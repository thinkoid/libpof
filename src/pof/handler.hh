// -*- mode: c++; -*-

#pragma once

// The POF file handler: the working representation of a Parallax Object File.
// This is the read side only -- it parses a POF into its per-chunk data and
// exposes the accessors the model loader reads back. The editing mutators
// (Add/Set/Edit/Del across every chunk) and the writer were removed with the
// reduction to a viewer library (see git history).

#include <pof/types.hh>

#include <fstream>
#include <string>
#include <vector>

namespace pof {

class handler_t
{
private:
    texture_chunk_t textures;
    header_chunk_t header;

    std::vector< object_chunk_t > objects;

    special_chunk_t specials;
    firepoint_chunk_t gunpoints;
    firepoint_chunk_t missilepoints;
    turret_chunk_t turretguns;
    turret_chunk_t turretmissiles;
    dock_chunk_t docking;
    thruster_chunk_t thrusters;
    shield_chunk_t shields;
    eye_chunk_t eyes;
    autocenter_chunk_t autocentering;
    insignia_chunk_t insignia;
    path_chunk_t paths;
    glow_chunk_t hull_lights; // FS2_OPEN Chunk
    shield_collision_chunk_t shield_collision;
    info_chunk_t pofinfo;

    // these are for loading up chunk data from files
    // 0 = gun, 1 = missile;
    void Parse_Memory_PNT(int mode, char *buffer);

    void Parse_Memory_T(int mode, char *buffer);

    void Parse_Memory_TXTR(char *buffer);
    void Parse_Memory_HDR2(char *buffer);
    void Parse_Memory_OBJ2(char *buffer);
    void Parse_Memory_SPCL(char *buffer);

    void Parse_Memory_GPNT(char *buffer) { Parse_Memory_PNT(0, buffer); }

    void Parse_Memory_MPNT(char *buffer) { Parse_Memory_PNT(1, buffer); }

    void Parse_Memory_TGUN(char *buffer) { Parse_Memory_T(0, buffer); }

    void Parse_Memory_TMIS(char *buffer) { Parse_Memory_T(1, buffer); }

    void Parse_Memory_DOCK(char *buffer);
    void Parse_Memory_FUEL(char *buffer);
    void Parse_Memory_GLOW(char *buffer);
    void Parse_Memory_SHLD(char *buffer);
    void Parse_Memory_EYE(char *buffer);
    void Parse_Memory_ACEN(char *buffer);
    void Parse_Memory_INSG(char *buffer);
    void Parse_Memory_PATH(char *buffer);
    void Parse_Memory_SLDC(char *buffer);
    void Parse_Memory_PINF(char *buffer, int size);

    // Point-bank readers shared by the GPNT_/MPNT_ accessors (mode 0 = gun, 1 = missile)
    unsigned int PNT_SlotCount(int mode);
    unsigned int PNT_PointCount(int mode, int slot);
    bool PNT_GetPoint(int mode, int slot, int point_num,
                      geom::vec3_t< float > &point, geom::vec3_t< float > &norm);

    // Turret-bank readers shared by the TGUN_/TMIS_ accessors (mode 0 = gun, 1 = missile)
    unsigned int T_Count_Banks(int mode);
    unsigned int T_Count_Points(int mode, int bank);
    bool T_Get_Bank(int mode, int bank, int &sobj_parent, int &sobj_par_phys,
                    geom::vec3_t< float > &normal);
    bool T_Get_FirePoint(int mode, int bank, int point,
                         geom::vec3_t< float > &pos);

    void ClearAllData();

    firepoint_chunk_t *PNT_Alias(int mode); //hehe
    turret_chunk_t *T_Alias(int mode); //hehe

public:
    int version; //2116 or 2117 pof version only

    void Reset() // reset the class to it's initial state [changing files]
    {
        version = 2117;
        ClearAllData();
    }

    // File IO Functions
    int LoadPOF(std::ifstream &infile); // must be binary mode

