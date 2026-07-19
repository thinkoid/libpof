// -*- mode: c++; -*-
#include "dae/handler.hh"
#include "model/pcs_file.hh"
#include "bsp/handler.hh"
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <limits>
#include <map>
#include <string_view>
#include <unordered_map>
#include "util/ascii_case.hh"

#undef max

using namespace std;

namespace {

bool
text_equals(std::string_view lhs, std::string_view rhs)
{
    return lhs == rhs;
}

} // namespace

namespace std {
template<>
struct hash< std::pair< float, float > >
{
    typedef std::pair< float, float > argument_type;
    typedef std::size_t value_type;

    value_type operator()(argument_type const &v) const
    {
        value_type const h1(std::hash< float >()(v.first));
        value_type const h2(std::hash< float >()(v.second));
        return h1 ^ (h2 << 3);
    }
};
}

namespace pof::dae {

namespace {

std::vector< std::string >
split_string(const std::string &str)
{
    std::vector< std::string > result;
    size_t last = 0;
    for (size_t i = 0; i < str.size(); i++) {
        if (isspace(str[i])) {
            if (i != last) {
                result.push_back(str.substr(last, i - last));
            }
            last = i + 1;
        }
    }
    if (last != str.size()) {
        result.push_back(str.substr(last));
    }
    return result;
}

pugi::xml_node
find_node(pugi::xml_node base, const char *type)
{
    string xpath = ".//";
    xpath += type;
    return base.select_node(xpath.c_str()).node();
}

std::vector< pugi::xml_node >
find_nodes(pugi::xml_node base, const char *type)
{
    string xpath = ".//";
    xpath += type;
    pugi::xpath_node_set xpath_nodes = base.select_nodes(xpath.c_str());
    std::vector< pugi::xml_node > nodes;
    nodes.reserve(xpath_nodes.size());
    for (const pugi::xpath_node *i = xpath_nodes.begin(); i != xpath_nodes.end();
         ++i) {
        nodes.push_back(i->node());
    }
    return nodes;
}

pugi::xml_node
find_by_id(const char *type, const char *id, const pugi::xml_document &doc)
{
    string xpath = "//";
    xpath += type;
    xpath += "[@id='";
    if (id[0] == '#') {
        id++;
    }
    xpath += id;
    xpath += "']";
    return doc.select_node(xpath.c_str()).node();
}

geom::vec3_t< float >
relative_to_absolute(geom::vec3_t< float > vec, const pof::model::sobj_t *subobj,
                     const std::vector< pof::model::sobj_t * > &subobjs)
{
    while (subobj->parent_sobj != -1) {
        vec += subobj->offset;
        subobj = subobjs[subobj->parent_sobj];
    }
    vec += subobj->offset;
    return vec;
}

geom::vec3_t< float >
relative_to_absolute(geom::vec3_t< float > vec, const pof::model::sobj_t *subobj,
                     pof::model::model_t *model)
{
    while (subobj->parent_sobj != -1) {
        vec += subobj->offset;
        subobj = &model->SOBJ(subobj->parent_sobj);
    }
    vec += subobj->offset;
    return vec;
}

pugi::xml_node
find_helper(pugi::xml_node parent)
{
    pugi::xml_node helper_parent;
    for (auto helper : parent.children("node")) {
        if (ascii_istarts_with(get_name(helper), "helper")) {
            return helper;
        }
    }
    return pugi::xml_node();
}
}

handler_t::handler_t(string filename_in, pof::model::model_t *model_in,
                       AsyncProgress *progress_in, bool mirror_x_axis,
                       bool mirror_y_axis, bool mirror_z_axis)
    : filename(filename_in)
    , model(model_in)
{
    root.load_file(filename_in.c_str());

    radius = 0;
    scaling_factor = 1.0f;

    pugi::xml_node temp = find_node(root, "up_axis");
    if (temp) {
        if (text_equals(temp.child_value(), "X_UP")) {
            up_axis = 0;
        }
        else if (text_equals(temp.child_value(), "Y_UP")) {
            up_axis = 1;
            front = { 0, 0, 1 };
            up = { 0, 1, 0 };
        }
        else {
            up_axis = 2;
            front = { 0, 1, 0 };
            up = { 0, 0, 1 };
        }
    }
    mirror_x = mirror_x_axis;
    mirror_y = mirror_y_axis;
    mirror_z = mirror_z_axis;

    this->progress = progress_in;
}

int
handler_t::populate(void)
{
    progress->setTarget(200);
    progress->setMessage("Opening and Reading DAE");
    progress->Notify();
    num_textures = 0;

    pugi::xml_node scene =
        root.child("COLLADA").child("library_visual_scenes").child("visual_scene");
    vector< int > lods;
    vector< pof::model::slot_t > guns, missiles;
    string name;
    map< string, pugi::xml_node > detail, debris;
    model->SetMass(-1);
    for (auto helper : scene.children("node")) {
        name = get_name(helper);
        progress->incrementWithMessage("Processing " + name);
        if (ascii_istarts_with(name, "subsystem")) {
            subsystem_handler(helper, true);
        }
        else if (ascii_istarts_with(name, "special")) {
            subsystem_handler(helper, false);
        }
        else if (ascii_istarts_with(name, "shield")) {
            shield_handler(helper);
        }
        else if (ascii_istarts_with(name, "thrusters")) {
            process_thrusters(helper, {}, {}, {});
        }
        else if (ascii_istarts_with(name, "insigLOD")) {
            process_insignia(helper);
        }
        else if (ascii_istarts_with(name, "debris")) {
            debris[name] = helper;
        }
        else if (ascii_istarts_with(name, "dockpoint")) {
            process_dockpoint(helper);
        }
        else if (ascii_istarts_with(name, "bay")) {
            process_path(helper, "", {}, {});
        }
        else if (ascii_istarts_with(name, "detail")) {
            detail[name] = helper;
        }
        else if (ascii_istarts_with(name, "eyepoint")) {
            unsigned int eye;
            if (name.length() > strlen("eyepoint")) {
                eye = atoi(name.substr(strlen("eyepoint"), 2).c_str()) - 1;
                if (eyes.size() <= eye) {
                    eyes.resize(eye + 1);
                }
            }
            else {
                continue;
            }
            eyes[eye] = process_eyepoint(helper);
        }
        else if (ascii_istarts_with(name, "gunbank")) {
            unsigned int bank;
            if (name.length() > strlen("gunbank")) {
                bank = atoi(name.substr(strlen("gunbank"), 2).c_str()) - 1;
                if (guns.size() <= bank) {
                    guns.resize(bank + 1);
                }
            }
            else {
                continue;
            }
            guns[bank] = process_gunbank(helper, 0);
        }
        else if (ascii_istarts_with(name, "missilebank")) {
            unsigned int bank;
            if (name.length() > strlen("missilebank")) {
                bank = atoi(name.substr(strlen("missilebank"), 2).c_str()) - 1;
                if (missiles.size() <= bank) {
                    missiles.resize(bank + 1);
                }
            }
            else {
                continue;
            }
            missiles[bank] = process_gunbank(helper, 1);
        }
        else if (ascii_istarts_with(name, "mass")) {
            process_mass(helper);
        }
        else if (ascii_istarts_with(name, "moi")) {
            process_moment_of_inertia(helper);
        }
        else if (ascii_istarts_with(name, "com")) {
            model->SetCenterOfMass(get_translation(helper));
        }
        else if (ascii_istarts_with(name, "acen")) {
            model->SetAutoCenter(get_translation(helper));
        }
    }
    for (auto detail_pair : detail) {
        model->AddLOD(model->GetSOBJCount());
        process_subobj(detail_pair.second, -1);
    }
    for (auto debris_pair : debris) {
        model->AddDebris(model->GetSOBJCount());
        process_subobj(debris_pair.second, -1);
    }
    progress->setTarget(203 + missiles.size() + 3);
    progress->SetProgress(203);

    model->set_eyes(eyes);
    int num_guns = guns.size();
    guns.resize(guns.size() + missiles.size());
    for (unsigned int i = 0; i < missiles.size(); i++) {
        progress->incrementWithMessage("Finalising gun " + std::to_string(i));
        guns[i + num_guns] = missiles[i];
    }
    model->set_weapons(guns);
    // Don't put this before subobject handling...
    progress->incrementWithMessage("Setting radius");
    model->SetMaxRadius(radius);
    progress->incrementWithMessage("Setting bounding box");
    model->SetMinBounding(min_bounding_box);
    model->SetMaxBounding(max_bounding_box);

    // Perpetuating a shonky way of calculating mass...
    progress->incrementWithMessage("Setting mass");
    if (model->GetMass() == -1) {
        model->SetMass((model->GetMaxBounding()[0] - model->GetMinBounding()[0]) *
                       (model->GetMaxBounding()[1] - model->GetMinBounding()[1]) *
                       (model->GetMaxBounding()[2] - model->GetMinBounding()[2]));
    }
    return 0;
}

void
handler_t::process_subobj(const pugi::xml_node &element, int parent,
                           geom::transform_t rotation_matrix)
{
    pugi::xml_node geom = element.child("instance_geometry");

    if (!geom) {
        stringstream error;
        error << "instance_geometry not found for subobject "
              << get_name(element);
        wxMessageBox(wxString(error.str().c_str(), wxConvUTF8));
        return;
    }
    progress->incrementWithMessage("Processing " + get_name(element));

    std::vector< pugi::xml_node > instance_materials = find_nodes(
        geom, "instance_material");
    std::map< string, string > symbol_to_id;
    for (auto material : instance_materials) {
        symbol_to_id.insert(make_pair(material.attribute("symbol").as_string(),
                                      material.attribute("target").as_string()));
    }
    pugi::xml_node mesh =
        find_by_id("geometry", geom.attribute("url").value(), root).child("mesh");
    model->AddSOBJ();
    auto subobj = &model->SOBJ(model->GetSOBJCount() - 1);
    subobj->bounding_box_min_point = { 1e30f, 1e30f, 1e30f };
    subobj->bounding_box_max_point = { -1e30f, -1e30f, -1e30f };
    subobj->name = get_name(element).c_str();
    subobj->properties = "";
    subobj->parent_sobj = parent;

    subobj->offset = get_translation(element, rotation_matrix);

    if (subobj->parent_sobj != -1) {
        subobj->geometric_center = relative_to_absolute(
            subobj->offset, &model->SOBJ(subobj->parent_sobj), model);
    }
    else {
        subobj->geometric_center = {};
    }

    rotation_matrix = get_rotation(element, rotation_matrix);

    // Add the polies to the subobj.
    for (auto poly_group : mesh.children("triangles")) {
        process_poly_group(poly_group, subobj, rotation_matrix, symbol_to_id);
    }
    for (auto poly_group : mesh.children("polylist")) {
        process_poly_group(poly_group, subobj, rotation_matrix, symbol_to_id);
    }
    pugi::xml_node trans = find_by_id(
        "node", (string(element.attribute("id").value()) + "-trans").c_str(),
        root);
    if (trans) {
        mesh = trans.child("instance_geometry");
        if (mesh) {
            mesh = find_by_id("geometry", geom.attribute("url").value(), root)
                       .child("mesh");
            if (mesh) {
                mesh = mesh.child("mesh");
                if (mesh) {
                    for (auto poly_group : mesh.children("triangles")) {
                        process_poly_group(poly_group, subobj, rotation_matrix,
                                           symbol_to_id);
                    }
                    for (auto poly_group : mesh.children("polylist")) {
                        process_poly_group(poly_group, subobj, rotation_matrix,
                                           symbol_to_id);
                    }
                }
            }
        }
    }

    int current_sobj_id = model->GetSOBJCount() - 1;

    pugi::xml_node sobj_helpers;
    std::map< std::string, pugi::xml_node > subobj_map;
    for (auto subobj_node : element.children()) {
        if (text_equals(subobj_node.name(), "node")) {
            if (!ascii_istarts_with(get_name(subobj_node), "helper")) {
                if (!strstr(get_name(subobj_node).c_str(), "-trans")) {
                    subobj_map[get_name(subobj_node)] = subobj_node;
                }
            }
            else {
                sobj_helpers = subobj_node;
            }
        }
        else if (text_equals(subobj_node.name(), "extra")) {
            pugi::xml_node props = find_node(subobj_node, "user_properties");
            if (props) {
                subobj->properties = props.child_value();
            }
        }
    }
    for (const auto &subobj_pair : subobj_map) {
        process_subobj(subobj_pair.second, current_sobj_id, rotation_matrix);
    }

    if (sobj_helpers) {
        process_sobj_helpers(sobj_helpers, current_sobj_id, parent,
                             rotation_matrix);
    }
}

void
handler_t::process_dockpoint(pugi::xml_node &dockpoint_helper)
{
    model->AddDocking();
    pof::model::dock_point_t *dockpoint = &model->Dock(model->GetDockingCount() - 1);
    pof::model::hardpoint_t temp;
    for (auto helper : dockpoint_helper.children("node")) {
        if (!ascii_istarts_with(get_name(helper), "helper")) {
            temp.norm = fix_axes(up, get_rotation(helper));
            temp.point = get_translation(helper);
            dockpoint->dockpoints.push_back(temp);
        }
    }
    process_dock_helpers(dockpoint_helper, dockpoint);
}

void
handler_t::process_poly_group(pugi::xml_node &element, pof::model::sobj_t *subobj,
                               geom::transform_t rotation,
                               const std::map< string, string > &symbol_to_id)
{
    int poly_offset = subobj->polygons.size();
    bool triangles = false;

    pugi::xml_node vcount = element.child("vcount");
    if (!vcount) {
        triangles = true;
    }

    string texture = element.attribute("material").value();
    int texture_id = find_texture_id(texture, symbol_to_id);
    int num_polies = element.attribute("count").as_int();

    subobj->polygons.resize(num_polies + poly_offset);
    vector< int > counts;
    if (!triangles) {
        parse_int_array(vcount.child_value(), &counts, num_polies);
    }

    inputs_t inputs(element);
    int position = 0;
    // add each polygon
    for (int j = poly_offset; j < num_polies + poly_offset; j++) {
        auto &polygon = subobj->polygons[j];
        polygon.verts.resize(triangles ? 3 : counts[j - poly_offset]);

        for (int k = polygon.verts.size() - 1; k >= 0; k--) {
            auto &vertex = polygon.verts[k];
            vertex.point = fix_axes(inputs.position(position), rotation);

            process_vector3d(vertex.point, subobj);
            polygon.centeroid += vertex.point;
            vertex.norm = fix_axes(inputs.normal(position), rotation);
            std::pair< float, float > uv = inputs.uv(position);
            vertex.u = uv.first;
            // upside down textures...
            vertex.v = 1.0f - uv.second;

            vertex.facet_angle = 180;
            position++;
        }
        polygon.norm = geom::unit_from(geom::normal_to(polygon.verts[0].point,
                                                       polygon.verts[1].point,
                                                       polygon.verts[2].point));
        polygon.centeroid = polygon.centeroid / polygon.verts.size();
        polygon.texture_id = texture_id;
    }
}

void
handler_t::process_sobj_helpers(pugi::xml_node &element, int current_sobj_id,
                                 int parent_sobj_id,
                                 geom::transform_t rotation_matrix)
{
    geom::vec3_t< float > offset = relative_to_absolute(
        {}, &model->SOBJ(current_sobj_id), model);
    for (auto helper : element.children("node")) {
        // better check for custom properties first
        if (ascii_istarts_with(get_name(helper), "properties")) {
            process_properties(helper, &model->SOBJ(current_sobj_id).properties);
        }
    }
    for (auto helper : element.children("node")) {
        std::string name = get_name(helper);
        if (ascii_istarts_with(name, "thrusters")) {
            process_thrusters(helper, model->SOBJ(current_sobj_id).name,
                              rotation_matrix, offset);
        }
        else if (ascii_istarts_with(name, "multifirepoints")) {
            process_firepoints(helper, parent_sobj_id, current_sobj_id,
                               rotation_matrix);
        }
        else if (ascii_istarts_with(name, "firepoints")) {
            process_firepoints(helper, current_sobj_id, current_sobj_id,
                               rotation_matrix);
        }
        else if (ascii_istarts_with(name, "glowbank")) {
            process_glowpoints(helper, current_sobj_id, rotation_matrix, offset);
        }
        else if (ascii_istarts_with(name, "bay")) {
            process_path(helper, model->SOBJ(current_sobj_id).name,
                         rotation_matrix, offset);
        }
        else if (ascii_istarts_with(name, "path")) {
            process_path(helper, model->SOBJ(current_sobj_id).name,
                         rotation_matrix, offset);
        }
        else if (ascii_istarts_with(name, "vec")) {
            process_sobj_vec(helper, rotation_matrix,
                             &model->SOBJ(current_sobj_id).properties);
        }
        else if (ascii_istarts_with(name, "rotate-nospeed")) {
            process_sobj_rotate(helper, rotation_matrix,
                                &model->SOBJ(current_sobj_id), false);
        }
        else if (ascii_istarts_with(name, "rotate")) {
            process_sobj_rotate(helper, rotation_matrix,
                                &model->SOBJ(current_sobj_id));
        }
        else if (ascii_istarts_with(name, "eyepoint")) {
            unsigned int eye;
            if (name.length() > strlen("eyepoint")) {
                eye = atoi(name.substr(strlen("eyepoint"), 2).c_str()) - 1;
                if (eyes.size() <= eye) {
                    eyes.resize(eye + 1);
                }
                eyes[eye] = process_eyepoint(helper, rotation_matrix,
                                             current_sobj_id);
            }
        }
    }
    trim_extra_spaces(model->SOBJ(current_sobj_id).properties);
}

void
handler_t::process_special_helpers(pugi::xml_node &element, pof::model::special_t *special,
                                    geom::transform_t rotation)
{
    pugi::xml_node helper_parent = find_helper(element);
    if (!helper_parent) {
        return;
    }

    geom::vec3_t< float > offset = special->point;
    for (auto helper : helper_parent.children("node")) {
        // better check for custom properties first
        if (ascii_istarts_with(get_name(helper), "properties")) {
            process_properties(helper, &special->properties);
        }
    }
    for (auto helper : helper_parent.children("node")) {
        if (ascii_istarts_with(get_name(helper), "thrusters")) {
            process_thrusters(helper, special->name, rotation, offset);
        }
        else if (ascii_istarts_with(get_name(helper), "bay")) {
            process_path(helper, special->name, rotation, offset);
        }
        else if (ascii_istarts_with(get_name(helper), "path")) {
            process_path(helper, special->name, rotation, offset);
        }
    }
}

void
handler_t::process_dock_helpers(pugi::xml_node &element,
                                 pof::model::dock_point_t *dockpoint)
{
    pugi::xml_node props = find_node(element, "user_properties");
    if (props) {
        dockpoint->properties = props.child_value();
    }

    pugi::xml_node helper_parent = find_helper(element);
    if (!helper_parent) {
        return;
    }
    geom::vec3_t< float > offset = {};
    for (auto helper : helper_parent.children("node")) {
        // better check for custom properties first
        if (ascii_istarts_with(get_name(helper), "properties")) {
            process_properties(helper, &dockpoint->properties);
        }
    }
    for (auto helper : helper_parent.children("node")) {
        if (ascii_istarts_with(get_name(helper), "path")) {
            process_path(helper, "", {}, offset, dockpoint);
        }
    }
}

void
handler_t::process_properties(pugi::xml_node element, string *properties)
{
    if (!element) {
        return;
    }

    pugi::xml_node extra = find_node(element, "user_properties");
    if (extra) {
        *properties = extra.child_value();
        return;
    }
    *properties = "";
    for (auto helper : element.children("node")) {
        *properties += get_name(helper);
        *properties += "\n";
    }
    trim_extra_spaces(*properties);
}

void
handler_t::process_sobj_vec(pugi::xml_node &element, geom::transform_t rotation,
                             std::string *properties)
{
    rotation = get_rotation(element, rotation);
    geom::vec3_t< float > uvec = geom::unit_from(fix_axes(up, rotation));
    geom::vec3_t< float > fvec = geom::unit_from(fix_axes(front, rotation));
    if (properties->find("uvec") == string::npos) {
        properties->append("\n$uvec:");
        stringstream output;
        output << -uvec[0] << ", " << uvec[1] << ", " << uvec[2];
        properties->append(output.str());
    }
    if (properties->find("fvec") == string::npos) {
        properties->append("\n$fvec:");
        stringstream output;
        output << -fvec[0] << ", " << fvec[1] << ", " << fvec[2];
        properties->append(output.str());
    }
}

void
handler_t::process_sobj_rotate(pugi::xml_node &element,
                                geom::transform_t rotation, pof::model::sobj_t *sobj,
                                bool speed)
{
    rotation = get_rotation(element, rotation);
    geom::vec3_t< float > rotate = fix_axes(up, rotation);
    float x, y, z, x_abs, y_abs, z_abs;
    x = geom::dot(rotate, { 1, 0, 0 });
    y = geom::dot(rotate, { 0, 1, 0 });
    z = geom::dot(rotate, { 0, 0, 1 });
    x_abs = std::fabs(x);
    y_abs = std::fabs(y);
    z_abs = std::fabs(z);
    float length;
    if (x_abs > y_abs) {
        if (x_abs > z_abs) {
            sobj->movement_axis = MV_X;
            length = x;
        }
        else {
            sobj->movement_axis = MV_Z;
            length = z;
        }
    }
    else if (y_abs > z_abs) {
        sobj->movement_axis = MV_Y;
        length = y;
    }
    else {
        sobj->movement_axis = MV_Z;
        length = z;
    }
    sobj->movement_type = ROTATE;
    if (speed) {
        if (sobj->properties.find("rotate") == string::npos) {
            sobj->properties.append("\n$rotate=");
            stringstream output;
            output << length;
            sobj->properties.append(output.str());
        }
    }
}

void
handler_t::process_thrusters(pugi::xml_node &element, string name,
                              geom::transform_t rotation_matrix,
                              geom::vec3_t< float > offset)
{
    offset = get_translation(element, rotation_matrix) + offset;
    rotation_matrix = get_rotation(element, rotation_matrix);
    pof::model::thruster_t thruster;
    pof::model::thrust_glow_t glow;
    if (name.size() > 0 && strlen(name.c_str()) > 0) {
        if (name[0] == '$') {
            thruster.properties = string("$engine_subsystem=") + name;
        }
        else {
            thruster.properties = string("$engine_subsystem=$") + name;
        }
    }
    for (auto thruster_node : element.children("node")) {
        glow.pos = get_translation(thruster_node, rotation_matrix) + offset;
        glow.norm = geom::unit_from(
            fix_axes(front, get_rotation(thruster_node, rotation_matrix)));
        glow.radius = geom::mean_scale(
            get_rotation(thruster_node, rotation_matrix));
        thruster.points.push_back(glow);
    }
    model->AddThruster(&thruster);
}

void
handler_t::process_firepoints(pugi::xml_node &element, int parent, int arm,
                               geom::transform_t rotation_matrix)
{
    pof::model::turret_t turret;
    turret.sobj_parent = parent;
    turret.sobj_par_phys = arm;
    turret.turret_normal = {};

    for (auto turret_node : element.children("node")) {
        turret.turret_normal += fix_axes(up, get_rotation(turret_node,
                                                          rotation_matrix));
        turret.fire_points.push_back(
            get_translation(turret_node, rotation_matrix));
    }
    if (model->SOBJ(parent).properties.size() == 0) {
        model->SOBJ(parent).properties =
            "$special=subsystem\n$fov=180\n$name=GunTurret\n";
    }
    else {
        if (!strstr(model->SOBJ(parent).properties.c_str(), "special")) {
            model->SOBJ(parent).properties += "$special=subsystem\n";
        }
        if (!strstr(model->SOBJ(parent).properties.c_str(), "fov")) {
            model->SOBJ(parent).properties += "$fov=180\n";
        }
    }
    turret.turret_normal = geom::unit_from(turret.turret_normal);
    model->AddTurret(&turret);
}

void
handler_t::process_path(pugi::xml_node &element, string parent,
                         geom::transform_t rotation_matrix,
                         geom::vec3_t< float > offset, pof::model::dock_point_t *dockpoint)
{
    pof::model::path_t path;
    path.name = string("$") + get_name(element).c_str();
    trim_extra_spaces(path.name);
    path.parent = parent;
    std::multimap< std::string, pof::model::pvert_t > ordered_paths;
    pof::model::pvert_t vert;

    for (auto path_node : element.children("node")) {
        vert.pos = get_translation(path_node, rotation_matrix) + offset;
        vert.radius = geom::mean_scale(get_rotation(path_node, rotation_matrix));
        ordered_paths.insert(make_pair(get_name(path_node), vert));
    }
    for (auto converted_path : ordered_paths) {
        path.verts.push_back(converted_path.second);
    }

    if (dockpoint) {
        dockpoint->paths.push_back(model->GetPathCount());
    }

    model->AddPath(&path);
}

void
handler_t::process_glowpoints(pugi::xml_node &element, int parent,
                               geom::transform_t rotation_matrix,
                               geom::vec3_t< float > offset)
{
    pof::model::glow_array_t glowbank;
    glowbank.obj_parent = parent;
    pof::model::thrust_glow_t glow;
    for (auto glow_node : element.children()) {
        if (text_equals(glow_node.name(), "node")) {
            if (ascii_istarts_with(get_name(glow_node), "helper")) {
                process_properties(glow_node.child("node"), &glowbank.properties);
            }
            else {
                glow.pos = get_translation(glow_node, rotation_matrix);
                glow.radius = geom::mean_scale(
                    get_rotation(glow_node, rotation_matrix));
                glow.norm = {};
                glowbank.lights.push_back(glow);
            }
        }
        else if (text_equals(glow_node.name(), "extra")) {
            pugi::xml_node props = find_node(glow_node, "user_properties");
            if (props) {
                glowbank.properties = props.child_value();
            }
        }
    }
    process_glowpoints_properties(glowbank);
    model->AddLight(&glowbank);
}

void
handler_t::process_glowpoints_properties(pof::model::glow_array_t &glowbank)
{
    std::stringstream stream(glowbank.properties);
    std::string temp;
    stream >> temp;
    while (!stream.eof()) {
        if (temp[0] == '$') {
            glowbank.properties = temp;
        }
        else {
            size_t offset = temp.find_first_of("=");
            if (offset != string::npos) {
                int value = atoi(temp.substr(offset + 1).c_str());
                if (ascii_iequals(temp.substr(0, offset), "type")) {
                    glowbank.type = value;
                }
                else if (ascii_iequals(temp.substr(0, offset), "on")) {
                    glowbank.on_time = value;
                }
                else if (ascii_iequals(temp.substr(0, offset), "off")) {
                    glowbank.off_time = value;
                }
                else if (ascii_iequals(temp.substr(0, offset), "displacement")) {
                    glowbank.disp_time = value;
                }
                else if (ascii_iequals(temp.substr(0, offset), "lod")) {
                    glowbank.LOD = value;
                }
            }
        }
        stream >> temp;
    }
}

string
strip_texture(string name)
{
    const auto separator = name.find_last_of("/\\\\");
    if (separator != string::npos) {
        name.erase(0, separator + 1);
    }

    const auto extension = name.find_last_of('.');
    if (extension != string::npos && extension != 0 &&
        extension + 1 < name.size()) {
        name.erase(extension);
    }
    return name;
}

int
handler_t::find_texture_id(
    string name, const std::map< std::string, std::string > &symbol_to_id)
{
    auto it = symbol_to_id.find(name);
    if (it != symbol_to_id.end()) {
        name.assign(it->second);
    }
    pugi::xml_node current = find_by_id("material", name.c_str(), root);
    if (!current) {
        return -1;
    }
    current = current.child("instance_effect");
    if (!current) {
        return -1;
    }
    current = find_by_id("effect", current.attribute("url").value(), root);
    if (!current) {
        return -1;
    }
    current = find_node(current, "init_from");
    if (!current) {
        return -1;
    }
    current = find_by_id("image", current.child_value(), root);
    if (!current) {
        return -1;
    }
    current = find_node(current, "init_from");
    if (!current) {
        return -1;
    }
    return find_or_add_texture(string(current.child_value()));
}

int
handler_t::find_or_add_texture(string name)
{
    if (texture_map.find(name) == texture_map.end()) {
        texture_map[name] = num_textures++;
        model->AddTextures(strip_texture(name));
    }
    return texture_map[name];
}

void
handler_t::subsystem_handler(pugi::xml_node &helper, bool isSubsystem)
{
    model->AddSpecial();
    pof::model::special_t *special = &model->Special(model->GetSpecialCount() - 1);
    geom::transform_t rot = get_rotation(helper);
    special->name = "$";
    if (isSubsystem) {
        special->name += &get_name(helper).c_str()[strlen("subsystem")];
    }
    else {
        special->properties.clear();
        special->name += &get_name(helper).c_str()[strlen("special")];
    }
    special->point = get_translation(helper);
    special->radius = geom::mean_scale(rot);
    process_special_helpers(helper, special, rot);
}

void
handler_t::shield_handler(pugi::xml_node &helper)
{
    pugi::xml_node geom = helper.child("instance_geometry");
    if (!geom) {
        return;
    }
    pugi::xml_node mesh =
        find_by_id("geometry", geom.attribute("url").value(), root).child("mesh");
    bool use_triangles = false;
    pugi::xml_node triangles = mesh.child("triangles");
    if (triangles) {
        use_triangles = true;
        mesh = triangles;
    }
    else {
        mesh = mesh.child("polylist");
    }
    geom::transform_t rotation = get_rotation(helper);

    int num_polies = mesh.attribute("count").as_int();

    std::vector< int > vcount;
    if (!use_triangles) {
        parse_int_array(mesh.child("vcount").child_value(), &vcount, num_polies);
    }

    inputs_t inputs(mesh);
    int position = 0;
    // add each polygon
    pof::model::shield_triangle_t shield_bit;
    for (int j = 0; j < num_polies; j++) {
        geom::vec3_t< float > common_vertex = fix_axes(inputs.position(position),
                                                       rotation);
        position++;
        for (int i = 0; i < (use_triangles ? 1 : (vcount[j] - 2)); i++) {
            shield_bit.corners[2] = common_vertex;
            shield_bit.corners[1] = fix_axes(inputs.position(position), rotation);
            shield_bit.corners[0] = fix_axes(inputs.position(position + 1),
                                             rotation);
            shield_bit.face_normal = geom::unit_from(
                geom::normal_to(shield_bit.corners[0], shield_bit.corners[1],
                                shield_bit.corners[2]));
            model->AddShldTri(&shield_bit);
            position++;
        }
        position++;
    }
}

void
handler_t::process_insignia(pugi::xml_node &element)
{
    pof::model::insig_t insignia;
    string name = get_name(element);
    insignia.lod = 0;
    if (name.length() >= 10) {
        name = name.substr(8, 2);
        insignia.lod = atoi(name.c_str()) - 1;
    }
    insignia.offset = get_translation(element);
    pugi::xml_node geom = element.child("instance_geometry");

    pugi::xml_node mesh =
        find_by_id("geometry", geom.attribute("url").value(), root).child("mesh");
    bool use_triangles = false;
    pugi::xml_node triangles = mesh.child("triangles");
    if (triangles) {
        use_triangles = true;
        mesh = triangles;
    }
    else {
        mesh = mesh.child("polylist");
    }

    geom::transform_t rotation = get_rotation(element);

    int num_polies = mesh.attribute("count").as_int();

    std::vector< int > vcount;
    if (!use_triangles) {
        parse_int_array(mesh.child("vcount").child_value(), &vcount, num_polies);
    }

    inputs_t inputs(mesh);
    int position = 0;
    insignia.faces.reserve(num_polies);

    // add each polygon
    for (int j = 0; j < num_polies; j++) {
        geom::vec3_t< float > common_vertex = fix_axes(inputs.position(position),
                                                       rotation);
        std::pair< float, float > common_uv = inputs.uv(position);
        position++;
        for (int i = 0; i < (use_triangles ? 1 : (vcount[j] - 2)); i++) {
            insignia.faces.emplace_back();
            auto &face = insignia.faces.back();
            face.verts[2] = common_vertex;
            face.u[2] = common_uv.first;
            face.v[2] = 1.0f - common_uv.second;
            face.verts[1] = fix_axes(inputs.position(position), rotation);
            std::pair< float, float > uv = inputs.uv(position);
            face.u[1] = uv.first;
            face.v[1] = 1.0f - uv.second;
            face.verts[0] = fix_axes(inputs.position(position + 1), rotation);
            uv = inputs.uv(position + 1);
            face.u[0] = uv.first;
            face.v[0] = 1.0f - uv.second;
            position++;
        }
        position++;
    }
    model->AddInsignia(&insignia);
}

void
handler_t::process_mass(pugi::xml_node element)
{
    element = element.child("node");
    if (element) {
        std::stringstream stream(get_name(element));
        float mass;
        stream >> mass;
        model->SetMass(mass);
    }
}

void
handler_t::process_moment_of_inertia(pugi::xml_node element)
{
    element = element.child("node");
    if (element) {
        std::stringstream moi(get_name(element));
        float numbers[3][3];
        char dummy;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                moi >> numbers[i][j];
                moi >> dummy;
            }
        }
        model->SetMOI(numbers);
    }
}

