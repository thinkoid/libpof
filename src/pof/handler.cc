// -*- mode: c++; -*-
#include <pof/handler.hh>

#include <util/nul_strings.hh>

#include <cstring>
#include <string>
#include <vector>

#include <strings.h> // strncasecmp

namespace pof {

// File IO Functions

std::string
Parse_BPOFstring(char *&localptr)
{
    std::string retval;
    int len;

    memcpy(&len, localptr, sizeof(int));
    localptr += sizeof(int);

    std::vector< char > str(len + 1);

    memcpy(str.data(), localptr, len);
    localptr += len;

    str[len] = '\0';

    retval = str.data();
    return retval;
}


void
handler_t::Parse_Memory_PNT(int mode, char *buffer)
{
    // this is going to be FUN
    char *localptr = buffer;
    firepoint_chunk_t *pnt = PNT_Alias(mode);

    unsigned int num_slots;
    memcpy(&num_slots, buffer, 4);
    localptr += 4;

    pnt->slots.resize(num_slots);

    for (unsigned int i = 0; i < num_slots; i++) {
        unsigned int num_guns;
        memcpy(&num_guns, localptr, 4);
        pnt->slots[i].guns.resize(num_guns);
        localptr += 4; //pointer arithmetic

        for (unsigned int j = 0; j < num_guns; j++) {
            memcpy(&pnt->slots[i].guns[j], localptr, sizeof(gun_point_t));
            localptr += sizeof(gun_point_t);
        }
    }
}


void
handler_t::Parse_Memory_T(int mode, char *buffer)
{
    turret_chunk_t *pnt = T_Alias(mode);

    char *localptr = buffer;

    unsigned int num_banks;
    memcpy(&num_banks, localptr, 4);
    localptr += 4;

    pnt->banks.resize(num_banks);

    for (unsigned int i = 0; i < num_banks; i++) {
        //int
        memcpy(&pnt->banks[i].sobj_parent, localptr, 4);
        localptr += 4; //pointer arithmetic

        //int
        memcpy(&pnt->banks[i].sobj_par_phys, localptr, 4);
        localptr += 4; //pointer arithmetic

        //vector (float[3])
        memcpy(&pnt->banks[i].turret_normal, localptr, 12);
        localptr += 12; //pointer arithmetic

        //int
        unsigned int num_firing_points;
        memcpy(&num_firing_points, localptr, 4);
        localptr += 4; //pointer arithmetic

        pnt->banks[i].position.resize(num_firing_points);

        for (unsigned int j = 0; j < num_firing_points; j++) {
            //verctor (float[3])
            memcpy(&pnt->banks[i].position[j], localptr, 12);
            localptr += 12;
        }
    }
}


void
handler_t::Parse_Memory_OBJ2(char *buffer)
{
    object_chunk_t temp;
    char *localptr = buffer;

    memcpy(&temp.submodel_number, localptr, sizeof(int));
    localptr += sizeof(int);

    memcpy(&temp.radius, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&temp.submodel_parent, localptr, sizeof(int));
    localptr += sizeof(int);

    memcpy(&temp.offset, localptr, sizeof(geom::vec_t));
    localptr += sizeof(geom::vec_t);

    memcpy(&temp.geometric_center, localptr, sizeof(geom::vec_t));
    localptr += sizeof(geom::vec_t);

    memcpy(&temp.bounding_box_min_point, localptr, sizeof(geom::vec_t));
    localptr += sizeof(geom::vec_t);

    memcpy(&temp.bounding_box_max_point, localptr, sizeof(geom::vec_t));
    localptr += sizeof(geom::vec_t);

    temp.submodel_name = Parse_BPOFstring(localptr);

    temp.properties = Parse_BPOFstring(localptr);

    memcpy(&temp.movement_type, localptr, sizeof(int));
    localptr += sizeof(int);

    memcpy(&temp.movement_axis, localptr, sizeof(int));
    localptr += sizeof(int);

    memcpy(&temp.reserved, localptr, sizeof(int));
    localptr += sizeof(int);

    int size = temp.bsp_data.size();
    memcpy(&size, localptr, sizeof(int));
    localptr += sizeof(int);

    temp.bsp_data.resize(size);

    memcpy(&temp.bsp_data.front(), localptr, temp.bsp_data.size());

    //done!
    temp.reserved = 0;
    objects.push_back(temp);
}


void
handler_t::Parse_Memory_DOCK(char *buffer)
{
    char *localptr = buffer;

    unsigned int num_docks;
    memcpy(&num_docks, localptr, sizeof(int));
    localptr += sizeof(int);

    docking.points.resize(num_docks);

    for (unsigned int i = 0; i < num_docks; i++) {
        docking.points[i].properties = Parse_BPOFstring(localptr);

        unsigned int num_spline_paths;
        memcpy(&num_spline_paths, localptr, sizeof(int));
        localptr += sizeof(int);

        docking.points[i].path_number.resize(num_spline_paths);

        for (unsigned int j = 0; j < num_spline_paths; j++) {
            memcpy(&docking.points[i].path_number[j], localptr, sizeof(int));
            localptr += sizeof(int);
        }

        unsigned int num_points;
        memcpy(&num_points, localptr, sizeof(int));
        localptr += sizeof(int);

        docking.points[i].points.resize(num_points);

        for (unsigned int k = 0; k < num_points; k++) {
            memcpy(&docking.points[i].points[k], localptr, sizeof(gun_point_t));
            localptr += sizeof(gun_point_t);
        }
    }
}


void
handler_t::Parse_Memory_GLOW(char *buffer)
{
    //hull_lights
    char *localptr = buffer;

    unsigned int num_glows_arrays;
    memcpy(&num_glows_arrays, localptr, sizeof(int));
    localptr += sizeof(int);

    hull_lights.lights.resize(num_glows_arrays);

    for (unsigned int i = 0; i < num_glows_arrays; i++) {
        memcpy(&hull_lights.lights[i].disp_time, localptr, sizeof(int));
        localptr += sizeof(int);

        memcpy(&hull_lights.lights[i].on_time, localptr, sizeof(int));
        localptr += sizeof(int);

        memcpy(&hull_lights.lights[i].off_time, localptr, sizeof(int));
        localptr += sizeof(int);

        memcpy(&hull_lights.lights[i].obj_parent, localptr, sizeof(int));
        localptr += sizeof(int);

        memcpy(&hull_lights.lights[i].LOD, localptr, sizeof(int));
        localptr += sizeof(int);

        memcpy(&hull_lights.lights[i].type, localptr, sizeof(int));
        localptr += sizeof(int);

        unsigned int num_Lights;
        memcpy(&num_Lights, localptr, sizeof(int));
        localptr += sizeof(int);

        hull_lights.lights[i].properties = Parse_BPOFstring(localptr);

        hull_lights.lights[i].lights.resize(num_Lights);

        for (unsigned int j = 0; j < num_Lights; j++) {
            memcpy(&hull_lights.lights[i].lights[j].point, localptr,
                   sizeof(geom::vec_t));
            localptr += sizeof(geom::vec_t);

            memcpy(&hull_lights.lights[i].lights[j].norm, localptr,
                   sizeof(geom::vec_t));
            localptr += sizeof(geom::vec_t);

            memcpy(&hull_lights.lights[i].lights[j].radius, localptr,
                   sizeof(float));
            localptr += sizeof(float);
        }
    }
}


void
handler_t::Parse_Memory_FUEL(char *buffer)
{
    char *localptr = buffer;

    unsigned int num_thrusters;
    memcpy(&num_thrusters, localptr, sizeof(int));
    localptr += sizeof(int);

    thrusters.thrusters.resize(num_thrusters);

    for (unsigned int i = 0; i < num_thrusters; i++) {
        unsigned int num_glows;
        memcpy(&num_glows, localptr, sizeof(int));
        localptr += sizeof(int);

        //warning: Version check. version >= 2117 only
        if (version >= 2117) {
            thrusters.thrusters[i].properties = Parse_BPOFstring(localptr);
        }

        thrusters.thrusters[i].points.resize(num_glows);

        for (unsigned int j = 0; j < num_glows; j++) {
            memcpy(&thrusters.thrusters[i].points[j], localptr,
                   sizeof(glow_point_t));
            localptr += sizeof(glow_point_t);
        }
    }
}


void
handler_t::Parse_Memory_SHLD(char *buffer)
{
    char *localptr = buffer;

    unsigned int num_vertices;
    memcpy(&num_vertices, localptr, sizeof(int));
    localptr += sizeof(int);

    shields.vertecies.resize(num_vertices);

    for (unsigned int i = 0; i < num_vertices; i++) {
        memcpy(&shields.vertecies[i], localptr, sizeof(geom::vec_t));
        localptr += sizeof(geom::vec_t);
    }

    unsigned int num_faces;
    memcpy(&num_faces, localptr, sizeof(int));
    localptr += sizeof(int);

    shields.shield_faces.resize(num_faces);

    for (unsigned int j = 0; j < num_faces; j++) {
        memcpy(&shields.shield_faces[j], localptr, sizeof(shield_face_t));
        localptr += sizeof(shield_face_t);
    }
}


void
handler_t::Parse_Memory_EYE(char *buffer)
{
    char *localptr = buffer;

    unsigned int num_eye_positions;
    memcpy(&num_eye_positions, localptr, sizeof(int));
    localptr += sizeof(int);

    eyes.eye_positions.resize(num_eye_positions);

    for (unsigned int i = 0; i < num_eye_positions; i++) {
        memcpy(&eyes.eye_positions[i], localptr, sizeof(eye_point_t));
        localptr += sizeof(eye_point_t);
    }
}


void
handler_t::Parse_Memory_ACEN(char *buffer)
{ // really hard.. mwahahah
    memcpy(&autocentering.point, buffer, sizeof(geom::vec_t));
    autocentering.present = true;
}

void
handler_t::Parse_Memory_INSG(char *buffer)
{
    char *localptr = buffer;

    unsigned int num_insignias;
    memcpy(&num_insignias, localptr, sizeof(int));
    localptr += sizeof(int);

    insignia.insignias.resize(num_insignias);

    for (unsigned int i = 0; i < num_insignias; i++) {
        memcpy(&insignia.insignias[i].detail_level, localptr, sizeof(int));
        localptr += sizeof(int);

        unsigned int num_faces;
        memcpy(&num_faces, localptr, sizeof(int));
        localptr += sizeof(int);

        unsigned int num_verticies;
        memcpy(&num_verticies, localptr, sizeof(int));
        localptr += sizeof(int);

        insignia.insignias[i].vertex_pos.resize(num_verticies);
        insignia.insignias[i].faces.resize(num_faces);

        for (unsigned int j = 0; j < num_verticies; j++) {
            memcpy(&insignia.insignias[i].vertex_pos[j], localptr,
                   sizeof(geom::vec_t));
            localptr += sizeof(geom::vec_t);
        }

        memcpy(&insignia.insignias[i].offset, localptr,
               sizeof(geom::vec_t));
        localptr += sizeof(geom::vec_t);

        for (unsigned int k = 0; k < num_faces; k++) {
            memcpy(&insignia.insignias[i].faces[k], localptr, sizeof(insignia_face_t));
            localptr += sizeof(insignia_face_t);
        }
    }
}

void
handler_t::Parse_Memory_PATH(char *buffer)
{
    char *localptr = buffer;

    unsigned int num_paths;
    memcpy(&num_paths, localptr, sizeof(int));
    localptr += sizeof(int);

    paths.paths.resize(num_paths);

    for (unsigned int i = 0; i < num_paths; i++) {
        paths.paths[i].name = Parse_BPOFstring(localptr);

        paths.paths[i].parent = Parse_BPOFstring(localptr);

        unsigned int num_verts;
        memcpy(&num_verts, localptr, sizeof(int));
        localptr += sizeof(int);

        paths.paths[i].verts.resize(num_verts);

        for (unsigned int j = 0; j < num_verts; j++) {
            memcpy(&paths.paths[i].verts[j].pos, localptr,
                   sizeof(geom::vec_t));
            localptr += sizeof(geom::vec_t);

            memcpy(&paths.paths[i].verts[j].radius, localptr, sizeof(float));
            localptr += sizeof(float);

            unsigned int num_turrets;
            memcpy(&num_turrets, localptr, sizeof(int));
            localptr += sizeof(int);

            paths.paths[i].verts[j].sobj_number.resize(num_turrets);

            for (unsigned int k = 0; k < num_turrets; k++) {
                memcpy(&paths.paths[i].verts[j].sobj_number[k], localptr,
                       sizeof(int));
                localptr += sizeof(int);
            }
        }
    }
}

void
handler_t::Parse_Memory_SLDC(char *buffer)
{
    char *localptr = buffer;

    int size;
    memcpy(&size, localptr, sizeof(unsigned int));
    localptr += sizeof(unsigned int);

    shield_collision.tree_data.resize(size);
    memcpy(&shield_collision.tree_data.front(), localptr, size);
}

void
handler_t::Parse_Memory_PINF(char *buffer, int size)
{
    pofinfo.strings.clear();
    if (size > 0)
        pofinfo.strings.assign(buffer, buffer + size);
}

void
handler_t::Parse_Memory_SPCL(char *buffer)
{
    //specials
    char *localptr = buffer;

    unsigned int num_special_points;
    memcpy(&num_special_points, localptr, sizeof(int));
    localptr += sizeof(int);

    specials.special_points.resize(num_special_points);

    for (unsigned int i = 0; i < num_special_points; i++) {
        specials.special_points[i].name = Parse_BPOFstring(localptr);

        specials.special_points[i].properties = Parse_BPOFstring(localptr);

        memcpy(&specials.special_points[i].point, localptr,
               sizeof(geom::vec_t));
        localptr += sizeof(geom::vec_t);

        memcpy(&specials.special_points[i].radius, localptr, sizeof(float));
        localptr += sizeof(float);
    }
}

void
handler_t::Parse_Memory_HDR2(char *buffer)
{
    unsigned int i, first = sizeof(float) + (2 * sizeof(int)) +
                            (2 * sizeof(geom::vec_t));
    char *localptr = buffer;
    //header
    //i get to cheat on the first 6 vars because they are all non-dyamic and i can pull chiggy stuff :)
    memcpy(&header, localptr, first);
    localptr += first;

    unsigned int num_detaillevels;
    memcpy(&num_detaillevels, localptr, sizeof(int));
    localptr += sizeof(int);

    header.sobj_detaillevels.resize(num_detaillevels);

    for (i = 0; i < num_detaillevels; i++) {
        memcpy(&header.sobj_detaillevels[i], localptr, sizeof(int));
        localptr += sizeof(int);
    }

    unsigned int num_debris;
    memcpy(&num_debris, localptr, sizeof(int));
    localptr += sizeof(int);

    header.sobj_debris.resize(num_debris);

    for (i = 0; i < num_debris; i++) {
        memcpy(&header.sobj_debris[i], localptr, sizeof(int));
        localptr += sizeof(int);
    }

    memcpy(&header.mass, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&header.mass_center, localptr, sizeof(geom::vec_t));
    localptr += sizeof(geom::vec_t);

    memcpy(header.moment_inertia, localptr, sizeof(float) * 9);
    localptr += (sizeof(float) * 9);

    int num_cross_sections;
    memcpy(&num_cross_sections, localptr, sizeof(int));
    localptr += sizeof(int);

    // dunno how this happened.. but i've seen it on atleast one model (created by PCS1 :( ) -- kaz
    if (num_cross_sections == -1)
        num_cross_sections = 0;

    header.cross_sections.resize(num_cross_sections);

    for (i = 0; i < (unsigned int)num_cross_sections; i++) {
        memcpy(&header.cross_sections[i], localptr, sizeof(cross_section_t));
        localptr += sizeof(cross_section_t);
    }

    unsigned int num_lights;
    memcpy(&num_lights, localptr, sizeof(int));
    localptr += sizeof(int);

    header.lights.resize(num_lights);

    for (i = 0; i < num_lights; i++) {
        memcpy(&header.lights[i], localptr, sizeof(muzzle_light_t));
        localptr += sizeof(muzzle_light_t);
    }
}

void
handler_t::Parse_Memory_TXTR(char *buffer)
{
    //textures
    char *localptr = buffer;

    unsigned int num_textures;
    memcpy(&num_textures, localptr, sizeof(int));
    localptr += sizeof(int);

    textures.tex_filename.resize(num_textures);

    for (unsigned int i = 0; i < num_textures; i++) {
        textures.tex_filename[i] = Parse_BPOFstring(localptr);
    }
}

//Error Codes
// -1: PSPO signature failed
// -2: Version < 2116
// -3: Contains Unknown Chunk - malformed data?
int
handler_t::LoadPOF(std::ifstream &infile)
{
    char main_buffer[5], secondary_buffer[5];
    std::vector< char > dynamic_buffer;
    int len;
    std::string sig("PSPO");

    memset(main_buffer, 0, 5);
    memset(secondary_buffer, 0, 5);

    infile.read(main_buffer, 4);

    if (std::string(main_buffer) != sig) {
        return -1;
    }

    infile.read(main_buffer, 4);
    memcpy(&version, main_buffer, 4);

    if (version < 2116) {
        return -2;
    }

    while (1) // enter the read loop;
    {
        memset(main_buffer, 0, 5);
        memset(secondary_buffer, 0, 5);

        if (!infile.read(main_buffer, 4))
            break; // EOF

        // get chunk length
        infile.read(secondary_buffer, 4);
        memcpy(&len, secondary_buffer, 4);

        dynamic_buffer.resize(len);
        infile.read(dynamic_buffer.data(), len);

        if (!strncasecmp(main_buffer, "TXTR", 4))
            Parse_Memory_TXTR(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "HDR2", 4))
            Parse_Memory_HDR2(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "OBJ2", 4))
            Parse_Memory_OBJ2(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "SPCL", 4))
            Parse_Memory_SPCL(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "GPNT", 4))
            Parse_Memory_GPNT(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "MPNT", 4))
            Parse_Memory_MPNT(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "TGUN", 4))
            Parse_Memory_TGUN(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "TMIS", 4))
            Parse_Memory_TMIS(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "DOCK", 4))
            Parse_Memory_DOCK(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "FUEL", 4))
            Parse_Memory_FUEL(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "SHLD", 4))
            Parse_Memory_SHLD(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "EYE ", 4))
            Parse_Memory_EYE(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "ACEN", 4))
            Parse_Memory_ACEN(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "INSG", 4))
            Parse_Memory_INSG(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "PATH", 4))
            Parse_Memory_PATH(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "GLOW", 4))
            Parse_Memory_GLOW(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "SLDC", 4))
            Parse_Memory_SLDC(dynamic_buffer.data());

        else if (!strncasecmp(main_buffer, "PINF ", 4))
            Parse_Memory_PINF(dynamic_buffer.data(), len);

        // if it's not recognized it's simply skipped
    }

    // NOTE: PCS2 overwrote `version` with 2117 here -- it was an editor, and
    // whatever it loaded it would save back as the newest format. The writers
    // are gone; keeping that assignment only destroyed what the file declared,
    // which the parse loop above has already finished using.

    return 0;
} // must be binary mode


