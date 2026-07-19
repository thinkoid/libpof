//****************************************************************************
// vector3d.cpp
// Author: Derem Meek
// Contents: Implementation of vector functions
//****************************************************************************

#include "vector3d.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

//****************************************************************************************************************

float
Magnitude(const vec3_t< float > &vec)
{
    return std::sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
}

//****************************************************************************************************************

vec3_t< float >
CrossProduct(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return { static_cast< float >(static_cast< double >(one[1]) * two[2] -
                                  static_cast< double >(two[1]) * one[2]),
             static_cast< float >(static_cast< double >(two[0]) * one[2] -
                                  static_cast< double >(one[0]) * two[2]),
             static_cast< float >(static_cast< double >(one[0]) * two[1] -
                                  static_cast< double >(two[0]) * one[1]) };
}

float
dot(const vec3_t< float > &A, const vec3_t< float > &B)
{
    return A[0] * B[0] + A[1] * B[1] + A[2] * B[2];
}

vec3_t< float >
FigureNormal(const vec3_t< float > &one, const vec3_t< float > &two,
             const vec3_t< float > &three)
{
    const double v1x = static_cast< double >(one[0]) - two[0];
    const double v1y = static_cast< double >(one[1]) - two[1];
    const double v1z = static_cast< double >(one[2]) - two[2];
    const double v2x = static_cast< double >(three[0]) - two[0];
    const double v2y = static_cast< double >(three[1]) - two[1];
    const double v2z = static_cast< double >(three[2]) - two[2];

    return { static_cast< float >(v1y * v2z - v1z * v2y),
             static_cast< float >(v1z * v2x - v1x * v2z),
             static_cast< float >(v1x * v2y - v1y * v2x) };
}

//****************************************************************************************************************

float
Angle(const vec3_t< float > &v1, const vec3_t< float > &v2)
{
    const float magnitude_product = Magnitude(v1) * Magnitude(v2);
    return std::acos(std::clamp(dot(v1, v2) / magnitude_product, -1.0f, 1.0f));
}

//****************************************************************************************************************

vec3_t< float > &
operator+=(vec3_t< float > &one, const vec3_t< float > &two)
{
    one = one + two;
    return one;
}

vec3_t< float > &
operator-=(vec3_t< float > &one, const vec3_t< float > &two)
{
    one = one - two;
    return one;
}

//****************************************************************************************************************

vec3_t< float >
AverageVectors(std::span< const vec3_t< float > > vectors)
{
    assert(!vectors.empty());
    vec3_t< float > result;

    for (const auto &vector : vectors)
        result += vector;

    return result / static_cast< float >(vectors.size());
}

//****************************************************************************************************************

vec3_t< float >
MakeUnitVector(const vec3_t< float > &vect)
{
    double VMag = sqrt(double(vect[0] * vect[0]) + double(vect[1] * vect[1]) +
                       double(vect[2] * vect[2]));

    return vec3_t< float >{ float(double(vect[0]) / VMag),
                            float(double(vect[1]) / VMag),
                            float(double(vect[2]) / VMag) };
}
//****************************************************************************************************************

vec3_t< float >
SafeMakeUnitVector(const vec3_t< float > &vect)
{
    double VMag = sqrt(double(vect[0] * vect[0]) + double(vect[1] * vect[1]) +
                       double(vect[2] * vect[2]));

    if (VMag < 1e-5) {
        return vec3_t< float >{};
    }
    return vec3_t< float >{ float(double(vect[0]) / VMag),
                            float(double(vect[1]) / VMag),
                            float(double(vect[2]) / VMag) };
}
//****************************************************************************************************************

bool
operator>(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return ((one[0] >= two[0]) && (one[1] >= two[1]) && (one[2] >= two[2]) &&
            !(one == two));
}

bool
operator<(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return ((one[0] <= two[0]) && (one[1] <= two[1]) && (one[2] <= two[2]) &&
            !(one == two));
}

bool
operator>=(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return ((one[0] >= two[0]) && (one[1] >= two[1]) && (one[2] >= two[2]));
}

bool
operator<=(const vec3_t< float > &one, const vec3_t< float > &two)
{
    return ((one[0] <= two[0]) && (one[1] <= two[1]) && (one[2] <= two[2]));
}

//****************************************************************************************************************

vec3_t< float >
operator+(const vec3_t< float > &one, const vec3_t< float > &two)
{
    vec3_t< float > RetVal;
    RetVal[0] = one[0] + two[0];
    RetVal[1] = one[1] + two[1];
    RetVal[2] = one[2] + two[2];
    return RetVal;
}

vec3_t< float >
operator-(const vec3_t< float > &one, const vec3_t< float > &two)
{
    vec3_t< float > Vtemp;
    Vtemp[0] = one[0] - two[0];
    Vtemp[1] = one[1] - two[1];
    Vtemp[2] = one[2] - two[2];

    return Vtemp;
}

//****************************************************************************************************************

