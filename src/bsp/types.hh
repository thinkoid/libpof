// -*- mode: c++; -*-

#pragma once

// In-memory representations of the chunks in a POF BSP tree.

#include <geometry/vec3d.hh>

#include <string>
#include <vector>

// Shared with the UI colour code; kept at global scope by design.
typedef unsigned char byte;

namespace pof::bsp {

struct block_header_t
{
    int id;
    //0 - EOF, 1 - DEFPOINTS, 2 - FLATPOLY, 3 - IMAPPOLY, 4- SORTNORM, 5- BOUNDBOX
    int size; //number of bytes in this structure instance - dynamic

    int Read(char *buffer);
    int Write(char *buffer);
    int MySize() { return 8; }
};


struct vertex_data_t
{
    geom::vec3_t< float > vertex{};
    std::vector< geom::vec3_t< float > > norms;
};

struct defpoints_t // 1 - Defines Verticies
{
    block_header_t head; //8			|8
    int n_verts; //4			|12
    int n_norms; //4			|16
    int offset; //4			|20			|from start of chunk to vertex data
    std::vector< unsigned char >
        norm_counts; //n_norms	|20+n_norms	|n_verts in size;
    // DM: I don't know WTF data size/format the vertex data is in.. so im GUESSING it's vertex point followed by vertex norms
    // DM: Ok after staring at that insanely bad code written by Knudson i finally made sense of it.. and YES im correct :)
    std::vector< vertex_data_t > vertex_data; //Equasion	|20+n_norms+Equasion
    //char *vertex_data // at startofmemory+BSP::DefPoints.offset; Each vertex n is a point followed by norm_counts[n] normals.

    std::vector< geom::vec3_t< float > > normals;

    defpoints_t()
    {
        head.id = 0;
        head.size = 0;
        n_verts = 0;
        n_norms = 0;
        offset = 0;
    }
    int Read(char *buffer, block_header_t hdr);
    int Write(char *buffer);
    int MySize();
};


struct flat_vertex_t
{
    unsigned short vertnum; //these are indecies into the vertex arrays
    unsigned short normnum;

    int Read(char *buffer);
    int Write(char *buffer);
    int MySize() { return 4; }
};

struct flat_poly_t //2 - FLATPOLY - Flat (non-textured) polygon
{
    block_header_t head; //8		|8
    geom::vec3_t< float > normal{}; //12	|20
    geom::vec3_t< float > center{}; //12	|32
    float radius; //4		|36
    int nverts; //4		|40
    byte red; //1		|41
    byte green; //1		|42
    byte blue; //1		|43
    byte pad; //1		|44
    std::vector< flat_vertex_t > verts;

    int Read(char *buffer, block_header_t hdr);
    int Write(char *buffer);
    int MySize() { return 44 + (4 * nverts); }
    float MyRadius(geom::vec3_t< float > center,
                   std::vector< geom::vec3_t< float > > Verts);
    geom::vec3_t< float > MyCenter(std::vector< geom::vec3_t< float > > Verts);
};

struct tmap_vertex_t
{
    unsigned short vertnum; //these are indecies into the vertex arrays
    unsigned short normnum;
    float u;
    float v;

    int Read(char *buffer);
    int Write(char *buffer);
    int MySize() { return 12; }
};

struct tmap_poly_t //3 - TMAPPOLY - Textured polygons
{
    block_header_t head; //8		|8		|0
    geom::vec3_t< float > normal{}; //12	|20		|8
    geom::vec3_t< float > center{}; //12	|32		|20
    float radius; //4		|36		|32
    int nverts; //4		|40		|36
    int tmap_num; //4		|44		|40
    std::vector< tmap_vertex_t > verts; //12 * nverts

    int Read(char *buffer, block_header_t hdr);
    int Write(char *buffer);
    int MySize() { return ((12 * nverts) + 44); }
    float MyRadius(geom::vec3_t< float > center,
                   std::vector< geom::vec3_t< float > > Verts);
    geom::vec3_t< float > MyCenter(std::vector< geom::vec3_t< float > > Verts);
};


struct sort_norm_t //4 - SORTNORM - Sortnorms are planes that split the model recursively
{
    block_header_t head; //8		|8
    geom::vec3_t< float > plane_normal{}; //12	|20
    geom::vec3_t< float > plane_point{}; //12	|32
    int reserved; //4		|36 set to 0
    int front_offset; //4		|40 Only recurse into this if non-zero.
    int back_offset; //4		|44 Only recurse into this if non-zero.
    int prelist_offset; //4		|48 Only recurse into this if non-zero.
    int postlist_offset; //4		|52 Only recurse into this if non-zero.
    int online_offset; //4		|56 Only recurse into this if non-zero.
    geom::vec3_t< float >
        min_bounding_box_point{}; //12	|68 of all polys under here
    geom::vec3_t< float >
        max_bounding_box_point{}; //12	|80 of all polys under here

    sort_norm_t()
        : reserved(0)
        , front_offset(0)
        , back_offset(0)
        , prelist_offset(0)
        , postlist_offset(0)
        , online_offset(0)
    { }
    int Read(char *buffer, block_header_t hdr);
    int Write(char *buffer);
    int MySize() { return 80; }
};

struct bound_box_t //5 - BOUNDBOX - Bounding boxes are used to speed up lighting and collision calculations.
{
    block_header_t head; //8	|8
    geom::vec3_t< float > min_point{}; //12	|20
    geom::vec3_t< float > max_point{}; //12	|32

    int Read(char *buffer, block_header_t hdr);
    int Write(char *buffer);
    int MySize() { return 32; }
};


} // namespace pof::bsp
