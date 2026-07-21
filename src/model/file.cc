// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format

#include <model/file.hh>

#include <algorithm>
#include <cfloat>
#include <set>

namespace pof::model {

// Resetter

void
model_t::Reset()
{
    can_bsp_cache = false;
    pof_version = 0;

    header.max_radius = 0;
    header.obj_flags = 0;
    has_autocenter = false;

    autocentering = header.mass_center = header.min_bounding =
        header.max_bounding = geom::vec_t{ 0, 0, 0 };

    header.detail_levels.clear();
    header.debris_pieces.clear();
    header.mass = 0.0;

    for (auto &row : header.MOI)
        std::ranges::fill(row, 0.0f);

    header.cross_sections.clear();
    header.lights.clear();
    textures.clear();
    subobjects.clear();
    model_info.clear();
    eyes.clear();
    special.clear();
    weapons.clear();
    turrets.clear();
    docking.clear();
    thrusters.clear();
    shield_mesh.verts.clear();
    shield_mesh.tris.clear();
    insignia.clear();
    ai_paths.clear();
    light_arrays.clear();

    bsp_cache.clear();
}

// Accessors

float
model_t::GetMaxRadius()
{
    return header.max_radius;
}


geom::vec_t
model_t::GetAutoCenter()
{
    return autocentering;
}


int
model_t::GetLODCount()
{
    return header.detail_levels.size();
}


int
model_t::GetSOBJCount()
{
    return subobjects.size();
}


int
model_t::GetEyeCount()
{
    return eyes.size();
}


int
model_t::GetTurretCount()
{
    return turrets.size();
}


int
model_t::GetPathCount()
{
    return ai_paths.size();
}


int
model_t::GetLightCount()
{
    return light_arrays.size();
}

// Referencers (both Acc/Mod)

int &
model_t::LOD(unsigned int idx)
{
    return header.detail_levels[idx];
}


sobj_t &
model_t::SOBJ(unsigned int idx)
{
    return subobjects[idx];
}


eye_pos_t &
model_t::Eye(unsigned int idx)
{
    return eyes[idx];
}


turret_t &
model_t::Turret(unsigned int idx)
{
    return turrets[idx];
}


path_t &
model_t::Path(unsigned int idx)
{
    return ai_paths[idx];
}


glow_bank_t &
model_t::Light(unsigned int idx)
{
    return light_arrays[idx];
}


void
model_t::SetObjectChanged(unsigned int idx)
{
    if (idx >= subobjects.size())
        return;

    if (can_bsp_cache)
        bsp_cache[idx].changed = true;
}


geom::vec_t
model_t::OffsetFromParent(int ObjNum)
{
    geom::vec_t RetVal{};
    int parnum;

    parnum = subobjects[ObjNum].parent_sobj;
    if (parnum == -1)
        return RetVal;
    else {
        RetVal = subobjects[ObjNum].offset;
        return RetVal + OffsetFromParent(parnum);
    }
}


} // namespace pof::model
