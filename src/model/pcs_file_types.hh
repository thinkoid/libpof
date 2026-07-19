// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format data structures

#pragma once

#include "geometry/vec3d.hh"
#include "geometry/transform.hh"
#include <string>
#include "ui/ogl_vertex_buffers.hh"

#include <algorithm>
#include <iostream>

//shortcuts

#define BFWrite(obj, type) out.write((char *)&(obj), sizeof(type));
#define BFRead(obj, type) in.read((char *)&(obj), sizeof(type));
#define BFWriteString(string) BF_WriteString(out, string);
#define BFReadString(string) BF_ReadString(in, string);
#define BFWriteVector(vector) BF_WriteVector(out, vector);
#define BFReadVector(vector) BF_ReadVector(in, vector);
#define BFWriteAdvVector(vec) BF_WriteAdvVector(out, vec);
#define BFReadAdvVector(vec) BF_ReadAdvVector(in, vec, ver);

void BF_ReadString(std::istream &in, std::string &retval);
void BF_WriteString(std::ostream &out, std::string &str);

// templates

// these will be useful in many places
template< class L2TYPE >
void
BF_WriteVector(std::ostream &out, std::vector< L2TYPE > &arr)
{
    int cnt = arr.size();
    BFWrite(cnt, int)
        out.write(reinterpret_cast< char * >(&arr.front()), sizeof(L2TYPE) * cnt);
}

template< class L3TYPE >
void
BF_ReadVector(std::istream &in, std::vector< L3TYPE > &arr)
{
    int cnt;
    BFRead(cnt, int) arr.resize(cnt);
    in.read(reinterpret_cast< char * >(&arr.front()), sizeof(L3TYPE) * cnt);
}

template< class L4TYPE >
void
BF_WriteAdvVector(std::ostream &out, std::vector< L4TYPE > &arr)
{
    int cnt = arr.size();
    BFWrite(cnt, int)

        for (int i = 0; i < cnt; i++) arr[i]
            .Write(out);
}

template< class L5TYPE >
void
BF_ReadAdvVector(std::istream &in, std::vector< L5TYPE > &arr, int ver)
{
    int cnt;
    BFRead(cnt, int) arr.resize(cnt);

    for (int i = 0; i < cnt; i++)
        arr[i].Read(in, ver);
}

// data structures

// movement-type / axis / weapon-slot enums (kept unnamespaced by design)
enum { MNONE = 0, ROTATE };
enum { ANONE = 0, MV_X, MV_Y, MV_Z };
enum { GUN, MISSILE };

namespace pof::model {

struct vertex_t
{
    geom::vec3_t< float > point{};
    geom::vec3_t< float > norm{};
    float u;
    float v;
    float facet_angle;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    vertex_t()
        : u(0.0)
        , v(0.0)
        , facet_angle(-1)
    { }
    //vertex_t(vertex_t &other) : point(other.point), norm(other.norm), u(other.u), v(other.v) {}
};

inline bool
operator==(const vertex_t &t, const vertex_t &o)
{
    return t.point == o.point && t.norm == o.norm && t.u == o.u && t.v == o.v &&
           t.facet_angle == o.facet_angle;
}



struct polygon_t
{
    std::vector< vertex_t > verts;
    int texture_id;
    geom::vec3_t< float > norm{};

    // This derived value is not saved to disk.
    geom::vec3_t< float > centeroid{};

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    polygon_t()
        : texture_id(-1)
    { }
    //polygon_t(polygon_t &other) : verts(other.verts), texture_id(other.texture_id), norm(other.norm) {}
};

inline bool
operator==(const polygon_t &t, const polygon_t &o)
{
    return t.verts == o.verts && t.texture_id == o.texture_id &&
           t.norm == o.norm && t.centeroid == o.centeroid;
}

class model_t;

struct sobj_t
{
    //int sobj_num is determined by it's place in the vector
    int parent_sobj;

    // some physics useful stuff
    float radius;
    float radius_override;
    bool radius_overridden;
    geom::vec3_t< float > offset{};

    geom::vec3_t< float > geometric_center{};
    geom::vec3_t< float > bounding_box_min_point{};
    geom::vec3_t< float > bounding_box_max_point{};
    geom::vec3_t< float > bounding_box_min_point_override{};
    geom::vec3_t< float > bounding_box_max_point_override{};
    bool bounding_box_min_point_overridden;
    bool bounding_box_max_point_overridden;

    // other stuff
    std::string name;
    std::string properties;

    int movement_type;
    int movement_axis;

    std::vector< polygon_t > polygons;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    sobj_t()
        : parent_sobj(-1)
        , radius(0.0)
        , radius_override(0.0f)
        , radius_overridden(false)
        , bounding_box_min_point_overridden(false)
        , bounding_box_max_point_overridden(false)
        , movement_type(MNONE)
        , movement_axis(ANONE)
    { }
    void GenerateBBoxes()
    {
        for (unsigned int i = 0; i < polygons.size(); i++) {
            for (unsigned int j = 0; j < polygons[i].verts.size(); j++) {
                geom::expand_bounds(bounding_box_min_point,
                                    bounding_box_max_point,
                                    polygons[i].verts[j].point);
            }
        }
    }
    void GenerateRadius()
    {
        radius = geom::bounding_radius(bounding_box_min_point,
                                       bounding_box_max_point, geometric_center);
    }