void
handler_t::ClearAllData()
{
    version = 2117;
    objects.clear();

    textures.tex_filename.clear();
    header = header_chunk_t();
    specials.special_points.clear();
    gunpoints.slots.clear();
    missilepoints.slots.clear();
    turretguns.banks.clear();
    turretmissiles.banks.clear();
    docking.points.clear();
    thrusters.thrusters.clear();
    shields.vertecies.clear();
    shields.shield_faces.clear();
    eyes.eye_positions.clear();
    autocentering.point = geom::vec_t{};
    insignia.insignias.clear();
    paths.paths.clear();
    pofinfo.strings.clear();
    hull_lights.lights.clear();
    shield_collision = shield_collision_chunk_t();
}

// These are the actual workhorse readers aliased by the GPNT_ and MPNT_ functions
// Mode 0 = Gun, 1 = missile

firepoint_chunk_t *
handler_t::PNT_Alias(int mode) //hehe
{
    // Here is the code to alias the funtion
    // simple to the point of being evil isn't it :)
    if (mode == 1)
        return &missilepoints;
    return &gunpoints;
}


unsigned int
handler_t::PNT_SlotCount(int mode)
{
    return PNT_Alias(mode)->slots.size();
}


unsigned int
handler_t::PNT_PointCount(int mode, int slot)
{
    if ((unsigned)slot > PNT_Alias(mode)->slots.size())
        return -1; //-1 means array out of bounds

    return PNT_Alias(mode)->slots[slot].guns.size();
}


