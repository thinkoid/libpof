// -*- mode: c++; -*-

#pragma once

// In-memory representations of the chunks in a Parallax Object File (POF).
// The chunk layouts follow the format documented on the Descent Network
// developer pages; each struct mirrors one on-disk chunk or one of its
// records. The four-character chunk tags (TXTR, HDR2, OBJ2, ...) survive as
// the on-disk magic read by the handler, not as type names.

#include <geometry/vec3d.hh>

#include <string>
#include <vector>

namespace pof {

// Chunk output priority (save order):
//  1 TXTR  2 HDR2  3 OBJ2  4 SPCL  5 GPNT  6 MPNT  7 TGUN  8 TMIS  9 DOCK
// 10 FUEL 11 SHLD 12 EYE  13 ACEN 14 INSG 15 PATH 16 GLOW 17 SLDC 18 PINF
// (GLOW and SLDC are fs2_open chunks, not part of version 2117.)
struct chunk_header_t
{
    char chunk_id[4]; // the four-character chunk tag
    int length; // payload byte count that follows
};

// The file opens with char[4] file_id (must be 'PSPO') and int version
// (Major * 100 + Minor).

// Needed for HDR2.
struct cross_section_t
{
    float depth, radius;
};

struct muzzle_light_t
{
    geom::vec3_t< float > location{};
    int type;
};

// 'HDR2' - object header info (assuming version 2116/2117).
struct header_chunk_t
{
    float max_radius; // maximum radius of entire ship
    int obj_flags; // bit 1 = textures contain tiling
    unsigned int num_subobjects;

    geom::vec3_t< float > min_bounding{}; // min bounding box point
    geom::vec3_t< float > max_bounding{}; // max bounding box point

    std::vector< int > sobj_detaillevels; // OBJ2 index per detail level, 0 highest
    std::vector< int > sobj_debris; // OBJ2 index per debris piece

    float mass; // volume mass for version < 2009, area mass otherwise
    geom::vec3_t< float > mass_center{};
    float moment_inertia[3][3]{};

    std::vector< cross_section_t > cross_sections;
    std::vector< muzzle_light_t > lights;

    header_chunk_t()
        : max_radius(0)
        , obj_flags(0)
        , num_subobjects(0)
        , mass(0)
    { }
};

// 'TXTR' - textures used on this ship. The order here is the index a face uses
// to reference a particular texture.
struct texture_chunk_t
{
    std::vector< std::string > tex_filename;
};

// 'PINF' - miscellaneous info about the POF file: a block of NUL-terminated
// strings read verbatim.
struct info_chunk_t
{
    std::vector< char > strings;
};

// Needed for PATH.
struct path_vertex_t
{
    geom::vec3_t< float > pos{};
    float radius;
    std::vector< int > sobj_number; // the SOBJ number for each turret
};

struct path_t
{
    std::string name;
    std::string parent;
    std::vector< path_vertex_t > verts;
};

// 'PATH' - paths for docking and AI ships to follow.
struct path_chunk_t
{
    std::vector< path_t > paths;
};

// Needed for SPCL.
struct special_point_t
{
    std::string name;
    std::string properties;
    geom::vec3_t< float > point{};
    float radius;
};

// 'SPCL' - data for special points.
struct special_chunk_t
{
    std::vector< special_point_t > special_points;
};

struct shield_face_t
{
    geom::vec3_t< float > face_normal{};
    int face_vertices[3]; // indices into the vertex list
    int neighbors[3]; // indices into the face list
};

// 'SHLD' - data for the shield mesh.
struct shield_chunk_t
{
    std::vector< geom::vec3_t< float > > vertecies;
    std::vector< shield_face_t > shield_faces;
};

// 'SLDC' - shield collision tree (fs2_open).
struct shield_collision_node_head_t // size = 5
{
    char type; // 0 = SPLIT, 1 = LEAF/polylist
    unsigned int size;
};

struct shield_collision_node_split_t // size = 37
{
    shield_collision_node_head_t header;
    geom::vec3_t< float > bound_min{};
    geom::vec3_t< float > bound_max{};
    unsigned int front_offset;
    unsigned int back_offset;
};

struct shield_collision_node_leaf_t // size = 33 + num_polygons * 4
{
    shield_collision_node_head_t header;
    geom::vec3_t< float > bound_min{};
    geom::vec3_t< float > bound_max{};
    unsigned int num_polygons;
    // followed by num_polygons unsigned int polygon indices
};

struct shield_collision_chunk_t
{
    std::vector< char > tree_data;
};

struct eye_point_t
{
    int sobj_number; // subobject this eye is attached to
    geom::vec3_t< float > sobj_offset{};
    geom::vec3_t< float > normal{};
};

// ' EYE' - eye points (where the pilot looks in first-person views). Note the
// leading space in the chunk tag.
struct eye_chunk_t
{
    std::vector< eye_point_t > eye_positions;
};

struct gun_point_t
{
    geom::vec3_t< float > point{};
    geom::vec3_t< float > norm{};
};

struct gun_slot_t
{
    std::vector< gun_point_t > guns;
};

// 'GPNT' and 'MPNT' - gun and missile firing points. A slot is what you see in
// the loadout screen; each slot holds one or more barrels.
struct firepoint_chunk_t
{
    std::vector< gun_slot_t > slots;
};

struct turret_bank_t
{
    int sobj_parent; // subobject this turret is associated with
    int sobj_par_phys; // subobject the turret rotates against

