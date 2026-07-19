// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format
//  This is our internal project format
//
//	It's generic, geometry manipulation is easy, etc
//  this also makes it so we have a single "Open" and "Save" menu,
//  extension determining output format and then the appropriate data
//  being generated and written
//
//  We're only doing one level of indirection (array management)
//  from the internal data, to the class, the GUI has raw access otherwise

#pragma once

#include <wx/msgdlg.h>
#include <wx/longlong.h>

#include "geometry/vec3d.hh"
#include "pof/handler.hh"

#include "model/pcs_file_types.hh"
#include <string>
#include <vector>
#include "ui/tex_ctrl.hh"
#include <cmath>
#include "app/async_progress.hh"

//ogl error probe
#define ERROR_CHECK                                                              \
    {                                                                            \
        GLenum err = glGetError();                                               \
        if (err != GL_NO_ERROR) {                                                \
            wxString fileline(                                                   \
                wxString::Format(_("%s (%d)"), _(__FILE__), __LINE__));          \
            wxMessageBox(wxString(_("Warning OGL reported \"")) +                \
                             wxString(reinterpret_cast< const char * >(          \
                                          gluErrorString(err)),                  \
                                      wxConvUTF8) +                              \
                             _("\" at ") + fileline +                            \
                             _("\n please report this issue"),                   \
                         _("OpenGL Error"));                                     \
        }                                                                        \
    }

// forward dec
class TextureControl;
class model_editor_ctrl_base;
struct omnipoints;

#define PMF_VERSION 103
#define PMF_MIN_VERSION 100
#define PMF_MAX_VERSION PMF_VERSION

enum CHUNK {
    ROOT,
    HDR2,
    HDR2_SUB_DTL,
    HDR2_SUB_DEBRIS,
    ACEN,
    TXTR,
    SOBJ,
    PINF,
    EYE,
    SPCL,
    WEAP,
    GPNT,
    MPNT,
    WEAP_SUB,
    TGUN,
    TGUN_SUB,
    DOCK,
    FUEL,
    FUEL_SUB,
    SHLD,
    INSG,
    INSG_SUB,
    PATH,
    PATH_SUB,
    GLOW,
    GLOW_SUB
};

namespace pof::model {

class model_t
{
private:
    // Data saved to disk
    // ---- -------------------- ----
    // ----  Model Editing Data  ----
    // ---- -------------------- ----

    header_data header;

    geom::vec3_t< float > autocentering{}; //ACEN

    // ---- -------------------- ----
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
    // ---- -------------------- ----
    // ----       BSP Cache      ----
    // ---- -------------------- ----
    // #Caveat: BSP Cache/can_cache saved to PMF files starting with PMF version 102
    std::vector< bsp_cache_t > bsp_cache;
    bool can_bsp_cache;

    bool has_fullsmoothing_data;

    // Data NOT saved to disk

    // ---- -------------------- ----
    // ----    Rendering Data    ----
    // ---- -------------------- ----
    int active_submodel;
    int active_texture;
    bool Wireframe;
    bool Textureless;
    bool highlight_active_model;
    bool vbos_enabled;

    // priv funcs
    void RenderGeometryRecursive(int sobj, TextureControl &tc, bool use_vbos);
    void RenderGeometry_vertex_buffers(int sobj, TextureControl &tc);
    int FindTexture(std::string name);

    bool PMFObj_to_POFObj2(int src_num, pof::object_chunk_t &dst, bool &bsp_compiled,
                           float &model_radius);

    inline void POFTranslateBoundingBoxes(geom::vec3_t< float > &min,
                                          geom::vec3_t< float > &max)
    {
        float temp = -min[0];
        min[0] = -max[0];
        max[0] = temp;
    }

    geom::mat3_t< float > moi_recalculate(float X, float Z, float xw, float zw);
    geom::mat3_t< float > moi_recalculate(float X, float Z, float xw, float zw,
                                          float Y, float dy);
    bool moi_colide(std::vector< geom::vec3_t< float > > &cpoints, float x,
                    float z);

public:
    geom::mat3_t< float > moi_recalculate(int Xres, int Yres);
    geom::vec3_t< float > OffsetFromParent(int ObjNum);
    void Transform(const geom::transform_t &transform,
                   const geom::vec3_t< float > &translation);

