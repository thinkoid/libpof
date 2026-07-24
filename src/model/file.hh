// -*- mode: c++; -*-
//  The in-memory model: the working representation a POF is decoded into.
//
//  This is the read side only. LoadFromPOF fills the per-chunk vectors below
//  and the viewer reads geometry back through the accessors; nothing is
//  derived, recomputed or canonicalised on the way in. The editing API (the
//  Add/Set/Del modifiers, the format writers, the render/BSP-compile state,
//  and the transform pass that recomputed bounds and normalised normals) was
//  removed with the reduction to a viewer library -- see git history.


#pragma once

#include <geometry/vec3d.hh>
#include <pof/handler.hh>

#include <model/types.hh>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace pof::model {

class model_t
{
private:
    header_data header;

    geom::vec_t autocentering{}; //ACEN
    bool has_autocenter = false; // an ACEN chunk was present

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
    shield_t shield_mesh; // SHLD
    insig_array_t insignia; // INSG
    path_array_t ai_paths; // PATH
    glow_bank_array_t light_arrays; // GLOW
    // BSP Cache
    bsp_cache_array_t bsp_cache;
    bool can_bsp_cache;

    // The parse mirrors X on every point (POFTranslate in bsp/funcs.cc, a
    // PCS2 inheritance); negating X also exchanges which corner is min and
    // which is max on that axis, hence the swap.
    inline void POFTranslateBoundingBoxes(geom::vec_t &min,
                                          geom::vec_t &max)
    {
        float temp = -min[0];
        min[0] = -max[0];
        max[0] = temp;
    }

public:
    geom::vec_t OffsetFromParent(int ObjNum);

    model_t()
        : header()
        , can_bsp_cache(false)
    { }
    ~model_t() { }

    void Reset();

    // Loader
    int LoadFromPOF(std::string filename);

    // The model dump: the cross-reader comparison and interchange format
    // (pofer doc/model-dump-spec.md), written to `out`. `path` supplies the
    // model's name, lowercased. Byte-identical to retail's pof_dump --model
    // and pofer's pof --model when the three readings agree.
    void dump(std::FILE *out, const std::string &path);

    // Accessors
    const header_data &get_header() { return header; }
    void set_header(const header_data &h) { header = h; }
    const std::vector< std::string > &get_textures() const { return textures; }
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

    // Const views of the remaining per-chunk vectors, for consumers that map
    // the whole model rather than render it (the pof2glb converter). Same
    // coordinate convention as everything above: libpof's X-mirrored space.
    const sobj_array_t &get_subobjects() const { return subobjects; }
    const std::vector< std::string > &get_model_info() const { return model_info; }
    const eye_array_t &get_eyes() const { return eyes; }
    const special_array_t &get_specials() const { return special; }
    const slot_array_t &get_weapons() const { return weapons; }
    const turret_array_t &get_turrets() const { return turrets; }
    const dock_point_array_t &get_docking() const { return docking; }
    const thruster_array_t &get_thrusters() const { return thrusters; }
    const shield_t &get_shield() const { return shield_mesh; }
    const insig_array_t &get_insignia() const { return insignia; }
    const path_array_t &get_paths() const { return ai_paths; }
    const glow_bank_array_t &get_glows() const { return light_arrays; }
    bool autocentered() const { return has_autocenter; }
};


} // namespace pof::model
