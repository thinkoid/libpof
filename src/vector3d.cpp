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
Magnitude(const vector3d &vec)
{
    return std::sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
}

//****************************************************************************************************************

vector3d
CrossProduct(const vector3d &one, const vector3d &two)
{
    return { static_cast< float >(static_cast< double >(one.y) * two.z -
                                  static_cast< double >(two.y) * one.z),
             static_cast< float >(static_cast< double >(two.x) * one.z -
                                  static_cast< double >(one.x) * two.z),
             static_cast< float >(static_cast< double >(one.x) * two.y -
                                  static_cast< double >(two.x) * one.y) };
}

float
dot(const vector3d &A, const vector3d &B)
{
    return A.x * B.x + A.y * B.y + A.z * B.z;
}

vector3d
FigureNormal(const vector3d &one, const vector3d &two, const vector3d &three)
{
    const double v1x = static_cast< double >(one.x) - two.x;
    const double v1y = static_cast< double >(one.y) - two.y;
    const double v1z = static_cast< double >(one.z) - two.z;
    const double v2x = static_cast< double >(three.x) - two.x;
    const double v2y = static_cast< double >(three.y) - two.y;
    const double v2z = static_cast< double >(three.z) - two.z;

    return { static_cast< float >(v1y * v2z - v1z * v2y),
             static_cast< float >(v1z * v2x - v1x * v2z),
             static_cast< float >(v1x * v2y - v1y * v2x) };
}

//****************************************************************************************************************

float
Angle(const vector3d &v1, const vector3d &v2)
{
    const float magnitude_product = Magnitude(v1) * Magnitude(v2);
    return std::acos(std::clamp(dot(v1, v2) / magnitude_product, -1.0f, 1.0f));
}

//****************************************************************************************************************

vector3d &
operator+=(vector3d &one, const vector3d &two)
{
    one = one + two;
    return one;
}

vector3d &
operator-=(vector3d &one, const vector3d &two)
{
    one = one - two;
    return one;
}

//****************************************************************************************************************

vector3d
AverageVectors(std::span< const vector3d > vectors)
{
    assert(!vectors.empty());
    vector3d result;

    for (const auto &vector : vectors)
        result += vector;

    return result / static_cast< float >(vectors.size());
}

//****************************************************************************************************************

vector3d
MakeUnitVector(const vector3d &vect)
{
    double VMag = sqrt(double(vect.x * vect.x) + double(vect.y * vect.y) +
                       double(vect.z * vect.z));

    return vector3d(float(double(vect.x) / VMag), float(double(vect.y) / VMag),
                    float(double(vect.z) / VMag));
}
//****************************************************************************************************************

vector3d
SafeMakeUnitVector(const vector3d &vect)
{
    double VMag = sqrt(double(vect.x * vect.x) + double(vect.y * vect.y) +
                       double(vect.z * vect.z));

    if (VMag < 1e-5) {
        return vector3d();
    }
    return vector3d(float(double(vect.x) / VMag), float(double(vect.y) / VMag),
                    float(double(vect.z) / VMag));
}
//****************************************************************************************************************

bool
operator>(const vector3d &one, const vector3d &two)
{
    return ((one.x >= two.x) && (one.y >= two.y) && (one.z >= two.z) &&
            !(one == two));
}

bool
operator<(const vector3d &one, const vector3d &two)
{
    return ((one.x <= two.x) && (one.y <= two.y) && (one.z <= two.z) &&
            !(one == two));
}

bool
operator>=(const vector3d &one, const vector3d &two)
{
    return ((one.x >= two.x) && (one.y >= two.y) && (one.z >= two.z));
}

bool
operator<=(const vector3d &one, const vector3d &two)
{
    return ((one.x <= two.x) && (one.y <= two.y) && (one.z <= two.z));
}

bool
operator==(const vector3d &one, const vector3d &two)
{
    return one.x == two.x && one.y == two.y && one.z == two.z;
}

bool
operator!=(const vector3d &one, const vector3d &two)
{
    return !(one == two);
}

//****************************************************************************************************************

vector3d
operator+(const vector3d &one, const vector3d &two)
{
    vector3d RetVal;
    RetVal.x = one.x + two.x;
    RetVal.y = one.y + two.y;
    RetVal.z = one.z + two.z;
    return RetVal;
}

vector3d
operator-(const vector3d &one, const vector3d &two)
{
    vector3d Vtemp;
    Vtemp.x = one.x - two.x;
    Vtemp.y = one.y - two.y;
    Vtemp.z = one.z - two.z;

    return Vtemp;
}

//****************************************************************************************************************

float
Distance(const vector3d &one, const vector3d &two)
{
    float A = (one.x - two.x);
    float B = (one.y - two.y);
    float C = (one.z - two.z);
    float D = (A * A) + (B * B) + (C * C);

    return float(sqrt(D));
}

