// -*- mode: c++; -*-

#pragma once

#include <fstream>
#include <string>
#include <vector>

namespace pof::vp {

// Reader for Volition Packfiles (.vp), the FreeSpace 2 asset archives.

struct header_t
{
    char signature[4]; // "VPVP"
    int version;       // 2
    int diroffset;     // bytes from the beginning of the file
    int direntries;    // number of files in the directory
};

struct dirent_t
{
    int offset; // from the beginning of the file
    int size;
    char filename[32]; // null-terminated
    int timestamp;     // seconds since 1970-01-01, as findfirst/findnext reports
};

class reader_t
{
    std::vector< dirent_t > m_files;
    header_t m_header{};
    std::ifstream m_file;
    std::string m_path;

    int load_directory();

public:
    reader_t() = default;
    explicit reader_t(std::string filename) { open(filename); }

    bool open(std::string filename)
    {
        m_file.open(filename.c_str(), std::ios::binary);
        if (!m_file)
            return false;

        m_path = filename;
        m_files.clear();
        load_directory();
        m_file.close();
        return true;
    }

    const dirent_t &get_info(int fileno) { return m_files[fileno]; }

    int find_file(std::string filename);
    int find_file_wild(std::string pattern, int start = 0);

    int load_file(int fileno, std::vector< char > &membuffer);
    int file_size(int fileno) { return m_files[fileno].size; }
    std::string file_name(int fileno);

    static bool read_from_vp(std::string vp, std::string filename,
                             std::string destination);
};

} // namespace pof::vp
