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

    header.max_radius = 0;

    autocentering = header.mass_center = header.min_bounding =
        header.max_bounding = geom::vec3_t< float >{ 0, 0, 0 };

    header.detail_levels.clear();
    header.debris_pieces.clear();
    header.mass = 0.0;

    for (auto &row : header.MOI)
        std::ranges::fill(row, 0.0f);

    header.cross_sections.clear();
    textures.clear();
    subobjects.clear();
    model_info.clear();
    eyes.clear();
    special.clear();
    weapons.clear();
    turrets.clear();
    docking.clear();
    thrusters.clear();
    shield_mesh.clear();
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


geom::vec3_t< float >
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


glow_array_t &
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


geom::vec3_t< float >
model_t::OffsetFromParent(int ObjNum)
{
    geom::vec3_t< float > RetVal{};
    int parnum;

    parnum = subobjects[ObjNum].parent_sobj;
    if (parnum == -1)
        return RetVal;
    else {
        RetVal = subobjects[ObjNum].offset;
        return RetVal + OffsetFromParent(parnum);
    }
}

void
model_t::Transform(const geom::transform_t &transform,
                     const geom::vec3_t< float > &translation)
{
    std::set< int > dock_paths;
    header.min_bounding = geom::vec3_t< float >{ FLT_MAX, FLT_MAX, FLT_MAX };
    header.max_bounding = geom::vec3_t< float >{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
    header.max_radius = 0.0f;
    for (std::vector< sobj_t >::iterator it = subobjects.begin();
         it < subobjects.end(); ++it) {
        if (it->parent_sobj == -1) {
            it->Transform(*this, (int)(it - subobjects.begin()), transform,
                          translation, true, true);
        }
    }
    if (header.max_radius == 0.0f) {
        header.min_bounding = geom::vec3_t< float >{ 0.0f, 0.0f, 0.0f };
        header.max_bounding = geom::vec3_t< float >{ 0.0f, 0.0f, 0.0f };
    }
    for (std::vector< special_t >::iterator it = special.begin();
         it < special.end(); ++it) {
        it->Transform(*this, transform, translation);
    }
    for (std::vector< slot_t >::iterator it = weapons.begin();
         it < weapons.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< dock_point_t >::iterator it = docking.begin();
         it < docking.end(); ++it) {
        it->Transform(*this, transform, translation);
        for (std::vector< int >::iterator jt = it->paths.begin();
             jt < it->paths.end(); ++jt) {
            dock_paths.insert(*jt);
        }
    }
    for (std::vector< thruster_t >::iterator it = thrusters.begin();
         it < thrusters.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< shield_triangle_t >::iterator it = shield_mesh.begin();
         it < shield_mesh.end(); ++it) {
        it->Transform(*this, transform, translation);
    }
    for (std::vector< insig_t >::iterator it = insignia.begin();
         it < insignia.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< path_t >::iterator it = ai_paths.begin();
         it < ai_paths.end(); ++it) {
        if (it->parent.empty() &&
            dock_paths.find((int)(it - ai_paths.begin())) != dock_paths.end()) {
            it->Transform(transform, translation);
        }
    }
    header.mass_center = transform * header.mass_center + translation;
    header.mass *= std::fabs(boost::qvm::determinant(transform));
    header.max_radius_override *= std::fabs(boost::qvm::determinant(transform));
    header.min_bounding_override = transform * header.min_bounding_override +
                                   translation;
    header.max_bounding_override = transform * header.max_bounding_override +
                                   translation;
}

} // namespace pof::model