void
parse_int_array(const char *chars, std::vector< int > *result, unsigned int count)
{
    if (count != (unsigned)-1) {
        result->reserve(count);
    }
    auto values = split_string(chars);
    for (const auto &value : values) {
        result->push_back(stoi(value));
    }
}

vector< float >
parse_float_array(const char *chars, unsigned int count)
{
    vector< float > result;
    if (count != (unsigned)-1) {
        result.reserve(count);
    }
    auto values = split_string(chars);
    for (const auto &value : values) {
        result.push_back(stof(value));
    }
    return result;
}

string
write_int_array(const vector< int > &vec)
{
    std::string result;
    for (unsigned int i = 0; i < vec.size(); i++) {
        if (i != 0) {
            result.push_back(' ');
        }
        result.append(std::to_string(vec[i]));
    }
    return result;
}

string
write_float_array(const vector< float > &vec)
{
    std::string result;
    for (unsigned int i = 0; i < vec.size(); i++) {
        if (i != 0) {
            result.push_back(' ');
        }
        result.append(std::to_string(vec[i]));
    }
    return result;
}

geom::vec3_t< float >
handler_t::get_translation(const pugi::xml_node &element,
                            geom::transform_t rotation)
{
    const pugi::xml_node &position = element.child("translate");
    const pugi::xml_node &matrix = element.child("matrix");
    if (position) {
        vector< float > points = parse_float_array(position.child_value(), 3);
        return fix_axes({ points[0], points[1], points[2] }, rotation);
    }
    else if (matrix) {
        vector< float > points = parse_float_array(matrix.child_value(), 16);
        return fix_axes({ points[3], points[7], points[11] }, rotation);
    }
    return {};
}

