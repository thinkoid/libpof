// -*- mode: c++; -*-
//
// Emits the model dump for each POF given: the cross-reader comparison and
// interchange format (pofer doc/model-dump-spec.md). Retail's loader is the
// only authoritative reading of the format, so the FS2 port's `pof_dump
// --model` output is the oracle and this is the thing under test;
// `pof_oracle.sh` pins the agreement.
//
//   pof-dump <model.pof> [model.pof ...]

#include <model/file.hh>

#include <cstdio>
#include <string>

namespace {

bool
dump(const std::string &path)
{
    pof::model::model_t model;

    if (model.LoadFromPOF(path) != 0) {
        std::fprintf(stderr, "pof-dump: cannot load %s\n", path.c_str());
        return false;
    }

    model.dump(stdout, path);
    return true;
}

} // namespace

int
main(int argc, char **argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: pof-dump <model.pof> ...\n");
        return 2;
    }

    bool ok = true;
    for (int i = 1; i < argc; i++)
        ok = dump(argv[i]) && ok;

    return ok ? 0 : 1;
}
