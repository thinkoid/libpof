// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format data structures


#pragma once

#include <geometry/vec3d.hh>

#include <algorithm>
#include <cstdint>
#include <string>

// data structures

// weapon-slot enum (kept unnamespaced by design). Movement type and axis are
// carried as the file's own integers (retail encoding: -1 none, 1 rotate;
// axis -1 none, 0 X, 1 Z, 2 Y) -- the old MNONE/ROTATE enums folded the
// distinct file values -1 and 0 together, which is data loss in a reader.
enum { GUN, MISSILE };

namespace pof::model {

struct vertex_t
{
    geom::vec_t point{};
    geom::vec_t norm{};

    float u{}; // texture coordinates
    float v{};

    float facet_angle = -1; // smoothing/crease angle; -1 = unset
};

inline bool
operator==(const vertex_t &t, const vertex_t &o)
{
    return t.point == o.point && t.norm == o.norm && t.u == o.u && t.v == o.v &&
           t.facet_angle == o.facet_angle;
}

using vert_array_t = std::vector< vertex_t >;



struct poly_t
{
    vert_array_t verts;
    int texture_id = -1; // index into the model texture list; -1 = untextured
    geom::vec_t norm{};

    // the file's own face center and radius, as stored in the poly chunk
    geom::vec_t center{};
    float radius{};

    // flat (untextured) polygons carry a colour instead of a texture
    std::uint8_t red{}, green{}, blue{};
};

inline bool
operator==(const poly_t &t, const poly_t &o)
{
    return t.verts == o.verts && t.texture_id == o.texture_id &&
           t.norm == o.norm && t.center == o.center && t.radius == o.radius &&
           t.red == o.red && t.green == o.green && t.blue == o.blue;
}

using poly_array_t = std::vector< poly_t >;

class model_t;

struct sobj_t
{
    // sobj_num is this subobject's position in the vector
    int parent_sobj = -1; // parent subobject index; -1 for the root

    // hull radius, with editor override alongside
    float radius{};

    geom::vec_t offset{}; // position relative to the parent subobject
    geom::vec_t geometric_center{};

    // axis-aligned bounding box, with editor overrides alongside
    geom::vec_t bounding_box_min_point{};
    geom::vec_t bounding_box_max_point{};

    std::string name;
    std::string properties;

    int movement_type = -1; // file value: -1 none, 1 rotate
    int movement_axis = -1; // file value: -1 none, 0 X, 1 Z, 2 Y

    poly_array_t polygons;

private:
};

inline bool
operator==(const sobj_t &t, const sobj_t &o)
{
    return t.parent_sobj == o.parent_sobj && t.radius == o.radius && t.offset == o.offset &&
           t.geometric_center == o.geometric_center &&
           t.bounding_box_min_point == o.bounding_box_min_point &&
           t.bounding_box_max_point == o.bounding_box_max_point &&
           t.name == o.name && t.properties == o.properties &&
           t.movement_type == o.movement_type &&
           t.movement_axis == o.movement_axis && t.polygons == o.polygons;
}

using sobj_array_t = std::vector< sobj_t >;


struct xsection_t
{
    float depth{}; // position along the ship's length
    float radius{}; // cross-section radius at that depth
};

inline bool
operator==(const xsection_t &t, const xsection_t &o)
{
    return t.depth == o.depth && t.radius == o.radius;
}

using xsection_array_t = std::vector< xsection_t >;


struct eye_pos_t
{
    int sobj_number = -1; // subobject number this eye is attached to
    geom::vec_t sobj_offset{}; // offset from subobject
    geom::vec_t norm{ 0, 0, 1 };

};

inline bool
operator==(const eye_pos_t &t, const eye_pos_t &o)
{
    return t.sobj_number == o.sobj_number && t.sobj_offset == o.sobj_offset &&
           t.norm == o.norm;
}

using eye_array_t = std::vector< eye_pos_t >;


struct special_t
{
    std::string name;
    std::string properties = "$special=subsystem";

    geom::vec_t point{}; // location of the special point
    float radius{}; // radius of its sphere of influence

};

inline bool
operator==(const special_t &t, const special_t &o)
{
    return t.properties == o.properties && t.point == o.point &&
           t.radius == o.radius;
}

using special_array_t = std::vector< special_t >;

// GPNT/MPNT

struct hardpoint_t
{
    geom::vec_t point{};
    geom::vec_t norm{ 0, 0, 1 };
};
inline bool
operator==(const hardpoint_t &t, const hardpoint_t &o)
{
    return t.point == o.point && t.norm == o.norm;
}

using hardpoint_array_t = std::vector< hardpoint_t >;

struct slot_t
{
    int type = GUN; // GUN/MISSILE
    hardpoint_array_t muzzles;
};

inline bool
operator==(const slot_t &t, const slot_t &o)
{
    return t.type == o.type && t.muzzles == o.muzzles;
}

using slot_array_t = std::vector< slot_t >;


struct turret_t
{
    int type = GUN; // GUN/MISSILE
    int parent = -1; // parent subobject (the subobject with which this turret is associated) (*)
    int physical_parent = -1; // physical parent subobject (the subobject to which the turret rotates) (*)

