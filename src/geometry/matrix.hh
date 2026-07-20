// -*- mode: c++; -*-

#pragma once

#include <geometry/vec3d.hh>

#include <boost/qvm/mat.hpp>
#include <boost/qvm/mat_operations.hpp>

namespace pof::geometry {

// A 4x4 transform in the row-vector convention (v' = v * M, translation in
// row 3) matching the OpenGL modelview matrices it manipulates. Storage is a
// boost::qvm matrix, so identity, multiplication, and inversion come from the
// library rather than hand-rolled code.
class matrix4x4_t
{
    boost::qvm::mat< float, 4, 4 > m_mat;

public:
    matrix4x4_t() { boost::qvm::set_identity(m_mat); }

    // Pointer to a row of the 16 contiguous floats, for glGetFloatv and
    // glMultMatrixf. operator[](0) addresses the whole matrix.
    float *operator[](int row) { return m_mat.a[row]; }
    const float *operator[](int row) const { return m_mat.a[row]; }

    float &operator()(int row, int col) { return m_mat.a[row][col]; }

    vec3_t< float > operator*(const vec3_t< float > &point) const;
    vec3_t< float > multiply_rot(const vec3_t< float > &point) const;

    void set_right(const vec3_t< float > &value);
    void set_up(const vec3_t< float > &value);
    void set_forward(const vec3_t< float > &value);
    void set_position(const vec3_t< float > &value);

    void invert() { m_mat = boost::qvm::inverse(m_mat); }
};

} // namespace pof::geometry
