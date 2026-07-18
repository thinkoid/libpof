/***************************************************************************
   FileList.h  -  Cross Platform directory list class
                             -------------------

    begin                : Oct 20, 2003
    copyright            : (C) 2000-2003 by Derek Meek
    email                : kazan@cs.iastate.edu

	Author(s)			 : Derek Meek
 ***************************************************************************/

#if !defined(_FILELIST_H_)
#define _FILELIST_H_

#if defined(_WIN32) // win32
#include <windows.h>
#include <wx/msw/winundef.h>
#pragma warning(disable : 4786)

#else // !win32

#include <sys/types.h>
#include <dirent.h>

#endif // win32 check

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

    void Clear() { files.resize(0); }
    size_t Size() const { return files.size(); }

    const std::string &operator[](size_t index) const { return files[index]; }
    FileList operator+=(const FileList &list2);

    size_t wild_search(std::string search, size_t start = 0) const;

    static bool IsCaseSensative()
    {
#if defined(_WIN32)
        return false;
#else
        return true;
#endif
    }

    std::string getDir() const { return listeddir; }
};

// used for resolving case-insensative paths to case-sensative ones
// when appropriate IsCaseSensative() = true
// root can be fed an already-normalized path to resolve from
bool PlatformNormalize(std::string &normpath, const std::string &path,
                       const std::string root = "");

// really only used in the non-windows version, but it's useful
size_t wildcmp(const char *wild, const char *string);

// could be useful
std::streamoff getFilesize(std::string filename);
size_t Expand(std::string str, char c, std::vector< std::string > &StrArray);

// *Grubmle* apparently stricmp isn't standard
std::string strUpper(const std::string &str);
std::string strLower(const std::string &str);

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-
// returns whether a value exists in the array
template< class vec_type >
bool
in_array(const std::vector< vec_type > &vec, const vec_type &val)
{
    for (unsigned int i = 0; i < vec.size(); i++) {
        if (vec[i] == val)
            return true;
    }
    return false;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-
// returns whether a value exists in the array
template< class vec_type >
int
find(const std::vector< vec_type > &vec, const vec_type &val)
{
    for (unsigned int i = 0; i < vec.size(); i++) {
        if (vec[i] == val)
            return i;
    }
    return -1;
}

#endif