void
handler_t::process_vector3d(geom::vec3_t< float > vec, pof::model::sobj_t *subobj)
{
    if (subobj != NULL) {
        if (vec[0] > subobj->bounding_box_max_point[0]) {
            subobj->bounding_box_max_point[0] = vec[0];
        }
        if (vec[1] > subobj->bounding_box_max_point[1]) {
            subobj->bounding_box_max_point[1] = vec[1];
        }
        if (vec[2] > subobj->bounding_box_max_point[2]) {
            subobj->bounding_box_max_point[2] = vec[2];
        }
        if (vec[0] < subobj->bounding_box_min_point[0]) {
            subobj->bounding_box_min_point[0] = vec[0];
        }
        if (vec[1] < subobj->bounding_box_min_point[1]) {
            subobj->bounding_box_min_point[1] = vec[1];
        }
        if (vec[2] < subobj->bounding_box_min_point[2]) {
            subobj->bounding_box_min_point[2] = vec[2];
        }
        if (geom::mag(vec) > subobj->radius) {
            subobj->radius = geom::mag(vec);
        }
        vec = relative_to_absolute(vec, subobj, model);
    }
    if (vec[0] > max_bounding_box[0]) {
        max_bounding_box[0] = vec[0];
    }
    if (vec[1] > max_bounding_box[1]) {
        max_bounding_box[1] = vec[1];
    }
    if (vec[2] > max_bounding_box[2]) {
        max_bounding_box[2] = vec[2];
    }
    if (vec[0] < min_bounding_box[0]) {
        min_bounding_box[0] = vec[0];
    }
    if (vec[1] < min_bounding_box[1]) {
        min_bounding_box[1] = vec[1];
    }
    if (vec[2] < min_bounding_box[2]) {
        min_bounding_box[2] = vec[2];
    }
    if (geom::mag(vec) > radius) {
        radius = geom::mag(vec);
    }
}

