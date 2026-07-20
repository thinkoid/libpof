// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format data structures


#pragma once

#include <geometry/vec3d.hh>
#include <geometry/transform.hh>

#include <algorithm>
#include <string>

// data structures

// movement-type / axis / weapon-slot enums (kept unnamespaced by design)
enum { MNONE = 0, ROTATE };
enum { ANONE = 0, MV_X, MV_Y, MV_Z };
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

    // derived, not saved to disk
    geom::vec_t centeroid{};
};

inline bool
operator==(const poly_t &t, const poly_t &o)
{
    return t.verts == o.verts && t.texture_id == o.texture_id &&
           t.norm == o.norm && t.centeroid == o.centeroid;
}

using poly_array_t = std::vector< poly_t >;

class model_t;

struct sobj_t
{
    // sobj_num is this subobject's position in the vector
    int parent_sobj = -1; // parent subobject index; -1 for the root

    // hull radius, with editor override alongside
    float radius{};
    float radius_override{};
    bool radius_overridden{};

    geom::vec_t offset{}; // position relative to the parent subobject
    geom::vec_t geometric_center{};

    // axis-aligned bounding box, with editor overrides alongside
    geom::vec_t bounding_box_min_point{};
    geom::vec_t bounding_box_max_point{};
    geom::vec_t bounding_box_min_point_override{};
    geom::vec_t bounding_box_max_point_override{};
    bool bounding_box_min_point_overridden{};
    bool bounding_box_max_point_overridden{};

    std::string name;
    std::string properties;

    int movement_type = MNONE; // MNONE | ROTATE
    int movement_axis = ANONE; // ANONE | MV_X | MV_Y | MV_Z

    poly_array_t polygons;
    void Transform(model_t &model, int idx, const geom::transform_t &transform,
                   const geom::vec_t &translation, bool transform_pivot,
                   bool fixed_pivot);

private:
    void TransformBefore(model_t &model, int idx);
    void TransformAfter(model_t &model, int idx,
                        const geom::transform_t &transform,
                        const geom::vec_t &translation,
                        bool transform_pivot, bool fixed_pivot);
};

inline bool
operator==(const sobj_t &t, const sobj_t &o)
{
    return t.parent_sobj == o.parent_sobj && t.radius == o.radius &&
           t.radius_override == o.radius_override &&
           t.radius_overridden == o.radius_overridden && t.offset == o.offset &&
           t.geometric_center == o.geometric_center &&
           t.bounding_box_min_point == o.bounding_box_min_point &&
           t.bounding_box_min_point_overridden ==
               o.bounding_box_min_point_overridden &&
           t.bounding_box_min_point_override ==
               o.bounding_box_min_point_override &&
           t.bounding_box_max_point == o.bounding_box_max_point &&
           t.bounding_box_max_point_overridden ==
               o.bounding_box_max_point_overridden &&
           t.bounding_box_max_point_override ==
               o.bounding_box_max_point_override &&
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
    geom::vec_t normal{ 0, 0, 1 };

    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
};

inline bool
operator==(const eye_pos_t &t, const eye_pos_t &o)
{
    return t.sobj_number == o.sobj_number && t.sobj_offset == o.sobj_offset &&
           t.normal == o.normal;
}

using eye_array_t = std::vector< eye_pos_t >;


struct special_t
{
    std::string name;
    std::string properties = "$special=subsystem";

    geom::vec_t point{}; // location of the special point
    float radius{}; // radius of its sphere of influence

    void Transform(model_t &model, const geom::transform_t &transform,
                   const geom::vec_t &translation);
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
    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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
    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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
    int sobj_parent = -1; // parent subobject (the subobject with which this turret is associated) (*)
    int sobj_par_phys = -1; // physical parent subobject (the subobject to which the turret rotates) (*)

    geom::vec_t turret_normal{}; // rest/aim direction
    geom::vec_array_t fire_points; // barrel muzzle positions

    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
};

