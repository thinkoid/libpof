// -*- mode: c++; -*-

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <vector>

#include <boost/qvm/mat.hpp>
#include <boost/qvm/mat_operations.hpp>

namespace pof::geometry {

// Three-component storage shared by the supported model formats.
using vec_t = std::array< float, 3 >;
using vec_array_t = std::vector< vec_t >;

static_assert(sizeof(vec_t) == 3 * sizeof(float));

inline std::size_t
hash_of(const vec_t &value)
{
    const std::size_t h0 = std::hash< float >{}(value[0]);
    const std::size_t h1 = std::hash< float >{}(value[1]);
    const std::size_t h2 = std::hash< float >{}(value[2]);
    return h0 ^ (h1 << 7) ^ (h2 << 13);
}

constexpr vec_t &
operator+=(vec_t &lhs, const vec_t &rhs)
{
    lhs[0] += rhs[0];
    lhs[1] += rhs[1];
    lhs[2] += rhs[2];
    return lhs;
}

constexpr vec_t
operator+(vec_t lhs, const vec_t &rhs)
{
    return lhs += rhs;
}

constexpr vec_t &
operator-=(vec_t &lhs, const vec_t &rhs)
{
    lhs[0] -= rhs[0];
    lhs[1] -= rhs[1];
    lhs[2] -= rhs[2];
    return lhs;
}

constexpr vec_t
operator-(vec_t lhs, const vec_t &rhs)
{
    return lhs -= rhs;
}

constexpr vec_t &
operator*=(vec_t &value, float scalar)
{
    value[0] *= scalar;
    value[1] *= scalar;
    value[2] *= scalar;
    return value;
}

constexpr vec_t
operator*(vec_t value, float scalar)
{
    return value *= scalar;
}

constexpr vec_t
operator*(float scalar, vec_t value)
{
    return value * scalar;
}

constexpr vec_t &
operator/=(vec_t &value, float scalar)
{
    value[0] /= scalar;
    value[1] /= scalar;
    value[2] /= scalar;
    return value;
}

constexpr vec_t
operator/(vec_t value, float scalar)
{
    return value /= scalar;
}

inline float
dot(const vec_t &lhs, const vec_t &rhs)
{
    return lhs[0] * rhs[0] + lhs[1] * rhs[1] + lhs[2] * rhs[2];
}

inline float
mag(const vec_t &value)
{
    return std::sqrt(dot(value, value));
}

inline vec_t
cross(const vec_t &lhs, const vec_t &rhs)
{
    return { static_cast< float >(static_cast< double >(lhs[1]) * rhs[2] -
                                  static_cast< double >(rhs[1]) * lhs[2]),
             static_cast< float >(static_cast< double >(rhs[0]) * lhs[2] -
                                  static_cast< double >(lhs[0]) * rhs[2]),
             static_cast< float >(static_cast< double >(lhs[0]) * rhs[1] -
                                  static_cast< double >(rhs[0]) * lhs[1]) };
}

inline vec_t
safe_unit_from(const vec_t &value)
{
    const float magnitude = mag(value);
    return magnitude < 1e-5f ? vec_t{} : value / magnitude;
}

inline void
expand_bounds(vec_t &min, vec_t &max, const vec_t &point)
{
    for (std::size_t i = 0; i < point.size(); ++i) {
        min[i] = std::min(min[i], point[i]);
        max[i] = std::max(max[i], point[i]);
    }
}

template< typename T >
using mat3_t = boost::qvm::mat< T, 3, 3 >;

constexpr vec_t
operator*(const mat3_t< float > &transform, const vec_t &vector)
{
    vec_t result{};
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t column = 0; column < 3; ++column) {
            result[row] += transform.a[row][column] * vector[column];
        }
    }
    return result;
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

// vec_t aliases std::array, so argument-dependent lookup cannot find the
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