bool
handler_t::PNT_GetPoint(int mode, int slot, int point_num, geom::vec_t &point,
                  geom::vec_t &norm)
{
    if ((unsigned)slot > PNT_Alias(mode)->slots.size())
        return false;

    if ((unsigned)point_num > PNT_Alias(mode)->slots[slot].guns.size())
        return false;

    point = PNT_Alias(mode)->slots[slot].guns[point_num].point;
    norm = PNT_Alias(mode)->slots[slot].guns[point_num].norm;

    return true;
}

// These are the actual workhorse readers aliased by the TGUN_ and TMIS_ functions
// Mode 0 = Gun, 1 = missile

turret_chunk_t *
handler_t::T_Alias(int mode) //hehe
{
    // Here is the code to alias the funtion
    // simple to the point of being evil isn't it :)
    if (mode == 1)
        return &turretmissiles;
    return &turretguns;
}


unsigned int
handler_t::T_Count_Banks(int mode)
{
    return T_Alias(mode)->banks.size();
}


unsigned int
handler_t::T_Count_Points(int mode, int bank)
{
    if ((unsigned)bank > T_Count_Banks(mode))
        return -1;
    return T_Alias(mode)->banks[bank].position.size();
}


bool
handler_t::T_Get_Bank(int mode, int bank, int &sobj_parent, int &sobj_par_phys,
                geom::vec_t &normal)
{
    if ((unsigned)bank > T_Count_Banks(mode))
        return false;

    sobj_parent = T_Alias(mode)->banks[bank].sobj_parent;
    sobj_par_phys = T_Alias(mode)->banks[bank].sobj_par_phys;
    normal = T_Alias(mode)->banks[bank].turret_normal;

    return true;
}


