// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format data structure functions

#include <cfloat>

#include <model/file.hh>
#include <model/types.hh>
#include <geometry/transform.hh>

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace {

inline bool
stricmp(std::string_view lhs, std::string_view rhs)
{
    return std::ranges::equal(
        lhs, rhs, {},
        static_cast<int(*)(int)>(tolower),
        static_cast<int(*)(int)>(tolower));
}

}

namespace pof::model {

void
sobj_t::Transform(model_t &model, int idx, const geom::transform_t &transform,
                    const geom::vec3_t< float > &translation,
                    bool transform_pivot, bool fixed_pivot)
{
    if (parent_sobj == -1) {
        fixed_pivot = true;
    }
    TransformBefore(model, idx);
    TransformAfter(model, idx, transform, translation, transform_pivot,
                   fixed_pivot);
}

void
sobj_t::TransformBefore(model_t &model, int idx)
{
    geom::vec3_t< float > global_offset(-1.0f * model.OffsetFromParent(idx));
    geom::transform_t transform = geom::identity_mat3< float >();
    // Child subobjects:
    for (int i = 0; i < model.GetSOBJCount(); i++) {
        sobj_t &other = model.SOBJ(i);
        if (other.parent_sobj == idx) {
            other.TransformBefore(model, i);
        }
    }
    // Paths:
    for (int i = 0; i < model.GetPathCount(); i++) {
        path_t &path = model.Path(i);
        if (!path.parent.empty() &&
            (stricmp(path.parent, name) ||
             (path.parent.size() > 1 &&
              stricmp(path.parent.substr(1), name)) ||
             (name.size() > 1 && stricmp(path.parent, name.substr(1))))) {
            path.Transform(transform, global_offset);
        }
    }
    // Glowpoints:
    for (int i = 0; i < model.GetLightCount(); i++) {
        glow_array_t &lights = model.Light(i);
        if (lights.obj_parent == idx) {
            lights.Transform(transform, global_offset);
        }
    }
}

void
sobj_t::TransformAfter(model_t &model, int idx,
                         const geom::transform_t &transform,
                         const geom::vec3_t< float > &translation,
                         bool transform_pivot, bool fixed_pivot)
{
    // TODO: uvec, fvec
    // TODO: rotation axis...
    geom::vec3_t< float > subtranslation = translation;
    if (transform_pivot) {
        offset = transform * offset;
    }
    if (!fixed_pivot) {
        offset += subtranslation;
        subtranslation = geom::vec3_t< float >{};
    }
    geom::vec3_t< float > global_offset(model.OffsetFromParent(idx));
    bool should_reverse = boost::qvm::determinant(transform) < 0.0f;
    header_data header = model.get_header();

    if (!polygons.empty()) {
        bounding_box_min_point = geom::vec3_t< float >{ FLT_MAX, FLT_MAX,
                                                        FLT_MAX };
        bounding_box_max_point = geom::vec3_t< float >{ -FLT_MAX, -FLT_MAX,
                                                        -FLT_MAX };
        radius = 0.0f;
    }
    for (std::vector< polygon_t >::iterator it = polygons.begin();
         it < polygons.end(); ++it) {
        it->norm = geom::safe_unit_from(transform * it->norm);
        it->centeroid = transform * it->centeroid + subtranslation;
        for (std::vector< vertex_t >::iterator jt = it->verts.begin();
             jt < it->verts.end(); ++jt) {
            jt->point = transform * jt->point + subtranslation;
            geom::expand_bounds(bounding_box_min_point, bounding_box_max_point,
                                jt->point);
            float point_radius = geom::mag(jt->point);
            if (point_radius > radius) {
                radius = point_radius;
            }
            // N.B.: Only expands global bounding boxes and radius.
            float point_global_radius = geom::mag(jt->point + global_offset);
            if (point_global_radius > header.max_radius) {
                header.max_radius = point_global_radius;
            }
            geom::expand_bounds(header.min_bounding, header.max_bounding,
                                jt->point + global_offset);
            jt->norm = geom::safe_unit_from(transform * jt->norm);
        }
        if (should_reverse) {
            std::reverse(it->verts.begin(), it->verts.end());
        }
    }
    model.set_header(header);
    // So OffsetFromParent works correctly.
    model.SOBJ(idx) = *this;
    // Child subobjects:
    for (int i = 0; i < model.GetSOBJCount(); i++) {
        sobj_t &other = model.SOBJ(i);
        if (other.parent_sobj == idx) {
            other.TransformAfter(model, i, transform, subtranslation, true,
                                 false);
        }
    }
    // Turrets:
    for (int i = 0; i < model.GetTurretCount(); i++) {
        turret_t &turret = model.Turret(i);
        if (turret.sobj_par_phys == idx) {
            turret.Transform(transform, subtranslation);
        }
    }
    // Eyepoints:
    for (int i = 0; i < model.GetEyeCount(); i++) {
        eye_pos_t &eye = model.Eye(i);
        if (eye.sobj_number == idx) {
            eye.Transform(transform, subtranslation);
        }
    }
    // Paths:
    for (int i = 0; i < model.GetPathCount(); i++) {
        path_t &path = model.Path(i);
        if (!path.parent.empty() &&
            (stricmp(path.parent, name) ||
             (path.parent.size() > 1 &&
              stricmp(path.parent.substr(1), name)) ||
             (name.size() > 1 && stricmp(path.parent, name.substr(1))))) {
            path.Transform(transform, subtranslation + global_offset);
        }
    }
    // Glowpoints:
    for (int i = 0; i < model.GetLightCount(); i++) {
        glow_array_t &lights = model.Light(i);
        if (lights.obj_parent == idx) {
            lights.Transform(transform, subtranslation + global_offset);
        }
    }
    model.SetObjectChanged(idx);
}

void
turret_t::Transform(const geom::transform_t &transform,
                      const geom::vec3_t< float > &translation)
{
    turret_normal = geom::safe_unit_from(transform * turret_normal);
    for (std::vector< geom::vec3_t< float > >::iterator it = fire_points.begin();
         it < fire_points.end(); ++it) {
        *it = transform * *it + translation;
    }
}

void
eye_pos_t::Transform(const geom::transform_t &transform,
                       const geom::vec3_t< float > &translation)
{
    sobj_offset = transform * sobj_offset + translation;
    normal = geom::safe_unit_from(transform * normal);
}

void
glow_array_t::Transform(const geom::transform_t &transform,
                          const geom::vec3_t< float > &translation)
{
    for (std::vector< thrust_glow_t >::iterator it = lights.begin();
         it < lights.end(); ++it) {
        it->Transform(transform, translation);
    }
}

void
thruster_t::Transform(const geom::transform_t &transform,
                        const geom::vec3_t< float > &translation)
{
    for (std::vector< thrust_glow_t >::iterator it = points.begin();
         it < points.end(); ++it) {
        it->Transform(transform, translation);
    }
}

void
thrust_glow_t::Transform(const geom::transform_t &transform,
                           const geom::vec3_t< float > &translation)
{
    float norm_before, norm_after;
    pos = transform * pos + translation;
    norm_before = geom::mag(norm);
    norm = transform * norm;
    norm_after = geom::mag(norm);
    norm = geom::safe_unit_from(norm);
    if (norm_after > 1e-5) {
        radius *= sqrt(std::fabs(boost::qvm::determinant(transform) / norm_after *
                                 norm_before));
    }
    else {
        radius *= pow(std::fabs(boost::qvm::determinant(transform)), 1.0f / 3);
    }
}

void
insig_t::Transform(const geom::transform_t &transform,
                     const geom::vec3_t< float > &translation)
{
    offset = transform * offset + translation;
    for (std::vector< insig_face_t >::iterator it = faces.begin();
         it < faces.end(); ++it) {
        it->Transform(transform, geom::vec3_t< float >{});
    }
    generator.Transform(transform, translation);
}

void
insig_generator_t::Transform(const geom::transform_t &transform,
                               const geom::vec3_t< float > &translation)
{
    pos = transform * pos + translation;
    forward = geom::safe_unit_from(transform * forward);
    up = geom::safe_unit_from(transform * up);
}

void
insig_face_t::Transform(const geom::transform_t &transform,
                          const geom::vec3_t< float > &translation)
{
    for (int i = 0; i < 3; i++) {
        verts[i] = transform * verts[i] + translation;
    }
    if (boost::qvm::determinant(transform) < 0.0f) {
        std::reverse(verts, verts + 3);
    }
}

void
path_t::Transform(const geom::transform_t &transform,
                    const geom::vec3_t< float > &translation)
{
    for (std::vector< pvert_t >::iterator it = verts.begin(); it < verts.end();
         ++it) {
        it->Transform(transform, translation);
    }
}

void
pvert_t::Transform(const geom::transform_t &transform,
                     const geom::vec3_t< float > &translation)
{
    pos = transform * pos + translation;
    radius *= pow(std::fabs(boost::qvm::determinant(transform)), 1.0f / 3);
}

void
dock_point_t::Transform(model_t &model, const geom::transform_t &transform,
                          const geom::vec3_t< float > &translation)
{
    for (std::vector< hardpoint_t >::iterator it = dockpoints.begin();
         it < dockpoints.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< int >::iterator it = paths.begin(); it < paths.end();
         ++it) {
        if (*it < model.GetPathCount() && *it >= 0) {
            model.Path(*it).Transform(transform, translation);
        }
    }
}

void
shield_triangle_t::Transform(model_t &model,
                               const geom::transform_t &transform,
                               const geom::vec3_t< float > &translation)
{
    face_normal = geom::safe_unit_from(transform * face_normal);
    header_data header = model.get_header();
    for (int i = 0; i < 3; i++) {
        corners[i] = transform * corners[i] + translation;
        geom::expand_bounds(header.min_bounding, header.max_bounding, corners[i]);
    }
    if (boost::qvm::determinant(transform) < 0.0f) {
        std::reverse(corners, corners + 3);
    }
    model.set_header(header);
}

void
hardpoint_t::Transform(const geom::transform_t &transform,
                         const geom::vec3_t< float > &translation)
{
    norm = geom::safe_unit_from(transform * norm);
    point = transform * point + translation;
}

void
slot_t::Transform(const geom::transform_t &transform,
                    const geom::vec3_t< float > &translation)
{
    for (std::vector< hardpoint_t >::iterator it = muzzles.begin();
         it < muzzles.end(); ++it) {
        it->Transform(transform, translation);
    }
}

void
special_t::Transform(model_t &model, const geom::transform_t &transform,
                       const geom::vec3_t< float > &translation)
{
    point = transform * point + translation;
    radius *= pow(std::fabs(boost::qvm::determinant(transform)), 1.0f / 3);
    for (int i = 0; i < model.GetPathCount(); i++) {
        path_t &path = model.Path(i);
        if (!path.parent.empty() &&
            (stricmp(path.parent, name) ||
             (path.parent.size() > 1 && stricmp(path.parent.substr(1), name)) ||
             (name.size() > 1 && stricmp(path.parent, name.substr(1))))) {
            path.Transform(transform, translation);
        }
    }
}

} // namespace pof::model
