// -*- mode: c++; -*-
#pragma once

#include "dae/types.hh"
#include "model/pcs_file.hh"
#include "geometry/vec3d.hh"

#include <pugixml.hpp>

#include <map>

namespace pof::dae {

class handler_t
{
private:
    pugi::xml_document root;
    std::string filename;
    float scaling_factor;
    int num_textures;
    std::vector< std::string > textures;
    pof::model::model_t *model;
    std::vector< pof::model::eye_pos_t > eyes;
    AsyncProgress *progress;

    int up_axis;
    geom::vec3_t< float > front{};
    geom::vec3_t< float > up{};
    bool mirror_x;
    bool mirror_y;
    bool mirror_z;
    std::map< std::string, int > texture_map;

    // processes a position vector, updating:
    // - bounding box
    // - radius
    void process_vector3d(geom::vec3_t< float > vec, pof::model::sobj_t *subobj = nullptr);

    int find_or_add_texture(std::string name);
    int find_texture_id(std::string name,
                        const std::map< std::string, std::string > &symbol_to_id);
    void subsystem_handler(pugi::xml_node &helper, bool isSubsystem);
    void shield_handler(pugi::xml_node &helper);
    void eyepoint_handler(pugi::xml_node &helper);
    void
    process_poly_group(pugi::xml_node &element, pof::model::sobj_t *subobj,
                       geom::transform_t rotation,
                       const std::map< std::string, std::string > &symbol_to_id);
    void process_sobj_helpers(pugi::xml_node &element, int current_sobj_id,
                              int parent_sobj_id, geom::transform_t rotation);
    void process_special_helpers(pugi::xml_node &element, pof::model::special_t *special,
                                 geom::transform_t rotation);
    void process_properties(pugi::xml_node element, std::string *properties);
    void process_thrusters(pugi::xml_node &element, std::string name,
                           geom::transform_t rotation,
                           geom::vec3_t< float > offset);
    void process_firepoints(pugi::xml_node &element, int parent, int arm,
                            geom::transform_t rotation);
    void process_glowpoints(pugi::xml_node &element, int parent,
                            geom::transform_t rotation,
                            geom::vec3_t< float > offset);
    void process_glowpoints_properties(pof::model::glow_array_t &glowbank);
    void process_path(pugi::xml_node &element, std::string parent,
                      geom::transform_t rotation, geom::vec3_t< float > offset,
                      pof::model::dock_point_t *dockpoint = nullptr);
    void process_insignia(pugi::xml_node &element);
    void process_dockpoint(pugi::xml_node &element);
    void process_sobj_vec(pugi::xml_node &element, geom::transform_t rotation,
                          std::string *properties);
    void process_sobj_rotate(pugi::xml_node &element, geom::transform_t rotation,
                             pof::model::sobj_t *sobj, bool speed = true);
    pof::model::eye_pos_t
    process_eyepoint(pugi::xml_node &helper,
                     geom::transform_t transform = geom::identity_mat3< float >(),
                     int subobj_idx = -1);
    pof::model::slot_t process_gunbank(pugi::xml_node &helper, int type);
    void process_mass(pugi::xml_node element);
    void process_moment_of_inertia(pugi::xml_node element);
    geom::vec3_t< float > fix_axes(geom::vec3_t< float > broken,
                                   geom::transform_t rotation);
    geom::vec3_t< float >
    get_translation(const pugi::xml_node &element,
                    geom::transform_t rotation = geom::identity_mat3< float >());
    geom::transform_t
    get_rotation(const pugi::xml_node &element,
                 geom::transform_t old = geom::identity_mat3< float >());

public:
    handler_t(std::string filename_in, pof::model::model_t *model_in,
               AsyncProgress *progress_in, bool mirror_x_axis, bool mirror_y_axis,
               bool mirror_z_axis);
    void
    process_subobj(const pugi::xml_node &element, int parent = -1,
                   geom::transform_t rotation = geom::identity_mat3< float >());
    void process_dock_helpers(pugi::xml_node &element, pof::model::dock_point_t *dockpoint);

    virtual ~handler_t() { }

    int populate(void);

    geom::vec3_t< float > min_bounding_box{};
    geom::vec3_t< float > max_bounding_box{};
    float radius;
};

class saver_t
{
private:
    pugi::xml_document doc;
    pugi::xml_node root;
    std::string filename;
    pof::model::model_t *model;
    int num_textures;
    std::vector< pugi::xml_node > subobjs;
    std::vector< pugi::xml_node > specials;
    std::vector< pugi::xml_node > docks;
    std::vector< pugi::xml_node > helpers;
    pugi::xml_node geoms;
    pugi::xml_node scene;
    pugi::xml_node materials;
    std::vector< pof::model::sobj_t * > model_subobjs;
    int export_helpers;
    int props_as_helpers;
    AsyncProgress *progress;

    void add_refs(pugi::xml_node &mesh, std::string name, std::vector< int > refs,
                  std::vector< int > sizes, pugi::xml_node *node = NULL,
                  int texture = -1);
    pugi::xml_node find_subsystem(std::string name, geom::vec3_t< float > &offset,
                                  geom::vec3_t< float > &scale);
    pugi::xml_node find_helper(pugi::xml_node &element);
    pugi::xml_node find_dockpoint(int idx, geom::vec3_t< float > &offset);
    void add_property(pugi::xml_node &props, const char *prop);
    void add_header();
    void add_textures();
    void add_geom();
    void get_subobj(int idx, std::string *name = NULL);
    pugi::xml_node
    get_polygroups(std::vector< std::vector< pof::model::polygon_t * > > polies,
                   std::string name, pugi::xml_node &node);
    void add_turret_fps();
    void add_docks();
    void add_thrusters();
    void add_guns();
    void add_eyes();
    void add_subsystems();
    void add_shield();
    void add_paths();
    pugi::xml_node add_helper(pugi::xml_node &element, std::string properties);
    void add_sobj_helpers(int idx);
    std::string add_material(int idx, pugi::xml_node &node);
    void add_glows();
    void add_insignia();
    void add_center_of_mass();
    void add_autocentering();
    void add_mass();
    void add_moment_of_inertia();
    static void write_transform(pugi::xml_node &element,
                                const geom::vec3_t< float > &offset,
                                const geom::vec3_t< float > &norm,
                                const geom::vec3_t< float > &base,
                                float scale = 1.0f, float external_scale = 1.0f);
    static void write_transform_binormal(pugi::xml_node &element,
                                         const geom::vec3_t< float > &offset,
                                         const geom::vec3_t< float > &norm,
                                         const geom::vec3_t< float > &binorm,
                                         const geom::vec3_t< float > &base,
                                         float scale = 1.0f,
                                         float external_scale = 1.0f);

public:
    saver_t(std::string name, pof::model::model_t *model_in, int helpers_in,
             int props_as_helpers_in, AsyncProgress *progress_in);
    int save(void);

    ~saver_t() { }
};


} // namespace pof::dae