    geom::vec_t norm{}; // rest/aim direction
    geom::vec_array_t fire_points; // barrel muzzle positions

};

inline bool
operator==(const turret_t &t, const turret_t &o)
{
    return t.type == o.type && t.parent == o.parent &&
           t.physical_parent == o.physical_parent &&
           t.norm == o.norm && t.fire_points == o.fire_points;
}

using turret_array_t = std::vector< turret_t >;


struct dock_point_t
{
    std::string properties; // notes below
    std::vector< int > paths; // indices into the model's ai_paths
    hardpoint_array_t dockpoints;
};

inline bool
operator==(const dock_point_t &t, const dock_point_t &o)
{
    return t.properties == o.properties && t.paths == o.paths &&
           t.dockpoints == o.dockpoints;
}

using dock_point_array_t = std::vector< dock_point_t >;


struct thrust_glow_t
{
    geom::vec_t pos{};
    geom::vec_t norm{ 0, 0, -1 }; // used to tell if behind glow
    float radius{};

};

inline bool
operator==(const thrust_glow_t &t, const thrust_glow_t &o)
{
    return t.pos == o.pos && t.norm == o.norm && t.radius == o.radius;
}

using thrust_glow_array_t = std::vector< thrust_glow_t >;

struct thruster_t
{
    thrust_glow_array_t glow_points;
    std::string properties;
};

inline bool
operator==(const thruster_t &t, const thruster_t &o)
{
    return t.glow_points == o.glow_points && t.properties == o.properties;
}

using thruster_array_t = std::vector< thruster_t >;


// A shield triangle references the shield's own vertex table by index, and
// its neighbors by triangle index -- both are file data (SHLD is a flat
// array, no BSP walk), so they are kept as stored rather than resolved.
struct shield_triangle_t
{
    geom::vec_t norm{};
    int verts[3]{};
    int neighbors[3]{};
};

inline bool
operator==(const shield_triangle_t &t, const shield_triangle_t &o)
{
    return t.norm == o.norm && std::ranges::equal(t.verts, o.verts) &&
           std::ranges::equal(t.neighbors, o.neighbors);
}

using shield_triangle_array_t = std::vector< shield_triangle_t >;

struct shield_t
{
    geom::vec_array_t verts;
    shield_triangle_array_t tris;
};

inline bool
operator==(const shield_t &t, const shield_t &o)
{
    return t.verts == o.verts && t.tris == o.tris;
}


struct insig_face_t
{
    geom::vec_t verts[3]{};

    // texture coordinates per vertex
    float u[3]{};
    float v[3]{};

};

inline bool
operator==(const insig_face_t &t, const insig_face_t &o)
{
    return t.verts[0] == o.verts[0] && t.verts[1] == o.verts[1] &&
           t.verts[2] == o.verts[2] && t.u[0] == o.u[0] && t.v[0] == o.v[0] &&
           t.u[1] == o.u[1] && t.v[1] == o.v[1] && t.u[2] == o.u[2] &&
           t.v[2] == o.v[2];
}

using insig_face_array_t = std::vector< insig_face_t >;

struct insig_generator_t
{
    // projection frame
    geom::vec_t pos{};
    geom::vec_t forward{ -1, 0, 0 };
    geom::vec_t up{ 0, 1, 0 };

    float radius = 3.0f; // projection radius
    float distance = 0.005f; // offset above the hull surface
    int subdivision = 128; // tessellation subdivisions
    float merge_eps = 0.9999f; // threshold for merging near-coincident verts
};

inline bool
operator==(const insig_generator_t &t, const insig_generator_t &o)
{
    return t.pos == o.pos && t.forward == o.forward && t.up == o.up &&
           t.radius == o.radius && t.merge_eps == o.merge_eps;
}

struct insig_t
{
    int lod{}; // detail level
    geom::vec_t offset{}; // offset from center of ship
    insig_face_array_t faces;

