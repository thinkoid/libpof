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

#include <sys/types.h>
#include <dirent.h>

#include <string>
#include <vector>

class FileList
{
private:
    std::vector< std::string > files;
    std::string listeddir;

public:
    static int new_search;
    bool inList(const std::string &filename) const;

    FileList();
    FileList(const std::string &dir, const std::string &filter = "*")
    {
        GetList(dir, filter);
    }

    void GetList(const std::string &dir, const std::string &filter = "*");

    void Clear() { files.clear(); }
    size_t Size() const { return files.size(); }

    const std::string &operator[](size_t index) const { return files[index]; }
    FileList operator+=(const FileList &list2);

    size_t wild_search(std::string search, size_t start = 0) const;

    std::string getDir() const { return listeddir; }
};

// used for resolving case-insensative paths to case-sensative ones
// root can be fed an already-normalized path to resolve from
bool PlatformNormalize(std::string &normpath, const std::string &path,
                       const std::string root = "");

size_t wildcmp(const char *wild, const char *string);

// could be useful
std::streamoff getFilesize(std::string filename);
size_t Expand(std::string str, char c, std::vector< std::string > &StrArray);

// *Grubmle* apparently stricmp isn't standard
std::string strUpper(const std::string &str);
std::string strLower(const std::string &str);

#endif
