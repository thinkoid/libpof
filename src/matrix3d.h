#ifndef _MATRIX3D_H_
#define _MATRIX3D_H_

#include "vec3d.h"

#include <string>
#include <vector>

std::string write_vector3d(geom::vec3_t< float > vec,
                           geom::vec3_t< float > scale);

struct matrix
{
    float a2d[3][3]{};

    matrix();

    // Construct a change of basis from e1,e2,e3 to the given vector
    explicit matrix(geom::vec3_t< float > basis);

    // Construct a rotation matrix from a given rotation angle
    explicit matrix(float angle);

    explicit matrix(const std::vector< float > &values);

    std::string tostring() const;

    float scale() const;

    explicit matrix(const float (&values)[3][3]);

    matrix(const geom::vec3_t< float > &right, const geom::vec3_t< float > &up,
           const geom::vec3_t< float > &forward);

    matrix operator*(float factor) const;

    matrix operator+(const matrix &other) const;

    matrix invert() const;

    float determinant() const;
};

geom::vec3_t< float > operator*(const matrix &transform,
                                const geom::vec3_t< float > &vector);
matrix operator%(const matrix &one, const matrix &two);

#endif /* _MATRIX3D_H_ */
