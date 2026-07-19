//****************************************************************************
//	pcs_file_dstructs.h
//	POF Constructor Suite 2 File Format data structures
//****************************************************************************

#if !defined(_pcs_file_dstructs_h_)
#define _pcs_file_dstructs_h_

#include "geometry/vec3d.hh"
#include "geometry/transform.hh"
#include <string>
#include "ui/ogl_vertex_buffers.hh"

#include <algorithm>
#include <iostream>

//****************************************************************************
//shortcuts
//****************************************************************************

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

//****************************************************************************
// templates
//****************************************************************************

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

//****************************************************************************
// data structures
//****************************************************************************

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_vertex
{
    geom::vec3_t< float > point{};
    geom::vec3_t< float > norm{};
    float u;
    float v;
    float facet_angle;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_vertex()
        : u(0.0)
        , v(0.0)
        , facet_angle(-1)
    { }
    //pcs_vertex(pcs_vertex &other) : point(other.point), norm(other.norm), u(other.u), v(other.v) {}
};

inline bool
operator==(const pcs_vertex &t, const pcs_vertex &o)
{
    return t.point == o.point && t.norm == o.norm && t.u == o.u && t.v == o.v &&
           t.facet_angle == o.facet_angle;
}

namespace std {
template<>
struct hash< pcs_vertex >
{
    typedef pcs_vertex argument_type;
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

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_polygon
{
    std::vector< pcs_vertex > verts;
    int texture_id;
    geom::vec3_t< float > norm{};

    // This derived value is not saved to disk.
    geom::vec3_t< float > centeroid{};

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_polygon()
        : texture_id(-1)
    { }
    //pcs_polygon(pcs_polygon &other) : verts(other.verts), texture_id(other.texture_id), norm(other.norm) {}
};

inline bool
operator==(const pcs_polygon &t, const pcs_polygon &o)
{
    return t.verts == o.verts && t.texture_id == o.texture_id &&
           t.norm == o.norm && t.centeroid == o.centeroid;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-
enum { MNONE = 0, ROTATE };
enum { ANONE = 0, MV_X, MV_Y, MV_Z };

class PCS_Model;

struct pcs_sobj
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

    std::vector< pcs_polygon > polygons;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_sobj()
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

    void Transform(PCS_Model &model, int idx, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation, bool transform_pivot,
                   bool fixed_pivot);

    void make_vertex_buffer(int tid, int texture_slot); // Sets up a vertex buffer
    void destroy_vertex_buffer(); //frees all the stuff

private:
    void TransformBefore(PCS_Model &model, int idx);
    void TransformAfter(PCS_Model &model, int idx,
                        const geom::transform_t &transform,
                        const geom::vec3_t< float > &translation,
                        bool transform_pivot, bool fixed_pivot);
};

inline bool
operator==(const pcs_sobj &t, const pcs_sobj &o)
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

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_crs_sect
{
    float depth, radius;

    pcs_crs_sect()
        : depth(0.0)
        , radius(0.0)
    { }
};

inline bool
operator==(const pcs_crs_sect &t, const pcs_crs_sect &o)
{
    return t.depth == o.depth && t.radius == o.radius;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_eye_pos
{
    int sobj_number; // subobject number this eye is attached to
    geom::vec3_t< float > sobj_offset{}; // offset from subobject
    geom::vec3_t< float > normal{};

    pcs_eye_pos()
        : sobj_number(-1)
        , normal{ 0, 0, 1 }
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_eye_pos &t, const pcs_eye_pos &o)
{
    return t.sobj_number == o.sobj_number && t.sobj_offset == o.sobj_offset &&
           t.normal == o.normal;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_special
{
    std::string name;
    std::string properties;
    geom::vec3_t< float > point{};
    float radius;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_special()
        : properties("$special=subsystem")
        , radius(0.0)
    { }
    void Transform(PCS_Model &model, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_special &t, const pcs_special &o)
{
    return t.properties == o.properties && t.point == o.point &&
           t.radius == o.radius;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-
// GPNT/MPNT

struct pcs_hardpoint
{
    geom::vec3_t< float > point{};
    geom::vec3_t< float > norm{};
    pcs_hardpoint()
        : norm{ 0, 0, 1 }
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};
inline bool
operator==(const pcs_hardpoint &t, const pcs_hardpoint &o)
{
    return t.point == o.point && t.norm == o.norm;
}

enum { GUN, MISSILE };

struct pcs_slot
{
    int type; // GUN/MISSILE
    std::vector< pcs_hardpoint > muzzles;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_slot()
        : type(GUN)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_slot &t, const pcs_slot &o)
{
    return t.type == o.type && t.muzzles == o.muzzles;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_turret
{
    int type; // GUN/MISSILE
    int sobj_parent; // parent subobject (the subobject with which this turret is associated) (*)
    int sobj_par_phys; // physical parent subobject (the subobject to which the turret rotates) (*)

    geom::vec3_t< float > turret_normal{};
    std::vector< geom::vec3_t< float > > fire_points;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_turret()
        : type(GUN)
        , sobj_parent(-1)
        , sobj_par_phys(-1)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_turret &t, const pcs_turret &o)
{
    return t.type == o.type && t.sobj_parent == o.sobj_parent &&
           t.sobj_par_phys == o.sobj_par_phys &&
           t.turret_normal == o.turret_normal && t.fire_points == o.fire_points;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_dock_point
{
    std::string properties; // notes below
    std::vector< int > paths;
    std::vector< pcs_hardpoint > dockpoints;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    void Transform(PCS_Model &model, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_dock_point &t, const pcs_dock_point &o)
{
    return t.properties == o.properties && t.paths == o.paths &&
           t.dockpoints == o.dockpoints;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_thrust_glow
{
    geom::vec3_t< float > pos{};
    geom::vec3_t< float > norm{}; // used to tell if behind glow
    float radius;

    pcs_thrust_glow()
        : norm{ 0, 0, -1 }
        , radius(0.0)
    { }
    pcs_thrust_glow(geom::vec3_t< float > apos, geom::vec3_t< float > anorm,
                    float arad)
        : pos(apos)
        , norm(anorm)
        , radius(arad)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_thrust_glow &t, const pcs_thrust_glow &o)
{
    return t.pos == o.pos && t.norm == o.norm && t.radius == o.radius;
}

struct pcs_thruster
{
    std::vector< pcs_thrust_glow > points;
    std::string properties;
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
};

inline bool
operator==(const pcs_thruster &t, const pcs_thruster &o)
{
    return t.points == o.points && t.properties == o.properties;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_shield_triangle
{
    geom::vec3_t< float > face_normal{};
    geom::vec3_t< float > corners[3]{};
    void Transform(PCS_Model &model, const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_shield_triangle &t, const pcs_shield_triangle &o)
{
    return t.face_normal == o.face_normal && t.corners[0] == o.corners[0] &&
           t.corners[1] == o.corners[1] && t.corners[2] == o.corners[2];
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_insig_face
{
    geom::vec3_t< float > verts[3]{};
    float u[3]{};
    float v[3]{};

    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_insig_face &t, const pcs_insig_face &o)
{
    return t.verts[0] == o.verts[0] && t.verts[1] == o.verts[1] &&
           t.verts[2] == o.verts[2] && t.u[0] == o.u[0] && t.v[0] == o.v[0] &&
           t.u[1] == o.u[1] && t.v[1] == o.v[1] && t.u[2] == o.u[2] &&
           t.v[2] == o.v[2];
}

struct pcs_insig_generator
{
    geom::vec3_t< float > pos{};
    geom::vec3_t< float > forward{};
    geom::vec3_t< float > up{};
    float radius;
    float distance;
    int subdivision;
    float merge_eps;
    pcs_insig_generator()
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
operator==(const pcs_insig_generator &t, const pcs_insig_generator &o)
{
    return t.pos == o.pos && t.forward == o.forward && t.up == o.up &&
           t.radius == o.radius && t.merge_eps == o.merge_eps;
}

struct pcs_insig
{
    int lod;
    geom::vec3_t< float > offset{}; // offset from center of ship
    std::vector< pcs_insig_face > faces;

    pcs_insig_generator generator;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    bool Generate(const std::vector< pcs_polygon > &polys, const float epsilon);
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

    pcs_insig()
        : lod(0)
    { }
};

inline bool
operator==(const pcs_insig &t, const pcs_insig &o)
{
    return t.lod == o.lod && t.offset == o.offset && t.faces == o.faces &&
           t.generator == o.generator;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_pvert
{
    geom::vec3_t< float > pos{};
    float radius;

    pcs_pvert()
        : radius(0.0)
    { }
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_pvert &t, const pcs_pvert &o)
{
    return t.pos == o.pos && t.radius == o.radius;
}

struct pcs_path
{
    std::string name;
    std::string parent;
    std::vector< pcs_pvert > verts;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);
};

inline bool
operator==(const pcs_path &t, const pcs_path &o)
{
    return t.name == o.name && t.parent == o.parent && t.verts == o.verts;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pcs_glow_array
{
    int disp_time;
    int on_time;
    int off_time;
    int obj_parent;
    int LOD;
    int type;
    std::string properties;
    std::vector< pcs_thrust_glow > lights;

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);
    pcs_glow_array()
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
operator==(const pcs_glow_array &t, const pcs_glow_array &o)
{
    return t.disp_time == o.disp_time && t.on_time == o.on_time &&
           t.off_time == o.off_time && t.obj_parent == o.obj_parent &&
           t.LOD == o.LOD && t.type == o.type && t.properties == o.properties &&
           t.lights == o.lights;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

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
    std::vector< pcs_crs_sect >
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

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-
// bsp caching for pof editing
//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

struct pmf_bsp_cache
{
    std::vector< char > bsp_data;
    bool changed;

    pmf_bsp_cache()
        : changed(false)
    { }

    void decache() // use this when it's been changed
    {
        bsp_data.clear();
        changed = true;
    }

    void Read(std::istream &in, int ver);
    void Write(std::ostream &out);

    ~pmf_bsp_cache() { }
};

#endif //_pcs_file_dstructs_h_