    model_t()
        : header()
        , can_bsp_cache(false)
        , has_fullsmoothing_data(false)
        , active_submodel(0)
        , Wireframe(false)
        , Textureless(false)
        , vbos_enabled(false)
        , draw_bsp(false)
    { }
    ~model_t()
    {
        for (unsigned int i = 0; i < subobjects.size(); i++) {
            subobjects[i].destroy_vertex_buffer();
        }
    }

    // Renderer commands
    void Rcall_Wireframe(bool tf) { Wireframe = tf; }
    void Rcall_Textureless(bool tf) { Textureless = tf; }

    bool draw_bsp;
    //

    //statistic trackers
    static wxLongLong BSP_TREE_TIME;
    static unsigned int BSP_MAX_DEPTH;
    static unsigned int BSP_CUR_DEPTH;
    static unsigned int BSP_NODE_POLYS;
    static bool BSP_COMPILE_ERROR;

    void Reset();
    void PurgeBSPcache()
    {
        bsp_cache.clear();
        can_bsp_cache = false;
    }
    // Loaders
    int LoadFromPMF(std::string filename,
                    AsyncProgress *progress); //PMF = PCS Model File
    int LoadFromPOF(std::string filename, AsyncProgress *progress);

    int LoadFromCOB(std::string filename, AsyncProgress *progress, float scaler,
                    bool useFilter);
    int LoadFromDAE(std::string filename, AsyncProgress *progress, bool mirror_x,
                    bool mirror_y, bool mirror_z);

    //geometery manipulation

    //splits the poly at position I into two seperate polyogns, along the ith and jth vert
    static bool split_poly(std::vector< polygon_t > &polys, int I, int i,
                           int j);

    //poly fixing

    //fixes a convex polygon within a list
    //also fixes polygons whith more than 20 points
    static void filter_polygon(std::vector< polygon_t > &polys, int i);

    //calls the above on all polys in a list
    static void filter_geometry(std::vector< polygon_t > &polys);

    // brute-force recovers the smoothing angle numbers for each polygon
    void Calculate_Smoothing_Data(
        int &sobjs_comp); // will IMMEDIATELY TERMINATE if has_fullsmoothing_data == true

    // Savers
    int SaveToPMF(std::string filename,
                  AsyncProgress *progress); // PMF = PCS Model File
    int SaveToPOF(std::string filename, AsyncProgress *progress);

    int SaveToCOB(std::string filename, AsyncProgress *progress, float scaler);

    // These functions don't actually work, and they're not likely to - just kept here for historical purposes
    // the ASE format was found to be unreliable
    //int SaveToASE(std::string filename, AsyncProgress* progress, float scaler);
    //int LoadFromASE(std::string filename, AsyncProgress* progress, float scaler);
    int SaveToDAE(std::string filename, AsyncProgress *progres, int helpers,
                  int props_as_helpers);

    // Rendering
    void Render(TextureControl &tc, bool use_vbos, bool highlight = false);
    void draw_shields();
    void draw_insignia(int lod, const omnipoints &omni, GLuint texture);

    // Accessors
    const header_data &get_header() { return header; }
    void set_header(const header_data &h) { header = h; }
    float GetMaxRadius();
    float GetMass();
    void GetMOI(std::vector< float > &tensor);

    geom::vec3_t< float > GetMinBounding();
    geom::vec3_t< float > GetMaxBounding();
    geom::vec3_t< float > GetCenterOfMass();
    geom::vec3_t< float > GetAutoCenter();

    size_t GetModelInfoCount() { return model_info.size(); }
    int GetLODCount();
    int GetDebrisCount();
    int GetCrossSectCount();
    int GetTexturesCount();
    int GetSOBJCount();
    int GetEyeCount();
    int GetSpecialCount();
    int GetWeaponCount();
    int GetTurretCount();
    int GetDockingCount();
    int GetThrusterCount();
    int GetShldTriCount();
    int GetInsigniaCount();
    int GetPathCount();
    int GetLightCount();

