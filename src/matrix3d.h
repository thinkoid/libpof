#ifndef _MATRIX3D_H_
#define _MATRIX3D_H_

#include "vector3d.h"

#include <string>
#include <vector>

std::string write_vector3d(vector3d vec, vector3d scale);

struct matrix
{
    float a2d[3][3]{};

    matrix();

    // Construct a change of basis from e1,e2,e3 to the given vector
    explicit matrix(vector3d basis);

    // Construct a rotation matrix from a given rotation angle
    explicit matrix(float angle);

    explicit matrix(const std::vector< float > &values);

    std::string tostring() const;

    float scale() const;

    explicit matrix(const float (&values)[3][3]);

    matrix(const vector3d &right, const vector3d &up, const vector3d &forward);

    matrix operator*(float factor) const;

    matrix operator+(const matrix &other) const;

    matrix invert() const;

    float determinant() const;
};

vector3d operator*(const matrix &transform, const vector3d &vector);
matrix operator%(const matrix &one, const matrix &two);

#endif /* _MATRIX3D_H_ */
