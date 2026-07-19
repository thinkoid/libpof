//****************************************************************************
// vec3d.h
// Derek Meek
// Had to do this because both POF and COB share the vector
//****************************************************************************

#ifndef PCS2_VEC3D_H
#define PCS2_VEC3D_H

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <span>
#include <type_traits>

#include <boost/qvm/mat.hpp>
#include <boost/qvm/mat_operations.hpp>

namespace pof::geometry {

// Three-component storage shared by the supported model formats.
template< typename T >
using vec3_t = std::array< T, 3 >;

static_assert(sizeof(vec3_t< float >) == 3 * sizeof(float));

template< typename T >
std::size_t
hash_of(const vec3_t< T > &value)
{
    const std::size_t h0 = std::hash< T >{}(value[0]);
    const std::size_t h1 = std::hash< T >{}(value[1]);
    const std::size_t h2 = std::hash< T >{}(value[2]);
    return h0 ^ (h1 << 7) ^ (h2 << 13);
}

template< std::floating_point T >
bool
is_nan(const vec3_t< T > &value)
{
    return std::isnan(value[0]) || std::isnan(value[1]) || std::isnan(value[2]);
}

template< typename T >
constexpr vec3_t< T > &
operator+=(vec3_t< T > &lhs, const vec3_t< T > &rhs)
{
    lhs[0] += rhs[0];
    lhs[1] += rhs[1];
    lhs[2] += rhs[2];
    return lhs;
}

template< typename T >
constexpr vec3_t< T >
operator+(vec3_t< T > lhs, const vec3_t< T > &rhs)
{
    return lhs += rhs;
}

template< typename T >
constexpr vec3_t< T > &
operator-=(vec3_t< T > &lhs, const vec3_t< T > &rhs)
{
    lhs[0] -= rhs[0];
    lhs[1] -= rhs[1];
    lhs[2] -= rhs[2];
    return lhs;
}

template< typename T >
constexpr vec3_t< T >
operator-(vec3_t< T > lhs, const vec3_t< T > &rhs)
{
    return lhs -= rhs;
}

template< typename T >
constexpr vec3_t< T > &
operator*=(vec3_t< T > &value, std::type_identity_t< T > scalar)
{
    value[0] *= scalar;
    value[1] *= scalar;
    value[2] *= scalar;
    return value;
}

template< typename T >
constexpr vec3_t< T >
operator*(vec3_t< T > value, std::type_identity_t< T > scalar)
{
    return value *= scalar;
}

template< typename T >
constexpr vec3_t< T >
operator*(std::type_identity_t< T > scalar, vec3_t< T > value)
{
    return value * scalar;
}

template< typename T >
constexpr vec3_t< T > &
operator/=(vec3_t< T > &value, std::type_identity_t< T > scalar)
{
    value[0] /= scalar;
    value[1] /= scalar;
    value[2] /= scalar;
    return value;
}

template< typename T >
constexpr vec3_t< T >
operator/(vec3_t< T > value, std::type_identity_t< T > scalar)
{
    return value /= scalar;
}

std::ostream &operator<<(std::ostream &os, const vec3_t< float > &vec);
std::istream &operator>>(std::istream &in, vec3_t< float > &vec);

inline float
dot(const vec3_t< float > &lhs, const vec3_t< float > &rhs)
{
    return lhs[0] * rhs[0] + lhs[1] * rhs[1] + lhs[2] * rhs[2];
}

inline float
mag(const vec3_t< float > &value)
{
    return std::sqrt(dot(value, value));
}

inline vec3_t< float >
cross(const vec3_t< float > &lhs, const vec3_t< float > &rhs)
{
    return { static_cast< float >(static_cast< double >(lhs[1]) * rhs[2] -
                                  static_cast< double >(rhs[1]) * lhs[2]),
             static_cast< float >(static_cast< double >(rhs[0]) * lhs[2] -
                                  static_cast< double >(lhs[0]) * rhs[2]),
             static_cast< float >(static_cast< double >(lhs[0]) * rhs[1] -
                                  static_cast< double >(rhs[0]) * lhs[1]) };
}

inline vec3_t< float >
normal_to(const vec3_t< float > &one, const vec3_t< float > &two,
          const vec3_t< float > &three)
{
    return cross(one - two, three - two);
}

inline float
angle(const vec3_t< float > &lhs, const vec3_t< float > &rhs)
{
    const float magnitude_product = mag(lhs) * mag(rhs);
    return std::acos(std::clamp(dot(lhs, rhs) / magnitude_product, -1.0f, 1.0f));
}

inline vec3_t< float >
unit_from(const vec3_t< float > &value)
{
    return value / mag(value);
}

inline vec3_t< float >
safe_unit_from(const vec3_t< float > &value)
{
    const float magnitude = mag(value);
    return magnitude < 1e-5f ? vec3_t< float >{} : value / magnitude;
}

inline vec3_t< float >
avg(std::span< const vec3_t< float > > vectors)
{
    assert(!vectors.empty());
    vec3_t< float > result{};
    for (const auto &vector : vectors)
        result += vector;
    return result / static_cast< float >(vectors.size());
}

inline float
dist(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return mag(one - two);
}

float bounding_radius(const vec3_t< float > &min, const vec3_t< float > &max,
                      const vec3_t< float > &center);
void expand_bounds(vec3_t< float > &min, vec3_t< float > &max,
                   const vec3_t< float > &point);

// Perpendicular distance to the ray's supporting line, negated when the
// point's projection lies behind the ray origin.
float signed_dist_to_ray(const vec3_t< float > &point,
                         const vec3_t< float > &ray_origin,
                         const vec3_t< float > &ray_direction);

// Returns zero and clears success when the line is parallel to the plane.
vec3_t< float > intersect(vec3_t< float > plane_point,
                          vec3_t< float > plane_normal,
                          vec3_t< float > line_point,
                          vec3_t< float > line_direction,
                          bool *success = nullptr);

// Returns the point on the first infinite line nearest the second. Parallel
// lines produce zero; callers cannot distinguish that failure from the origin.
vec3_t< float > closest_on_first_line(vec3_t< float > first_point,
                                      vec3_t< float > first_direction,
                                      vec3_t< float > second_point,
                                      vec3_t< float > second_direction);

// Orthogonally projects point onto the infinite line.
vec3_t< float > project_onto_line(vec3_t< float > point,
                                  vec3_t< float > line_point,
                                  vec3_t< float > line_direction);

// Tests whether a coplanar point lies inside a polygon. Based on Graphics
// Gems I, "An Efficient Ray-Polygon Intersection", p. 390.
bool point_face(const vec3_t< float > &point,
                std::span< const vec3_t< float > > vertices,
                const vec3_t< float > &normal);

template< typename T >
using mat3_t = boost::qvm::mat< T, 3, 3 >;

template< typename T >
constexpr vec3_t< T >
operator*(const mat3_t< T > &transform, const vec3_t< T > &vector)
{
    vec3_t< T > result{};
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t column = 0; column < 3; ++column) {
            result[row] += transform.a[row][column] * vector[column];
        }
    }
    return result;
}

template< typename T >
constexpr mat3_t< T >
mat3_from_rows(const vec3_t< T > &first, const vec3_t< T > &second,
               const vec3_t< T > &third)
{
    return { { { first[0], first[1], first[2] },
               { second[0], second[1], second[2] },
               { third[0], third[1], third[2] } } };
}

template< typename T >
mat3_t< T >
identity_mat3()
{
    mat3_t< T > result{};
    boost::qvm::set_identity(result);
    return result;
}

} // namespace pof::geometry

namespace geom = pof::geometry;

// vec3_t aliases std::array, so argument-dependent lookup cannot find the
// arithmetic operators in pof::geometry. Import only those operators as a
// compatibility bridge while model code moves into namespace pof.
using geom::operator*;
using geom::operator*=;
using geom::operator+;
using geom::operator+=;
using geom::operator-;
using geom::operator-=;
using geom::operator/;
using geom::operator/=;
using geom::operator<<;
using geom::operator>>;

#endif
