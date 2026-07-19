/***************************************************************************
                          matrix.h  -  matrix mathmatics module
                             -------------------
    begin                : Sun Nov 3 2002
    copyright            : (C) 2002 by Derek Meek
    email                : kazan@cs.iastate.edu
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#if !defined(__matrix__h_)
#define __matrix__h_

#include "vec3d.h"
#include <array>
#include <cmath>
#include <stack>

struct m4x4
{
    std::array< std::array< float, 4 >, 4 > vals{};

    m4x4 operator*(const m4x4 &rhv) const;
};

class matrix_4x4
{
private:
    m4x4 myMatrix;
    std::stack< m4x4 > matrixStack;

public:
    matrix_4x4() // sets up the matrix as an identity matrix
    {
        myMatrix.vals[0][0] = myMatrix.vals[1][1] = 1;
        myMatrix.vals[2][2] = myMatrix.vals[3][3] = 1;
    }

    explicit matrix_4x4(const m4x4 &val)
        : myMatrix(val)
    { }

    void LoadIdentity()
    {
        myMatrix = {};
        myMatrix.vals[0][0] = myMatrix.vals[1][1] = 1;
        myMatrix.vals[2][2] = myMatrix.vals[3][3] = 1;
    }
    // vector and matrix arithmetic
    geom::vec3_t< float > operator*(const geom::vec3_t< float > &point) const;
    geom::vec3_t< float > multiply_rot(const geom::vec3_t< float > &point) const;
    //same as above exept it has the fourth element as 0 rather than 1
    //thus only takes rotation into account

    // matrix arithmetic
    matrix_4x4 operator*(const matrix_4x4 &rhv) const;

    // accessors
    float *operator[](int n) { return myMatrix.vals[n].data(); }
    const float *operator[](int n) const { return myMatrix.vals[n].data(); }

    float &operator()(int x, int y) { return myMatrix.vals[x][y]; }

    const m4x4 &MyMatrix() const { return myMatrix; }

    //mutliplies the current matrix by a matrix produced by the named operation
    void RotateX(float xr);
    void RotateY(float yr);
    void RotateZ(float zr);
    void Rotate(geom::vec3_t< float > rotation);
    void Scale(float sz);
    void Scale(geom::vec3_t< float > scale);
    void Translate(geom::vec3_t< float > trans);

    // matrix stack
    void PushMatrix() { matrixStack.push(myMatrix); }

    void PopMatrix()
    {
        myMatrix = matrixStack.top();
        matrixStack.pop();
    }

    void set_right(const geom::vec3_t< float > &value);
    void set_up(const geom::vec3_t< float > &value);
    void set_forward(const geom::vec3_t< float > &value);
    void set_position(const geom::vec3_t< float > &value);

    void Invert();
};

#endif
