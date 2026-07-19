//****************************************************************************
//	pcs_file_dstructs.cpp
//	POF Constructor Suite 2 File Format data structure functions
//****************************************************************************

#include <cfloat>
#include <set>
#include "util/ascii_case.hh"

#include "model/pcs_file.hh"
#include "model/pcs_file_dstructs.hh"
#include "geometry/transform.hh"

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
BF_ReadString(std::istream &in, std::string &retval)
{
    int len;

    in.read((char *)&len, sizeof(int));

    char *str = new char[len + 1];
    in.read(str, len);
    str[len] = '\0';

    retval = str;
    delete[] str;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
BF_WriteString(std::ostream &out, std::string &str)
{
    int len = str.length();

    out.write((char *)&len, sizeof(int));
    out.write(str.c_str(), len);
}
//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_vertex::Read(std::istream &in, int ver)
{
    BFRead(point, geom::vec3_t< float >) BFRead(norm, geom::vec3_t< float >)
        BFRead(u, float) BFRead(v, float) if (ver >= 101)
    {
        BFRead(facet_angle, float)
    }
    else
    {
        facet_angle = -1;
    }
}

void
pcs_vertex::Write(std::ostream &out)
{
    BFWrite(point, geom::vec3_t< float >) BFWrite(norm, geom::vec3_t< float >)
        BFWrite(u, float) BFWrite(v, float) BFWrite(facet_angle, float)
}
//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_polygon::Read(std::istream &in, int ver)
{
    if (ver >= 101)
        BFReadAdvVector(verts) else BFReadVector(verts) BFRead(texture_id, int)
            BFRead(norm, geom::vec3_t< float >)
}

void
pcs_polygon::Write(std::ostream &out)
{
    BFWriteAdvVector(verts) BFWrite(texture_id, int)
        BFWrite(norm, geom::vec3_t< float >)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_sobj::Write(std::ostream &out)
{
    //BF_WriteString
    BFWrite(parent_sobj, int)
        BFWrite(radius_overridden ? radius_override : radius, float)
            BFWrite(offset, geom::vec3_t< float >)
                BFWrite(geometric_center, geom::vec3_t< float >)
                    BFWrite(bounding_box_min_point_overridden
                                ? bounding_box_min_point_override
                                : bounding_box_min_point,
                            geom::vec3_t< float >)
                        BFWrite(bounding_box_max_point_overridden
                                    ? bounding_box_max_point_override
                                    : bounding_box_max_point,
                                geom::vec3_t< float >) BFWriteString(name);
    BFWriteString(properties);
    BFWrite(movement_type, int) BFWrite(movement_axis, int)

        int cnt = polygons.size();
    BFWrite(cnt, int) for (int i = 0; i < cnt; i++) polygons[i].Write(out);
}

void
pcs_sobj::Read(std::istream &in, int ver)
{
    BFRead(parent_sobj, int) BFRead(radius, float) radius_override = radius;
    BFRead(offset, geom::vec3_t< float >)
        BFRead(geometric_center, geom::vec3_t< float >)
            BFRead(bounding_box_min_point, geom::vec3_t< float >)
                bounding_box_min_point_override = bounding_box_min_point;
    BFRead(bounding_box_max_point, geom::vec3_t< float >)
        bounding_box_max_point_override = bounding_box_max_point;
    BFReadString(name);
    BFReadString(properties);
    BFRead(movement_type, int) BFRead(movement_axis, int)

        int cnt;
    BFRead(cnt, int) polygons.resize(cnt);
    for (int i = 0; i < cnt; i++)
        polygons[i].Read(in, ver);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_special::Read(std::istream &in, int ver)
{
    BFReadString(name) BFReadString(properties)
        BFRead(point, geom::vec3_t< float >) BFRead(radius, float)
}

void
pcs_special::Write(std::ostream &out)
{
    BFWriteString(name) BFWriteString(properties)
        BFWrite(point, geom::vec3_t< float >) BFWrite(radius, float)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_slot::Read(std::istream &in, int ver)
{
    BFRead(type, int) BFReadVector(muzzles)
}

void
pcs_slot::Write(std::ostream &out)
{
    BFWrite(type, int) BFWriteVector(muzzles)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_turret::Read(std::istream &in, int ver)
{
    BFRead(type, int) BFRead(sobj_parent, int) BFRead(sobj_par_phys, int)
        BFRead(turret_normal, geom::vec3_t< float >) BFReadVector(fire_points)
}

void
pcs_turret::Write(std::ostream &out)
{
    BFWrite(type, int) BFWrite(sobj_parent, int) BFWrite(sobj_par_phys, int)
        BFWrite(turret_normal, geom::vec3_t< float >) BFWriteVector(fire_points)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_dock_point::Read(std::istream &in, int ver)
{
    BFReadString(properties) BFReadVector(paths) BFReadVector(dockpoints)
}

void
pcs_dock_point::Write(std::ostream &out)
{
    BFWriteString(properties) BFWriteVector(paths) BFWriteVector(dockpoints)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_thruster::Read(std::istream &in, int ver)
{
    BFReadVector(points) BFReadString(properties)
}

void
pcs_thruster::Write(std::ostream &out)
{
    BFWriteVector(points) BFWriteString(properties)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_insig::Read(std::istream &in, int ver)
{
    BFRead(lod, int) BFRead(offset, geom::vec3_t< float >) BFReadVector(faces)
}

void
pcs_insig::Write(std::ostream &out)
{
    BFWrite(lod, int) BFWrite(offset, geom::vec3_t< float >) BFWriteVector(faces)
}

bool
pcs_insig::Generate(const std::vector< pcs_polygon > &polygons,
                    const float epsilon)
{
    if (!(generator.up != geom::vec3_t< float >{} &&
          generator.forward != geom::vec3_t< float >{} &&
          generator.radius > 0.0f && generator.subdivision > 0)) {
        return false;
    }
    geom::vec3_t< float > forward = geom::unit_from(generator.forward);
    geom::vec3_t< float > up = geom::unit_from(
        generator.up - (geom::dot(generator.up, forward) * forward));
    geom::vec3_t< float > right = geom::cross(forward, up);
    geom::transform_t transform = geom::mat3_from_rows(up, right, forward);
    transform = transform * (2.0f / generator.radius);

    std::vector< std::vector< geom::vec3_t< float > > > polys;
    for (std::vector< pcs_polygon >::const_iterator it = polygons.begin();
         it != polygons.end(); ++it) {
        if (geom::dot(it->norm, forward) >= 0) {
            continue;
        }
        std::vector< geom::vec3_t< float > > transformed;
        for (std::vector< pcs_vertex >::const_iterator jt = it->verts.begin();
             jt != it->verts.end(); ++jt) {
            transformed.push_back(transform * (jt->point - generator.pos));
        }
        if (!outside_viewport(transformed)) {
            polys.push_back(transformed);
        }
    }
    std::vector< float > zbuffer(generator.subdivision * generator.subdivision,
                                 FLT_MAX);
    std::vector< int > zbuffer_idx(generator.subdivision * generator.subdivision,
                                   -1);
    for (unsigned int j = 0; j < polys.size(); j++) {
        for (int i = 0; i < generator.subdivision; i++) {
            for (int k = 0; k < generator.subdivision; k++) {
                geom::vec3_t< float > point{ i * 2.0f / generator.subdivision - 1,
                                             k * 2.0f / generator.subdivision - 1,
                                             0 };
                if (inside_polygon(point, polys[j])) {
                    float result = interpolate_z(point, polys[j]);
                    if (result < zbuffer[i * generator.subdivision + k]) {
                        zbuffer[i * generator.subdivision + k] = result;
                        zbuffer_idx[i * generator.subdivision + k] = j;
                    }
                }
            }
        }
    }
    std::set< unsigned int > included_polys;
    for (unsigned int i = 0; i < zbuffer_idx.size(); i++) {
        if (zbuffer_idx[i] != -1) {
            included_polys.insert(zbuffer_idx[i]);
        }
    }
    transform = boost::qvm::inverse(transform);
    pcs_insig_face face;
    geom::vec3_t< float > min_bounding_box{}, max_bounding_box{};
    bool merged = true;
    while (merged) {
        merged = false;
        for (std::set< unsigned int >::const_iterator it = included_polys.begin();
             it != included_polys.end(); ++it) {
            std::set< unsigned int >::const_iterator jt = it;
            ++jt;
            for (; jt != included_polys.end(); ++jt) {
                if (geom::dot(geom::unit_from(
                                  geom::cross(polys[*it][1] - polys[*it][0],
                                              polys[*it][2] - polys[*it][0])),
                              geom::unit_from(geom::cross(
                                  polys[*jt][1] - polys[*jt][0],
                                  polys[*jt][2] - polys[*jt][0]))) > epsilon) {
                    for (size_t k = 0; k < polys[*it].size() && !merged; k++) {
                        for (size_t l = 0; l < polys[*jt].size() && !merged;
                             l++) {
                            if (polys[*it][(k + 1) % polys[*it].size()] ==
                                    polys[*jt][l] &&
                                polys[*it][k] ==
                                    polys[*jt][(l + 1) % polys[*jt].size()]) {
                                // TODO: test for convexity
                                merged = true;
                                polys[*it].resize(polys[*it].size() +
                                                  polys[*jt].size() - 2);
                                // Shift vertices after the break out of the way.
                                for (size_t i = polys[*it].size() - 1; i > k + 1;
                                     i--) {
                                    polys[*it][i] =
                                        polys[*it][i - polys[*jt].size() + 2];
                                }
                                // Copy vertices from poly being merged, in order.
                                int i = k + 1;
                                for (size_t j = (l + 2) % polys[*jt].size();
                                     j != l; j = (j + 1) % polys[*jt].size()) {
                                    polys[*it][i] = polys[*jt][j];
                                    i++;
                                }
                                included_polys.erase(jt);
                            }
                        }
                    }
                }
            }
        }
    }
    for (std::set< unsigned int >::const_iterator it = included_polys.begin();
         it != included_polys.end(); ++it) {
        std::vector< geom::vec3_t< float > > clipped_poly(clip(polys[*it]));
        for (unsigned int i = 0; i < clipped_poly.size() - 2; i++) {
            face.verts[0] = generator.pos + (transform * clipped_poly[i]);
            face.u[0] = (1.0f + clipped_poly[i][1]) / 2.0f;
            face.v[0] = (1.0f - clipped_poly[i][0]) / 2.0f;
            face.verts[1] = generator.pos + (transform * clipped_poly[i + 1]);
            face.u[1] = (1.0f + clipped_poly[i + 1][1]) / 2.0f;
            face.v[1] = (1.0f - clipped_poly[i + 1][0]) / 2.0f;
            face.verts[2] = generator.pos +
                            (transform * clipped_poly[clipped_poly.size() - 1]);
            face.u[2] = (1.0f + clipped_poly[clipped_poly.size() - 1][1]) / 2.0f;
            face.v[2] = (1.0f - clipped_poly[clipped_poly.size() - 1][0]) / 2.0f;
            faces.push_back(face);
            for (int j = 0; j < 3; j++) {
                for (int k = 0; k < 3; k++) {
                    if (face.verts[j][k] > max_bounding_box[k]) {
                        max_bounding_box[k] = face.verts[j][k];
                    }
                    if (face.verts[j][k] < min_bounding_box[k]) {
                        min_bounding_box[k] = face.verts[j][k];
                    }
                }
            }
        }
    }
    geom::vec3_t< float > center = min_bounding_box +
                                   ((max_bounding_box - min_bounding_box) / 2.0f);
    offset = center - forward * (generator.distance);
    for (unsigned int i = 0; i < faces.size(); i++) {
        for (int j = 0; j < 3; j++) {
            faces[i].verts[j] -= center;
        }
    }
    return true;
}

namespace {
class edge
{
    float a, b, c;

public:
    edge(float a_in, float b_in, float c_in)
        : a(a_in)
        , b(b_in)
        , c(c_in)
    { }

    bool inside(const geom::vec3_t< float > &v) const
    {
        return a * v[0] + b * v[1] + c >= 0;
    }

    geom::vec3_t< float > intersection(const geom::vec3_t< float > &u,
                                       const geom::vec3_t< float > &v) const
    {
        geom::vec3_t< float > direction = v - u;
        float t = (a * u[0] + b * u[1] + c) /
                  (a * (u[0] - v[0]) + b * (u[1] - v[1]));
        return u + (t * direction);
    }
};

std::vector< geom::vec3_t< float > >
clip_edge(const std::vector< geom::vec3_t< float > > verts,
          const edge &current_edge)
{
    std::vector< geom::vec3_t< float > > result;
    unsigned int i;
    int j;
    for (i = 0, j = verts.size() - 1; i < verts.size(); j = i++) {
        if (current_edge.inside(verts[i])) {
            if (!current_edge.inside(verts[j])) {
                result.push_back(current_edge.intersection(verts[i], verts[j]));
            }
            result.push_back(verts[i]);
        }
        else if (current_edge.inside(verts[j])) {
            result.push_back(current_edge.intersection(verts[i], verts[j]));
        }
    }
    return result;
}

}

std::vector< geom::vec3_t< float > >
pcs_insig::clip(const std::vector< geom::vec3_t< float > > &verts)
{
    return clip_edge(
        clip_edge(clip_edge(clip_edge(verts, edge(1, 0, 1)), edge(-1, 0, 1)),
                  edge(0, 1, 1)),
        edge(0, -1, 1));
}

float
pcs_insig::interpolate_z(const geom::vec3_t< float > &v,
                         const std::vector< geom::vec3_t< float > > &verts)
{
    if (verts.size() < 3) {
        return FLT_MAX;
    }
    geom::transform_t transform = geom::mat3_from_rows(verts[0], verts[1],
                                                       verts[2]);
    for (int i = 0; i < 3; i++) {
        transform.a[i][2] = 1.0f;
    }
    transform = boost::qvm::inverse(transform);
    geom::vec3_t< float > z{ verts[0][2], verts[1][2], verts[2][2] };
    return geom::dot(transform * z, geom::vec3_t< float >{ v[0], v[1], 1 });
}

bool
pcs_insig::inside_polygon(const geom::vec3_t< float > &v,
                          const std::vector< geom::vec3_t< float > > &verts)
{
    bool result = false;
    unsigned int i;
    int j;
    for (i = 0, j = verts.size() - 1; i < verts.size(); j = i++) {
        if ((verts[i][1] > v[1]) != (verts[j][1] > v[1]) &&
            (v[0] < (verts[j][0] - verts[i][0]) * (v[1] - verts[i][1]) /
                            (verts[j][1] - verts[i][1]) +
                        verts[i][0])) {
            result = !result;
        }
    }
    return result;
}

bool
pcs_insig::outside_viewport(const std::vector< geom::vec3_t< float > > &verts)
{
    bool abovex(true), abovey(true), belowx(true), belowy(true), belowz(true);
    for (std::vector< geom::vec3_t< float > >::const_iterator it = verts.begin();
         it != verts.end(); ++it) {
        if ((*it)[0] >= -1.0f) {
            belowx = false;
        }
        if ((*it)[0] <= 1.0f) {
            abovex = false;
        }
        if ((*it)[1] >= -1.0f) {
            belowy = false;
        }
        if ((*it)[1] <= 1.0f) {
            abovey = false;
        }
        if ((*it)[2] >= 0.0f) {
            belowz = false;
        }
    }
    return abovex || abovey || belowx || belowy || belowz;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_path::Read(std::istream &in, int ver)
{
    BFReadString(name) BFReadString(parent) BFReadVector(verts)
}

void
pcs_path::Write(std::ostream &out)
{
    BFWriteString(name) BFWriteString(parent) BFWriteVector(verts)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_glow_array::Read(std::istream &in, int ver)
{
    BFRead(disp_time, int) BFRead(on_time, int) BFRead(off_time, int)
        BFRead(obj_parent, int) BFRead(LOD, int) BFRead(type, int)
            BFReadString(properties) BFReadVector(lights)
}

void
pcs_glow_array::Write(std::ostream &out)
{
    BFWrite(disp_time, int) BFWrite(on_time, int) BFWrite(off_time, int)
        BFWrite(obj_parent, int) BFWrite(LOD, int) BFWrite(type, int)
            BFWriteString(properties) BFWriteVector(lights)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

#include <cstdio>
void
pmf_bsp_cache::Read(std::istream &in, int ver)
{
    if (ver >= 103) {
        BFReadVector(bsp_data) BFRead(changed, bool)
    }
    else if (ver >= 102) {
        int bsp_size;
        BFRead(bsp_size, int) if (bsp_size != 0)
        {
            bsp_data.resize(bsp_size);
            // Note: This reads sizeof(bsp_size): 4 bytes.
            BFRead(bsp_data.front(), bsp_size)
        }
        BFRead(changed, bool)
            // Any values read will be useless, so we might as well override them
            // with some values that shouldn't crash.
            bsp_data.clear();
        changed = true;
    }
}

void
pmf_bsp_cache::Write(std::ostream &out)
{
    // As above, but this might help older versions crash less.
    BFWriteVector(bsp_data) BFWrite(changed, bool)
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
pcs_sobj::Transform(PCS_Model &model, int idx, const geom::transform_t &transform,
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
pcs_sobj::TransformBefore(PCS_Model &model, int idx)
{
    geom::vec3_t< float > global_offset(-1.0f * model.OffsetFromParent(idx));
    geom::transform_t transform = geom::identity_mat3< float >();
    // Child subobjects:
    for (int i = 0; i < model.GetSOBJCount(); i++) {
        pcs_sobj &other = model.SOBJ(i);
        if (other.parent_sobj == idx) {
            other.TransformBefore(model, i);
        }
    }
    // Paths:
    for (int i = 0; i < model.GetPathCount(); i++) {
        pcs_path &path = model.Path(i);
        if (!path.parent.empty() &&
            (ascii_iequals(path.parent, name) ||
             (path.parent.size() > 1 &&
              ascii_iequals(path.parent.substr(1), name)) ||
             (name.size() > 1 && ascii_iequals(path.parent, name.substr(1))))) {
            path.Transform(transform, global_offset);
        }
    }
    // Glowpoints:
    for (int i = 0; i < model.GetLightCount(); i++) {
        pcs_glow_array &lights = model.Light(i);
        if (lights.obj_parent == idx) {
            lights.Transform(transform, global_offset);
        }
    }
}

void
pcs_sobj::TransformAfter(PCS_Model &model, int idx,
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
    for (std::vector< pcs_polygon >::iterator it = polygons.begin();
         it < polygons.end(); ++it) {
        it->norm = geom::safe_unit_from(transform * it->norm);
        it->centeroid = transform * it->centeroid + subtranslation;
        for (std::vector< pcs_vertex >::iterator jt = it->verts.begin();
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
        pcs_sobj &other = model.SOBJ(i);
        if (other.parent_sobj == idx) {
            other.TransformAfter(model, i, transform, subtranslation, true,
                                 false);
        }
    }
    // Turrets:
    for (int i = 0; i < model.GetTurretCount(); i++) {
        pcs_turret &turret = model.Turret(i);
        if (turret.sobj_par_phys == idx) {
            turret.Transform(transform, subtranslation);
        }
    }
    // Eyepoints:
    for (int i = 0; i < model.GetEyeCount(); i++) {
        pcs_eye_pos &eye = model.Eye(i);
        if (eye.sobj_number == idx) {
            eye.Transform(transform, subtranslation);
        }
    }
    // Paths:
    for (int i = 0; i < model.GetPathCount(); i++) {
        pcs_path &path = model.Path(i);
        if (!path.parent.empty() &&
            (ascii_iequals(path.parent, name) ||
             (path.parent.size() > 1 &&
              ascii_iequals(path.parent.substr(1), name)) ||
             (name.size() > 1 && ascii_iequals(path.parent, name.substr(1))))) {
            path.Transform(transform, subtranslation + global_offset);
        }
    }
    // Glowpoints:
    for (int i = 0; i < model.GetLightCount(); i++) {
        pcs_glow_array &lights = model.Light(i);
        if (lights.obj_parent == idx) {
            lights.Transform(transform, subtranslation + global_offset);
        }
    }
    model.SetObjectChanged(idx);
}

void
pcs_turret::Transform(const geom::transform_t &transform,
                      const geom::vec3_t< float > &translation)
{
    turret_normal = geom::safe_unit_from(transform * turret_normal);
    for (std::vector< geom::vec3_t< float > >::iterator it = fire_points.begin();
         it < fire_points.end(); ++it) {
        *it = transform * *it + translation;
    }
}

void
pcs_eye_pos::Transform(const geom::transform_t &transform,
                       const geom::vec3_t< float > &translation)
{
    sobj_offset = transform * sobj_offset + translation;
    normal = geom::safe_unit_from(transform * normal);
}

void
pcs_glow_array::Transform(const geom::transform_t &transform,
                          const geom::vec3_t< float > &translation)
{
    for (std::vector< pcs_thrust_glow >::iterator it = lights.begin();
         it < lights.end(); ++it) {
        it->Transform(transform, translation);
    }
}

void
pcs_thruster::Transform(const geom::transform_t &transform,
                        const geom::vec3_t< float > &translation)
{
    for (std::vector< pcs_thrust_glow >::iterator it = points.begin();
         it < points.end(); ++it) {
        it->Transform(transform, translation);
    }
}

void
pcs_thrust_glow::Transform(const geom::transform_t &transform,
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
pcs_insig::Transform(const geom::transform_t &transform,
                     const geom::vec3_t< float > &translation)
{
    offset = transform * offset + translation;
    for (std::vector< pcs_insig_face >::iterator it = faces.begin();
         it < faces.end(); ++it) {
        it->Transform(transform, geom::vec3_t< float >{});
    }
    generator.Transform(transform, translation);
}

void
pcs_insig_generator::Transform(const geom::transform_t &transform,
                               const geom::vec3_t< float > &translation)
{
    pos = transform * pos + translation;
    forward = geom::safe_unit_from(transform * forward);
    up = geom::safe_unit_from(transform * up);
}

void
pcs_insig_face::Transform(const geom::transform_t &transform,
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
pcs_path::Transform(const geom::transform_t &transform,
                    const geom::vec3_t< float > &translation)
{
    for (std::vector< pcs_pvert >::iterator it = verts.begin(); it < verts.end();
         ++it) {
        it->Transform(transform, translation);
    }
}

void
pcs_pvert::Transform(const geom::transform_t &transform,
                     const geom::vec3_t< float > &translation)
{
    pos = transform * pos + translation;
    radius *= pow(std::fabs(boost::qvm::determinant(transform)), 1.0f / 3);
}

void
pcs_dock_point::Transform(PCS_Model &model, const geom::transform_t &transform,
                          const geom::vec3_t< float > &translation)
{
    for (std::vector< pcs_hardpoint >::iterator it = dockpoints.begin();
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
pcs_shield_triangle::Transform(PCS_Model &model,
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
pcs_hardpoint::Transform(const geom::transform_t &transform,
                         const geom::vec3_t< float > &translation)
{
    norm = geom::safe_unit_from(transform * norm);
    point = transform * point + translation;
}

void
pcs_slot::Transform(const geom::transform_t &transform,
                    const geom::vec3_t< float > &translation)
{
    for (std::vector< pcs_hardpoint >::iterator it = muzzles.begin();
         it < muzzles.end(); ++it) {
        it->Transform(transform, translation);
    }
}

void
pcs_special::Transform(PCS_Model &model, const geom::transform_t &transform,
                       const geom::vec3_t< float > &translation)
{
    point = transform * point + translation;
    radius *= pow(std::fabs(boost::qvm::determinant(transform)), 1.0f / 3);
    for (int i = 0; i < model.GetPathCount(); i++) {
        pcs_path &path = model.Path(i);
        if (!path.parent.empty() &&
            (ascii_iequals(path.parent, name) ||
             (path.parent.size() > 1 &&
              ascii_iequals(path.parent.substr(1), name)) ||
             (name.size() > 1 && ascii_iequals(path.parent, name.substr(1))))) {
            path.Transform(transform, translation);
        }
    }
}