    insig_generator_t generator;
};

inline bool
operator==(const insig_t &t, const insig_t &o)
{
    return t.lod == o.lod && t.offset == o.offset && t.faces == o.faces &&
           t.generator == o.generator;
}

using insig_array_t = std::vector< insig_t >;


struct pvert_t
{
    geom::vec_t pos{};
    float radius{};
    std::vector< int > turrets; // turret sobj numbers guarding this vert

};

inline bool
operator==(const pvert_t &t, const pvert_t &o)
{
    return t.pos == o.pos && t.radius == o.radius && t.turrets == o.turrets;
}

using pvert_array_t = std::vector< pvert_t >;

struct path_t
{
    std::string name;
    std::string parent; // name of the subobject this path is attached to
    pvert_array_t verts;
};

inline bool
operator==(const path_t &t, const path_t &o)
{
    return t.name == o.name && t.parent == o.parent && t.verts == o.verts;
}

using path_array_t = std::vector< path_t >;


struct glow_bank_t
{
    int disp_time{}; // time displacement that offsets this bank's blink phase

    // blink duty cycle, milliseconds
    int on_time{};
    int off_time{};

    int obj_parent{}; // subobject the bank is mounted on
    int LOD{}; // detail level at which the bank is drawn
    int type{}; // glow-type selector

    std::string properties;
    thrust_glow_array_t lights; // the individual glow points

};

inline bool
operator==(const glow_bank_t &t, const glow_bank_t &o)
{
    return t.disp_time == o.disp_time && t.on_time == o.on_time &&
           t.off_time == o.off_time && t.obj_parent == o.obj_parent &&
           t.LOD == o.LOD && t.type == o.type && t.properties == o.properties &&
           t.lights == o.lights;
}

using glow_bank_array_t = std::vector< glow_bank_t >;


// HDR2 muzzle lights: a point and a type (1 or 2), retained by retail and
// therefore part of the model.
struct light_t
{
    geom::vec_t point{};
    int type{};
};

inline bool
operator==(const light_t &t, const light_t &o)
{
    return t.point == o.point && t.type == o.type;
}

using light_array_t = std::vector< light_t >;

struct header_data
{
    // ++++ "header" information ++++ //HDR2
    float max_radius{}; // maximum radius of entire ship // custom maximum radius of entire ship

    int obj_flags{}; // bit 0 = textures allow tiling

    geom::vec_t min_bounding{}; // min bounding box point
    geom::vec_t max_bounding{}; // max bounding box point // user-specified override for min bounding box point // user-specified override for max bounding box point

    std::vector< int > detail_levels; // indexes into the subobjects vector
    // defining "top level" for each sobj
    std::vector< int > debris_pieces; // same as details, but stores debris instead

    float mass{}; // mass of the entire model
    geom::vec_t mass_center{};

    float MOI[3][3]{ { 1.0f, 0.0f, 0.0f },
                     { 0.0f, 1.0f, 0.0f },
                     { 0.0f, 0.0f, 1.0f } };
    xsection_array_t
        cross_sections; // FS2 uses this to split exploding ships
    light_array_t lights; // muzzle lights
};
inline bool
operator==(const header_data &t, const header_data &h)
{
    return t.max_radius == h.max_radius && t.obj_flags == h.obj_flags &&
           t.min_bounding == h.min_bounding && t.max_bounding == h.max_bounding &&
           t.detail_levels == h.detail_levels &&
           t.debris_pieces == h.debris_pieces && t.mass == h.mass &&
           t.mass_center == h.mass_center &&
           std::ranges::equal(t.MOI[0], h.MOI[0]) &&
           std::ranges::equal(t.MOI[1], h.MOI[1]) &&
           std::ranges::equal(t.MOI[2], h.MOI[2]) &&
           t.cross_sections == h.cross_sections && t.lights == h.lights;
}

// bsp caching for pof editing

struct bsp_cache_t
{
    std::vector< char > bsp_data;
    bool changed = false;
};

using bsp_cache_array_t = std::vector< bsp_cache_t >;


} // namespace pof::model

namespace std {
template<>
struct hash< pof::model::vertex_t >
{
    typedef pof::model::vertex_t argument_type;
    typedef std::size_t value_type;

    value_type operator()(argument_type const &v) const
    {
        value_type const h1(geom::hash_of(v.point));
        value_type const h2(geom::hash_of(v.norm));
        value_type const h3(std::hash< float >()(v.u));
        value_type const h4(std::hash< float >()(v.v));
        value_type const h5(std::hash< float >()(v.facet_angle));
        return h1 ^ (h2 << 7) ^ (h3 << 13) ^ (h4 << 17) ^ (h4 << 5) ^ (h5 << 19);
    }
};
}
