// -*- mode: c++; -*-
#include <vp/reader.hh>

#include <util/file_list.hh>

#include <fstream>
#include <strings.h>

namespace pof::vp {

std::string
reader_t::file_name(int fileno)
{
    return m_files[fileno].filename;
}

int
reader_t::load_directory()
{
    m_file.seekg(0);
    m_file.read((char *)&m_header, sizeof(header_t));

    if (strncasecmp(m_header.signature, "VPVP", 4))
        return -1; // bad signature

    if (m_header.version != 2)
        return -2; // bad version

    m_file.seekg(m_header.diroffset);
    m_files.resize(m_header.direntries);

    int i;
    for (i = 0; i < m_header.direntries; i++) {
        dirent_t entry;
        m_file.read((char *)&entry, sizeof(dirent_t));
        m_files[i] = entry;

        if (m_file.eof())
            break;
    }
    if (m_file.eof() && i < m_header.direntries)
        m_header.direntries = i;

    m_file.seekg(0);
    return m_header.direntries;
}

int
reader_t::find_file_wild(std::string pattern, int start)
{
    for (int i = start + 1; i < m_header.direntries; i++) {
        if (wildcard_match(pattern, m_files[i].filename))
            return i;
    }
    return -1;
}

int
reader_t::find_file(std::string filename)
{
    for (int i = 0; i < m_header.direntries; i++) {
        if (!strncasecmp(filename.c_str(), m_files[i].filename, 32))
            return i;
    }
    return -1;
}

int
reader_t::load_file(int fileno, std::vector< char > &membuffer)
{
    std::ifstream readfile(m_path.c_str(), std::ios::binary);

    if (!readfile)
        return -2; // cannot open file

    membuffer.clear();
    if (fileno < 0 || fileno > m_header.direntries)
        return -1; // bad index

    membuffer.resize(m_files[fileno].size);
    readfile.seekg(m_files[fileno].offset, std::ios::beg);
    readfile.read(membuffer.data(), m_files[fileno].size);

    return m_files[fileno].size;
}

bool
reader_t::read_from_vp(std::string vp, std::string filename,
                          std::string destination)
{
    reader_t reader(vp);
    int filenum = reader.find_file(filename);
    if (filenum == -1)
        return false;

    std::vector< char > membuffer;
    reader.load_file(filenum, membuffer);

    std::ofstream outfile(destination.c_str(),
                          std::ios::out | std::ios::binary);
    outfile.write(membuffer.data(), reader.file_size(filenum));
    return true;
}

} // namespace pof::vp
