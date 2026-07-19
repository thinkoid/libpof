/***************************************************************************
   FileList.h  -  Directory list class
                             -------------------

    begin                : Oct 20, 2003
    copyright            : (C) 2000-2003 by Derek Meek
    email                : kazan@cs.iastate.edu

	Author(s)			 : Derek Meek
 ***************************************************************************/

#if !defined(_FILELIST_H_)
#define _FILELIST_H_

#include <optional>
#include <string>
#include <string_view>
#include <vector>

class FileList
{
private:
    std::vector< std::string > files;
    std::string listeddir;

public:
    bool contains(const std::string &filename) const;

    FileList() = default;
    explicit FileList(const std::string &dir, const std::string &filter = "*")
    {
        scan(dir, filter);
    }

    void scan(const std::string &dir, const std::string &filter = "*");

    size_t size() const { return files.size(); }

    const std::string &operator[](size_t index) const { return files[index]; }
    std::string full_path(size_t index) const;

    std::optional< size_t >
    find_wildcard(std::string_view search,
                  std::optional< size_t > start = std::nullopt) const;

    const std::string &directory() const { return listeddir; }
};

bool resolve_case_insensitive_path(std::string &resolved, const std::string &path,
                                   const std::string root = "");

bool wildcard_match(std::string_view pattern, std::string_view value);

#endif