bool
handler_t::T_Get_FirePoint(int mode, int bank, int point, geom::vec_t &pos)
{
    if ((unsigned)bank > T_Count_Banks(mode))
        return false;

    if ((unsigned)point > T_Count_Points(mode, bank))
        return false;

    pos = T_Alias(mode)->banks[bank].position[point];

    return true;
}

// Texture Functions
std::string
handler_t::TXTR_GetTextures(int texture)
{
    if (texture < 0 || (unsigned)texture > textures.tex_filename.size())
        return std::string("Error: Invalid Index");

    return textures.tex_filename[texture];
}

// Header Functions

void
handler_t::HDR2_Get_Details(int &num, std::vector< int > &SOBJ_nums)
{
    num = header.sobj_detaillevels.size();
    SOBJ_nums = header.sobj_detaillevels;
}


void
handler_t::HDR2_Get_Debris(int &num, std::vector< int > &SOBJ_nums)
{
    num = header.sobj_debris.size();
    SOBJ_nums = header.sobj_debris;
}


bool
handler_t::HDR2_Get_Light(int light, geom::vec_t &point, int &type)
{
    if ((unsigned)light >= header.lights.size())
        return false;

    point = header.lights[light].location;
    type = header.lights[light].type;

    return true;
}

void
handler_t::HDR2_Get_MomentInertia(float inertia[3][3])
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            inertia[i][j] = header.moment_inertia[i][j];
}


