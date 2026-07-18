// VPReader.cpp
// Derek Meek
// For Reading Volition Packfiles associated with freespace 2

#if !defined(_WIN32)
#include "compat/filelength.h"
#include "compat/strncmp.h"
#endif
#include "VPReader.h"
#include <cstring>
#include <fstream>

//***********************************************************************************************************************

std::string
VolitionPackfileReader::FileName(int fileno)
{
    std::string t = Files[fileno].filename;
    return t;
}

int
VolitionPackfileReader::LoadVPDirectory()
{
    VPFile.seekg(0);
    VPFile.read((char *)&HeaderData, sizeof(Read_VPHeader));

    if (_strnicmp(HeaderData.signature, "VPVP", 4))
        return -1; // bad signature

    if (HeaderData.version != 2)
        return -2; // bad version

    VPFile.seekg(0);
    VPFile.seekg(HeaderData.diroffset);
    Read_VPDirent DirentTemp;
    Files.resize(HeaderData.direntries);

    int i;
    for (i = 0; i < HeaderData.direntries; i++) {
        VPFile.read((char *)&DirentTemp, sizeof(Read_VPDirent));
        Files[i] = DirentTemp;

        if (VPFile.eof())
            break;
    }
    if (VPFile.eof()) {
        if (i < HeaderData.direntries)
            HeaderData.direntries = i;
    }
    VPFile.seekg(0);
    return HeaderData.direntries;
}

//***********************************************************************************************************************

int
VolitionPackfileReader::FindFileWild(std::string pattern, int start)
{
    for (int i = start + 1; i < HeaderData.direntries; i++) {
#ifdef UNIX
#define _strlwr(s) (s)
#endif
        if (wildcmp(_strlwr((char *)pattern.c_str()), _strlwr(Files[i].filename)))
#ifdef UNIX
#undef _strlwr
#endif
            return i;
    }

    return -1;
}

//***********************************************************************************************************************

int
VolitionPackfileReader::FindFile(std::string filename)
{
    for (int i = 0; i < HeaderData.direntries; i++) {
        if (!_strnicmp(filename.c_str(), Files[i].filename, 32))
            return i;
    }

    return -1;
}

//***********************************************************************************************************************

int
VolitionPackfileReader::LoadFile(int fileno,
                                 boost::scoped_array< char > &membuffer)
{
    std::ifstream readfile(lfname.c_str(), std::ios::binary);

    if (!readfile)
        return -2; //cannot open file

    membuffer.reset(NULL);
    if (fileno < 0 || fileno > HeaderData.direntries)
        return -1; // bad index;

    membuffer.reset(new char[Files[fileno].size]);
    readfile.seekg(0, std::ios::beg);
    readfile.seekg(Files[fileno].offset, std::ios::beg);

    readfile.read(membuffer.get(), Files[fileno].size);

    readfile.close();
    return Files[fileno].size;
}

//***********************************************************************************************************************

bool
VolitionPackfileReader::OpenFile(int fileno, std::ifstream &infile)
{
    infile.open(lfname.c_str(), std::ios::binary);
    infile.seekg(0, std::ios::beg);
    infile.seekg(Files[fileno].offset, std::ios::beg);

    return true;
}

//***********************************************************************************************************************

bool
operator<(Read_VPDirent &lhs, Read_VPDirent &rhs)
{
    return lhs.timestamp < rhs.timestamp;
}

//***********************************************************************************************************************

bool
operator>(Read_VPDirent &lhs, Read_VPDirent &rhs)
{
    return lhs.timestamp > rhs.timestamp;
}

bool
VolitionPackfileReader::ReadFromVP(std::string vp, std::string filename,
                                   std::string destination)
{
    using namespace std;
    VolitionPackfileReader VPR(vp);
    int filenum = VPR.FindFile(filename);
    if (filenum != -1) {
        boost::scoped_array< char > membuffer;
        VPR.LoadFile(filenum,
                     membuffer); // loadfile allocates the required size of memory

        ofstream outfile(destination.c_str(), ios::out | ios::binary);
        outfile.write(membuffer.get(), VPR.FileSize(filenum));
        outfile.close();
        return true;
    }
    return false;
}
