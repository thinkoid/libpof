#include "util/nul_strings.hh"

#include <array>
#include <cassert>
#include <string>
#include <vector>

int
main()
{
    assert(parse_nul_separated_strings({}).empty());

    const std::array terminated{ 'f', 'i', 'r', 's', 't', '\0', 's',
                                 'e', 'c', 'o', 'n', 'd', '\0' };
    assert(parse_nul_separated_strings(terminated) ==
           std::vector< std::string >({ "first", "second" }));

    const std::array unterminated{ 'f', 'i', 'n', 'a', 'l' };
    assert(parse_nul_separated_strings(unterminated) ==
           std::vector< std::string >({ "final" }));

    std::array< char, 200 > full_chunk;
    full_chunk.fill('x');
    const auto strings = parse_nul_separated_strings(full_chunk);
    assert(strings.size() == 1);
    assert(strings.front().size() == full_chunk.size());

    const std::array leading_terminator{ '\0', 'i', 'g', 'n', 'o', 'r', 'e' };
    assert(parse_nul_separated_strings(leading_terminator).empty());
}