void
handler_t::HDR2_Get_CrossSections(int &num, std::vector< cross_section_t > &sections)
{
    num = header.cross_sections.size();
    sections = header.cross_sections;
}

// Object [OBJ2] Stuff
unsigned int
handler_t::OBJ2_Count()
{
    return objects.size();
}


bool
handler_t::OBJ2_Get_Radius(int SOBJNum, float &rad)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    rad = objects[SOBJNum].radius;

    return true;
}


bool
handler_t::OBJ2_Get_Parent(int SOBJNum, int &parent)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    parent = objects[SOBJNum].submodel_parent;

    return true;
}


bool
handler_t::OBJ2_Get_Offset(int SOBJNum, geom::vec_t &offset)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    offset = objects[SOBJNum].offset;

    return true;
}


bool
handler_t::OBJ2_Get_GeoCenter(int SOBJNum, geom::vec_t &GeoCent)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    GeoCent = objects[SOBJNum].geometric_center;

    return true;
}


bool
handler_t::OBJ2_Get_BoundingMin(int SOBJNum, geom::vec_t &min)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    min = objects[SOBJNum].bounding_box_min_point;

    return true;
}


bool
handler_t::OBJ2_Get_BoundingMax(int SOBJNum, geom::vec_t &max)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    max = objects[SOBJNum].bounding_box_max_point;

    return true;
}