    // Referencers (both Acc/Mod)

    int &LOD(unsigned int idx);
    int &Debris(unsigned int idx);
    crs_sect_t &CrossSect(unsigned int idx);
    std::string &Texture(unsigned int idx);
    sobj_t &SOBJ(unsigned int idx);
    eye_pos_t &Eye(unsigned int idx);
    special_t &Special(unsigned int idx);
    slot_t &Weapon(unsigned int idx);
    turret_t &Turret(unsigned int idx);
    dock_point_t &Dock(unsigned int idx);
    thruster_t &Thruster(unsigned int idx);
    shield_triangle_t &ShldTri(unsigned int idx);
    insig_t &Insignia(unsigned int idx);
    path_t &Path(unsigned int idx);
    glow_array_t &Light(unsigned int idx);
    std::string &ModelInfo(unsigned int idx);

    // Modifiers
    void SetMaxRadius(float rad);
    void SetMass(float mass);
    void SetMOI(float tensor[3][3]); // float[3][3]

    void SetMinBounding(const geom::vec3_t< float > &bnd);
    void SetMaxBounding(const geom::vec3_t< float > &bnd);
    void SetCenterOfMass(const geom::vec3_t< float > &cnt);
    void SetAutoCenter(const geom::vec3_t< float > &cnt);

    void AddModelInfo(std::string info = "");
    void SetModelInfo(unsigned int idx, std::string info);

    void SetNumLODs(int num) { header.detail_levels.resize(num); }
    void AddLOD(
        int sobj = -1); // we can add an emtpy lod, or initialize it upon creation
    void DelLOD(unsigned int idx);

    void SetNumDebris(int num) { header.debris_pieces.resize(num); }
    void AddDebris(
        int sobj = -1); // we can add an emtpy lod, or initialize it upon creation
    void DelDebris(unsigned int idx);

    void SetNumCrossSects(int num) { header.cross_sections.resize(num); }
    void AddCrossSect(
        crs_sect_t *cs =
            NULL); // we can add an emtpy lod, or initialize it upon creation
    void DelCrossSect(unsigned int idx);

    int maybeAddTexture(std::string txt);
    void AddTextures(std::string txt = "");
    void DelTextures(unsigned int idx);

    void AddSOBJ(sobj_t *obj = NULL);
    void DelSOBJ(int idx);
    void SetObjectChanged(unsigned int idx);

    void AddEye(eye_pos_t *eye = NULL);
    void DelEye(unsigned int idx);

    void AddSpecial(special_t *spcl = NULL);
    void DelSpecial(unsigned int idx);

    void AddWeapon(slot_t *weap = NULL);
    void DelWeapon(unsigned int idx);

    void AddTurret(turret_t *trrt = NULL);
    void DelTurret(unsigned int idx);

    void AddDocking(dock_point_t *dock = NULL);
    void DelDocking(unsigned int idx);

    void AddThruster(thruster_t *thrust = NULL);
    void DelThruster(unsigned int idx);

    void AddShldTri(shield_triangle_t *stri = NULL);
    void DelShldTri(unsigned int idx);

    void AddInsignia(insig_t *insig = NULL);
    void DelInsignia(unsigned int idx);

    void AddPath(path_t *path = NULL);
    void DelPath(unsigned int idx);

    void AddLight(glow_array_t *lights = NULL);
    void DelLight(unsigned int idx);

    //interface accessors
    std::vector< std::string > get_textures() { return textures; }
    void set_textures(const std::vector< std::string > &t)
    {
        if (t.size() != textures.size()) {
            textures = t;
            make_vertex_buffers();
        }
        else {
            textures = t;
        }
    }

    std::vector< sobj_t > get_subobjects() { return subobjects; }
    void set_subobjects(const std::vector< sobj_t > &t) { subobjects = t; }

    std::vector< std::string > get_model_info() { return model_info; }
    void set_model_info(const std::vector< std::string > &t) { model_info = t; }