geom::vec3_t< float >
absolute_to_relative(geom::vec3_t< float > vec, pof::model::sobj_t *subobj,
                     vector< pof::model::sobj_t * > *subobjs)
{
    while (subobj->parent_sobj != -1) {
        vec += subobj->offset * -1;
        subobj = subobjs[0][subobj->parent_sobj];
    }
    vec += subobj->offset;
    return vec;
}

vector_input_t::vector_input_t(vector_input_t &&other)
    : x(other.x)
    , y(other.y)
    , z(other.z)
    , strides(other.strides)
    , values(std::move(other.values))
    , valid(other.valid)
{ }

vector_input_t &
vector_input_t::operator=(vector_input_t &&other)
{
    valid = other.valid;
    if (valid) {
        x = other.x;
        y = other.y;
        z = other.z;
        strides = other.strides;
        values = std::move(other.values);
    }
    return *this;
}

vector_input_t::vector_input_t(pugi::xml_node element)
{
    valid = false;
    pugi::xml_node next = element.child("input");
    next = element.child("technique_common");
    if (!next) {
        return;
    }
    next = next.child("accessor");
    if (!next) {
        return;
    }
    strides = atoi(next.attribute("stride").value());

    // find coord order
    int found = 0;
    int i = 0;
    for (auto child : next.children()) {
        switch (get_name(child).c_str()[0]) {
        case 'X':
            x = i;
            found++;
            break;
        case 'Y':
            y = i;
            found++;
            break;
        case 'Z':
            z = i;
            found++;
            break;
        default:
            break;
        }
        i++;
    }
    if (found != 3) {
        wxMessageBox(wxT("Incorrect number of coordinate axes found!"));
        return;
    }
    next = element.find_child_by_attribute("id",
                                           &next.attribute("source").value()[1]);
    if (!next) {
        return;
    }
    if (next.attribute("count")) {
        values = parse_float_array(next.child_value(),
                                   atoi(next.attribute("count").value()));
    }
    else {
        values = parse_float_array(next.child_value());
    }
    valid = true;
}

bool
vector_input_t::is_valid() const
{
    return valid;
}

geom::vec3_t< float >
vector_input_t::operator[](size_t index) const
{
    size_t index_offset = strides * index;
    return { values[index_offset + x], values[index_offset + y],
             values[index_offset + z] };
}
uv_input_t::uv_input_t(uv_input_t &&other)
    : u(other.u)
    , v(other.v)
    , strides(other.strides)
    , values(std::move(other.values))
    , valid(other.valid)
{ }

uv_input_t &
uv_input_t::operator=(uv_input_t &&other)
{
    valid = other.valid;
    if (valid) {
        u = other.u;
        v = other.v;
        strides = other.strides;
        values = std::move(other.values);
    }
    return *this;
}

uv_input_t::uv_input_t(pugi::xml_node element)
{
    valid = false;
    pugi::xml_node next = element.child("input");
    next = element.child("technique_common");
    if (!next) {
        return;
    }
    next = next.child("accessor");
    if (!next) {
        return;
    }
    strides = atoi(next.attribute("stride").value());

    // find coord order
    int found = 0;
    int i = 0;
    for (auto child : next.children()) {
        switch (get_name(child).c_str()[0]) {
        case 'S':
            u = i;
            found++;
            break;
        case 'T':
            v = i;
            found++;
            break;
        default:
            break;
        }
        i++;
    }
    if (found != 2) {
        wxMessageBox(wxT("Incorrect number of coordinate axes found!"));
        return;
    }
    next = element.find_child_by_attribute("id",
                                           &next.attribute("source").value()[1]);
    if (!next) {
        return;
    }
    if (next.attribute("count")) {
        values = parse_float_array(next.child_value(),
                                   atoi(next.attribute("count").value()));
    }
    else {
        values = parse_float_array(next.child_value());
    }
    valid = true;
}

bool
uv_input_t::is_valid() const
{
    return valid;
}

std::pair< float, float >
uv_input_t::operator[](size_t index) const
{
    size_t index_offset = strides * index;
    return make_pair(values[index_offset + u], values[index_offset + v]);
}

inputs_t::inputs_t(pugi::xml_node &element)
{
    int vert_offset;
    max_offset = 0;
    int uv_set_id = std::numeric_limits< int >::max();
    pugi::xml_node mesh = element.parent();
    for (auto poly_bit : element.children()) {
        if (text_equals(poly_bit.attribute("semantic").value(), "VERTEX")) {
            vert_offset = atoi(poly_bit.attribute("offset").value());
            max_offset = max(max_offset, vert_offset);
            pugi::xml_node vertices = mesh.child("vertices");
            for (auto vertex : vertices.children()) {
                if (text_equals(vertex.attribute("semantic").value(),
                                "POSITION")) {
                    pos_offset = vert_offset;
                    pos = vector_input_t(mesh.find_child_by_attribute(
                        "id", &vertex.attribute("source").value()[1]));
                }
                else if (text_equals(vertex.attribute("semantic").value(),
                                     "NORMAL")) {
                    norm_offset = vert_offset;
                    norm = vector_input_t(mesh.find_child_by_attribute(
                        "id", &vertex.attribute("source").value()[1]));
                }
            }
        }
        else if (text_equals(poly_bit.attribute("semantic").value(), "NORMAL")) {
            norm_offset = atoi(poly_bit.attribute("offset").value());
            max_offset = max(max_offset, norm_offset);
            norm = vector_input_t(mesh.find_child_by_attribute(
                "id", &poly_bit.attribute("source").value()[1]));
        }
        else if (text_equals(poly_bit.attribute("semantic").value(),
                             "TEXCOORD")) {
            int current_offset = atoi(poly_bit.attribute("offset").value());
            max_offset = max(max_offset, current_offset);
            if (poly_bit.attribute("set")) {
                int current_uv_set_id = atoi(poly_bit.attribute("set").value());
                if (current_uv_set_id >= uv_set_id) {
                    continue;
                }
                uv_set_id = current_uv_set_id;
            }
            uv_offset = current_offset;
            uvs = uv_input_t(mesh.find_child_by_attribute(
                "id", &poly_bit.attribute("source").value()[1]));
        }
        else if (!poly_bit.attribute("offset").empty()) {
            max_offset = max(max_offset,
                             atoi(poly_bit.attribute("offset").value()));
        }
    }
    max_offset++;
    pugi::xml_node ref_element = element.child("p");
    if (ref_element) {
        parse_int_array(ref_element.child_value(), &refs);
    }
}

geom::vec3_t< float >
inputs_t::position(size_t index) const
{
    size_t index_offset = max_offset * index;
    return pos[refs[index_offset + pos_offset]];
}
geom::vec3_t< float >
inputs_t::normal(size_t index) const
{
    if (!norm.is_valid()) {
        return {};
    }
    size_t index_offset = max_offset * index;
    return norm[refs[index_offset + norm_offset]];
}

std::pair< float, float >
inputs_t::uv(size_t index) const
{
    if (!uvs.is_valid()) {
        return std::make_pair(0.0f, 1.0f);
    }
    size_t index_offset = max_offset * index;
    return uvs[refs[index_offset + uv_offset]];
}

geom::vec3_t< float >
handler_t::fix_axes(geom::vec3_t< float > broken, geom::transform_t rotation)
{
    broken = rotation * broken;

    if (up_axis == 1) {
        broken = { -broken[0], -broken[1], broken[2] };
    }
    else if (up_axis == 2) {
        broken = { -broken[0], broken[2], broken[1] };
    }
    else {
        broken = { broken[1], -broken[0], broken[2] };
    }
    if (mirror_x)
        broken[0] *= -1;
    if (mirror_y)
        broken[1] *= -1;
    if (mirror_z)
        broken[2] *= -1;
    return broken;
}

geom::transform_t
handler_t::get_rotation(const pugi::xml_node &element, geom::transform_t old)
{
    geom::transform_t rot = geom::identity_mat3< float >();
    geom::transform_t base = geom::identity_mat3< float >();
    for (auto child : element.children()) {
        if (text_equals(child.name(), "rotate")) {
            auto temp = parse_float_array(child.child_value(), 4);
            rot = geom::rotation_about_x(temp[3]);
            base = geom::basis_to_x_axis(
                geom::vec3_t< float >{ temp[0], temp[1], temp[2] });
            old = old * boost::qvm::inverse(base) * rot * base;
        }
        else if (text_equals(child.name(), "scale")) {
            auto temp = parse_float_array(child.child_value(), 3);
            base = {};
            for (int j = 0; j < 3; j++) {
                base.a[j][j] = temp[j];
            }
            old = old * base;
        }
        else if (text_equals(child.name(), "matrix")) {
            auto temp = parse_float_array(child.child_value(), 16);
            rot = geom::transform_from_4x4(temp);
            old = old * rot;
        }
    }
    return old;
}

pof::model::slot_t
handler_t::process_gunbank(pugi::xml_node &element, int type)
{
    pof::model::slot_t bank;
    bank.type = type;
    pof::model::hardpoint_t temp;
    geom::transform_t rot = get_rotation(element);
    geom::vec3_t< float > translation = get_translation(element);
    std::multimap< std::string, pof::model::hardpoint_t > ordered_gunpoints;

    for (auto helper : element.children("node")) {
        temp.norm = fix_axes(up, get_rotation(helper, rot));
        temp.point = get_translation(helper, rot) + translation;
        ordered_gunpoints.insert(make_pair(get_name(helper), temp));
    }
    for (auto converted_gunpoint : ordered_gunpoints) {
        bank.muzzles.push_back(converted_gunpoint.second);
    }
    return bank;
}

pof::model::eye_pos_t
handler_t::process_eyepoint(pugi::xml_node &helper, geom::transform_t transform,
                             int subobj_idx)
{
    pof::model::eye_pos_t result;
    result.normal = fix_axes(up, get_rotation(helper, transform));
    result.sobj_offset = get_translation(helper, transform);
    result.sobj_number = subobj_idx;
    return result;
}

saver_t::saver_t(string name, pof::model::model_t *model_in, int helpers_in,
                   int props_as_helpers_in, AsyncProgress *progress_in)
{
    this->model = model_in;
    this->filename = name;
    root = doc.append_child("COLLADA");
    for (int i = 0; i < model_in->GetSOBJCount(); i++) {
        subobjs.push_back(pugi::xml_node());
        model_subobjs.push_back(&model_in->SOBJ(i));
    }
    this->export_helpers = helpers_in;
    this->props_as_helpers = props_as_helpers_in;
    this->progress = progress_in;
}

