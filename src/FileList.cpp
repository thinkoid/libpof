/***************************************************************************
   FileList.cpp  -  Cross Platform directory list class
                             -------------------

    begin                : Oct 20, 2003
    copyright            : (C) 2000-2003 by Derek Meek
    email                : kazan@cs.iastate.edu

	Author(s)			 : Derek Meek
 ***************************************************************************/

#if defined(_WIN32) // win32
#include <windows.h>
#include <wx/msw/winundef.h>
#include <tchar.h>
#pragma warning(disable : 4786)

#else // !win32

#include <sys/types.h>
#include <dirent.h>
#include <algorithm>

#endif // win32 check

#include "FileList.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <limits>

std::string
strUpper(const std::string &str)
{
    std::string retval = str;
    for (unsigned int i = 0; i < retval.length(); i++)
        retval[i] = retval[i] & 0xDF; //1101111
    return retval;
    //return _strupr(str.c_str());
}

std::string
strLower(const std::string &str)
{
    std::string retval = str;
    for (unsigned int i = 0; i < retval.length(); i++)
        retval[i] = retval[i] | 0x20; //00100000
    return retval;
    //return _strlwr(str.c_str());
}

//****************************************************************************

FileList::FileList()
{
    files.resize(0);
}

//****************************************************************************

FileList
FileList::operator+=(const FileList &list2)
{
    size_t oldsize = files.size();
    files.resize(oldsize + list2.Size());

    for (size_t i = oldsize; i < files.size(); i++) {
        files[i] = list2[i - oldsize];
    }

    return *this;
}

//****************************************************************************

bool
FileList::inList(const std::string &filename) const
{
    std::string fname = strLower(filename), curfile;
    for (unsigned int i = 0; i < files.size(); i++) {
        curfile = strLower(files[i]);
        if (!strcmp(curfile.c_str(), fname.c_str()))
            return true;
    }

    return false;
}

//****************************************************************************

void
FileList::GetList(const std::string &dir, const std::string &filter)
{
    unsigned int numFiles = 0;
    files.resize(50); // good starting number

#if defined(_WIN32)
    // ------------------------------
    // Windows Implementation
    // ------------------------------
    // sorry, can't be bothered getting the unicode version working...
    WIN32_FIND_DATAA FoundFile;
    memset((char *)&FoundFile, 0, sizeof(WIN32_FIND_DATAA));
    HANDLE DirHandle;

    std::string SearchPattern = dir + "\\" + filter;

    DirHandle = FindFirstFileA(SearchPattern.c_str(), &FoundFile);

    if (DirHandle != INVALID_HANDLE_VALUE) {
        do {
            if (!(FoundFile.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                (FoundFile.cFileName[0] != '\0')) {
                if (numFiles >= files.size())
                    files.resize(files.size() * 2);

                files[numFiles] = FoundFile.cFileName;
                numFiles++;
            }

        } while (FindNextFileA(DirHandle, &FoundFile));
        FindClose(DirHandle);
    }

#else
    // ------------------------------
    // Linux Implementation
    // ------------------------------
    DIR *mydir;
    mydir = opendir(dir.c_str());

    dirent *curfile;
    std::string lfilter(filter.size(), '\0');
    std::transform(filter.begin(), filter.end(), lfilter.begin(), tolower);
    std::string dname;
    if (mydir) {
        while ((curfile = readdir(mydir)) != NULL) {
            dname = curfile->d_name;
            std::transform(dname.begin(), dname.end(), dname.begin(), tolower);
            if (wildcmp(lfilter.c_str(), dname.c_str())) {
                if (numFiles >= files.size())
                    files.resize(files.size() * 2);

                files[numFiles] = curfile->d_name;
                numFiles++;
            }
        }

        closedir(mydir);
    }
#endif
    listeddir = dir;
    files.resize(numFiles);
}

//****************************************************************************
int FileList::new_search = -1;

size_t
FileList::wild_search(std::string search, size_t start) const
{
    search = strLower(search);
    std::string temp;
    for (size_t i = start + 1; i < files.size(); i++) {
        temp = strLower(files[i]);
        if (wildcmp(search.c_str(), temp.c_str()))
            return i;
    }
    return -1; //invalid
}

//****************************************************************************

// used for resolving case-insensative paths to case-sensative ones
// when appropriate IsCaseSensative() = true
bool
PlatformNormalize(std::string &normpath, const std::string &path,
                  const std::string root)
{
    if (!FileList::IsCaseSensative()) // windows simply returns identity
    {
        // should only get hit on windows
        if (root[root.length() - 1] != '\\') {
            normpath = root + "\\" + path;
        }
        else {
            normpath = root + path;
        }
        return true;
    }
    // else it's a *nix system - normalize it to / instead of \  -
    FileList curdir;
    normpath = root;
    // break path down into it's componants

    std::vector< std::string > parts;
    Expand(path, '/', parts);
    bool found;
    for (size_t i = 0; i < parts.size(); i++) {
        curdir.GetList(normpath);
        found = false;

        for (size_t j = 0; j < curdir.Size(); j++) {
            if (strLower(std::string(curdir[j])) ==
                strLower(std::string(parts[i]))) {
                normpath += std::string("/") + curdir[j];
                found = true;
                break;
            }
        }

        if (!found)
            return false; //yikes

        curdir.Clear();
    }

    return true;
}

//****************************************************************************

std::streamoff
getFilesize(std::string filename)
{
    std::ifstream is;
    is.open(filename.c_str(), std::ios::binary);

    // get length of file:
    is.seekg(0, std::ios::end);
    std::streamoff length = is.tellg();
    is.close();

    return length;
}

//****************************************************************************

size_t
Expand(std::string str, char c, std::vector< std::string > &StrArray)
// Breaks str into vector of std::strings cutting it appart at occurences of c
{
    size_t i = 0, splits = 0;
    StrArray.resize(1);
    size_t len = str.length();

    StrArray[0] = "";
    if (str[0] == c) //ignore leading c
        i++;
    if (str[len - 1] == c) //ignore trailing c
        len--;

    for (; i < len; i++) {
        if (str[i] != c)
            StrArray[splits] = StrArray[splits] + str[i];
        if (str[i] == c) {
            splits++;
            StrArray.resize(splits + 1);
        }
    }
    return splits + 1;
}

//****************************************************************************
// Shamelessly borrowed from http://www.codeproject.com/string/wildcmp.asp
//****************************************************************************

size_t
wildcmp(const char *wild, const char *string)
{
    const char *cp = NULL;
    const char *mp = NULL;

    while ((*string) && (*wild != '*')) {
        if ((*wild != *string) && (*wild != '?')) {
            return 0;
        }
        wild++;
        string++;
    }

    while (*string) {
        if (*wild == '*') {
            if (!*++wild) {
                return 1;
            }
            mp = wild;
            cp = string + 1;
        }
        else if ((*wild == *string) || (*wild == '?')) {
            wild++;
            string++;
        }
        else {
            wild = mp;
            string = cp++;
        }
    }

    while (*wild == '*') {
        wild++;
    }
    return !*wild;
}
