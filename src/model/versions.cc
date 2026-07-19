// -*- mode: c++; -*-
// Version strings. This file must be recompiled every build so the __DATE__/
// __TIME__ baked into PCS2_VERSION stays accurate (wired into the build step).

#include "model/versions.hh"

namespace {
const std::string build_time = std::string(__DATE__) + " " + __TIME__;
#ifdef PUBLIC_RELEASE
const std::string build_type = "Stable";
const std::string build_ver = "2.0";
#else
const std::string build_type = "Alpha";
const std::string build_ver = "2.1";
#endif
} // namespace

#ifdef _DEBUG
const std::string PCS2_VERSION =
    "PCS " + build_ver + " " + build_type + " Debug(" + build_time + ")";
#elif defined(PUBLIC_RELEASE)
const std::string PCS2_VERSION =
    "PCS " + build_ver + " " + build_type + " (" + build_time + ")";
#else
const std::string PCS2_VERSION =
    "PCS " + build_ver + " " + build_type + " Release(" + build_time + ")";
#endif

const std::string PCS2_COMP_VERSION = "PCS 2.0 Compiler Version 2 Final";
