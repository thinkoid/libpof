//****************************************************************************
// vec3d.cpp
// Author: Derem Meek
// Contents: Implementation of vector functions
//****************************************************************************

#include "vec3d.h"

#include <cmath>
#include <iostream>

namespace pof::geometry {

//****************************************************************************************************************

std::ostream &
operator<<(std::ostream &os, const vec3_t< float > &vec)
{
    os << vec[0] << " " << vec[1] << " " << vec[2];
    return os;
}

std::istream &
operator>>(std::istream &in, vec3_t< float > &vec)
{
    in >> vec[0];
    in >> vec[1];
    in >> vec[2];

    return in;
}

void
expand_bounds(vec3_t< float > &min, vec3_t< float > &max,
              const vec3_t< float > &point)
{
    for (std::size_t i = 0; i < point.size(); ++i) {
        min[i] = std::min(min[i], point[i]);
        max[i] = std::max(max[i], point[i]);
    }
}

float
bounding_radius(const vec3_t< float > &min, const vec3_t< float > &max,
                const vec3_t< float > &center)
{
    vec3_t< float > extent{};
    for (std::size_t i = 0; i < extent.size(); ++i)
        extent[i] = std::max(std::fabs(max[i] - center[i]),
                             std::fabs(center[i] - min[i]));
    return mag(extent);
}

float
signed_dist_to_ray(const vec3_t< float > &point,
                   const vec3_t< float > &ray_origin,
                   const vec3_t< float > &ray_direction)
{
    const vec3_t< float > direction = unit_from(ray_direction);

    const float projection = dot(point - ray_origin, direction);
    const vec3_t< float > nearest = ray_origin + direction * projection;

    const float distance = dist(nearest, point);
    return projection < 0.0f ? -distance : distance;
}

vec3_t< float >
intersect(vec3_t< float > plane_point, vec3_t< float > plane_normal,
          vec3_t< float > line_point, vec3_t< float > line_direction,
          bool *success)
{
    const vec3_t< float > offset = line_point - plane_point;

    const float denominator = -dot(plane_normal, line_direction);

    if (denominator == 0.0f) {
        if (success)
            *success = false;
        return vec3_t< float >{ 0, 0, 0 };
    }
    if (success)
        *success = true;
    return line_point +
           line_direction * (dot(plane_normal, offset) / denominator);
}

vec3_t< float >
project_onto_line(vec3_t< float > point, vec3_t< float > line_point,
                  vec3_t< float > line_direction)
{
    line_direction = unit_from(line_direction);

    return line_point + line_direction * dot(point - line_point, line_direction);
}

vec3_t< float >
closest_on_first_line(vec3_t< float > first_point,
                      vec3_t< float > first_direction,
                      vec3_t< float > second_point,
                      vec3_t< float > second_direction)
{
    const vec3_t< float > line_cross = cross(first_direction, second_direction);
    const vec3_t< float > delta = second_point - first_point;

    const float denominator = dot(line_cross, line_cross);

    if (denominator > 1e-10) {
        const float numerator = dot(cross(delta, second_direction), line_cross);
        const float s = numerator / denominator;
        return first_point + first_direction * s;
    }
    else {
        return vec3_t< float >{ 0, 0, 0 };
    }
}

namespace {

constexpr float point_face_delta = 0.0001f;
constexpr float uninitialized_value = -1234567.8f;
constexpr int ij_table[3][2] = {
    { 2, 1 }, //pos x biggest
    { 0, 2 }, //pos y biggest
    { 1, 0 }, //pos z biggest
};

} // namespace

bool
point_face(const vec3_t< float > &point, std::span< const vec3_t< float > > verts,
           const vec3_t< float > &normal)
{
    vec3_t< float > t{};
    int i0, i1, i2;

    //project polygon onto plane by finding largest component of normal
    t[0] = std::fabs(normal[0]);
    t[1] = std::fabs(normal[1]);
    t[2] = std::fabs(normal[2]);

    if (t[0] > t[1])
        if (t[0] > t[2])
            i0 = 0;
        else
            i0 = 2;
    else if (t[1] > t[2])
        i0 = 1;
    else
        i0 = 2;

    if (normal[i0] > 0.0f) {
        i1 = ij_table[i0][0];
        i2 = ij_table[i0][1];
    }
    else {
        i1 = ij_table[i0][1];
        i2 = ij_table[i0][0];
    }

    // Have i0, i1, i2
    float u0, u1, u2, v0, v1, v2, alpha = uninitialized_value;
    double beta;

    int inter = 0, i = 2;

    u0 = point[i1] - verts[0][i1];
    v0 = point[i2] - verts[0][i2];

    do {
        u1 = verts[i - 1][i1] - verts[0][i1];
        u2 = verts[i][i1] - verts[0][i1];

        v1 = verts[i - 1][i2] - verts[0][i2];
        v2 = verts[i][i2] - verts[0][i2];

        if ((u1 > -point_face_delta) && (u1 < point_face_delta)) {
            beta = u0 / u2;
            if ((beta >= 0.0f) && (beta <= 1.0f)) {
                alpha = float((v0 - beta * v2) / v1);
                inter = ((alpha >= 0.0f) && (alpha + beta <= 1.0f));
            }
        }
        else {
            beta = (v0 * u1 - u0 * v1) / (v2 * u1 - u2 * v1);
            if ((beta >= 0.0f) && (beta <= 1.0f)) {
                alpha = float((u0 - beta * u2) / u1);
                inter = ((alpha >= 0.0f) && (alpha + beta <= 1.0f));
            }
        }

    } while ((!inter) && ((unsigned int)(++i) < verts.size()));

    return inter != 0;
}

} // namespace pof::geometry
