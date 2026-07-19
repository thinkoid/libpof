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
Magnitude(const vec3_t< float > &value)
{
    return std::sqrt(dot(value, value));
}

inline vec3_t< float >
CrossProduct(const vec3_t< float > &lhs, const vec3_t< float > &rhs)
{
    return { static_cast< float >(static_cast< double >(lhs[1]) * rhs[2] -
                                  static_cast< double >(rhs[1]) * lhs[2]),
             static_cast< float >(static_cast< double >(rhs[0]) * lhs[2] -
                                  static_cast< double >(lhs[0]) * rhs[2]),
             static_cast< float >(static_cast< double >(lhs[0]) * rhs[1] -
                                  static_cast< double >(rhs[0]) * lhs[1]) };
}

inline vec3_t< float >
FigureNormal(const vec3_t< float > &one, const vec3_t< float > &two,
             const vec3_t< float > &three)
{
    return CrossProduct(one - two, three - two);
}

inline float
Angle(const vec3_t< float > &lhs, const vec3_t< float > &rhs)
{
    const float magnitude_product = Magnitude(lhs) * Magnitude(rhs);
    return std::acos(std::clamp(dot(lhs, rhs) / magnitude_product, -1.0f, 1.0f));
}

inline vec3_t< float >
MakeUnitVector(const vec3_t< float > &value)
{
    return value / Magnitude(value);
}

inline vec3_t< float >
SafeMakeUnitVector(const vec3_t< float > &value)
{
    const float magnitude = Magnitude(value);
    return magnitude < 1e-5f ? vec3_t< float >{} : value / magnitude;
}

inline vec3_t< float >
AverageVectors(std::span< const vec3_t< float > > vectors)
{
    assert(!vectors.empty());
    vec3_t< float > result{};
    for (const auto &vector : vectors)
        result += vector;
    return result / static_cast< float >(vectors.size());
}

inline float
Distance(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return Magnitude(one - two);
}

inline bool
null_vec(const vec3_t< float > &a)
{
    return a[0] == 0.0f && a[1] == 0.0f && a[2] == 0.0f;
}

float FindObjectRadius(const vec3_t< float > &max, const vec3_t< float > &min,
                       const vec3_t< float > &center);
void ExpandBoundingBoxes(vec3_t< float > &max, vec3_t< float > &min,
                         const vec3_t< float > &cur);

//returns distance of p from the line defined as starting at lp and
//going in the direction of ln, is negitive if the point is behind
//the start of the line
float point_line_distance(const vec3_t< float > &p, const vec3_t< float > &lp,
                          const vec3_t< float > &ln);

//gives the point were the
//success is true unless the line is paralel to the plane,
//in this case the return value is {0,0,0}
vec3_t< float > plane_line_intersect(vec3_t< float > plane_pt,
                                     vec3_t< float > plane_norm,
                                     vec3_t< float > line_pt,
                                     vec3_t< float > line_norm,
                                     bool *success = NULL);

//returns the closest point on line 2 to line 1
vec3_t< float > closest_point_between_lines(vec3_t< float > p1,
                                            vec3_t< float > v1,
                                            vec3_t< float > p2,
                                            vec3_t< float > v2);

//returns the closes point on he line tp p
vec3_t< float > closest_point_on_line(vec3_t< float > p, vec3_t< float > lp,
                                      vec3_t< float > ln);

//given a point on the poly plane, find if it is in the poly
//stolen from FS2 source, which was in turn stolen from
//From Graphics Gems I, "An efficient Ray-Polygon intersection", p390
//returns non zero on sucsess
bool point_face(const vec3_t< float > &point,
                std::span< const vec3_t< float > > vertices,
                const vec3_t< float > &normal);

//there is probly a better place for this, but as of now it's only used in the header
namespace bobboau {

struct matrix
{
    matrix()
        : a2d{}
    {
        a2d[0][0] = 1;
        a2d[1][1] = 1;
        a2d[2][2] = 1;
    }
    explicit matrix(const float (&values)[3][3])
        : a2d{}
    {
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t column = 0; column < 3; ++column)
                a2d[row][column] = values[row][column];
    }
    matrix(const vec3_t< float > &right, const vec3_t< float > &up,
           const vec3_t< float > &forward)
        : a2d{ { right[0], right[1], right[2] },
               { up[0], up[1], up[2] },
               { forward[0], forward[1], forward[2] } }
    { }

    float a2d[3][3];

    matrix operator*(float f) const
    {
        return matrix(
            vec3_t< float >{ a2d[0][0] * f, a2d[0][1] * f, a2d[0][2] * f },
            vec3_t< float >{ a2d[1][0] * f, a2d[1][1] * f, a2d[1][2] * f },
            vec3_t< float >{ a2d[2][0] * f, a2d[2][1] * f, a2d[2][2] * f });
    }

    matrix operator+(const matrix &m) const
    {
        return matrix(
            vec3_t< float >{ a2d[0][0] + m.a2d[0][0], a2d[0][1] + m.a2d[0][1],
                             a2d[0][2] + m.a2d[0][2] },
            vec3_t< float >{ a2d[1][0] + m.a2d[1][0], a2d[1][1] + m.a2d[1][1],
                             a2d[1][2] + m.a2d[1][2] },
            vec3_t< float >{ a2d[2][0] + m.a2d[2][0], a2d[2][1] + m.a2d[2][1],
                             a2d[2][2] + m.a2d[2][2] });
    }
    matrix invert() const
    {
        matrix ret;
        double d = -a2d[0][2] * a2d[1][1] * a2d[2][0] +
                   a2d[0][1] * a2d[1][2] * a2d[2][0] +
                   a2d[0][2] * a2d[1][0] * a2d[2][1] -
                   a2d[0][0] * a2d[1][2] * a2d[2][1] -
                   a2d[0][1] * a2d[1][0] * a2d[2][2] +
                   a2d[0][0] * a2d[1][1] * a2d[2][2];

        ret.a2d[0][0] = float(
            double(-a2d[1][2] * a2d[2][1] + a2d[1][1] * a2d[2][2]) / d);
        ret.a2d[0][1] = float(
            double(a2d[0][2] * a2d[2][1] - a2d[0][1] * a2d[2][2]) / d);
        ret.a2d[0][2] = float(
            double(-a2d[0][2] * a2d[1][1] + a2d[0][1] * a2d[1][2]) / d);

        ret.a2d[1][0] = float(
            double(a2d[1][2] * a2d[2][0] - a2d[1][0] * a2d[2][2]) / d);
        ret.a2d[1][1] = float(
            double(-a2d[0][2] * a2d[2][0] + a2d[0][0] * a2d[2][2]) / d);
        ret.a2d[1][2] = float(
            double(a2d[0][2] * a2d[1][0] - a2d[0][0] * a2d[1][2]) / d);

        ret.a2d[2][0] = float(
            double(-a2d[1][1] * a2d[2][0] + a2d[1][0] * a2d[2][1]) / d);
        ret.a2d[2][1] = float(
            double(a2d[0][1] * a2d[2][0] - a2d[0][0] * a2d[2][1]) / d);
        ret.a2d[2][2] = float(
            double(-a2d[0][1] * a2d[1][0] + a2d[0][0] * a2d[1][1]) / d);

        return ret;
    }
};

} //namespace bobboau

#endif
