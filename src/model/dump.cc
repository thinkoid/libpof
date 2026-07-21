// -*- mode: c++; -*-
//
// The model dump: the cross-reader comparison and interchange format,
// specified in pofer's doc/model-dump-spec.md and implemented independently
// here, in pofer, and in the FS2 port's pof_dump --model (retail's loader,
// the authority). The three converge on that document, not on each other's
// sources.
//
// Two libpof conventions are undone on the way out, because they are this
// reader's and not the file's:
//
//   - libpof mirrors X on every point, normal and offset as it parses
//     (POFTranslate in bsp/funcs.cc, inherited from PCS2). The dump speaks
//     the file's own coordinates, so X is negated back; for the bounding
//     boxes that also swaps min and max on X, the same way the parse did.
//
//   - polygons arrive in libpof's BSP walk order. The dump orders them by a
//     key computed from the data -- the complete record, compared as values
//     -- so the order is a property of the model, not of any reader's walk.

#include <model/file.hh>
#include <model/types.hh>

#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace pof::model {

namespace {

// lowercase basename -- the dump folds filename case so that an unpacked
// install and the VP archives produce the same text
std::string
fold_name(const std::string &path)
{
    std::string s = path.substr(path.find_last_of('/') + 1);
    for (char &c : s)
        c = char(std::tolower(static_cast< unsigned char >(c)));
    return s;
}

// A NaN or infinity would poison both the text and the sort key's total
// order; no retail model contains one, so meeting one is corruption and the
// dump must die, not print.
float
canon(float f)
{
    if (!std::isfinite(f)) {
        std::fprintf(stderr, "libpof: non-finite float in model\n");
        std::exit(3);
    }
    return f == 0.0f ? 0.0f : f;
}

void
app(std::string &line, const char *fmt, ...)
{
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    line += buf;
}

void
app_f(std::string &line, float f)
{
    app(line, "%.9g", canon(f));
}

// every stored vector was X-mirrored at parse; this prints the file's own
void
app_vec(std::string &line, const geom::vec_t &v)
{
    app(line, "(%.9g %.9g %.9g)", canon(-v[0]), canon(v[1]), canon(v[2]));
}

// the file's row, from a parse-mirrored min/max pair: min.x = -max.x
void
app_boxes(std::string &line, const geom::vec_t &min, const geom::vec_t &max)
{
    app(line, "min (%.9g %.9g %.9g) max (%.9g %.9g %.9g)",
        canon(-max[0]), canon(min[1]), canon(min[2]),
        canon(-min[0]), canon(max[1]), canon(max[2]));
}

void
put(std::FILE *out, const std::string &line)
{
    std::fprintf(out, "%s\n", line.c_str());
}

// Retail's property-string accessor (get_user_prop_value): from the end of
// the key, skip whitespace and '=', take everything up to a control
// character. Empty doubles as absence for the callers here.
std::string
user_prop(const std::string &props, const char *key)
{
    const std::size_t pos = props.find(key);
    if (pos == std::string::npos)
        return {};

    const char *p = props.c_str() + pos + std::strlen(key);
    while (*p && (std::isspace((unsigned char)*p) || *p == '='))
        ++p;

    std::string value;
    for (; *p && !std::iscntrl((unsigned char)*p); ++p)
        value += *p;
    return value;
}

bool
iequals(const std::string &a, const std::string &b)
{
    if (a.size() != b.size())
        return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (std::tolower((unsigned char)a[i]) !=
            std::tolower((unsigned char)b[i]))
            return false;
    return true;
}

// Retail's ID_SOBJ movement interpretation (pofparse.cpp): a plain-rotation
// submodel is renamed a special rotation if it is a turret by name, and
// stripped of rotation altogether if it is a thruster, opts out via
// $special=no_rotate, or rotates without being a subsystem.
void
loaded_movement(const sobj_t &obj, int &type, int &axis)
{
    type = obj.movement_type;
    axis = obj.movement_axis;

    if (type == 1) {
        if (obj.name.find("turret") != std::string::npos ||
            obj.name.find("gun") != std::string::npos ||
            obj.name.find("cannon") != std::string::npos)
            type = 2;
        else if (obj.name.find("thruster") != std::string::npos)
            type = axis = -1;
    }

    bool has_subsystem = type != 1;

    if (obj.properties.find("$special") != std::string::npos) {
        const std::string value = user_prop(obj.properties, "$special");
        if (iequals(value, "subsystem"))
            has_subsystem = true;
        else if (iequals(value, "no_rotate"))
            type = axis = -1;
    }

    if (!has_subsystem)
        type = axis = -1;
}

// One polygon, carrying its own sort key: every field of the line, in the
// line's field order, as values -- a double holds an int and a float exactly,
// so one vector compares the mixed record lexicographically. Keying the
// complete record makes ties free: records equal on it are byte-identical.
struct dump_poly_t
{
    std::vector< double > key;
    std::string line;