    std::vector< eye_pos_t > get_eyes() { return eyes; }
    void set_eyes(const std::vector< eye_pos_t > &t) { eyes = t; }

    std::vector< special_t > get_special() { return special; }
    void set_special(const std::vector< special_t > &t) { special = t; }

    std::vector< slot_t > get_weapons() { return weapons; }
    void set_weapons(const std::vector< slot_t > &t) { weapons = t; }

    std::vector< turret_t > get_turrets() { return turrets; }
    void set_turrets(const std::vector< turret_t > &t) { turrets = t; }

    std::vector< dock_point_t > get_docking() { return docking; }
    void set_docking(const std::vector< dock_point_t > &t) { docking = t; }

    std::vector< thruster_t > get_thrusters() { return thrusters; }
    void set_thrusters(const std::vector< thruster_t > &t) { thrusters = t; }

    std::vector< shield_triangle_t > get_shield_mesh() { return shield_mesh; }
    void set_shield_mesh(const std::vector< shield_triangle_t > &t)
    {
        shield_mesh = t;
    }

    std::vector< insig_t > get_insignia() { return insignia; }
    void set_insignia(const std::vector< insig_t > &t) { insignia = t; }

    std::vector< path_t > get_ai_paths() { return ai_paths; }
    void set_ai_paths(const std::vector< path_t > &t) { ai_paths = t; }

    std::vector< glow_array_t > get_glow_points() { return light_arrays; }
    void set_glow_points(const std::vector< glow_array_t > &t)
    {
        light_arrays = t;
    }

    void set_active_model(int idx) { active_submodel = idx; }
    int get_active_model() { return active_submodel; };

    void set_active_texture(int idx) { active_texture = idx; }
    int get_active_texture() { return active_texture; };

    int find_LOD_root(int idx)
    {
        if (idx < 0)
            return 0;
        if (subobjects[idx].parent_sobj < 0)
            return idx;
        for (unsigned int i = 0; i < header.detail_levels.size(); i++) {
            if (idx == header.detail_levels[i])
                return idx;
        }
        return find_LOD_root(subobjects[idx].parent_sobj);
    }

    bool is_debris(int idx)
    {
        if (idx < 0)
            return false;
        for (unsigned int i = 0; i < header.debris_pieces.size(); i++) {
            if (idx == header.debris_pieces[i])
                return true;
        }
        return false;
    }

    geom::vec3_t< float > get_model_offset(int i)
    {
        if (i >= (int)subobjects.size())
            return geom::vec3_t< float >{ 0, 0, 0 };
        if (i < 0)
            return autocentering;
        return get_model_offset(subobjects[i].parent_sobj) + subobjects[i].offset;
    }

    //gets the poly count of all children of subobject idx
    size_t get_child_subobj_poly_count(int idx)
    {
        size_t total = 0;
        //we realy need to make a proper tree
        for (unsigned int i = 0; i < subobjects.size(); i++) {
            if (subobjects[i].parent_sobj == idx) {
                total += subobjects[i].polygons.size() +
                         get_child_subobj_poly_count(i);
            }
        }
        return total;
    }

    bool get_bsp_cache_status() { return can_bsp_cache; }

    //gets the average size of the model
    float get_avg_dimintion()
    {
        float d[6];
        d[0] = std::fabs(header.min_bounding[0]);
        d[1] = std::fabs(header.min_bounding[1]);
        d[2] = std::fabs(header.min_bounding[2]);
        d[3] = std::fabs(header.max_bounding[0]);
        d[4] = std::fabs(header.max_bounding[1]);
        d[5] = std::fabs(header.max_bounding[2]);

        float avg = 0;
        for (int i = 0; i < 6; i++) {
            avg += d[i];
        }
        avg /= 6.0f;
        return avg;
    }

    void
    init_vertex_buffers(bool enabled); //sets up all vertex buffers for this model
    void make_vertex_buffers(); //sets up all vertex buffers for this model
    void make_vertex_buffer(int sobj); //sets up vertex buffers for a subobject
};


} // namespace pof::model