int
saver_t::save(void)
{
    if (export_helpers) {
        progress->setTarget(subobjs.size() + 18);
    }
    else {
        progress->setTarget(subobjs.size() + 4);
    }

    progress->incrementWithMessage("Adding header");
    add_header();
    progress->incrementWithMessage("Adding textures");
    add_textures();
    progress->incrementWithMessage("Adding geometry");
    add_geom();
    if (export_helpers) {
        progress->incrementWithMessage("Adding specials");
        add_subsystems();
        progress->incrementWithMessage("Adding turrets");
        add_turret_fps();
        progress->incrementWithMessage("Adding dockpoints");
        add_docks();
        progress->incrementWithMessage("Adding thrusters");
        add_thrusters();
        progress->incrementWithMessage("Adding gunpoints");
        add_guns();
        progress->incrementWithMessage("Adding eyepoints");
        add_eyes();
        progress->incrementWithMessage("Adding shield");
        add_shield();
        progress->incrementWithMessage("Adding paths");
        add_paths();
        progress->incrementWithMessage("Adding glowpoints");
        add_glows();
        progress->incrementWithMessage("Adding insignia");
        add_insignia();
        for (int i = 0; i < model->GetSOBJCount(); i++) {
            add_sobj_helpers(i);
        }
        progress->incrementWithMessage("Adding mass");
        add_mass();
        progress->incrementWithMessage("Adding moment of inertia");
        add_moment_of_inertia();
        progress->incrementWithMessage("Adding center of mass");
        add_center_of_mass();
        progress->incrementWithMessage("Adding autocentering");
        add_autocentering();
    }

    for (size_t i = 0; i < helpers.size(); i++) {
        if (!helpers[i].first_child()) {
            helpers[i].parent().remove_child(helpers[i]);
        }
    }

    pugi::xml_node scene_xml = root.append_child("scene").append_child(
        "instance_visual_scene");
    scene_xml.append_attribute("url") = "#Scene";

    progress->incrementWithMessage("Saving DAE");
    doc.save_file(filename.c_str());
    return 0;
}

void
saver_t::add_header()
{
    root.append_attribute("version") = "1.4.1";
    root.append_attribute(
        "xmlns") = "http://www.collada.org/2005/11/COLLADASchema";
    pugi::xml_node asset = root.append_child("asset");
    asset.append_child("contributor");
    time_t now = time(NULL);
    struct tm *tm = gmtime(&now);
    char time_string[20];
    strftime(time_string, sizeof(time_string), "%Y-%m-%dT%H:%M:%S", tm);
    pugi::xml_node created = asset.append_child("created");
    pugi::xml_node modified = asset.append_child("modified");
    created.text().set(time_string);
    modified.text().set(time_string);
    pugi::xml_node up = asset.append_child("up_axis");
    up.text().set("Z_UP");
}

void
saver_t::add_textures()
{
    materials = root.append_child("library_materials");
    pugi::xml_node images = root.append_child("library_images");
    pugi::xml_node effects = root.append_child("library_effects");
    pugi::xml_node current_image;
    pugi::xml_node current_init;
    pugi::xml_node current_effect;
    pugi::xml_node sampler;
    pugi::xml_node surface;
    pugi::xml_node shader;
    string temp;
    num_textures = model->GetTexturesCount();

    for (int i = 0; i < model->GetTexturesCount(); i++) {
        temp = model->Texture(i);
        current_image = images.append_child("image");
        current_init = current_image.append_child("init_from");
        current_init.text().set((temp + ".tga").c_str());
        temp += "-img";
        current_image.append_attribute("id") = temp.c_str();
        current_image.append_attribute("name") = temp.c_str();
        current_effect = effects.append_child("effect");
        temp = model->Texture(i);
        temp += "-fx";
        current_effect.append_attribute("id") = temp.c_str();
        current_effect.append_attribute("name") = temp.c_str();
        current_effect = current_effect.append_child("profile_COMMON");
        temp = model->Texture(i);
        surface = current_effect.append_child("newparam");
        surface.append_attribute(
            "sid") = (string(model->Texture(i)) + "-surface").c_str();
        surface = surface.append_child("surface");
        surface.append_attribute("type") = "2D";
        surface = surface.append_child("init_from");
        surface.text().set((string(model->Texture(i)) + "-img").c_str());
        sampler = current_effect.append_child("newparam");
        sampler.append_attribute(
            "sid") = (string(model->Texture(i)) + "-sampler").c_str();
        sampler = sampler.append_child("sampler2D").append_child("source");
        sampler.text().set((string(model->Texture(i)) + "-surface").c_str());
        shader = current_effect.append_child("technique");
        shader.append_attribute("sid");
        shader = shader.append_child("phong");
        shader = shader.append_child("diffuse");
        shader = shader.append_child("texture");
        shader.append_attribute("texcoord") = "CHANNEL1";
        shader.append_attribute(
            "texture") = (string(model->Texture(i)) + "-sampler").c_str();

        pugi::xml_node mat = materials.append_child("material");
        temp = string(model->Texture(i).c_str()) + "-mat";
        mat.append_attribute("id") = temp.c_str();
        mat.append_attribute("name") = temp.c_str();
        pugi::xml_node effect = mat.append_child("instance_effect");
        effect.append_attribute(
            "url") = (string("#") + model->Texture(i) + "-fx").c_str();
    }
}

void
saver_t::add_geom()
{
    geoms = root.append_child("library_geometries");
    scene =
        root.append_child("library_visual_scenes").append_child("visual_scene");
    scene.append_attribute("id") = "Scene";
    scene.append_attribute("name") = "Scene";
    string temp("detail0");
    for (int i = 0; i < model->GetLODCount(); i++) {
        temp[strlen("detail")] = i + '0';
        get_subobj(model->LOD(i), &temp);
    }
    // better fix debris names too
    temp = "debris01";
    for (int i = 0; i < model->GetDebrisCount(); i++) {
        temp[strlen("debris0")] = ((i + 1) % 10) + '0';
        temp[strlen("debris")] = ((i + 1) / 10) + '0';
        get_subobj(model->Debris(i), &temp);
    }
    for (int i = 0; i < model->GetSOBJCount(); i++) {
        get_subobj(i);
    }
}

void
saver_t::get_subobj(int idx, string *name)
{
    if (subobjs[idx])
        return;
    pugi::xml_node subobj;
    pof::model::sobj_t &sobj = model->SOBJ(idx);
    if (sobj.parent_sobj == -1) {
        subobj = scene.append_child("node");
    }
    else {
        if (subobjs[sobj.parent_sobj]) {
            subobj = subobjs[sobj.parent_sobj].append_child("node");
        }
        else {
            return;
        }
    }
    subobjs[idx] = subobj;
    pugi::xml_node translate = subobj.prepend_child("translate");
    translate.text().set(write_vector3d(sobj.offset).c_str());
    if (name) {
        progress->incrementWithMessage("Adding " + *name);
        subobj.append_attribute("id") = name->c_str();
        subobj.append_attribute("name") = name->c_str();
    }
    else {
        subobj.append_attribute("id") = sobj.name.c_str();
        subobj.append_attribute("name") = sobj.name.c_str();
        progress->incrementWithMessage("Adding " + sobj.name);
    }

    // split up polies by texture...
    vector< vector< pof::model::polygon_t * > > polies;
    polies.resize(num_textures + 1);
    vector< unsigned int > counters;
    counters.resize(num_textures + 1, 0);
    for (unsigned int i = 0; i < sobj.polygons.size(); i++) {
        if (sobj.polygons[i].texture_id < num_textures &&
            sobj.polygons[i].texture_id >= 0) {
            polies[sobj.polygons[i].texture_id].push_back(&(sobj.polygons[i]));
            counters[sobj.polygons[i].texture_id]++;
        }
        else {
            polies[num_textures].push_back(&(sobj.polygons[i]));
            counters[num_textures]++;
        }
    }
    for (int i = 0; i <= num_textures; i++) {
        if (polies[i].size() != counters[i]) {
            polies[i].resize(counters[i]);
        }
    }
    pugi::xml_node current_group;
    pugi::xml_node temp;
    stringstream group_name;
    temp = subobj.insert_child_after("instance_geometry", translate);
    temp.append_child("bind_material").append_child("technique_common");
    temp.append_attribute(
        "url") = (string("#") + get_name(subobj).c_str() + "-geometry").c_str();
    group_name << get_name(subobj).c_str() << "-geometry";
    current_group = get_polygroups(polies, string(group_name.str().c_str()),
                                   subobj);
}

void
saver_t::add_sobj_helpers(int idx)
{
    pof::model::sobj_t &sobj = model->SOBJ(idx);
    pugi::xml_node subobj = subobjs[idx];
    pugi::xml_node helper = add_helper(subobj, sobj.properties);
    if (sobj.movement_type == 1 && sobj.movement_axis != ANONE) {
        geom::vec3_t< float > direction{};
        double length = 1;
        size_t rotate_offset = sobj.properties.find("$rotate=");
        if (rotate_offset != string::npos) {
            sscanf(sobj.properties.c_str() + rotate_offset, "$rotate=%lf",
                   &length);
        }
        switch (sobj.movement_axis) {
        case MV_X:
            direction = { 1, 0, 0 };
            break;
        case MV_Y:
            direction = { 0, 1, 0 };
            break;
        case MV_Z:
            direction = { 0, 0, 1 };
            break;
        }
        pugi::xml_node rotation = helper.append_child("node");
        if (rotate_offset != string::npos) {
            rotation.append_attribute("id") = "rotate";
            rotation.append_attribute("name") = "rotate";
        }
        else {
            rotation.append_attribute("id") = "rotate-nospeed";
            rotation.append_attribute("name") = "rotate-nospeed";
        }
        write_transform(rotation, {}, direction, { 0, 1, 0 }, length);
    }
    size_t uvec_offset, fvec_offset;
    uvec_offset = sobj.properties.find("$uvec");
    fvec_offset = sobj.properties.find("$fvec");
    if (uvec_offset != string::npos && fvec_offset != string::npos) {
        float x = 0;
        float y = 0;
        float z = 0;
        geom::vec3_t< float > fvec{}, uvec{};
        sscanf(sobj.properties.c_str() + fvec_offset, "$fvec:%f,%f,%f", &x, &y,
               &z);
        fvec = { -x, y, z };
        sscanf(sobj.properties.c_str() + uvec_offset, "$uvec:%f,%f,%f", &x, &y,
               &z);
        uvec = { -x, y, z };
        if (!helper) {
            helper = subobj.append_child("node");
            helper.append_attribute("id") = "helper";
            helper.append_attribute("name") = "helper";
        }
        pugi::xml_node vec = helper.append_child("node");
        vec.append_attribute("id") = "vec";
        vec.append_attribute("name") = "vec";
        write_transform_binormal(vec, {}, fvec, uvec, { 0, 0, 1 });
    }
}