bool
handler_t::OBJ2_Get_Name(int SOBJNum, std::string &name)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    name = objects[SOBJNum].submodel_name;

    return true;
}


bool
handler_t::OBJ2_Get_Props(int SOBJNum, std::string &properties)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return false;
    properties = objects[SOBJNum].properties;

    return true;
}


bool
handler_t::OBJ2_Get_MoveType(int SOBJNum, int &type)
{
    if ((unsigned)SOBJNum > OBJ2_Count() || SOBJNum < 0)
        return false;
    type = objects[SOBJNum].movement_type;

    return true;
}


bool
handler_t::OBJ2_Get_MoveAxis(int SOBJNum, int &axis)
{
    if ((unsigned)SOBJNum > OBJ2_Count() || SOBJNum < 0)
        return false;
    axis = objects[SOBJNum].movement_axis;

    return true;
}


unsigned int
handler_t::OBJ2_BSP_Datasize(int SOBJNum)
{
    if ((unsigned)SOBJNum > OBJ2_Count())
        return -1;
    return objects[SOBJNum].bsp_data.size();
}


bool
handler_t::OBJ2_Get_BSPDataPtr(int SOBJNum, int &size, char *&bsp_data)
{
    if ((unsigned)SOBJNum > OBJ2_Count() || SOBJNum < 0)
        return false;
    size = OBJ2_BSP_Datasize(SOBJNum);

    if (size == 0) {
        bsp_data = NULL;
        return true;
    }

    bsp_data = &objects[SOBJNum].bsp_data.front();

    return true;
}

bool
handler_t::OBJ2_Get_BSPData(int SOBJNum, std::vector< char > &bsp_data)
{
    if ((unsigned)SOBJNum > OBJ2_Count() || SOBJNum < 0)
        return false;
    int size = OBJ2_BSP_Datasize(SOBJNum);

    if (size == 0) {
        bsp_data.clear();
        return true;
    }
    bsp_data = objects[SOBJNum].bsp_data;

    return true;
}

//'SPCL' specials functions

unsigned int
handler_t::SPCL_Count()
{
    return specials.special_points.size();
}


bool
handler_t::SPCL_Get_Special(int num, std::string &Name, std::string &Properties,
                      geom::vec_t &point, float &radius)
{
    if ((unsigned)num > SPCL_Count())
        return false;

    Name = specials.special_points[num].name;
    Properties = specials.special_points[num].properties;
    point = specials.special_points[num].point;
    radius = specials.special_points[num].radius;
    return true;
}

// DOCK Functions

unsigned int
handler_t::DOCK_Count_Docks()
{
    return docking.points.size();
}

