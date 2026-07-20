// -*- mode: c++; -*-
#include <util/nul_strings.hh>

#include <algorithm>

std::vector< std::string >
parse_nul_separated_strings(std::span< const char > bytes)
{
    std::vector< std::string > strings;

    while (!bytes.empty() && bytes.front() != '\0') {
        const auto terminator = std::ranges::find(bytes, '\0');
        const auto length = static_cast< std::size_t >(
            std::ranges::distance(bytes.begin(), terminator));
        strings.emplace_back(bytes.data(), length);

        if (terminator == bytes.end())
            break;

        bytes = bytes.subspan(length + 1);
    }

    return strings;
}