pugi::xml_node
saver_t::get_polygroups(vector< vector< pof::model::polygon_t * > > polies, string name,
                         pugi::xml_node &node)
{
    pugi::xml_node result = geoms.append_child("geometry");
    result.append_attribute("id") = name.c_str();
    result.append_attribute("name") = name.c_str();
    pugi::xml_node mesh = result.append_child("mesh");
    vector< float > vert, norm, uv;
    vector< int > ref, sizes;
    unordered_map< geom::vec3_t< float >, int, decltype(&geom::hash_of< float >) >
        vert_map(0, geom::hash_of< float >);
    unordered_map< geom::vec3_t< float >, int, decltype(&geom::hash_of< float >) >
        norm_map(0, geom::hash_of< float >);
    unordered_map< pair< float, float >, int > uv_map;
    unsigned int vert_idx = 0, norm_idx = 0, uv_idx = 0;

    for (unsigned int i = 0; i < polies.size(); i++) {
        if (polies[i].size() > 0) {
            ref.clear();
            sizes.clear();
            int count = 0;
            sizes.resize(polies[i].size());
            for (unsigned int j = 0; j < polies[i].size(); j++) {
                sizes[j] = polies[i][j]->verts.size();
                for (int k = polies[i][j]->verts.size() - 1; k >= 0; k--) {
                    if (vert_map.find(polies[i][j]->verts[k].point) ==
                        vert_map.end()) {
                        vert_map.insert(make_pair(polies[i][j]->verts[k].point,
                                                  vert_map.size()));
                        vert.push_back(-polies[i][j]->verts[k].point[0]);
                        vert.push_back(polies[i][j]->verts[k].point[2]);
                        vert.push_back(polies[i][j]->verts[k].point[1]);
                        vert_idx += 3;
                    }
                    if (norm_map.find(polies[i][j]->verts[k].norm) ==
                        norm_map.end()) {
                        norm_map.insert(make_pair(polies[i][j]->verts[k].norm,
                                                  norm_map.size()));
                        norm.push_back(-polies[i][j]->verts[k].norm[0]);
                        norm.push_back(polies[i][j]->verts[k].norm[2]);
                        norm.push_back(polies[i][j]->verts[k].norm[1]);
                        norm_idx += 3;
                    }
                    if (uv_map.find(make_pair(polies[i][j]->verts[k].u,
                                              polies[i][j]->verts[k].v)) ==
                        uv_map.end()) {
                        uv_map.insert(
                            make_pair(make_pair(polies[i][j]->verts[k].u,
                                                polies[i][j]->verts[k].v),
                                      uv_map.size()));
                        uv.push_back(polies[i][j]->verts[k].u);
                        uv.push_back(1.0f - polies[i][j]->verts[k].v);
                        uv_idx += 2;
                    }
                    count += 3;
                }
            }
            vert.resize(vert_idx);
            norm.resize(norm_idx);
            uv.resize(uv_idx);
            ref.resize(count);
            count = 0;
            for (unsigned int j = 0; j < polies[i].size(); j++) {
                for (int k = polies[i][j]->verts.size() - 1; k >= 0; k--) {
                    ref[count] = vert_map[polies[i][j]->verts[k].point];
                    ref[count + 1] = norm_map[polies[i][j]->verts[k].norm];
                    ref[count + 2] = uv_map[make_pair(polies[i][j]->verts[k].u,
                                                      polies[i][j]->verts[k].v)];
                    count += 3;
                }
            }
            add_refs(mesh, name, ref, sizes, &node, i);
        }
    }
    pugi::xml_node pos = mesh.prepend_child("source");
    pos.append_attribute("id") = (name + "-position").c_str();
    pugi::xml_node pos_float_array = pos.append_child("float_array");
    pos_float_array.append_attribute("id") = (name + "-position-array").c_str();
    pos_float_array.text().set(write_float_array(vert).c_str());
    pos_float_array.append_attribute(
        "count") = std::to_string(vert.size()).c_str();
    add_accessor(pos, name + "-position-array", vert.size() / 3);

    pugi::xml_node norms = mesh.insert_child_after("source", pos);
    norms.append_attribute("id") = (name + "-normals").c_str();
    pugi::xml_node norms_float_array = norms.append_child("float_array");
    norms_float_array.append_attribute("id") = (name + "-normals-array").c_str();
    norms_float_array.text().set(write_float_array(norm).c_str());
    norms_float_array.append_attribute(
        "count") = std::to_string(norm.size()).c_str();
    add_accessor(norms, name + "-normals-array", norm.size() / 3);

    pugi::xml_node verts = mesh.insert_child_after("vertices", norms);
    verts.append_attribute("id") = (name + "-vertex").c_str();
    pugi::xml_node vert_input = verts.append_child("input");
    vert_input.append_attribute("semantic") = "POSITION";
    vert_input.append_attribute(
        "source") = (string("#") + name + "-position").c_str();
    pugi::xml_node uvs = mesh.insert_child_after("source", norms);
    uvs.append_attribute("id") = (name + "-uv").c_str();
    pugi::xml_node uvs_float_array = uvs.append_child("float_array");
    uvs_float_array.append_attribute("id") = (name + "-uv-array").c_str();
    uvs_float_array.text().set(write_float_array(uv).c_str());
    uvs_float_array.append_attribute("count") = std::to_string(uv.size()).c_str();
    add_accessor(uvs, name + "-uv-array", uv.size() / 2, true);

    return result;
}

void
saver_t::add_refs(pugi::xml_node &mesh, string name, vector< int > refs,
                   vector< int > sizes, pugi::xml_node *node, int texture)
{
    pugi::xml_node polylist;
    bool tri = true;
    for (unsigned int i = 0; i < sizes.size(); i++) {
        if (sizes[i] != 3) {
            tri = false;
            break;
        }
    }
    if (tri) {
        polylist = mesh.append_child("triangles");
    }
    else {
        polylist = mesh.append_child("polylist");
    }
    if (texture > -1 && texture < num_textures) {
        polylist.append_attribute(
            "material") = add_material(texture, *node).c_str();
    }
    pugi::xml_node vert, norm, uv;
    vert = polylist.append_child("input");
    vert.append_attribute("offset") = "0";
    vert.append_attribute("semantic") = "VERTEX";
    vert.append_attribute("source") = (string("#") + name + "-vertex").c_str();
    if (texture < num_textures + 1) {
        norm = polylist.append_child("input");
        norm.append_attribute("offset") = "1";
        norm.append_attribute("semantic") = "NORMAL";
        norm.append_attribute(
            "source") = (string("#") + name + "-normals").c_str();
    }
    if (texture > -1) {
        uv = polylist.append_child("input");
        if (texture < num_textures + 1) {
            uv.append_attribute("offset") = "2";
        }
        else {
            uv.append_attribute("offset") = "1";
        }
        uv.append_attribute("semantic") = "TEXCOORD";
        uv.append_attribute("source") = (string("#") + name + "-uv").c_str();
    }
    if (!tri) {
        pugi::xml_node vcount = polylist.append_child("vcount");
        vcount.text().set(write_int_array(sizes).c_str());
    }

    pugi::xml_node p = polylist.append_child("p");
    p.text().set(write_int_array(refs).c_str());
    polylist.append_attribute("count") = std::to_string(sizes.size()).c_str();
}

void
saver_t::add_turret_fps()
{
    pugi::xml_node element;
    stringstream name;
    pof::model::turret_t *turret;
    pugi::xml_node helper;
    for (int i = 0; i < model->GetTurretCount(); i++) {
        turret = &model->Turret(i);
        helper = find_helper(subobjs[turret->sobj_par_phys]);
        if (!helper) {
            helper = scene;
        }
        helper = helper.prepend_child("node");
        name.str("");
        if (turret->sobj_parent == turret->sobj_par_phys) {
            name << "firepoints" << i;
        }
        else {
            name << "multifirepoints" << i;
        }
        helper.append_attribute("id") = name.str().c_str();
        helper.append_attribute("name") = name.str().c_str();
        for (unsigned int j = 0; j < turret->fire_points.size(); j++) {
            name.str("");
            name << model_subobjs[0][turret->sobj_parent].name.c_str() << "-"
                 << setfill('0') << setw(2) << (j + 1);
            element = helper.append_child("node");
            element.append_attribute("id") = name.str().c_str();
            element.append_attribute("name") = name.str().c_str();
            write_transform(element, turret->fire_points[j],
                            turret->turret_normal, { 0, 1, 0 });
        }
    }
}

void
saver_t::add_docks()
{
    pugi::xml_node element;
    pugi::xml_node group;
    stringstream name;
    pof::model::dock_point_t *dockpoint;
    for (int i = 0; i < model->GetDockingCount(); i++) {
        dockpoint = &model->Dock(i);
        name.str("");
        name << "dockpoint" << setfill('0') << setw(2) << (i + 1);
        group = scene.append_child("node");
        group.append_attribute("id") = name.str().c_str();
        group.append_attribute("name") = name.str().c_str();
        docks.push_back(group);

        for (unsigned int j = 0; j < dockpoint->dockpoints.size(); j++) {
            name.str("");
            name << "dockpoint" << setfill('0') << setw(2) << (i + 1) << "-"
                 << setfill('0') << setw(2) << (j + 1);
            element = group.append_child("node");
            element.append_attribute("id") = name.str().c_str();
            element.append_attribute("name") = name.str().c_str();
            write_transform(element, dockpoint->dockpoints[j].point,
                            dockpoint->dockpoints[j].norm, { 0, 1, 0 });
        }
        add_helper(group, dockpoint->properties);
    }
}

void
saver_t::add_thrusters()
{
    pugi::xml_node element;
    stringstream name;
    pof::model::thruster_t *thruster;
    pugi::xml_node helper;
    string engine_name;
    geom::vec3_t< float > offset{}, scale_vec{};
    for (int i = 0; i < model->GetThrusterCount(); i++) {
        helper = pugi::xml_node();
        thruster = &model->Thruster(i);
        engine_name = thruster->properties;
        if (!engine_name.empty() &&
            ascii_istarts_with(engine_name, "$engine_subsystem=")) {
            engine_name = engine_name.substr(engine_name.find("="));
            helper = find_subsystem(engine_name, offset, scale_vec);
        }
        if (!helper) {
            helper = scene;
            scale_vec = { 1, 1, 1 };
        }
        helper = helper.append_child("node");
        helper.append_attribute("id") = "thrusters";
        helper.append_attribute("name") = "thrusters";

        for (unsigned int j = 0; j < thruster->points.size(); j++) {
            element = helper.append_child("node");
            element.append_attribute("id") = "thruster";
            element.append_attribute("name") = "thruster";
            write_transform(element, thruster->points[j].pos - offset,
                            geom::unit_from(thruster->points[j].norm),
                            { 0, 0, 1 }, thruster->points[j].radius,
                            scale_vec[0]);
        }
    }
}

void
saver_t::add_guns()
{
    pugi::xml_node element;
    stringstream name;
    pof::model::slot_t *gunbank;
    pugi::xml_node group;
    int guns = 0;
    int missiles = 0;

    for (int i = 0; i < model->GetWeaponCount(); i++) {
        gunbank = &model->Weapon(i);
        if (gunbank->type == GUN) {
            guns++;
        }
        else if (gunbank->type == MISSILE) {
            missiles++;
        }
        name.str("");
        if (gunbank->type == GUN) {
            name << "gunbank" << setfill('0') << setw(2) << (guns);
        }
        else {
            name << "missilebank" << setfill('0') << setw(2) << (missiles);
        }
        group = scene.append_child("node");
        group.append_attribute("id") = name.str().c_str();
        group.append_attribute("name") = name.str().c_str();
        for (unsigned int j = 0; j < gunbank->muzzles.size(); j++) {
            name.str("");
            if (gunbank->type == GUN) {
                name << "gunbank" << setfill('0') << setw(2) << (guns);
            }
            else {
                name << "missilebank" << setfill('0') << setw(2) << (missiles);
            }
            name << "-" << setfill('0') << setw(2) << (j + 1);
            element = group.append_child("node");
            element.append_attribute("id") = name.str().c_str();
            element.append_attribute("name") = name.str().c_str();
            write_transform(element, gunbank->muzzles[j].point,
                            gunbank->muzzles[j].norm, { 0, 1, 0 });
        }
    }
}

