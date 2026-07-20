// -*- mode: c++; -*-

#pragma once

#include <span>
#include <string>
#include <vector>

std::vector< std::string >
parse_nul_separated_strings(std::span< const char > bytes);
