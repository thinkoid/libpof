// -*- mode: c++; -*-
//  The in-memory model: the working representation a POF is decoded into.
//
//  This is the read side only. LoadFromPOF fills the per-chunk vectors below
//  and transform bakes the subobject hierarchy into world space; the viewer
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

    geom::vec_t autocentering{}; //ACEN

    // the POF version the file declared (2116 or 2117); 0 before a load
    int pof_version = 0;

    std::vector< std::string > textures; //TXTR
    sobj_array_t subobjects; // OBJ2
    std::vector< std::string > model_info; // PINF
    eye_array_t eyes; // ' EYE'
    special_array_t special; // SPCL
    slot_array_t weapons; // GPNT and MPNT
    turret_array_t turrets; // TGUN and TMIS
    dock_point_array_t docking; // DOCK
    thruster_array_t thrusters; // FUEL
    shield_triangle_array_t shield_mesh; // SHLD
    insig_array_t insignia; // INSG
    path_array_t ai_paths; // PATH
    glow_bank_array_t light_arrays; // GLOW
    // BSP Cache
    bsp_cache_array_t bsp_cache;
    bool can_bsp_cache;

    inline void POFTranslateBoundingBoxes(geom::vec_t &min,
                                          geom::vec_t &max)
    {
        float temp = -min[0];
        min[0] = -max[0];
        max[0] = temp;
    }

public:
    geom::vec_t OffsetFromParent(int ObjNum);
    void transform(const geom::transform_t &transform,
                   const geom::vec_t &translation);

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
    int GetVersion() const { return pof_version; }
    float GetMaxRadius();
    geom::vec_t GetAutoCenter();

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
    glow_bank_t &Light(unsigned int idx);

    void SetObjectChanged(unsigned int idx);

    //interface accessors
    std::vector< std::string > get_textures() { return textures; }
};


} // namespace pof::model