void
saver_t::add_eyes()
{
    for (int i = 0; i < model->GetEyeCount(); i++) {
        pof::model::eye_pos_t &eye = model->Eye(i);
        stringstream name;
        name << "eyepoint" << setfill('0') << setw(2) << (i + 1);
        pugi::xml_node element;
        if (eye.sobj_number == -1) {
            element = scene.append_child("node");
        }
        else {
            element = find_helper(subobjs[eye.sobj_number]).append_child("node");
        }
        element.append_attribute("id") = name.str().c_str();
        element.append_attribute("name") = name.str().c_str();
        write_transform(element, eye.sobj_offset, eye.normal, { 0, 1, 0 });
    }
}

void
saver_t::add_subsystems()
{
    pugi::xml_node element;
    pugi::xml_node translate;
    stringstream name;
    pof::model::special_t *subsys;
    geom::vec3_t< float > scale_vec{};
    for (int i = 0; i < model->GetSpecialCount(); i++) {
        subsys = &model->Special(i);
        name.str("");
        if (subsys->properties.find("$special=subsystem") != string::npos) {
            name << "subsystem";
        }
        else {
            name << "special";
        }
        name << (subsys->name.c_str() + 1);
        element = scene.append_child("node");
        element.append_attribute("id") = name.str().c_str();
        element.append_attribute("name") = name.str().c_str();
        translate = element.append_child("translate");
        translate.append_attribute("sid") = "translate";
        translate.text().set(write_vector3d(subsys->point).c_str());
        add_scale(element, radius_to_scale(subsys->radius));
        specials.push_back(element);
        add_helper(element, subsys->properties);
    }
}

void
saver_t::add_shield()
{
    if (model->GetShldTriCount() == 0) {
        return;
    }
    unordered_map< geom::vec3_t< float >, int, decltype(&geom::hash_of< float >) >
        vert_map(0, geom::hash_of< float >);
    unordered_map< geom::vec3_t< float >, int, decltype(&geom::hash_of< float >) >
        norm_map(0, geom::hash_of< float >);
    int vert_idx = 0, norm_idx = 0;
    pugi::xml_node element = scene.append_child("node");
    element.append_attribute("id") = "shield";
    element.append_attribute("name") = "shield";
    pugi::xml_node temp = element.append_child("instance_geometry");
    temp.append_attribute("url") = "#shield-geometry";
    pugi::xml_node geom = geoms.append_child("geometry");
    geom.append_attribute("id") = "shield-geometry";
    geom.append_attribute("name") = "shield-geometry";
    vector< float > vert, norm;
    vector< int > ref, size;
    pof::model::shield_triangle_t tri;
    for (int i = 0; i < model->GetShldTriCount(); i++) {
        tri = model->ShldTri(i);
        if (norm_map.find(tri.face_normal) == norm_map.end()) {
            norm_map.insert(make_pair(tri.face_normal, norm_map.size()));
            norm.push_back(-tri.face_normal[0]);
            norm.push_back(tri.face_normal[2]);
            norm.push_back(tri.face_normal[1]);
        }
        norm_idx = norm_map[tri.face_normal];

        for (int j = 2; j >= 0; j--) {
            if (vert_map.find(tri.corners[j]) == vert_map.end()) {
                vert_map.insert(make_pair(tri.corners[j], vert_map.size()));
                vert.push_back(-tri.corners[j][0]);
                vert.push_back(tri.corners[j][2]);
                vert.push_back(tri.corners[j][1]);
            }
            vert_idx = vert_map[tri.corners[j]];
            ref.push_back(vert_idx);
            ref.push_back(norm_idx);
        }
        size.push_back(3);
    }
    pugi::xml_node mesh = geom.append_child("mesh");
    add_refs(mesh, "shield", ref, size);
    pugi::xml_node pos = mesh.prepend_child("source");
    pos.append_attribute("id") = "shield-position";
    pugi::xml_node pos_float_array = pos.append_child("float_array");
    pos_float_array.append_attribute("id") = "shield-position-array";
    pos_float_array.text().set(write_float_array(vert).c_str());
    pos_float_array.append_attribute(
        "count") = std::to_string(vert.size()).c_str();
    add_accessor(pos, "shield-position-array", vert.size() / 3);

    pugi::xml_node norms = mesh.insert_child_after("source", pos);
    norms.append_attribute("id") = "shield-normals";
    pugi::xml_node norms_float_array = norms.append_child("float_array");
    norms_float_array.append_attribute("id") = "shield-normals-array";
    norms_float_array.text().set(write_float_array(norm).c_str());
    norms_float_array.append_attribute(
        "count") = std::to_string(norm.size()).c_str();
    add_accessor(norms, "shield-normals-array", norm.size() / 3);

    pugi::xml_node verts = mesh.insert_child_after("vertices", norms);
    verts.append_attribute("id") = "shield-vertex";
    pugi::xml_node vert_input = verts.append_child("input");
    vert_input.append_attribute("semantic") = "POSITION";
    vert_input.append_attribute("source") = "#shield-position";
}

void
saver_t::add_paths()
{
    pof::model::path_t *path;
    pugi::xml_node element;
    pugi::xml_node translate;
    pugi::xml_node helper;
    stringstream name;
    geom::vec3_t< float > offset{ 0, 0, 0 };
    geom::vec3_t< float > scale_vec{};
    for (int i = 0; i < model->GetPathCount(); i++) {
        path = &model->Path(i);
        helper = find_subsystem(path->parent, offset, scale_vec);
        if (!helper) {
            helper = find_dockpoint(i, offset);
        }
        if (!helper) {
            helper = scene;
        }
        name.str("");
        name << (path->name.c_str() + 1);
        helper = helper.append_child("node");
        helper.append_attribute("id") = name.str().c_str();
        helper.append_attribute("name") = name.str().c_str();
        for (unsigned int j = 0; j < path->verts.size(); j++) {
            name.str("");
            name << (path->name.c_str() + 1) << "-" << setw(2) << setfill('0')
                 << (j + 1);
            element = helper.append_child("node");
            element.append_attribute("id") = name.str().c_str();
            element.append_attribute("name") = name.str().c_str();
            translate = element.append_child("translate");
            translate.append_attribute("sid") = "translate";
            translate.text().set(
                write_vector3d(path->verts[j].pos - offset, scale_vec).c_str());
            add_scale(element, radius_to_scale(path->verts[j].radius), scale_vec);
        }
    }
}

void
saver_t::add_glows()
{
    pof::model::glow_array_t glows;
    pof::model::thrust_glow_t glow;
    string name;
    pugi::xml_node element;
    pugi::xml_node glowpoint;
    pugi::xml_node trans;

    for (int i = 0; i < model->GetLightCount(); i++) {
        glows = model->Light(i);
        element = find_helper(subobjs[glows.obj_parent]).append_child("node");
        element.append_attribute("id") = "glowbank";
        element.append_attribute("name") = "glowbank";
        std::stringstream fields;
        fields << glows.properties;
        fields << endl << "type=" << glows.type;
        fields << endl << "on=" << glows.on_time;
        fields << endl << "off=" << glows.off_time;
        fields << endl << "displacement=" << glows.disp_time;
        fields << endl << "lod=" << glows.LOD;
        for (unsigned int j = 0; j < glows.lights.size(); j++) {
            glow = glows.lights[j];
            glowpoint = element.append_child("node");
            glowpoint.append_attribute("id") = "glowpoint";
            glowpoint.append_attribute("name") = "glowpoint";
            add_scale(glowpoint, radius_to_scale(glow.radius));
            trans = glowpoint.append_child("translate");
            trans.append_attribute("sid") = "translate";
            trans.text().set(write_vector3d(glow.pos).c_str());
        }
        add_helper(element, fields.str());
    }
}

void
saver_t::add_insignia()
{
    unordered_map< geom::vec3_t< float >, int, decltype(&geom::hash_of< float >) >
        vert_map(0, geom::hash_of< float >);
    unordered_map< pair< float, float >, int > uv_map;
    int vert_idx = 0, uv_idx = 0;
    vector< int > counts(model->GetLODCount(), 1);

    pof::model::insig_t insignia;
    stringstream name;
    pugi::xml_node element;
    pugi::xml_node translate;
    pof::model::insig_face_t face;
    for (int i = 0; i < model->GetInsigniaCount(); i++) {
        insignia = model->Insignia(i);
        name.str("");
        name << "insigLOD" << setfill('0') << setw(2) << insignia.lod + 1 << "-"
             << setfill('0') << setw(2) << counts[insignia.lod];
        counts[insignia.lod]++;
        element = scene.append_child("node");
        element.append_attribute("id") = name.str().c_str();
        element.append_attribute("name") = name.str().c_str();
        translate = element.append_child("translate");
        translate.text().set(write_vector3d(insignia.offset).c_str());

        pugi::xml_node temp = element.append_child("instance_geometry");
        temp.append_attribute(
            "url") = (string("#") + name.str().c_str() + "-geometry").c_str();
        pugi::xml_node geom = geoms.append_child("geometry");
        geom.append_attribute("id") = (name.str() + "-geometry").c_str();
        geom.append_attribute("name") = (name.str() + "-geometry").c_str();
        vector< float > vert, uv;
        vector< int > ref, size;
        vert_map.clear();
        uv_map.clear();
        for (unsigned int face_idx = 0; face_idx < insignia.faces.size();
             face_idx++) {
            face = insignia.faces[face_idx];
            for (int j = 2; j >= 0; j--) {
                if (vert_map.find(face.verts[j]) == vert_map.end()) {
                    vert_map.insert(make_pair(face.verts[j], vert_map.size()));
                    vert.push_back(-face.verts[j][0]);
                    vert.push_back(face.verts[j][2]);
                    vert.push_back(face.verts[j][1]);
                }
                vert_idx = vert_map[face.verts[j]];
                if (uv_map.find(make_pair(face.u[j], face.v[j])) ==
                    uv_map.end()) {
                    uv_map.insert(make_pair(make_pair(face.u[j], face.v[j]),
                                            uv_map.size()));
                    uv.push_back(face.u[j]);
                    uv.push_back(1.0 - face.v[j]);
                }
                uv_idx = uv_map[make_pair(face.u[j], face.v[j])];

                ref.push_back(vert_idx);
                ref.push_back(uv_idx);
            }
            size.push_back(3);
        }
        pugi::xml_node mesh = geom.append_child("mesh");
        add_refs(mesh, name.str().c_str(), ref, size, NULL, num_textures + 1);
        pugi::xml_node pos = mesh.prepend_child("source");
        pos.append_attribute("id") = (name.str() + "-position").c_str();
        pugi::xml_node pos_float_array = pos.append_child("float_array");
        pos_float_array.append_attribute(
            "id") = (name.str() + "-position-array").c_str();
        pos_float_array.text().set(write_float_array(vert).c_str());
        pos_float_array.append_attribute(
            "count") = std::to_string(vert.size()).c_str();
        add_accessor(pos, (name.str() + "-position-array").c_str(),
                     vert.size() / 3);

        pugi::xml_node uvs = mesh.insert_child_after("source", pos);
        uvs.append_attribute("id") = (name.str() + "-uv").c_str();
        pugi::xml_node uvs_float_array = uvs.append_child("float_array");
        uvs_float_array.append_attribute(
            "id") = (name.str() + "-uv-array").c_str();
        uvs_float_array.text().set(write_float_array(uv).c_str());
        uvs_float_array.append_attribute(
            "count") = std::to_string(uv.size()).c_str();
        add_accessor(uvs, (name.str() + "-uv-array").c_str(), uv.size() / 2,
                     true);

        pugi::xml_node verts = mesh.insert_child_after("vertices", uvs);
        verts.append_attribute("id") = (name.str() + "-vertex").c_str();
        pugi::xml_node vert_input = verts.append_child("input");
        vert_input.append_attribute("semantic") = "POSITION";
        vert_input.append_attribute(
            "source") = (string("#") + name.str().c_str() + "-position").c_str();
    }
}

