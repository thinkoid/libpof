/***************************************************************************
   FileList.cpp  -  Directory list class
                             -------------------

    begin                : Oct 20, 2003
    copyright            : (C) 2000-2003 by Derek Meek
    email                : kazan@cs.iastate.edu

	Author(s)				: Derek Meek
 ***************************************************************************/

#include "util/file_list.hh"

#include "util/ascii_case.hh"

#include <algorithm>
#include <filesystem>
#include <fnmatch.h>
#include <system_error>

namespace fs = std::filesystem;

bool
wildcard_match(std::string_view pattern, std::string_view value)
{
    const std::string pattern_string(pattern);
    const std::string value_string(value);
    return fnmatch(pattern_string.c_str(), value_string.c_str(), 0) == 0;
}

bool
FileList::contains(const std::string &filename) const
{
    return std::ranges::any_of(files, [&](const std::string &candidate) {
        return ascii_iequals(candidate, filename);
    });
}

void
FileList::scan(const std::string &dir, const std::string &filter)
{
    files.clear();
    listeddir = dir;

    const std::string folded_filter = ascii_lowercase(filter);
    std::error_code error;
    fs::directory_iterator entry(dir, error);
    const fs::directory_iterator end;

    while (!error && entry != end) {
        const std::string filename = entry->path().filename().string();
        if (wildcard_match(folded_filter, ascii_lowercase(filename)))
            files.push_back(filename);
        entry.increment(error);
    }
}

std::string
FileList::full_path(size_t index) const
{
    return (fs::path(listeddir) / files[index]).string();
}

std::optional< size_t >
FileList::find_wildcard(std::string_view search,
                        std::optional< size_t > start) const
{
    const std::string folded_search = ascii_lowercase(search);
    const size_t first = start ? *start + 1 : 0;
    for (size_t i = first; i < files.size(); ++i) {
        if (wildcard_match(folded_search, ascii_lowercase(files[i])))
            return i;
    }
    return std::nullopt;
}

bool
resolve_case_insensitive_path(std::string &resolved, const std::string &path,
                              const std::string root)
{
    std::string portable_path = path;
    std::ranges::replace(portable_path, '\\', '/');
    resolved = root;

    for (const fs::path &part : fs::path(portable_path)) {
        if (part.empty() || part == "/" || part == ".")
            continue;

        const std::string directory = resolved.empty() ? "." : resolved;
        const FileList entries(directory);
        bool found = false;
        for (size_t i = 0; i < entries.size(); ++i) {
            if (ascii_iequals(entries[i], part.string())) {
                resolved = (fs::path(resolved) / entries[i]).string();
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }

    return true;
}
