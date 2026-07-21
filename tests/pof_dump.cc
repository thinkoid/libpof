// -*- mode: c++; -*-
//
// Emits the canonical geometry projection for a POF model, in the same format
// as the FreeSpace 2 port's `pof_dump --geom`. Retail's loader is the only
// authoritative reading of the format, so that dump is the oracle and this is
// the thing under test; `pof_oracle.sh` diffs the two.
//
//   pof_dump <model.pof> [model.pof ...]
//
// Two differences between the readers are reconciled here rather than in the
// oracle, because both are libpof's own conventions and not properties of the
// file:
//
//   - libpof mirrors X on every point and normal as it parses (POFTranslate in
//     bsp/funcs.cc, inherited from PCS2). The negation is undone on the way out
//     so the dump speaks the coordinates the file actually stores.
//
//   - the two readers visit BSP branches in different orders (retail takes
//     pre/back/on/front/post, libpof front/back/pre/post/on), so they enumerate
//     the same polygons in a different sequence. Both sides sort the formatted
//     polygons, which removes the ordering difference without masking a real
//     one: a changed coordinate still changes a line.

#include <model/file.hh>
#include <model/types.hh>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// lowercase basename -- the oracle folds filename case so that an unpacked
// install and the VP archives produce the same text
std::string
fold_name(const std::string &path)
{
    std::string s = path.substr(path.find_last_of('/') + 1);
    for (char &c : s)
        c = char(std::tolower(static_cast< unsigned char >(c)));
    return s;
}

// +0 and -0 are the same point; which one a reader ends up holding depends on
// whether it negated an axis on the way in, so it says nothing about the model.
float
zero(float f)
{
    return f == 0.0f ? 0.0f : f;
}

// %.6g on both sides; the oracle prints with printf and so do we
void
append_triple(std::string &line, float a, float b, float c)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "(%.6g %.6g %.6g)", zero(a), zero(b),
                  zero(c));
    line += buf;
}

std::string
format_poly(const pof::model::poly_t &poly)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "    poly tex %d nv %d", poly.texture_id,
                  int(poly.verts.size()));
    std::string line = buf;

    for (const pof::model::vertex_t &v : poly.verts) {
        // -x undoes the parse-time mirror; the rest is stored as read
        line += ' ';
        append_triple(line, -v.point[0], v.point[1], v.point[2]);
        append_triple(line, -v.norm[0], v.norm[1], v.norm[2]);
        std::snprintf(buf, sizeof(buf), "(%.6g %.6g)", zero(v.u), zero(v.v));
        line += buf;
    }
    return line;
}

bool
dump(const std::string &path)
{
    pof::model::model_t model;

    if (model.LoadFromPOF(path) != 0) {
        std::printf("geom %s LOAD-FAILED\n", fold_name(path).c_str());
        return false;
    }

    std::printf("geom %s version %d\n", fold_name(path).c_str(),
                model.GetVersion());

    const int nobj = model.GetSOBJCount();
    std::printf("submodels %d\n", nobj);

    for (int i = 0; i < nobj; i++) {
        const pof::model::sobj_t &obj = model.SOBJ(i);
        std::printf("  sub %d \"%s\" parent %d\n", i, obj.name.c_str(),
                    obj.parent_sobj);

        std::vector< std::string > polys;
        polys.reserve(obj.polygons.size());
        for (const pof::model::poly_t &poly : obj.polygons)
            polys.push_back(format_poly(poly));

        std::sort(polys.begin(), polys.end());

        std::printf("  polys %d\n", int(polys.size()));
        for (const std::string &s : polys)
            std::printf("%s\n", s.c_str());
    }

    return true;
}

} // namespace

int
main(int argc, char *argv[])
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: pof_dump <model.pof> [model.pof ...]\n");
        return 2;
    }

    // the caller decides the order; the oracle is generated model by model
    bool ok = true;
    for (int i = 1; i < argc; i++)
        ok = dump(argv[i]) && ok;

    return ok ? 0 : 1;
}
