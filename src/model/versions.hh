// -*- mode: c++; -*-

#pragma once

#include <string>

// Version banner strings embedded in saved models. Defined in versions.cc,
// which is recompiled each build so the baked-in __DATE__/__TIME__ stays fresh.
extern const std::string PCS2_VERSION;
extern const std::string PCS2_COMP_VERSION;