    bool operator<(const dump_poly_t &rhs) const { return key < rhs.key; }
};

dump_poly_t
format_poly(const poly_t &poly)
{
    const bool textured = poly.texture_id >= 0;

    dump_poly_t out;
    out.key.push_back(textured ? 3 : 2); // the chunk opcodes' order

    if (textured) {
        out.key.push_back(poly.texture_id);
        app(out.line, "      poly tex %d nv %d normal ", poly.texture_id,
            int(poly.verts.size()));
    } else {
        out.key.push_back(poly.red);
        out.key.push_back(poly.green);
        out.key.push_back(poly.blue);
        app(out.line, "      poly flat %d %d %d nv %d normal ", poly.red,
            poly.green, poly.blue, int(poly.verts.size()));
    }

    out.key.push_back(double(poly.verts.size()));

    for (float f : { -poly.norm[0], poly.norm[1], poly.norm[2],
                     -poly.center[0], poly.center[1], poly.center[2],
                     poly.radius })
        out.key.push_back(canon(f));

    app_vec(out.line, poly.norm);
    out.line += " center ";
    app_vec(out.line, poly.center);
    out.line += " radius ";
    app_f(out.line, poly.radius);

    for (const vertex_t &v : poly.verts) {
        for (float f : { -v.point[0], v.point[1], v.point[2], -v.norm[0],
                         v.norm[1], v.norm[2] })
            out.key.push_back(canon(f));

        out.line += ' ';
        app_vec(out.line, v.point);
        app_vec(out.line, v.norm);

        if (textured) {
            out.key.push_back(canon(v.u));
            out.key.push_back(canon(v.v));
            app(out.line, "(%.9g %.9g)", canon(v.u), canon(v.v));
        }
    }

    return out;
}

} // namespace

