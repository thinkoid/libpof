// -*- mode: c++; -*-
//  The in-memory model: the working representation a POF is decoded into.
//
//  This is the read side only. LoadFromPOF fills the per-chunk vectors below
//  and Transform bakes the subobject hierarchy into world space; the viewer
//  then reads geometry back through the accessors. The editing API (the
//  Add/Set/Del modifiers, the format writers, the render/BSP-compile state)
//  was removed with the reduction to a viewer library -- see git history.


#pragma once

#include <geometry/vec3d.hh>
#include <pof/handler.hh>

#include <model/types.hh>

#include <cmath>
#include <string>
#include <vector>

namespace pof::model {

class model_t
{
private:
    header_data header;

    geom::vec3_t< float > autocentering{}; //ACEN

    std::vector< std::string > textures; //TXTR
    std::vector< sobj_t > subobjects; // OBJ2
    std::vector< std::string > model_info; // PINF
    std::vector< eye_pos_t > eyes; // ' EYE'
    std::vector< special_t > special; // SPCL
    std::vector< slot_t > weapons; // GPNT and MPNT
    std::vector< turret_t > turrets; // TGUN and TMIS
    std::vector< dock_point_t > docking; // DOCK
    std::vector< thruster_t > thrusters; // FUEL
    std::vector< shield_triangle_t > shield_mesh; // SHLD
    std::vector< insig_t > insignia; // INSG
    std::vector< path_t > ai_paths; // PATH
    std::vector< glow_array_t > light_arrays; // GLOW
    // BSP Cache
    std::vector< bsp_cache_t > bsp_cache;
    bool can_bsp_cache;

    inline void POFTranslateBoundingBoxes(geom::vec3_t< float > &min,
                                          geom::vec3_t< float > &max)
    {
        float temp = -min[0];
        min[0] = -max[0];
        max[0] = temp;
    }

public:
    geom::vec3_t< float > OffsetFromParent(int ObjNum);
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);

    model_t()
        : header()
        , can_bsp_cache(false)
    { }
    ~model_t() { }

    void Reset();

    // Loader
    int LoadFromPOF(std::string filename);

    // Accessors
    const header_data &get_header() { return header; }
    void set_header(const header_data &h) { header = h; }
    float GetMaxRadius();
    geom::vec3_t< float > GetAutoCenter();

    int GetLODCount();
    int GetSOBJCount();
    int GetEyeCount();
    int GetTurretCount();
    int GetPathCount();
    int GetLightCount();

    // Referencers (both Acc/Mod)
    int &LOD(unsigned int idx);
    sobj_t &SOBJ(unsigned int idx);
    eye_pos_t &Eye(unsigned int idx);
    turret_t &Turret(unsigned int idx);
    path_t &Path(unsigned int idx);
    glow_array_t &Light(unsigned int idx);

    void SetObjectChanged(unsigned int idx);

    //interface accessors
    std::vector< std::string > get_textures() { return textures; }
};


} // namespace pof::model