    geom::vec3_t< float > turret_normal{};
    std::vector< geom::vec3_t< float > > position; // firing positions
};

// 'TGUN' and 'TMIS' - turret gun and turret missile firing points. For
// multipart turrets sobj_parent is the barrel (firing points are in its axial
// frame) and sobj_par_phys is the base it rotates with; for single-part
// turrets the two are equal.
struct turret_chunk_t
{
    std::vector< turret_bank_t > banks;
};

struct dock_point_t
{
    std::string properties; // if $name= found this is a name; "cargo" marks a bay
    std::vector< int > path_number;
    std::vector< gun_point_t > points;
};

// 'DOCK' - data for docking points.
struct dock_chunk_t
{
    std::vector< dock_point_t > points;
};

struct glow_point_t
{
    geom::vec3_t< float > pos{};
    geom::vec3_t< float > norm{}; // used to tell if behind the glow
    float radius;
};

struct thruster_bank_t
{
    std::string properties; // version >= 2117 (FreeSpace 2); absent in 2116
    std::vector< glow_point_t > points;
};

// 'FUEL' - data for engine thruster glows.
struct thruster_chunk_t
{
    std::vector< thruster_bank_t > thrusters;
};

// 'OBJ2' - data for a subobject: some info plus a BSP tree of vertices and
// polygons.
struct object_chunk_t
{
    int submodel_number;

    // Begin don't-touch data.
    float radius;
    int submodel_parent; // -1 if none
    geom::vec3_t< float > offset{}; // offset from parent object
    geom::vec3_t< float > geometric_center{};
    geom::vec3_t< float > bounding_box_min_point{};
    geom::vec3_t< float > bounding_box_max_point{};
    // End don't-touch data.

    // User-editable fields.
    std::string submodel_name;
    std::string properties;
    int movement_type;
    int movement_axis;

    // Begin don't-touch data.
    int reserved; // must be 0
    std::vector< char > bsp_data; // the polygons, blitted through untouched
    // End don't-touch data.

    object_chunk_t()
        : submodel_number(0)
        , radius(0.0)
        , submodel_parent(-1)
        , movement_type(-1)
        , movement_axis(-1)
        , reserved(0)
    { }
};

struct insignia_face_point_t
{
    int vertex_index;
    float u_texture_coordinate;
    float v_texture_coordinate;
};

struct insignia_face_t
{
    insignia_face_point_t points[3];
};

struct insignia_t
{
    int detail_level; // ship detail level
    std::vector< geom::vec3_t< float > > vertex_pos;
    geom::vec3_t< float > offset{}; // offset of the insignia in model coords
    std::vector< insignia_face_t > faces;
};

// 'INSG' - squad logo / insignia data (FreeSpace 2 only).
struct insignia_chunk_t
{
    std::vector< insignia_t > insignias;
};

// 'ACEN' - auto-centering info (FreeSpace 2 only).
struct autocenter_chunk_t
{
    geom::vec3_t< float > point{};
};

// 'GLOW' - hull running lights (fs2_open, not a version 2117 chunk).
struct hull_light_point_t
{
    geom::vec3_t< float > point{};
    geom::vec3_t< float > norm{};
    float radius;
};

struct hull_light_group_t
{
    int disp_time;
    int on_time;
    int off_time;
    int obj_parent;
    int LOD;
    int type;
    std::string properties;
    std::vector< hull_light_point_t > lights;

    hull_light_group_t()
        : disp_time(0)
        , on_time(0)
        , off_time(0)
        , obj_parent(0)
        , LOD(0)
        , type(0)
    { }
};

struct glow_chunk_t
{
    std::vector< hull_light_group_t > lights;
};

} // namespace pof