unsigned int
handler_t::DOCK_Count_SplinePaths(int dock)
{
    if (dock < 0 || (unsigned)dock > docking.points.size())
        return -1;
    return docking.points[dock].path_number.size();
}

unsigned int
handler_t::DOCK_Count_Points(int dock)
{
    if (dock < 0 || (unsigned)dock > docking.points.size())
        return -1;
    return docking.points[dock].points.size();
}


bool
handler_t::DOCK_Get_SplinePath(int dock, int spline_path_num, int &path)
{
    if (dock < 0 || spline_path_num < 0 || (unsigned)dock > DOCK_Count_Docks() ||
        (unsigned)spline_path_num > DOCK_Count_SplinePaths(dock))
        return false;

    path = docking.points[dock].path_number[spline_path_num];
    return true;
}

bool
handler_t::DOCK_Get_Point(int dock, int point, geom::vec_t &pnt,
                    geom::vec_t &norm)
{
    if (dock < 0 || point < 0 || (unsigned)dock > DOCK_Count_Docks() ||
        (unsigned)point > DOCK_Count_Points(dock))
        return false;

    norm = docking.points[dock].points[point].norm;
    pnt = docking.points[dock].points[point].point;
    return true;
}

bool
handler_t::DOCK_Get_DockProps(int dock, std::string &properties)
{
    {
        if (dock < 0 || (unsigned)dock > DOCK_Count_Docks())
            return false;

        properties = docking.points[dock].properties;

        return true;
    }
}

// FUEL Functions

unsigned int
handler_t::FUEL_Count_Thrusters()
{
    return thrusters.thrusters.size();
}

unsigned int
handler_t::FUEL_Count_Glows(int thruster)
{
    if ((unsigned)thruster > FUEL_Count_Thrusters())
        return -1;
    return thrusters.thrusters[thruster].points.size();
}


bool
handler_t::FUEL_Get_GlowPoint(int thruster, int gp, float &radius,
                        geom::vec_t &pos, geom::vec_t &norm)
{
    if ((unsigned)thruster > FUEL_Count_Thrusters() ||
        (unsigned)gp > FUEL_Count_Glows(thruster))
        return false;

    radius = thrusters.thrusters[thruster].points[gp].radius;
    pos = thrusters.thrusters[thruster].points[gp].pos;
    norm = thrusters.thrusters[thruster].points[gp].norm;

    return true;
}

bool
handler_t::FUEL_Get_ThrusterProps(int thruster, std::string &properties)
{
    if ((unsigned)thruster > FUEL_Count_Thrusters())
        return false;
    properties = thrusters.thrusters[thruster].properties;

    return true;
}

// SHLD Functions

unsigned int
handler_t::SHLD_Count_Vertices()
{
    return shields.vertecies.size();
}

unsigned int
handler_t::SHLD_Count_Faces()
{
    return shields.shield_faces.size();
}


bool
handler_t::SHLD_Get_Face(int face, geom::vec_t &normal, int fcs[3],
                   int nbs[3])
{
    if ((unsigned)face > SHLD_Count_Faces())
        return false;
    normal = shields.shield_faces[face].face_normal;

    for (int i = 0; i < 3; i++) {
        fcs[i] = shields.shield_faces[face].face_vertices[i];
        nbs[i] = shields.shield_faces[face].neighbors[i];
    }

    return true;
}

bool
handler_t::SHLD_Get_Vertex(int vertex, geom::vec_t &vert)
{
    if ((unsigned)vertex > SHLD_Count_Vertices())
        return false;
    vert = shields.vertecies[vertex];

    return true;
}

// EYE Functions

unsigned int
handler_t::EYE_Count_Eyes()
{
    return eyes.eye_positions.size();
}

bool
handler_t::EYE_Get_Eye(int eye, int &sobj_num, geom::vec_t &offset,
                 geom::vec_t &normal)
{
    if ((unsigned)eye > eyes.eye_positions.size())
        return false;

    sobj_num = eyes.eye_positions[eye].sobj_number;
    offset = eyes.eye_positions[eye].sobj_offset;
    normal = eyes.eye_positions[eye].normal;

    return true;
}

// ACEN Functions

geom::vec_t
handler_t::ACEN_Get_acen()
{
    return autocentering.point;
}

// INSG Functions

unsigned int
handler_t::INSG_Count_Insignia()
{
    return insignia.insignias.size();
}

unsigned int
handler_t::INSG_Count_Vertecies(int insig)
{
    if ((unsigned)insig > INSG_Count_Insignia())
        return -1;
    return insignia.insignias[insig].vertex_pos.size();
}

unsigned int
handler_t::INSG_Count_Faces(int insig)
{
    if ((unsigned)insig > INSG_Count_Insignia())
        return -1;
    return insignia.insignias[insig].faces.size();
}


