// -*- mode: c++; -*-

#pragma once

// In-memory representations of the chunks in a POF BSP tree. Each chunk knows
// how to read its own body from a reader positioned just past the block header.

#include <geometry/vec3d.hh>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pof::bsp {

class reader;

struct block_header_t
{
    int id{};
    //0 - EOF, 1 - DEFPOINTS, 2 - FLATPOLY, 3 - TMAPPOLY, 4 - SORTNORM, 5 - BOUNDBOX
    int size{}; // whole chunk, in bytes

    void read(reader &r);
};


struct defpoints_t // 1 - defines the vertices and their normals
{
    int n_verts{};
    int n_norms{};
    int offset{}; // from chunk start to the vertex data
    std::vector< std::uint8_t > norm_counts; // normals per vertex; n_verts long

    geom::vec_array_t vertex_data; // one point per vertex
    geom::vec_array_t normals; // every vertex normal, flattened in vertex order

    void read(reader &r, std::size_t chunk_start);
};


struct flat_vertex_t
{
    unsigned short vertnum{}; // indices into defpoints' vertex / normal arrays
    unsigned short normnum{};

    void read(reader &r);
};

struct flat_poly_t // 2 - FLATPOLY - flat (non-textured) polygon
{
    geom::vec_t normal{};
    geom::vec_t center{};
    float radius{};
    int nverts{};
    std::uint8_t red{};
    std::uint8_t green{};
    std::uint8_t blue{};
    std::uint8_t pad{};
    std::vector< flat_vertex_t > verts;

    void read(reader &r);
};

struct tmap_vertex_t
{
    unsigned short vertnum{}; // indices into defpoints' vertex / normal arrays
    unsigned short normnum{};
    float u{};
    float v{};

    void read(reader &r);
};

struct tmap_poly_t // 3 - TMAPPOLY - textured polygon
{
    geom::vec_t normal{};
    geom::vec_t center{};
    float radius{};
    int nverts{};
    int tmap_num{};
    std::vector< tmap_vertex_t > verts;

    void read(reader &r);
};


struct sort_norm_t // 4 - SORTNORM - a plane that splits the model recursively
{
    geom::vec_t plane_normal{};
    geom::vec_t plane_point{};
    int reserved{}; // set to 0
    int front_offset{}; // recurse into each of these if non-zero
    int back_offset{};
    int prelist_offset{};
    int postlist_offset{};
    int online_offset{};
    geom::vec_t min_bounding_box_point{}; // of all polys under here
    geom::vec_t max_bounding_box_point{};

    void read(reader &r);
};


} // namespace pof::bsp