    // Constructor(s) and Destructor
    handler_t(std::ifstream &infile) // binary mode
    {
        version = 2117;
        ClearAllData();
        LoadPOF(infile);
    }

    handler_t()
    {
        ClearAllData();
        version = 2117;
    }

    virtual ~handler_t() // i almost forgot to do this;
    { }

    // Texture Functions
    std::string TXTR_GetTextures(int texture);

    unsigned int TXTR_Count_Textures() { return textures.tex_filename.size(); }

    // Header Functions
    float HDR2_Get_MaxRadius() { return header.max_radius; }

    geom::vec3_t< float > HDR2_Get_MinBound() { return header.min_bounding; }

    geom::vec3_t< float > HDR2_Get_MaxBound() { return header.max_bounding; }

    void HDR2_Get_Details(int &num, std::vector< int > &SOBJ_nums);
    void HDR2_Get_Debris(int &num, std::vector< int > &SOBJ_nums);

    float HDR2_Get_Mass() { return header.mass; }

    geom::vec3_t< float > HDR2_Get_MassCenter() { return header.mass_center; }

    void HDR2_Get_MomentInertia(float inertia[3][3]);
    void HDR2_Get_CrossSections(int &num, std::vector< cross_section_t > &sections);

    // Object [OBJ2] Stuff
    unsigned int OBJ2_BSP_Datasize(int SOBJNum);
    unsigned int OBJ2_Count();

    bool OBJ2_Get_Radius(int SOBJNum, float &rad);
    bool OBJ2_Get_Parent(int SOBJNum, int &parent);
    bool OBJ2_Get_Offset(int SOBJNum, geom::vec3_t< float > &offset);
    bool OBJ2_Get_GeoCenter(int SOBJNum, geom::vec3_t< float > &GeoCent);
    bool OBJ2_Get_BoundingMin(int SOBJNum, geom::vec3_t< float > &min);
    bool OBJ2_Get_BoundingMax(int SOBJNum, geom::vec3_t< float > &max);
    bool OBJ2_Get_Name(int SOBJNum, std::string &name);
    bool OBJ2_Get_Props(int SOBJNum, std::string &properties);
    bool OBJ2_Get_MoveType(int SOBJNum, int &type);
    bool OBJ2_Get_MoveAxis(int SOBJNum, int &axis);
    bool OBJ2_Get_BSPData(int SOBJNum, std::vector< char > &bsp_data);
    bool OBJ2_Get_BSPDataPtr(int SOBJNum, int &size, char *&bsp_data);

    //'SPCL' specials functions
    unsigned int SPCL_Count();
    bool SPCL_Get_Special(int num, std::string &Name, std::string &Properties,
                          geom::vec3_t< float > &point, float &radius);

    //GPNT and MPNT
    //These functions are just moded aliases for the underlying PNT_ readers
    //(mode 0 = gun, 1 = missile).
    unsigned int GPNT_SlotCount() { return PNT_SlotCount(0); }

    unsigned int GPNT_PointCount(int slot) { return PNT_PointCount(0, slot); }

    bool GPNT_GetPoint(int slot, int point_num, geom::vec3_t< float > &point,
                       geom::vec3_t< float > &norm)
    {
        return PNT_GetPoint(0, slot, point_num, point, norm);
    }

    unsigned int MPNT_SlotCount() { return PNT_SlotCount(1); }

    unsigned int MPNT_PointCount(int slot) { return PNT_PointCount(1, slot); }

    bool MPNT_GetPoint(int slot, int point_num, geom::vec3_t< float > &point,
                       geom::vec3_t< float > &norm)
    {
        return PNT_GetPoint(1, slot, point_num, point, norm);
    }

    //TGUN and TMIS
    //These functions are just moded aliases for the underlying T_ readers
    //(mode 0 = gun, 1 = missile).
    unsigned int TGUN_Count_Banks() { return T_Count_Banks(0); }

    unsigned int TGUN_Count_Points(int bank) { return T_Count_Points(0, bank); }

