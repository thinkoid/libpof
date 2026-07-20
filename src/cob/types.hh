// -*- mode: c++; -*-

#pragma once

// In-memory representations of the chunks in a Caligari trueSpace object
// (COB) file, following Frank Krueger's example and the Caligari docs.

#include <geometry/vec3d.hh>

#include <string>
#include <vector>

namespace pof::cob {

struct header_t
{
    char signature[9]; //"Caligari "
    char version[6]; // V00.01
    char mode; //A for ASCII, B for BINARY - I will accept binary files only
    char edian
        [2]; //LH = Little Endian, HL = Big Endian: Intel machines and Caligari files are LH
    char reserved[13]; //Nulls
    char newline; //A New Line Char.. i presume with must be the structure terminator
};

struct chunk_header_t
{
    char type[4]; // Chunk Signature
    short MajVer; // Major Version
    short MinVer; // Minor Version
    int ChunkID; //obvious
    int ParentID; //obvious
    int size; // Data size of chunk
};


struct name_t
{
    short DupCount; //Numeric ID of this duplicate ie the X part of "ObjectName,X"
    std::string name; //The ObjectName part of "ObjectName,X"
};

struct axis_t
{
    geom::vec3_t< float > center{};
    geom::vec3_t< float > XAxisDirection{};
    geom::vec3_t< float > YAxisDirection{};
    geom::vec3_t< float > ZAxisDirection{};
};

struct matrix_t
{
    float RowOne[4];
    float RowTwo[4];
    float RowThree[4];
    //float RowFour[4]; // Never written to file assumed to be [0,0,0,1]
};

// Begin Chunks

//Ingored Chunks: 'Audi' 'Axes' 'Came' 'Chan' 'CImg' 'DDiv'  'DefP' 'Dims' 'EyeC' 'Grou' 'Hidn' 'Join' 'Mba1' 'MRec' 'Nail'
// Ignored cont: 'OPar'  'OPDf'  'OPP1' 'PANT' 'Path' 'PhAn' 'PhAs'  'PhWd' 'PrTx' 'ROpt' 'SADf' 'Scen' 'URL ' 'VCol' 'Vews'
// Chunk: 'END ' catches the end of file

// Chunks to Handle:


struct light_t
{
    chunk_header_t head;
    name_t name;
    axis_t local_axis;
    matrix_t CurPos;
    // Light Data
    short type; //1 - infinite, 2 - local, 4 - spot light
    short shadows; //1 - shadows, 0 - no shadows

    // If shadows == 0

    short shad_type; //shadow type: 1 - ray traced, 2 - shadow map, 4 - memory map

    // If shad_type == 2 || shad_type == 4
    short shad_res; // Shadow Map Resolution;
    // if Minor Version > 3
    short shad_sharpness; //1 - 3 low - medium

    geom::vec3_t< float >
        RGB{}; // it's a Float[3] i may as well use a vector.. this is the normalized RGBA of the light
    float angle; // Angle illuminted by light (degrees)
    float hotspot; //Hot Spot of the light (degrees)
    short falloff; // 0 -constant
};



struct material_t
{
    chunk_header_t head;

    // material data

    short Mat_num; //material number;	|2
    char shader_type; //'f' - flat, 'p' - phong, 'm' - metal |3
    char facet_type; //'f' - facted, 'a' autofacet, 's' smooth |4
    char autoface_angle; //0 to 179 degrees |5
    float R; // Red Part: 0.0 to 1.0 |9
    float G; // Green Part: 0.0 to 1.0 |13
    float B; // Blue Part: 0.0 to 1.0 |17
    float opacity; //0.0 to 1.0 |21
    float ambience; // Ambient Coeffecient; 0.0 to 1.0 |25
    float specular; // << Coef. 0.0-1.0 |29
    float hilight; // << Coef, 0.0-1.0 |33
    float refraction_index; //37

    // Extended data
    char Ext_id[2]; // "e:" for envir //39
    // "t:" for texture - only we use
    // 'b:' for bump maps
    char flags; // Ex data flags //40

    //texture map data - these is what we need

    std::string TexMap_Fname; // filename of texmap // 42 + length
    float U_offset; // 46 + length
    float V_offset; // 50 + length
    float U_reps; // 54 + length
    float V_reps; // 58 + length
};

struct uv_vertex_t
{
    float u;
    float v;
};

struct face_vertex_t
{
    int local_vert;
    int uv_vert;
};

#define F_HOLE 0x08 // (bit 3)
#define F_BACKCULL 0x10 // (bit 4)

struct face_t
{
    char flags;

    // F_Hole !set
    short Material_index; //Reference to a Material ('Mat1')
    // cont normal

    std::vector< face_vertex_t >
        verts; //Face vertices.  Each consists of a long index in
    //the local Vertex list followed by a long index into the UV Vertex list
};

struct polygon_t
{
    chunk_header_t head;
    name_t name;
    axis_t local_axis;
    matrix_t CurPos;

    //Local Vertex list
    std::vector< geom::vec3_t< float > > verts; // guess what!

    //UV Vertex list
    std::vector< uv_vertex_t > uv_verts;

    //Face list
    std::vector< face_t > fhs;

    int GetSize();
};

struct group_t
{
    chunk_header_t head;
    name_t name;
    axis_t local_axis;
    matrix_t CurPos;
};

struct unit_t
{
    chunk_header_t head;
    short flag;
};


struct scene_t
{
    // major 0, minor 1, type 'Scen' - think i can sneak by with a type 1 and save myself time
    chunk_header_t head;
    name_t name;
    name_t selobject;

    // ver = 2;
    /*
	float background_RGBA[4];
	name_t background_bitmap;
	float env_RGB[3];
	name_t env_map;
	short fog_enabled; //1=enable, 0=disabled
	float fog_RGB[3];
	float fog_near_clip;
	float fog_far_Clip;*/
};


} // namespace pof::cob
