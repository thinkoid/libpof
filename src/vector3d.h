//****************************************************************************
// vector3d.h
// Derek Meek
// Had to do this because both POF and COB share the vector
//****************************************************************************

#ifndef PCS2_VECTOR3D_H
#define PCS2_VECTOR3D_H

#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <span>

// Three-component storage shared by the supported model formats.
template< typename T >
using vec3_t = std::array< T, 3 >;

static_assert(sizeof(vec3_t< float >) == 3 * sizeof(float));

template< typename T >
struct vec3_hash_t
{
    std::size_t operator()(const vec3_t< T > &value) const
    {
        const std::size_t h0 = std::hash< T >{}(value[0]);
        const std::size_t h1 = std::hash< T >{}(value[1]);
        const std::size_t h2 = std::hash< T >{}(value[2]);
        return h0 ^ (h1 << 7) ^ (h2 << 13);
    }
};

//return true if non NAN
inline bool
no_nan(float f)
{
    return !std::isnan(f);
}
//return true if none of the values are NAN
inline bool
no_nan(const vec3_t< float > &vec)
{
    return no_nan(vec[0]) && no_nan(vec[1]) && no_nan(vec[2]);
}

std::ostream &operator<<(std::ostream &os, const vec3_t< float > &vec);
std::istream &operator>>(std::istream &in, vec3_t< float > &vec);
vec3_t< float > operator-(const vec3_t< float > &one, const vec3_t< float > &two);
vec3_t< float > operator+(const vec3_t< float > &one, const vec3_t< float > &two);
vec3_t< float > &operator+=(vec3_t< float > &one, const vec3_t< float > &two);
vec3_t< float > &operator-=(vec3_t< float > &one, const vec3_t< float > &two);

vec3_t< float > MakeUnitVector(const vec3_t< float > &vect);
vec3_t< float > SafeMakeUnitVector(const vec3_t< float > &vect);

vec3_t< float > operator*(float scalar, const vec3_t< float > &v);
vec3_t< float > operator*(const vec3_t< float > &v, float scalar);
vec3_t< float > operator/(const vec3_t< float > &v, float scalar);
float Distance(const vec3_t< float > &one, const vec3_t< float > &two);

bool operator>(const vec3_t< float > &one, const vec3_t< float > &two);
bool operator<(const vec3_t< float > &one, const vec3_t< float > &two);

bool operator>=(const vec3_t< float > &one, const vec3_t< float > &two);
bool operator<=(const vec3_t< float > &one, const vec3_t< float > &two);

vec3_t< float > AverageVectors(std::span< const vec3_t< float > > vectors);
float Angle(const vec3_t< float > &v1, const vec3_t< float > &v2);

vec3_t< float > CrossProduct(const vec3_t< float > &one,
                             const vec3_t< float > &two);
float dot(const vec3_t< float > &A, const vec3_t< float > &B);
float Magnitude(const vec3_t< float > &vec);
inline bool
null_vec(const vec3_t< float > &a)
{
    return a[0] == 0.0f && a[1] == 0.0f && a[2] == 0.0f;
}

vec3_t< float > FigureNormal(const vec3_t< float > &one,
                             const vec3_t< float > &two,
                             const vec3_t< float > &three);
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