void
model_t::dump(std::FILE *out, const std::string &path)
{
    std::string line;

    std::fprintf(out, "model %s version %d\n", fold_name(path).c_str(),
                 pof_version);
    std::fprintf(out, "flags %d\n",
                 header.obj_flags | (has_autocenter ? 2 : 0));
    std::fprintf(out, "radius %.9g\n", canon(header.max_radius));

    // the file's rows, from the parse-mirrored pair: min.x = -max.x
    std::fprintf(out, "min (%.9g %.9g %.9g)\n",
                 canon(-header.max_bounding[0]), canon(header.min_bounding[1]),
                 canon(header.min_bounding[2]));
    std::fprintf(out, "max (%.9g %.9g %.9g)\n",
                 canon(-header.min_bounding[0]), canon(header.max_bounding[1]),
                 canon(header.max_bounding[2]));

    line = "mass ";
    app_f(line, header.mass);
    put(out, line);

    line = "mass_center ";
    app_vec(line, header.mass_center);
    put(out, line);

    // memcpy'd from the file, never mirrored: rows are the file's rows
    line = "moi ";
    for (int r = 0; r < 3; ++r) {
        if (r)
            line += ' ';
        app(line, "(%.9g %.9g %.9g)", canon(header.MOI[r][0]),
            canon(header.MOI[r][1]), canon(header.MOI[r][2]));
    }
    put(out, line);

    if (has_autocenter) {
        line = "autocenter ";
        app_vec(line, autocentering);
        put(out, line);
    }

    std::fprintf(out, "details %d", int(header.detail_levels.size()));
    for (int i : header.detail_levels)
        std::fprintf(out, " %d", i);
    std::fprintf(out, "\n");

    std::fprintf(out, "debris %d", int(header.debris_pieces.size()));
    for (int i : header.debris_pieces)
        std::fprintf(out, " %d", i);
    std::fprintf(out, "\n");

    std::fprintf(out, "cross_sections %d\n",
                 int(header.cross_sections.size()));
    for (std::size_t i = 0; i < header.cross_sections.size(); ++i) {
        line.clear();
        app(line, "  xc %d depth ", int(i));
        app_f(line, header.cross_sections[i].depth);
        line += " radius ";
        app_f(line, header.cross_sections[i].radius);
        put(out, line);
    }

    std::fprintf(out, "lights %d\n", int(header.lights.size()));
    for (std::size_t i = 0; i < header.lights.size(); ++i) {
        line.clear();
        app(line, "  light %d ", int(i));
        app_vec(line, header.lights[i].point);
        app(line, " type %d", header.lights[i].type);
        put(out, line);
    }

    // Retail retains, of all the special points, only the z of those named
    // $split; the rest convert to ship subsystems against an external table,
    // or drop. z was never mirrored.
    {
        std::vector< float > splits;
        for (const special_t &sp : special)
            if (sp.name.find("$split") != std::string::npos)
                splits.push_back(sp.point[2]);

        std::fprintf(out, "split_planes %d", int(splits.size()));
        for (float z : splits)
            std::fprintf(out, " %.9g", canon(z));
        std::fprintf(out, "\n");
    }

    std::fprintf(out, "textures %d\n", int(textures.size()));
    for (std::size_t i = 0; i < textures.size(); ++i)
        std::fprintf(out, "  tex %d \"%s\"\n", int(i), textures[i].c_str());

    std::fprintf(out, "submodels %d\n", int(subobjects.size()));
    for (std::size_t i = 0; i < subobjects.size(); ++i) {
        const sobj_t &obj = subobjects[i];

        std::fprintf(out, "  sub %d \"%s\" parent %d\n", int(i),
                     obj.name.empty() ? "unknown object name"
                                      : obj.name.c_str(),
                     obj.parent_sobj);

        int type, axis;
        loaded_movement(obj, type, axis);
        std::fprintf(out, "    movement type %d axis %d\n", type, axis);

        line = "    radius ";
        app_f(line, obj.radius);
        line += " offset ";
        app_vec(line, obj.offset);
        line += " center ";
        app_vec(line, obj.geometric_center);
        put(out, line);

        line = "    ";
        app_boxes(line, obj.bounding_box_min_point,
                  obj.bounding_box_max_point);
        put(out, line);

        std::vector< dump_poly_t > polys;
        polys.reserve(obj.polygons.size());
        for (const poly_t &poly : obj.polygons)
            polys.push_back(format_poly(poly));

        std::sort(polys.begin(), polys.end());

        std::fprintf(out, "    polys %d\n", int(polys.size()));
        for (const dump_poly_t &poly : polys)
            put(out, poly.line);
    }

    // weapons holds the GPNT banks then the MPNT banks, each in file order
    for (int wtype = 0; wtype < 2; ++wtype) {
        int nbanks = 0;
        for (const slot_t &bank : weapons)
            if (bank.type == (wtype ? MISSILE : GUN))
                nbanks++;

        std::fprintf(out, "%s %d\n", wtype ? "missiles" : "guns", nbanks);

        int index = 0;
        for (const slot_t &bank : weapons) {
            if (bank.type != (wtype ? MISSILE : GUN))
                continue;

            std::fprintf(out, "  bank %d slots %d\n", index++,
                         int(bank.muzzles.size()));

            for (std::size_t j = 0; j < bank.muzzles.size(); ++j) {
                line.clear();
                app(line, "    slot %d point ", int(j));
                app_vec(line, bank.muzzles[j].point);
                line += " normal ";
                app_vec(line, bank.muzzles[j].norm);
                put(out, line);
            }
        }
    }

    // Retail keeps one turret per base submodel, last bank winning, and does
    // not retain which chunk (gun or missile) it came from. The turrets
    // vector holds TGUN banks then TMIS banks, each in file order.
    {
        struct merged_t
        {
            int arm;
            geom::vec_t norm;
            geom::vec_array_t points;
        };

        std::map< int, merged_t > merged;
        for (const turret_t &bank : turrets)
            merged[bank.parent] = { bank.physical_parent, bank.norm,
                                    bank.fire_points };

        std::fprintf(out, "turrets %d\n", int(merged.size()));

        for (const auto &[base, turret] : merged) {
            line.clear();
            app(line, "  turret sub %d arm %d normal ", base, turret.arm);
            app_vec(line, turret.norm);
            app(line, " points %d", int(turret.points.size()));
            for (const geom::vec_t &point : turret.points) {
                line += ' ';
                app_vec(line, point);
            }
            put(out, line);
        }
    }

    std::fprintf(out, "docks %d\n", int(docking.size()));
    for (std::size_t i = 0; i < docking.size(); ++i) {
        const dock_point_t &dock = docking[i];

        std::string name = user_prop(dock.properties, "$name");
        if (name.empty()) {
            name = "<unnamed bay A>";
            name[13] = char('A' + int(i));
        }

        line.clear();
        app(line, "  dock %d \"%s\" paths %d", int(i), name.c_str(),
            int(dock.paths.size()));
        for (int p : dock.paths)
            app(line, " %d", p);
        app(line, " slots %d", int(dock.dockpoints.size()));
        put(out, line);

        for (std::size_t j = 0; j < dock.dockpoints.size(); ++j) {
            line.clear();
            app(line, "    slot %d point ", int(j));
            app_vec(line, dock.dockpoints[j].point);
            line += " normal ";
            app_vec(line, dock.dockpoints[j].norm);
            put(out, line);
        }
    }

    std::fprintf(out, "thrusters %d\n", int(thrusters.size()));
    for (std::size_t i = 0; i < thrusters.size(); ++i) {
        const thruster_t &bank = thrusters[i];

        std::fprintf(out, "  bank %d slots %d\n", int(i),
                     int(bank.glow_points.size()));

        for (std::size_t j = 0; j < bank.glow_points.size(); ++j) {
            line.clear();
            app(line, "    slot %d point ", int(j));
            app_vec(line, bank.glow_points[j].pos);
            line += " normal ";
            app_vec(line, bank.glow_points[j].norm);
            line += " radius ";
            app_f(line, bank.glow_points[j].radius);
            put(out, line);
        }
    }

    std::fprintf(out, "eyes %d\n", int(eyes.size()));
    for (std::size_t i = 0; i < eyes.size(); ++i) {
        line.clear();
        app(line, "  eye %d parent %d point ", int(i), eyes[i].sobj_number);
        app_vec(line, eyes[i].sobj_offset);
        line += " normal ";
        app_vec(line, eyes[i].norm);
        put(out, line);
    }

    std::fprintf(out, "shield verts %d tris %d\n",
                 int(shield_mesh.verts.size()), int(shield_mesh.tris.size()));
    for (std::size_t i = 0; i < shield_mesh.verts.size(); ++i) {
        line.clear();
        app(line, "  v %d ", int(i));
        app_vec(line, shield_mesh.verts[i]);
        put(out, line);
    }
    for (std::size_t i = 0; i < shield_mesh.tris.size(); ++i) {
        const shield_triangle_t &tri = shield_mesh.tris[i];
        line.clear();
        app(line, "  tri %d normal ", int(i));
        app_vec(line, tri.norm);
        app(line, " verts %d %d %d neighbors %d %d %d", tri.verts[0],
            tri.verts[1], tri.verts[2], tri.neighbors[0], tri.neighbors[1],
            tri.neighbors[2]);
        put(out, line);
    }

    std::fprintf(out, "paths %d\n", int(ai_paths.size()));
    for (std::size_t i = 0; i < ai_paths.size(); ++i) {
        const path_t &path = ai_paths[i];

        // The parent name loses its leading '$', and resolves to the last
        // submodel matching it case-insensitively, -1 when none does.
        std::string parent = path.parent;
        if (!parent.empty() && parent[0] == '$')
            parent.erase(0, 1);

        int sub = -1;
        for (std::size_t j = 0; j < subobjects.size(); ++j)
            if (iequals(subobjects[j].name, parent))
                sub = int(j);

        std::fprintf(out, "  path %d \"%s\" parent \"%s\" sub %d verts %d\n",
                     int(i), path.name.c_str(), parent.c_str(), sub,
                     int(path.verts.size()));

        for (std::size_t j = 0; j < path.verts.size(); ++j) {
            const pvert_t &vert = path.verts[j];
            line.clear();
            app(line, "    vert %d ", int(j));
            app_vec(line, vert.pos);
            line += " radius ";
            app_f(line, vert.radius);
            app(line, " turrets %d", int(vert.turrets.size()));
            for (int t : vert.turrets)
                app(line, " %d", t);
            put(out, line);
        }
    }

    std::fprintf(out, "insignia %d\n", int(insignia.size()));
    for (std::size_t i = 0; i < insignia.size(); ++i) {
        const insig_t &ins = insignia[i];

        line.clear();
        app(line, "  ins %d detail %d offset ", int(i), ins.lod);
        app_vec(line, ins.offset);
        app(line, " faces %d", int(ins.faces.size()));
        put(out, line);

        for (std::size_t f = 0; f < ins.faces.size(); ++f) {
            const insig_face_t &face = ins.faces[f];
            line.clear();
            app(line, "    face %d", int(f));
            for (int k = 0; k < 3; ++k)
                app(line, " (%.9g %.9g %.9g %.9g %.9g)",
                    canon(-face.verts[k][0]), canon(face.verts[k][1]),
                    canon(face.verts[k][2]), canon(face.u[k]),
                    canon(face.v[k]));
            put(out, line);
        }
    }
}

} // namespace pof::model