inline bool
operator==(const turret_t &t, const turret_t &o)
{
    return t.type == o.type && t.sobj_parent == o.sobj_parent &&
           t.sobj_par_phys == o.sobj_par_phys &&
           t.turret_normal == o.turret_normal && t.fire_points == o.fire_points;
}

using turret_array_t = std::vector< turret_t >;


struct dock_point_t
{
    std::string properties; // notes below
    std::vector< int > paths; // indices into the model's ai_paths
    hardpoint_array_t dockpoints;
    void Transform(model_t &model, const geom::transform_t &transform,
                   const geom::vec_t &translation);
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

    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
};

inline bool
operator==(const thrust_glow_t &t, const thrust_glow_t &o)
{
    return t.pos == o.pos && t.norm == o.norm && t.radius == o.radius;
}

using thrust_glow_array_t = std::vector< thrust_glow_t >;

struct thruster_t
{
    thrust_glow_array_t points;
    std::string properties;
    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
};

inline bool
operator==(const thruster_t &t, const thruster_t &o)
{
    return t.points == o.points && t.properties == o.properties;
}

using thruster_array_t = std::vector< thruster_t >;


struct shield_triangle_t
{
    geom::vec_t face_normal{};
    geom::vec_t corners[3]{};
    void Transform(model_t &model, const geom::transform_t &transform,
                   const geom::vec_t &translation);
};

inline bool
operator==(const shield_triangle_t &t, const shield_triangle_t &o)
{
    return t.face_normal == o.face_normal && t.corners[0] == o.corners[0] &&
           t.corners[1] == o.corners[1] && t.corners[2] == o.corners[2];
}

using shield_triangle_array_t = std::vector< shield_triangle_t >;


struct insig_face_t
{
    geom::vec_t verts[3]{};

    // texture coordinates per vertex
    float u[3]{};
    float v[3]{};

    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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
    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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
    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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

    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
};

inline bool
operator==(const pvert_t &t, const pvert_t &o)
{
    return t.pos == o.pos && t.radius == o.radius;
}

using pvert_array_t = std::vector< pvert_t >;

struct path_t
{
    std::string name;
    std::string parent; // name of the subobject this path is attached to
    pvert_array_t verts;
    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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

    void Transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);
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


struct header_data
{
    // ++++ "header" information ++++ //HDR2
    float max_radius{}; // maximum radius of entire ship
    float max_radius_override{}; // custom maximum radius of entire ship
    bool max_radius_overridden{};

    geom::vec_t min_bounding{}; // min bounding box point
    geom::vec_t max_bounding{}; // max bounding box point
    geom::vec_t
        min_bounding_override{}; // user-specified override for min bounding box point
    geom::vec_t
        max_bounding_override{}; // user-specified override for max bounding box point
    bool min_bounding_overridden{};
    bool max_bounding_overridden{};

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
    // i'd do muzzle_light for FS2 - but it's useless
};
inline bool
operator==(const header_data &t, const header_data &h)
{
    return t.max_radius == h.max_radius &&
           t.max_radius_override == h.max_radius_override &&
           t.max_radius_overridden == h.max_radius_overridden &&
           t.min_bounding == h.min_bounding && t.max_bounding == h.max_bounding &&
           t.min_bounding_override == h.min_bounding_override &&
           t.max_bounding_override == h.max_bounding_override &&
           t.min_bounding_overridden == h.min_bounding_overridden &&
           t.max_bounding_overridden == h.max_bounding_overridden &&
           t.detail_levels == h.detail_levels &&
           t.debris_pieces == h.debris_pieces && t.mass == h.mass &&
           t.mass_center == h.mass_center &&
           std::ranges::equal(t.MOI[0], h.MOI[0]) &&
           std::ranges::equal(t.MOI[1], h.MOI[1]) &&
           std::ranges::equal(t.MOI[2], h.MOI[2]) &&
           t.cross_sections == h.cross_sections;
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