//****************************************************************************************************************

std::ostream &
operator<<(std::ostream &os, const vector3d &vec)
{
    os << vec.x << " " << vec.y << " " << vec.z;
    return os;
}

std::istream &
operator>>(std::istream &in, vector3d &vec)
{
    in >> vec.x;
    in >> vec.y;
    in >> vec.z;

    return in;
}

//****************************************************************************************************************

vector3d
operator*(float scalar, const vector3d &v)
{
    vector3d Ret;
    Ret.x = scalar * v.x;
    Ret.y = scalar * v.y;
    Ret.z = scalar * v.z;
    return Ret;
}

//diferent parameter order
vector3d
operator*(const vector3d &v, float scalar)
{
    vector3d Ret;
    Ret.x = scalar * v.x;
    Ret.y = scalar * v.y;
    Ret.z = scalar * v.z;
    return Ret;
}

vector3d
operator/(const vector3d &v, float scalar)
{
    vector3d Ret;
    Ret.x = v.x / scalar;
    Ret.y = v.y / scalar;
    Ret.z = v.z / scalar;
    return Ret;
}

void
ExpandBoundingBoxes(vector3d &max, vector3d &min, const vector3d &cur)
{
    if (cur.x > max.x)
        max.x = cur.x;
    if (cur.y > max.y)
        max.y = cur.y;
    if (cur.z > max.z)
        max.z = cur.z;

    if (cur.x < min.x)
        min.x = cur.x;
    if (cur.y < min.y)
        min.y = cur.y;
    if (cur.z < min.z)
        min.z = cur.z;
}

float
FindObjectRadius(const vector3d &max, const vector3d &min, const vector3d &center)
{
    vector3d temp_vector;
    // Set Radius
    if (std::fabs(max.x - center.x) > std::fabs(center.x - min.x))
        temp_vector.x = std::fabs(max.x - center.x);
    else
        temp_vector.x = std::fabs(center.x - min.x);

    if (std::fabs(max.y - center.y) > std::fabs(center.y - min.y))
        temp_vector.y = std::fabs(max.y - center.y);
    else
        temp_vector.y = std::fabs(center.y - min.y);

    if (std::fabs(max.z - center.z) > std::fabs(center.z - min.z))
        temp_vector.z = std::fabs(max.z - center.z);
    else
        temp_vector.z = std::fabs(center.z - min.z);
    return Magnitude(temp_vector);
}

//returns distance of p from the line defined as starting at lp and
//going in the direction of ln, is negitive if the point is behind
//the start of the line
float
point_line_distance(const vector3d &p, const vector3d &lp, const vector3d &ln)
{
    const vector3d direction = MakeUnitVector(ln);

    vector3d nearest;
    float comp;

    comp = dot(p - lp, direction);
    nearest = lp + direction * comp;

    if (comp < 0.0f)
        return -1.0f * Distance(nearest, p);
    else
        return Distance(nearest, p);
}

vector3d
plane_line_intersect(vector3d plane_pt, vector3d plane_norm, vector3d line_pt,
                     vector3d line_norm, bool *success)
{
    vector3d w = line_pt - plane_pt;

    float d = -dot(plane_norm, line_norm);

    if (d == 0.0f) {
        if (success)
            *success = false;
        return vector3d(0, 0, 0);
    }
    if (success)
        *success = true;
    vector3d temp(line_norm);
    return line_pt + temp * (dot(plane_norm, w) / d);
}

//returns the closest point on the given line
vector3d
closest_point_on_line(vector3d p, vector3d lp, vector3d ln)
{
    ln = MakeUnitVector(ln);

    return lp + ln * dot(p - lp, ln);
}

float
matrix_determinant_from_vectors(vector3d v1, vector3d v2, vector3d v3)
{
    float ans;
    ans = v1.x * v2.y * v3.z;
    ans += v2.x * v3.y * v1.z;
    ans += v3.x * v1.y * v2.z;
    ans -= v1.z * v2.y * v3.x;
    ans -= v2.z * v3.y * v1.x;
    ans -= v3.z * v1.y * v2.x;

    return ans;
}

vector3d
closest_point_between_lines(vector3d p1, vector3d v1, vector3d p2, vector3d v2)
{
    vector3d cross, delta;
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
        return vector3d(0, 0, 0);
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
point_face(const vector3d &point, std::span< const vector3d > verts,
           const vector3d &normal)
{
    vector3d t;
    int i0, i1, i2;

    //project polygon onto plane by finding largest component of normal
    t.x = std::fabs(normal[0]);
    t.y = std::fabs(normal[1]);
    t.z = std::fabs(normal[2]);

    if (t.x > t.y)
        if (t.x > t.z)
            i0 = 0;
        else
            i0 = 2;
    else if (t.y > t.z)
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
