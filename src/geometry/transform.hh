// -*- mode: c++; -*-

#pragma once

#include <geometry/vec3d.hh>

#include <span>

namespace pof::geometry {

using transform_t = mat3_t< float >;

// Returns an orthonormal change of basis which maps axis onto the x axis.
transform_t basis_to_x_axis(vec3_t< float > axis);

transform_t rotation_about_x(float angle_degrees);

// Extracts the upper-left 3x3 matrix from a row-major 4x4 transform.
transform_t transform_from_4x4(std::span< const float > values);

float mean_scale(const transform_t &transform);

} // namespace pof::geometry
