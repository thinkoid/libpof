// VPReader.h
// Derek Meek
// For Reading Volition Packfiles associated with freespace 2

//#include <iostream.h>
#include <fstream>

#if !defined(_VPREADER_H__)
#define _VPREADER_H__
#include <string>
#include "FileList.h"
#include <memory.h>
#include <boost/scoped_array.hpp>

struct Read_VPHeader
{
    char signature[4]; //"VPVP"
    int version; //"2"
    int diroffset; //bytes from beginning of file
    int direntries; //number of files in directory
};

struct Read_VPDirent
{
    int offset; //from beginning of file
    int size;
    char filename[32]; //Null-terminated string
    int timestamp; //The time the file was last modified in seconds since 1.1.1970 0:00
    // Same as from calling findfirst/findnext file using any C compiler.
};
bool operator<(Read_VPDirent &lhs, Read_VPDirent &rhs);
bool operator>(Read_VPDirent &lhs, Read_VPDirent &rhs);

class VolitionPackfileReader
{
private:
    // let's use a linked list
    std::vector< Read_VPDirent > Files;
    Read_VPHeader HeaderData;
    std::ifstream VPFile;

    std::string lfname;
    int LoadVPDirectory();

public:
    VolitionPackfileReader() { memset(&HeaderData, 0, sizeof(Read_VPHeader)); }
    VolitionPackfileReader(std::string filename) { OpenVP(filename); }
    ~VolitionPackfileReader()
    {
        if (VPFile.is_open())
            VPFile.close();
        memset(&HeaderData, 0, sizeof(Read_VPHeader));
    }

    bool OpenVP(std::string filename)
    {
        VPFile.open(filename.c_str(), std::ios::binary);
        if (!VPFile)
            return false;

        /* validity checks */

        lfname = filename;
        Files.resize(0);
        LoadVPDirectory();
        VPFile.close();
        return true;
    }

    const Read_VPDirent &GetInfo(int fileno) { return Files[fileno]; }

    int FindFile(std::string filename);
    int FindFileWild(std::string pattern, int start = 0);

    size_t NumFiles() { return Files.size(); }

    int
    LoadFile(int fileno,
             boost::scoped_array< char >
                 &membuffer); // reference to a pointer - Data is ALLOCED AT READ

    bool OpenFile(int fileno, std::ifstream &infile);

    int FileSize(int fileno) { return Files[fileno].size; }
    std::string FileName(int fileno);

    void Reset()
    {
        if (VPFile.is_open())
            VPFile.close();
        Files.resize(0);
        memset(&HeaderData, 0, sizeof(Read_VPHeader));
    }
    static bool ReadFromVP(std::string vp, std::string filename,
                           std::string destination);
};

#endif
