// -*- mode: c++; -*-

#pragma once

#include <algorithm>
#include <string>
#include <string_view>

constexpr char
ascii_lower(char value) noexcept
{
    if (value >= 'A' && value <= 'Z')
        return static_cast< char >(value + ('a' - 'A'));
    return value;
}

inline bool
ascii_iequals(std::string_view lhs, std::string_view rhs)
{
    return std::ranges::equal(lhs, rhs, {}, ascii_lower, ascii_lower);
}

inline bool
ascii_istarts_with(std::string_view value, std::string_view prefix)
{
    return value.size() >= prefix.size() &&
           ascii_iequals(value.substr(0, prefix.size()), prefix);
}

inline std::string
ascii_lowercase(std::string_view value)
{
    std::string result(value);
    std::ranges::transform(result, result.begin(), ascii_lower);
    return result;
}
