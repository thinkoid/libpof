#include "util/file_list.hh"
#include "util/ascii_case.hh"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

namespace {

class temporary_directory
{
public:
    temporary_directory()
        : path_(
              fs::temp_directory_path() /
              ("pcs2-file-list-" +
               std::to_string(
                   std::chrono::steady_clock::now().time_since_epoch().count())))
    {
        fs::create_directories(path_ / "Data" / "Maps");
        fs::create_directories(path_ / "Data" / "Models");
    }

    ~temporary_directory()
    {
        std::error_code error;
        fs::remove_all(path_, error);
    }

    const fs::path &path() const { return path_; }

private:
    fs::path path_;
};

void
touch(const fs::path &path)
{
    std::ofstream file(path);
    assert(file);
}

} // namespace

int
main()
{
    assert(ascii_lowercase("Model_[01].POF") == "model_[01].pof");
    assert(ascii_iequals("Thruster01", "thruster01"));
    assert(!ascii_iequals("Thruster01", "thruster02"));

    assert(wildcard_match("*.pof", "fighter.pof"));
    assert(wildcard_match("ship??.dds", "ship01.dds"));
    assert(!wildcard_match("*.pof", "fighter.pmf"));

    temporary_directory temporary;
    touch(temporary.path() / "archive.VP");
    touch(temporary.path() / "readme.txt");
    touch(temporary.path() / "Data" / "Maps" / "Ship.DDS");
    touch(temporary.path() / "Data" / "Maps" / "Ship-glow.DDS");

    FileList archives(temporary.path().string(), "*.vp");
    assert(archives.size() == 1);
    assert(archives.contains("ARCHIVE.vp"));

    FileList textures((temporary.path() / "Data" / "Maps").string());
    assert(fs::path(textures.full_path(0)).parent_path() ==
           temporary.path() / "Data" / "Maps");
    const auto first = textures.find_wildcard("ship*.dds");
    assert(first);
    const auto second = textures.find_wildcard("ship*.dds", first);
    assert(second);
    assert(!textures.find_wildcard("ship*.dds", second));

    std::string resolved;
    assert(resolve_case_insensitive_path(resolved, "data\\maps\\",
                                         temporary.path().string()));
    assert(fs::path(resolved) == temporary.path() / "Data" / "Maps");

    assert(resolve_case_insensitive_path(
        resolved, "maps",
        (temporary.path() / "Data" / "Models").parent_path().string()));
    assert(fs::path(resolved) == temporary.path() / "Data" / "Maps");
}
