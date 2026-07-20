// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format

#include <model/file.hh>
#include <bsp/funcs.hh>
#include <util/ascii_case.hh>

#include <algorithm>
#include <cfloat>
#include <set>

namespace pof::model {

unsigned int model_t::BSP_MAX_DEPTH = 0;
unsigned int model_t::BSP_CUR_DEPTH = 0;
unsigned int model_t::BSP_NODE_POLYS = 1;
bool model_t::BSP_COMPILE_ERROR = false;
long model_t::BSP_TREE_TIME = 0;

// PP shortcuts
#define PCS_ADD_TO_VEC(vec, var)                                                 \
    unsigned int idx = vec.size();                                               \
    vec.resize(idx + 1);                                                         \
    if (var)                                                                     \
        vec[idx] = *var;

// Resetter

void
model_t::Reset()
{
    //leaveing this here in case other code uses it, it needs to be something
    active_submodel = 0;
    active_texture = -1;
    highlight_active_model = false;
    //Wireframe = false;
    //Textureless = false;
    can_bsp_cache = false;
    has_fullsmoothing_data = false;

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


float
model_t::GetMass()
{
    return header.mass;
}


void
model_t::GetMOI(std::vector< float > &tensor)
// float[3][3]
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            tensor[(3 * i) + j] = header.MOI[i][j];
}


geom::vec3_t< float >
model_t::GetMinBounding()
{
    return header.min_bounding;
}


geom::vec3_t< float >
model_t::GetMaxBounding()
{
    return header.max_bounding;
}


geom::vec3_t< float >
model_t::GetCenterOfMass()
{
    return header.mass_center;
}


geom::vec3_t< float >
model_t::GetAutoCenter()
{
    return autocentering;
}


std::string &
model_t::ModelInfo(unsigned int idx)
{
    return model_info[idx];
}


int
model_t::GetLODCount()
{
    return header.detail_levels.size();
}


int
model_t::GetDebrisCount()
{
    return header.debris_pieces.size();
}


int
model_t::GetCrossSectCount()
{
    return header.cross_sections.size();
}


int
model_t::GetTexturesCount()
{
    return textures.size();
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
model_t::GetSpecialCount()
{
    return special.size();
}


int
model_t::GetWeaponCount()
{
    return weapons.size();
}


int
model_t::GetTurretCount()
{
    return turrets.size();
}


int
model_t::GetDockingCount()
{
    return docking.size();
}


int
model_t::GetThrusterCount()
{
    return thrusters.size();
}


int
model_t::GetShldTriCount()
{
    return shield_mesh.size();
}


int
model_t::GetInsigniaCount()
{
    return insignia.size();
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


int &
model_t::Debris(unsigned int idx)
{
    return header.debris_pieces[idx];
}


crs_sect_t &
model_t::CrossSect(unsigned int idx)
{
    return header.cross_sections[idx];
}


std::string &
model_t::Texture(unsigned int idx)
{
    return textures[idx];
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


special_t &
model_t::Special(unsigned int idx)
{
    return special[idx];
}


slot_t &
model_t::Weapon(unsigned int idx)
{
    return weapons[idx];
}


turret_t &
model_t::Turret(unsigned int idx)
{
    return turrets[idx];
}


dock_point_t &
model_t::Dock(unsigned int idx)
{
    return docking[idx];
}


thruster_t &
model_t::Thruster(unsigned int idx)
{
    return thrusters[idx];
}


shield_triangle_t &
model_t::ShldTri(unsigned int idx)
{
    return shield_mesh[idx];
}


insig_t &
model_t::Insignia(unsigned int idx)
{
    return insignia[idx];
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

// Modifiers

void
model_t::SetMaxRadius(float rad)
{
    header.max_radius = rad;
}


void
model_t::SetMass(float mass)
{
    this->header.mass = mass;
}


void
model_t::SetMOI(float tensor[3][3])
// float[3][3]
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            header.MOI[i][j] = tensor[i][j];
}


void
model_t::SetMinBounding(const geom::vec3_t< float > &bnd)
{
    header.min_bounding = bnd;
}


void
model_t::SetMaxBounding(const geom::vec3_t< float > &bnd)
{
    header.max_bounding = bnd;
}


void
model_t::SetCenterOfMass(const geom::vec3_t< float > &cnt)
{
    header.mass_center = cnt;
}


void
model_t::SetAutoCenter(const geom::vec3_t< float > &cnt)
{
    autocentering = cnt;
}


void
model_t::AddModelInfo(std::string info)
{
    /*unsigned int idx = model_info.size();
	model_info.resize(idx+1);
	model_info[idx] = info;*/
    model_info.push_back(info);
}


void
model_t::SetModelInfo(unsigned int idx, std::string info)
{
    model_info[idx] = info;
}


void
model_t::AddLOD(int sobj)
{
    /*	unsigned int idx = header.detail_levels.size();
	header.detail_levels.resize(idx+1);
	header.detail_levels[idx] = sobj;*/
    header.detail_levels.push_back(sobj);
}


void
model_t::DelLOD(unsigned int idx)
{
    header.detail_levels.erase(header.detail_levels.begin() + idx);
}


void
model_t::AddDebris(int sobj)
{
    /*	unsigned int idx = header.debris_pieces.size();
	header.debris_pieces.resize(idx+1);
	header.debris_pieces[idx] = sobj;*/
    header.debris_pieces.push_back(sobj);
}


void
model_t::DelDebris(unsigned int idx)
{
    header.debris_pieces.erase(header.debris_pieces.begin() + idx);
}


void
model_t::AddCrossSect(crs_sect_t *cs)
{
    PCS_ADD_TO_VEC(header.cross_sections, cs)
}


void
model_t::DelCrossSect(unsigned int idx)
{
    header.cross_sections.erase(header.cross_sections.begin() + idx);
}


void
model_t::AddTextures(std::string txt)
{
    //unsigned int idx = textures.size();
    //textures.resize(idx+1);
    //textures[idx] = txt;
    textures.push_back(txt);
}


void
model_t::DelTextures(unsigned int idx)
{
    textures.erase(textures.begin() + idx);
}


void
model_t::AddSOBJ(sobj_t *obj)
{
    bsp_cache_t cache;
    cache.decache();
    bsp_cache.push_back(cache);
    if (obj)
        subobjects.push_back(*obj);
    else {
        sobj_t empty;
        subobjects.push_back(empty);
    }
}


void
model_t::DelSOBJ(int idx)
{
    //we have to push down every reference to every subobject after this one
    //and mark each reference to this one as -1 (none, or root) or just erase it, or reparent it

    //start with subobject parents
    unsigned int i;
    for (i = 0; i < subobjects.size(); i++) {
        if (subobjects[i].parent_sobj == idx)
            subobjects[i].parent_sobj =
                subobjects[idx].parent_sobj; //reparent to my parent
        if (subobjects[i].parent_sobj > (int)idx)
            subobjects[i]
                .parent_sobj--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }

    //LODs, if we deleted
    for (i = 0; i < header.detail_levels.size(); i++) {
        if (header.detail_levels[i] == idx)
            header.detail_levels.erase(header.detail_levels.begin() +
                                       i); //does not exsist anymore
        if (i >= header.detail_levels.size())
            break; //we just deleted the last level
        if (header.detail_levels[i] > (int)idx)
            header.detail_levels
                [i]--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }
    //debris, if we deleted
    for (i = 0; i < header.debris_pieces.size(); i++) {
        if (header.debris_pieces[i] == idx)
            header.debris_pieces.erase(header.debris_pieces.begin() +
                                       i); //does not exsist anymore
        if (i >= header.debris_pieces.size())
            break; //we just deleted the last level
        if (header.debris_pieces[i] > (int)idx)
            header.debris_pieces
                [i]--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }
    for (i = 0; i < turrets.size(); i++) {
        if (turrets[i].sobj_par_phys == idx)
            turrets[i].sobj_par_phys = turrets[i].sobj_parent;
        if (turrets[i].sobj_par_phys > (int)idx)
            turrets[i].sobj_par_phys--;

        if (turrets[i].sobj_parent == idx)
            turrets.erase(turrets.begin() + i); //does not exsist anymore
        if (i >= turrets.size())
            break; //we just deleted the end
        if (turrets[i].sobj_parent > (int)idx)
            turrets[i]
                .sobj_parent--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }
    for (i = 0; i < eyes.size(); i++) {
        if (eyes[i].sobj_number == idx)
            eyes[i].sobj_number = subobjects[idx].parent_sobj;
        if (i >= eyes.size())
            break; //we just deleted the end
        if (eyes[i].sobj_number > (int)idx)
            eyes[i].sobj_number--;
    }
    for (i = 0; i < light_arrays.size(); i++) {
        if (light_arrays[i].obj_parent == idx)
            light_arrays[i].obj_parent = subobjects[idx].parent_sobj;
        if (i >= light_arrays.size())
            break; //we just deleted the end
        if (light_arrays[i].obj_parent > (int)idx)
            light_arrays[i].obj_parent--;
    }

    //finaly...
    if (active_submodel == idx)
        active_submodel = subobjects[idx].parent_sobj;
    if (active_submodel > (int)idx)
        active_submodel--;
    if (active_submodel < 0 && header.detail_levels.size() > 0)
        active_submodel = header.detail_levels[0];

    if (bsp_cache.size() > (unsigned)idx) {
        bsp_cache.erase(bsp_cache.begin() + idx);
    }
    subobjects.erase(subobjects.begin() + idx);
}


void
model_t::SetObjectChanged(unsigned int idx)
{
    if (idx >= subobjects.size())
        return;

    if (can_bsp_cache)
        bsp_cache[idx].changed = true;
}


void
model_t::AddEye(eye_pos_t *eye)
{
    PCS_ADD_TO_VEC(eyes, eye)
}


void
model_t::DelEye(unsigned int idx)
{
    eyes.erase(eyes.begin() + idx);
}


void
model_t::AddSpecial(special_t *spcl)
{
    PCS_ADD_TO_VEC(special, spcl)
}


void
model_t::DelSpecial(unsigned int idx)
{
    special.erase(special.begin() + idx);
}


void
model_t::AddWeapon(slot_t *weap)
{
    PCS_ADD_TO_VEC(weapons, weap)
}


void
model_t::DelWeapon(unsigned int idx)
{
    weapons.erase(weapons.begin() + idx);
}


void
model_t::AddTurret(turret_t *trrt)
{
    turrets.push_back(*trrt);
    //	PCS_ADD_TO_VEC(turrets, trrt)
    //was getting an invalid allocation size with this for some reason
}


void
model_t::DelTurret(unsigned int idx)
{
    turrets.erase(turrets.begin() + idx);
}


void
model_t::AddDocking(dock_point_t *dock)
{
    PCS_ADD_TO_VEC(docking, dock)
}


void
model_t::DelDocking(unsigned int idx)
{
    docking.erase(docking.begin() + idx);
}


void
model_t::AddThruster(thruster_t *thrust)
{
    PCS_ADD_TO_VEC(thrusters, thrust)
}


void
model_t::DelThruster(unsigned int idx)
{
    thrusters.erase(thrusters.begin() + idx);
}


void
model_t::AddShldTri(shield_triangle_t *stri)
{
    PCS_ADD_TO_VEC(shield_mesh, stri)
}


void
model_t::DelShldTri(unsigned int idx)
{
    shield_mesh.erase(shield_mesh.begin() + idx);
}


void
model_t::AddInsignia(insig_t *insig)
{
    PCS_ADD_TO_VEC(insignia, insig)
}


void
model_t::DelInsignia(unsigned int idx)
{
    insignia.erase(insignia.begin() + idx);
}


void
model_t::AddPath(path_t *path)
{
    PCS_ADD_TO_VEC(ai_paths, path)
}


void
model_t::DelPath(unsigned int idx)
{
    ai_paths.erase(ai_paths.begin() + idx);
}


void
model_t::AddLight(glow_array_t *lights)
{
    PCS_ADD_TO_VEC(light_arrays, lights)
}


void
model_t::DelLight(unsigned int idx)
{
    light_arrays.erase(light_arrays.begin() + idx);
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


int
model_t::FindTexture(std::string name)
{
    for (unsigned int i = 0; i < textures.size(); i++)
        if (textures[i] == name)
            return i;
    return -1;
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