    bool TGUN_Get_Bank(int bank, int &sobj_parent, int &sobj_par_phys,
                       geom::vec3_t< float > &normal)
    {
        return T_Get_Bank(0, bank, sobj_parent, sobj_par_phys, normal);
    }

    bool TGUN_Get_FirePoint(int bank, int point, geom::vec3_t< float > &pos)
    {
        return T_Get_FirePoint(0, bank, point, pos);
    }

    unsigned int TMIS_Count_Banks() { return T_Count_Banks(1); }

    unsigned int TMIS_Count_Points(int bank) { return T_Count_Points(1, bank); }

    bool TMIS_Get_Bank(int bank, int &sobj_parent, int &sobj_par_phys,
                       geom::vec3_t< float > &normal)
    {
        return T_Get_Bank(1, bank, sobj_parent, sobj_par_phys, normal);
    }

    bool TMIS_Get_FirePoint(int bank, int point, geom::vec3_t< float > &pos)
    {
        return T_Get_FirePoint(1, bank, point, pos);
    }

    // DOCK Functions
    unsigned int DOCK_Count_Docks();
    unsigned int DOCK_Count_SplinePaths(int dock);
    unsigned int DOCK_Count_Points(int dock);

    bool DOCK_Get_SplinePath(int dock, int spline_path_num, int &path);
    bool DOCK_Get_Point(int dock, int point, geom::vec3_t< float > &pnt,
                        geom::vec3_t< float > &norm);
    bool DOCK_Get_DockProps(int dock, std::string &properties);

    // FUEL Functions
    unsigned int FUEL_Count_Thrusters();
    unsigned int FUEL_Count_Glows(int thruster);

    bool FUEL_Get_GlowPoint(int thruster, int gp, float &radius,
                            geom::vec3_t< float > &pos,
                            geom::vec3_t< float > &norm);
    bool FUEL_Get_ThrusterProps(int thruster, std::string &properties);

    // GLOW Functions
    unsigned int GLOW_Count_LightGroups() { return hull_lights.lights.size(); }

    unsigned int GLOW_Count_Glows(int group);

    bool GLOW_Get_GlowPoint(int group, int gp, float &radius,
                            geom::vec3_t< float > &pos,
                            geom::vec3_t< float > &norm);
    bool GLOW_Get_Group(int group, int &disp_time, int &on_time, int &off_time,
                        int &obj_parent, int &LOD, int &type,
                        std::string &properties);

    // SHLD Functions
    unsigned int SHLD_Count_Vertices();
    unsigned int SHLD_Count_Faces();

    bool SHLD_Get_Face(int face, geom::vec3_t< float > &normal, int fcs[3],
                       int nbs[3]);
    bool SHLD_Get_Vertex(int vertex, geom::vec3_t< float > &vert);

    // EYE Functions
    unsigned int EYE_Count_Eyes();
    bool EYE_Get_Eye(int eye, int &sobj_num, geom::vec3_t< float > &offset,
                     geom::vec3_t< float > &normal);

    // ACEN Functions
    geom::vec3_t< float > ACEN_Get_acen();

    // INSG Functions
    unsigned int INSG_Count_Insignia();
    unsigned int INSG_Count_Vertecies(int insig);
    unsigned int INSG_Count_Faces(int insig);

    bool INSG_Get_Insignia(int insig, int &lod, geom::vec3_t< float > &offset);
    bool INSG_Get_Insig_Vertex(int insig, int vert,
                               geom::vec3_t< float > &vertex);
    bool INSG_Get_Insig_Face(int insig, int face, int vert_indecies[3],
                             geom::vec3_t< float > &u_tex_coord,
                             geom::vec3_t< float > &v_tex_coord);

    // PATH Functions
    unsigned int PATH_Count_Paths();
    unsigned int PATH_Count_Verts(int path);

    bool PATH_Get_Path(int path, std::string &name, std::string &parents);
    bool PATH_Get_Vert(int path, int vert, geom::vec3_t< float > &point,
                       float &rad);

    // PINF Functions
    std::vector< std::string > PINF_Get() const;
};

} // namespace pof