void
saver_t::add_center_of_mass()
{
    const geom::vec3_t< float > &com = model->GetCenterOfMass();
    if (com == geom::vec3_t< float >{})
        return;
    pugi::xml_node center_of_mass = scene.append_child("node");
    if (center_of_mass) {
        center_of_mass.append_attribute("id") = "com";
        center_of_mass.append_attribute("name") = "com";
        pugi::xml_node translate = center_of_mass.append_child("translate");
        if (translate) {
            translate.append_attribute("sid") = "translate";
            translate.text().set(write_vector3d(com).c_str());
        }
    }
}

void
saver_t::add_autocentering()
{
    const geom::vec3_t< float > &acen = model->GetAutoCenter();
    if (acen == geom::vec3_t< float >{})
        return;
    pugi::xml_node autocentering = scene.append_child("node");
    if (autocentering) {
        autocentering.append_attribute("id") = "acen";
        autocentering.append_attribute("name") = "acen";
        pugi::xml_node translate = autocentering.append_child("translate");
        if (translate) {
            translate.append_attribute("sid") = "translate";
            translate.text().set(write_vector3d(acen).c_str());
        }
    }
}

void
saver_t::add_mass()
{
    pugi::xml_node mass = scene.append_child("node");
    if (mass) {
        mass.append_attribute("id") = "mass";
        mass.append_attribute("name") = "mass";
        mass = mass.append_child("node");
        if (mass) {
            stringstream stream;
            stream << model->GetMass();
            mass.append_attribute("id") = stream.str().c_str();
            mass.append_attribute("name") = stream.str().c_str();
        }
    }
}

void
saver_t::add_moment_of_inertia()
{
    std::vector< float > numbers(9, 0);
    model->GetMOI(numbers);
    std::stringstream stream;
    bool calculated = false;
    for (int i = 0; i < 9; i++) {
        stream << numbers[i] << ",";
        if (numbers[i] != 0) {
            calculated = true;
        }
    }
    // let's not bother saving a heap of zeroes.
    if (calculated) {
        pugi::xml_node moi = scene.append_child("node");
        if (moi) {
            moi.append_attribute("id") = "moi";
            moi.append_attribute("name") = "moi";
            moi = moi.append_child("node");
            if (moi) {
                moi.append_attribute("id") = stream.str().c_str();
                moi.append_attribute("name") = stream.str().c_str();
            }
        }
    }
}

string
saver_t::add_material(int idx, pugi::xml_node &node)
{
    pugi::xml_node instance = find_node(node, "technique_common");
    instance = instance.append_child("instance_material");
    instance.append_attribute("symbol") = (model->Texture(idx) + "-mat").c_str();
    instance.append_attribute(
        "target") = (string("#") + model->Texture(idx) + "-mat").c_str();
    instance = instance.append_child("bind_vertex_input");
    instance.append_attribute("input_semantic") = "TEXCOORD";
    instance.append_attribute("input_set") = "1";
    instance.append_attribute("semantic") = "CHANNEL1";

    return string(model->Texture(idx) + "-mat");
}

void
filter_string(std::string &base, const std::string &property)
{
    size_t start = base.find(property);
    if (start == string::npos) {
        return;
    }
    size_t end = base.find("\n", start);
    if (end == string::npos) {
        base.erase(start);
    }
    else {
        base.erase(start, end - start + 1);
    }
}

pugi::xml_node
saver_t::add_helper(pugi::xml_node &element, string properties)
{
    if (export_helpers) {
        pugi::xml_node helper = find_helper(element);
        if (properties.size() > 0 && strlen(properties.c_str()) > 0) {
            if (!helper) {
                helper = element.append_child("node");
                helper.append_attribute("id") = "helper";
                helper.append_attribute("name") = "helper";
            }
            pugi::xml_node props;
            stringstream temp;

            string result;
            string properti;
            string previous;
            filter_string(properties, "$rotate");
            filter_string(properties, "$uvec");
            filter_string(properties, "$fvec");
            trim_extra_spaces(properties);

            if (props_as_helpers) {
                props = helper.append_child("node");
                props.append_attribute("id") = "properties";
                props.append_attribute("name") = "properties";
                result = properties;
                temp.str(result.c_str());
                while (!temp.eof()) {
                    temp >> properti;
                    if (ascii_iequals(properti, previous)) {
                        add_property(props, properti.c_str());
                    }
                    previous = properti;
                }
            }
            else {
                props = element.append_child("extra").append_child("technique");
                props.append_attribute("profile") = "FCOLLADA";
                props = props.append_child("user_properties");
                props.text().set(properties.c_str());
            }
        }
        return helper;
    }
    return pugi::xml_node();
}

void
saver_t::add_property(pugi::xml_node &props, const char *prop)
{
    pugi::xml_node current_prop;
    current_prop = props.append_child("node");
    current_prop.append_attribute("id") = prop;
    current_prop.append_attribute("name") = prop;
}

pugi::xml_node
saver_t::find_subsystem(string name, geom::vec3_t< float > &offset,
                         geom::vec3_t< float > &scale)
{
    pugi::xml_node answer;
    offset = { 0, 0, 0 };
    scale = { 1, 1, 1 };
    for (unsigned int i = 0; i < subobjs.size(); i++) {
        if (ascii_iequals(model->SOBJ(i).name, name)) {
            offset = relative_to_absolute({ 0, 0, 0 }, &model->SOBJ(i),
                                          model_subobjs);
            answer = subobjs[i];
            break;
        }
    }
    if (!answer) {
        for (int i = 0; i < model->GetSpecialCount(); i++) {
            if (ascii_iequals(model->Special(i).name, name)) {
                offset = model->Special(i).point;
                scale = radius_to_scale(model->Special(i).radius);
                answer = specials[i];
                break;
            }
        }
    }
    if (!answer) {
        if (name[0] != '$') {
            name.insert(0, "$");
        }
        else if (name[0] == '$') {
            name.erase(0, 1);
        }
        for (unsigned int i = 0; i < subobjs.size(); i++) {
            if (ascii_iequals(model->SOBJ(i).name, name)) {
                offset = relative_to_absolute({ 0, 0, 0 }, &model->SOBJ(i),
                                              model_subobjs);
                answer = subobjs[i];
                break;
            }
        }
        if (!answer) {
            for (int i = 0; i < model->GetSpecialCount(); i++) {
                if (ascii_iequals(model->Special(i).name, name)) {
                    offset = model->Special(i).point;
                    scale = radius_to_scale(model->Special(i).radius);
                    answer = specials[i];
                    break;
                }
            }
        }
    }
    return find_helper(answer);
}

pugi::xml_node
saver_t::find_helper(pugi::xml_node &element)
{
    if (!element)
        return element;
    pugi::xml_node helper = element.find_child_by_attribute("node", "id",
                                                            "helper");
    if (helper)
        return helper;
    helper = element.append_child("node");
    helpers.push_back(helper);
    helper.append_attribute("id") = "helper";
    helper.append_attribute("name") = "helper";
    return helper;
}

pugi::xml_node
saver_t::find_dockpoint(int idx, geom::vec3_t< float > &offset)
{
    offset = { 0, 0, 0 };
    for (unsigned int i = 0; i < docks.size(); i++) {
        for (unsigned int j = 0; j < model->Dock(i).paths.size(); j++) {
            if (model->Dock(i).paths[j] == idx) {
                if (model->Dock(i).dockpoints.size() > 0) {
                    //offset = model->Dock(i).dockpoints[0].point;
                }
                return find_helper(docks[i]);
            }
        }
    }
    return pugi::xml_node();
}

void
add_accessor(pugi::xml_node element, string source, int count, bool uv)
{
    pugi::xml_node accessor =
        element.append_child("technique_common").append_child("accessor");
    accessor.append_attribute("count") = std::to_string(count).c_str();
    accessor.append_attribute("source") = (string("#") + source).c_str();
    if (uv) {
        accessor.append_attribute("stride") = "2";
        add_param(accessor, "S");
        add_param(accessor, "T");
    }
    else {
        accessor.append_attribute("stride") = "3";
        add_param(accessor, "X");
        add_param(accessor, "Y");
        add_param(accessor, "Z");
    }
}

void
add_param(pugi::xml_node accessor, string name)
{
    pugi::xml_node temp = accessor.append_child("param");
    temp.append_attribute("type") = "float";
    temp.append_attribute("name") = name.c_str();
}

string
write_vector3d(geom::vec3_t< float > vec, geom::vec3_t< float > scale)
{
    stringstream output;
    output << -vec[0] / scale[0] << " " << vec[2] / scale[2] << " "
           << vec[1] / scale[1];
    return string(output.str().c_str());
}

void
saver_t::write_transform(pugi::xml_node &element,
                          const geom::vec3_t< float > &offset,
                          const geom::vec3_t< float > &norm,
                          const geom::vec3_t< float > &base, float scale,
                          float external_scale)
{
    write_transform_binormal(element, offset, norm, { 1, 0, 0 }, base, scale,
                             external_scale);
}

void
saver_t::write_transform_binormal(pugi::xml_node &element,
                                   const geom::vec3_t< float > &offset,
                                   const geom::vec3_t< float > &norm,
                                   const geom::vec3_t< float > &binorm,
                                   const geom::vec3_t< float > &base, float scale,
                                   float external_scale)
{
    element = element.append_child("matrix");
    element.append_attribute("sid") = "matrix";
    int order[3] = { 0, 2, 1 };
    geom::vec3_t< float > one(geom::unit_from(norm)),
        two(geom::unit_from(binorm)), three{};
    if (std::fabs(geom::dot(one, two)) > 0.9) {
        two = { 0, 1, 0 };
    }
    two = geom::unit_from(two - geom::dot(one, two) * one);
    three = geom::cross(one, two);
    const geom::vec3_t< float > *columns[3];
    if (base[0]) {
        columns[0] = &one;
        columns[1] = &two;
        columns[2] = &three;
    }
    else if (base[1]) {
        columns[1] = &one;
        columns[0] = &two;
        columns[2] = &three;
    }
    else {
        columns[2] = &one;
        columns[1] = &two;
        columns[0] = &three;
    }
    stringstream output;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            float value = scale * (*columns[order[j]])[order[i]] / external_scale;
            if (order[i] == 0) {
                value = -value;
            }
            if (order[j] == 0) {
                value = -value;
            }
            output << value;
            output << " ";
        }
        if (order[i] == 0) {
            output << -offset[order[i]] / external_scale;
        }
        else {
            output << offset[order[i]] / external_scale;
        }
        output << " ";
    }
    output << "0 0 0 1";
    element.text().set(output.str().c_str());
}

geom::vec3_t< float >
radius_to_scale(float radius)
{
    return { radius, radius, radius };
}

void
add_scale(pugi::xml_node element, geom::vec3_t< float > scale,
          geom::vec3_t< float > parent_scale)
{
    element = element.append_child("scale");
    element.append_attribute("sid") = "scale";
    scale[0] = -scale[0];
    element.text().set(write_vector3d(scale, parent_scale).c_str());
}

void
trim_extra_spaces(std::string &s)
{
    if (s.empty()) {
        return;
    }
    string::iterator it, jt;
    jt = s.begin();
    for (it = jt; it < s.end() && isspace(*it); ++it)
        ;
    if (it == s.end()) {
        s.clear();
        return;
    }
    *jt = *it;
    ++it;
    for (; it < s.end(); ++it) {
        if (!(isspace(*it) && isspace(*jt))) {
            ++jt;
            if (*it == '\r' || *it == '\n') {
                *jt = '\n';
            }
            else if (isspace(*it)) {
                *jt = ' ';
            }
            else {
                *jt = *it;
            }
        }
        else if (*it == '\r' || *it == '\n') {
            *jt = '\n';
        }
    }
    if (isspace(*jt)) {
        jt--;
    }
    s.resize(jt - s.begin() + 1);
}

std::string
get_name(const pugi::xml_node &element)
{
    std::string name = element.attribute("name").as_string();
    if (name.empty()) {
        name = element.attribute("id").as_string();
    }
    return name;
}

} // namespace pof::dae