float
Distance(const vec3_t< float > &one, const vec3_t< float > &two)
{
    float A = (one[0] - two[0]);
    float B = (one[1] - two[1]);
    float C = (one[2] - two[2]);
    float D = (A * A) + (B * B) + (C * C);

    return float(sqrt(D));
}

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

//****************************************************************************************************************

vec3_t< float >
operator*(float scalar, const vec3_t< float > &v)
{
    vec3_t< float > Ret;
    Ret[0] = scalar * v[0];
    Ret[1] = scalar * v[1];
    Ret[2] = scalar * v[2];
    return Ret;
}

//diferent parameter order
vec3_t< float >
operator*(const vec3_t< float > &v, float scalar)
{
    vec3_t< float > Ret;
    Ret[0] = scalar * v[0];
    Ret[1] = scalar * v[1];
    Ret[2] = scalar * v[2];
    return Ret;
}

vec3_t< float >
operator/(const vec3_t< float > &v, float scalar)
{
    vec3_t< float > Ret;
    Ret[0] = v[0] / scalar;
    Ret[1] = v[1] / scalar;
    Ret[2] = v[2] / scalar;
    return Ret;
}

void
ExpandBoundingBoxes(vec3_t< float > &max, vec3_t< float > &min,
                    const vec3_t< float > &cur)
{
    if (cur[0] > max[0])
        max[0] = cur[0];
    if (cur[1] > max[1])
        max[1] = cur[1];
    if (cur[2] > max[2])
        max[2] = cur[2];

    if (cur[0] < min[0])
        min[0] = cur[0];
    if (cur[1] < min[1])
        min[1] = cur[1];
    if (cur[2] < min[2])
        min[2] = cur[2];
}

float
FindObjectRadius(const vec3_t< float > &max, const vec3_t< float > &min,
                 const vec3_t< float > &center)
{
    vec3_t< float > temp_vector;
    // Set Radius
    if (std::fabs(max[0] - center[0]) > std::fabs(center[0] - min[0]))
        temp_vector[0] = std::fabs(max[0] - center[0]);
    else
        temp_vector[0] = std::fabs(center[0] - min[0]);

    if (std::fabs(max[1] - center[1]) > std::fabs(center[1] - min[1]))
        temp_vector[1] = std::fabs(max[1] - center[1]);
    else
        temp_vector[1] = std::fabs(center[1] - min[1]);

    if (std::fabs(max[2] - center[2]) > std::fabs(center[2] - min[2]))
        temp_vector[2] = std::fabs(max[2] - center[2]);
    else
        temp_vector[2] = std::fabs(center[2] - min[2]);
    return Magnitude(temp_vector);
}

//returns distance of p from the line defined as starting at lp and
//going in the direction of ln, is negitive if the point is behind
//the start of the line
float
point_line_distance(const vec3_t< float > &p, const vec3_t< float > &lp,
                    const vec3_t< float > &ln)
{
    const vec3_t< float > direction = MakeUnitVector(ln);

    vec3_t< float > nearest;
    float comp;

    comp = dot(p - lp, direction);
    nearest = lp + direction * comp;

    if (comp < 0.0f)
        return -1.0f * Distance(nearest, p);
    else
        return Distance(nearest, p);
}

vec3_t< float >
plane_line_intersect(vec3_t< float > plane_pt, vec3_t< float > plane_norm,
                     vec3_t< float > line_pt, vec3_t< float > line_norm,
                     bool *success)
{
    vec3_t< float > w = line_pt - plane_pt;

    float d = -dot(plane_norm, line_norm);

    if (d == 0.0f) {
        if (success)
            *success = false;
        return vec3_t< float >{ 0, 0, 0 };
    }
    if (success)
        *success = true;
    vec3_t< float > temp(line_norm);
    return line_pt + temp * (dot(plane_norm, w) / d);
}

//returns the closest point on the given line
vec3_t< float >
closest_point_on_line(vec3_t< float > p, vec3_t< float > lp, vec3_t< float > ln)
{
    ln = MakeUnitVector(ln);

    return lp + ln * dot(p - lp, ln);
}

float
matrix_determinant_from_vectors(vec3_t< float > v1, vec3_t< float > v2,
                                vec3_t< float > v3)
{
    float ans;
    ans = v1[0] * v2[1] * v3[2];
    ans += v2[0] * v3[1] * v1[2];
    ans += v3[0] * v1[1] * v2[2];
    ans -= v1[2] * v2[1] * v3[0];
    ans -= v2[2] * v3[1] * v1[0];
    ans -= v3[2] * v1[1] * v2[0];

    return ans;
}

vec3_t< float >
closest_point_between_lines(vec3_t< float > p1, vec3_t< float > v1,
                            vec3_t< float > p2, vec3_t< float > v2)
{
    vec3_t< float > cross, delta;
    cross = CrossProduct(v1, v2);
    delta = p2 - p1;

    float denominator = Magnitude(cross);
    denominator *= denominator;
    float num_s, s;

    if (denominator > 1e-10) {
        num_s = matrix_determinant_from_vectors(delta, v2, cross);
        s = num_s / denominator;
        return p1 + v1 * s;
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
    vec3_t< float > t;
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