    /*
OGL vertex buffer stuf!
		*/

    std::vector< ogl_vertex_buffer > vertex_buffer;
    std::vector< ogl_vertex_buffer > line_vertex_buffer; //for outlineing

    void Transform(model_t &model, int idx, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation, bool transform_pivot,
                   bool fixed_pivot);

    void make_vertex_buffer(int tid, int texture_slot); // Sets up a vertex buffer
    void destroy_vertex_buffer(); //frees all the stuff

private:
    void TransformBefore(model_t &model, int idx);
    void TransformAfter(model_t &model, int idx,
                        const geom::transform_t &transform,
                        const geom::vec3_t< float > &translation,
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


struct crs_sect_t
{
    float depth, radius;

    crs_sect_t()
        : depth(0.0)
        , radius(0.0)
    { }
};

inline bool
operator==(const crs_sect_t &t, const crs_sect_t &o)
{
    return t.depth == o.depth && t.radius == o.radius;
}


struct eye_pos_t
{
    int sobj_number; // subobject number this eye is attached to
    geom::vec3_t< float > sobj_offset{}; // offset from subobject
    geom::vec3_t< float > normal{};

    eye_pos_t()
        : sobj_number(-1)
        , normal{ 0, 0, 1 }
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const eye_pos_t &t, const eye_pos_t &o)
{
    return t.sobj_number == o.sobj_number && t.sobj_offset == o.sobj_offset &&
           t.normal == o.normal;
}


struct special_t
{
    std::string name;
    std::string properties;
    geom::vec3_t< float > point{};
    float radius;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    special_t()
        : properties("$special=subsystem")
        , radius(0.0)
    { }
    void Transform(model_t &model, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const special_t &t, const special_t &o)
{
    return t.properties == o.properties && t.point == o.point &&
           t.radius == o.radius;
}

// GPNT/MPNT

struct hardpoint_t
{
    geom::vec3_t< float > point{};
    geom::vec3_t< float > norm{};
    hardpoint_t()
        : norm{ 0, 0, 1 }
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};
inline bool
operator==(const hardpoint_t &t, const hardpoint_t &o)
{
    return t.point == o.point && t.norm == o.norm;
}

struct slot_t
{
    int type; // GUN/MISSILE
    std::vector< hardpoint_t > muzzles;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    slot_t()
        : type(GUN)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const slot_t &t, const slot_t &o)
{
    return t.type == o.type && t.muzzles == o.muzzles;
}


struct turret_t
{
    int type; // GUN/MISSILE
    int sobj_parent; // parent subobject (the subobject with which this turret is associated) (*)
    int sobj_par_phys; // physical parent subobject (the subobject to which the turret rotates) (*)

    geom::vec3_t< float > turret_normal{};
    std::vector< geom::vec3_t< float > > fire_points;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    turret_t()
        : type(GUN)
        , sobj_parent(-1)
        , sobj_par_phys(-1)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const turret_t &t, const turret_t &o)
{
    return t.type == o.type && t.sobj_parent == o.sobj_parent &&
           t.sobj_par_phys == o.sobj_par_phys &&
           t.turret_normal == o.turret_normal && t.fire_points == o.fire_points;
}


struct dock_point_t
{
    std::string properties; // notes below
    std::vector< int > paths;
    std::vector< hardpoint_t > dockpoints;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    void Transform(model_t &model, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const dock_point_t &t, const dock_point_t &o)
{
    return t.properties == o.properties && t.paths == o.paths &&
           t.dockpoints == o.dockpoints;
}


struct thrust_glow_t
{
    geom::vec3_t< float > pos{};
    geom::vec3_t< float > norm{}; // used to tell if behind glow
    float radius;

    thrust_glow_t()
        : norm{ 0, 0, -1 }
        , radius(0.0)
    { }
    thrust_glow_t(geom::vec3_t< float > apos, geom::vec3_t< float > anorm,
                    float arad)
        : pos(apos)
        , norm(anorm)
        , radius(arad)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const thrust_glow_t &t, const thrust_glow_t &o)
{
    return t.pos == o.pos && t.norm == o.norm && t.radius == o.radius;
}

struct thruster_t
{
    std::vector< thrust_glow_t > points;
    std::string properties;
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
};

inline bool
operator==(const thruster_t &t, const thruster_t &o)
{
    return t.points == o.points && t.properties == o.properties;
}


struct shield_triangle_t
{
    geom::vec3_t< float > face_normal{};
    geom::vec3_t< float > corners[3]{};
    void Transform(model_t &model, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const shield_triangle_t &t, const shield_triangle_t &o)
{
    return t.face_normal == o.face_normal && t.corners[0] == o.corners[0] &&
           t.corners[1] == o.corners[1] && t.corners[2] == o.corners[2];
}


struct insig_face_t
{
    geom::vec3_t< float > verts[3]{};
    float u[3]{};
    float v[3]{};

    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const insig_face_t &t, const insig_face_t &o)
{
    return t.verts[0] == o.verts[0] && t.verts[1] == o.verts[1] &&
           t.verts[2] == o.verts[2] && t.u[0] == o.u[0] && t.v[0] == o.v[0] &&
           t.u[1] == o.u[1] && t.v[1] == o.v[1] && t.u[2] == o.u[2] &&
           t.v[2] == o.v[2];
}

struct insig_generator_t
{
    geom::vec3_t< float > pos{};
    geom::vec3_t< float > forward{};
    geom::vec3_t< float > up{};
    float radius;
    float distance;
    int subdivision;
    float merge_eps;
    insig_generator_t()
        : forward{ -1, 0, 0 }
        , up{ 0, 1, 0 }
        , radius(3.0f)
        , distance(0.005f)
        , subdivision(128)
        , merge_eps(0.9999f)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const insig_generator_t &t, const insig_generator_t &o)
{
    return t.pos == o.pos && t.forward == o.forward && t.up == o.up &&
           t.radius == o.radius && t.merge_eps == o.merge_eps;
}

struct insig_t
{
    int lod;
    geom::vec3_t< float > offset{}; // offset from center of ship
    std::vector< insig_face_t > faces;

    insig_generator_t generator;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    bool Generate(const std::vector< polygon_t > &polys, const float epsilon);
    static bool
    outside_viewport(const std::vector< geom::vec3_t< float > > &verts);
    static bool inside_polygon(const geom::vec3_t< float > &v,
                               const std::vector< geom::vec3_t< float > > &verts);
    static float interpolate_z(const geom::vec3_t< float > &v,
                               const std::vector< geom::vec3_t< float > > &verts);
    static std::vector< geom::vec3_t< float > >
    clip(const std::vector< geom::vec3_t< float > > &verts);
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);

    insig_t()
        : lod(0)
    { }
};

inline bool
operator==(const insig_t &t, const insig_t &o)
{
    return t.lod == o.lod && t.offset == o.offset && t.faces == o.faces &&
           t.generator == o.generator;
}


struct pvert_t
{
    geom::vec3_t< float > pos{};
    float radius;

    pvert_t()
        : radius(0.0)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pvert_t &t, const pvert_t &o)
{
    return t.pos == o.pos && t.radius == o.radius;
}

struct path_t
{
    std::string name;
    std::string parent;
    std::vector< pvert_t > verts;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const path_t &t, const path_t &o)
{
    return t.name == o.name && t.parent == o.parent && t.verts == o.verts;
}


struct glow_array_t
{
    int disp_time;
    int on_time;
    int off_time;
    int obj_parent;
    int LOD;
    int type;
    std::string properties;
    std::vector< thrust_glow_t > lights;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    glow_array_t()
        : disp_time(0)
        , on_time(0)
        , off_time(0)
        , obj_parent(0)
        , LOD(0)
        , type(0)
        , lights()
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const glow_array_t &t, const glow_array_t &o)
{
    return t.disp_time == o.disp_time && t.on_time == o.on_time &&
           t.off_time == o.off_time && t.obj_parent == o.obj_parent &&
           t.LOD == o.LOD && t.type == o.type && t.properties == o.properties &&
           t.lights == o.lights;
}


struct header_data
{
    // ++++ "header" information ++++ //HDR2
    float max_radius{}; // maximum radius of entire ship
    float max_radius_override{}; // custom maximum radius of entire ship
    bool max_radius_overridden{};

    geom::vec3_t< float > min_bounding{}; // min bounding box point
    geom::vec3_t< float > max_bounding{}; // max bounding box point
    geom::vec3_t< float >
        min_bounding_override{}; // user-specified override for min bounding box point
    geom::vec3_t< float >
        max_bounding_override{}; // user-specified override for max bounding box point
    bool min_bounding_overridden{};
    bool max_bounding_overridden{};

    std::vector< int > detail_levels; // indexes into the subobjects vector
    // defining "top level" for each sobj
    std::vector< int > debris_pieces; // same as details, but stores debris instead

    float mass{}; // mass of the entire model
    geom::vec3_t< float > mass_center{};

    float MOI[3][3]{ { 1.0f, 0.0f, 0.0f },
                     { 0.0f, 1.0f, 0.0f },
                     { 0.0f, 0.0f, 1.0f } };
    std::vector< crs_sect_t >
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
    bool changed;

    bsp_cache_t()
        : changed(false)
    { }

    void decache() // use this when it's been changed
    {
        bsp_data.clear();
        changed = true;
    }

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);

    ~bsp_cache_t() { }
};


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