bool
handler_t::INSG_Get_Insignia(int insig, int &lod, geom::vec_t &offset)
{
    if ((unsigned)insig > INSG_Count_Insignia())
        return false;
    lod = insignia.insignias[insig].detail_level;
    offset = insignia.insignias[insig].offset;

    return true;
}

bool
handler_t::INSG_Get_Insig_Vertex(int insig, int vert, geom::vec_t &vertex)
{
    if ((unsigned)insig > INSG_Count_Insignia() ||
        (unsigned)vert > INSG_Count_Vertecies(insig))
        return false;

    vertex = insignia.insignias[insig].vertex_pos[vert];
    return true;
}

bool
handler_t::INSG_Get_Insig_Face(int insig, int face, int vert_indecies[],
                         geom::vec_t &u_tex_coord,
                         geom::vec_t &v_tex_coord)
{
    if ((unsigned)insig > INSG_Count_Insignia() ||
        (unsigned)face > INSG_Count_Faces(insig))
        return false;
    int i;
    float a[3], b[3];

    for (i = 0; i < 3; i++) {
        vert_indecies[i] =
            insignia.insignias[insig].faces[face].points[i].vertex_index;
        a[i] =
            insignia.insignias[insig].faces[face].points[i].u_texture_coordinate;
        b[i] =
            insignia.insignias[insig].faces[face].points[i].v_texture_coordinate;
    }
    //this [the memcpy's] really stems from me rewriting the code from an error in my binary read/write
    // and i didn't want to change what the user of the class sees for function calls

    memcpy((char *)&u_tex_coord, (char *)a,
           sizeof(geom::vec_t)); // mesa BITCH :)
    memcpy((char *)&v_tex_coord, (char *)b, sizeof(geom::vec_t));

    return true;
}

// PATH Functions

unsigned int
handler_t::PATH_Count_Paths()
{
    return paths.paths.size();
}

unsigned int
handler_t::PATH_Count_Verts(int path)
{
    if ((unsigned)path > PATH_Count_Paths())
        return -1;
    return paths.paths[path].verts.size();
}


bool
handler_t::PATH_Get_Path(int path, std::string &name, std::string &parents)
{
    if ((unsigned)path > PATH_Count_Paths())
        return false;

    name = paths.paths[path].name;
    parents = paths.paths[path].parent;
    return true;
}

bool
handler_t::PATH_Get_Vert(int path, int vert, geom::vec_t &point, float &rad)
{
    if ((unsigned)path > PATH_Count_Paths() ||
        (unsigned)vert > PATH_Count_Verts(path))
        return false;

    point = paths.paths[path].verts[vert].pos;
    rad = paths.paths[path].verts[vert].radius;

    return true;
}

bool
handler_t::PATH_Get_Turrets(int path, int vert, std::vector< int > &turrets)
{
    if ((unsigned)path > PATH_Count_Paths() ||
        (unsigned)vert > PATH_Count_Verts(path))
        return false;

    turrets = paths.paths[path].verts[vert].sobj_number;

    return true;
}

// GLOW Functions

unsigned int
handler_t::GLOW_Count_Glows(int group)
{
    if (group < 0 || (unsigned)group > GLOW_Count_LightGroups())
        return -1;
    return hull_lights.lights[group].lights.size();
}

bool
handler_t::GLOW_Get_GlowPoint(int group, int gp, float &radius,
                        geom::vec_t &pos, geom::vec_t &norm)
{
    if (group < 0 || (unsigned)group >= GLOW_Count_LightGroups())
        return false;
    if (gp < 0 || (unsigned)gp > GLOW_Count_Glows(group))
        return false;
    //hull_lights.lights[group].lights[gp]
    radius = hull_lights.lights[group].lights[gp].radius;
    pos = hull_lights.lights[group].lights[gp].point;
    norm = hull_lights.lights[group].lights[gp].norm;
    return true;
}

bool
handler_t::GLOW_Get_Group(int group, int &disp_time, int &on_time, int &off_time,
                    int &obj_parent, int &LOD, int &type, std::string &properties)
{
    if (group < 0 || (unsigned)group >= GLOW_Count_LightGroups())
        return false;
    //hull_lights.lights[group]
    disp_time = hull_lights.lights[group].disp_time;
    on_time = hull_lights.lights[group].on_time;
    off_time = hull_lights.lights[group].off_time;
    obj_parent = hull_lights.lights[group].obj_parent;
    LOD = hull_lights.lights[group].LOD;
    type = hull_lights.lights[group].type;
    properties = hull_lights.lights[group].properties;
    return true;
}

// PINF Functions

std::vector< std::string >
handler_t::PINF_Get() const
{
    return parse_nul_separated_strings(pofinfo.strings);
}


} // namespace pof
