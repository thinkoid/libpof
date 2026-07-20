// -*- mode: c++; -*-
#include <geometry/matrix.hh>

namespace pof::geometry {

vec3_t< float >
matrix4x4_t::operator*(const vec3_t< float > &point) const
{
    return { point[0] * m_mat.a[0][0] + point[1] * m_mat.a[1][0] +
                 point[2] * m_mat.a[2][0] + m_mat.a[3][0],
             point[0] * m_mat.a[0][1] + point[1] * m_mat.a[1][1] +
                 point[2] * m_mat.a[2][1] + m_mat.a[3][1],
             point[0] * m_mat.a[0][2] + point[1] * m_mat.a[1][2] +
                 point[2] * m_mat.a[2][2] + m_mat.a[3][2] };
}

vec3_t< float >
matrix4x4_t::multiply_rot(const vec3_t< float > &point) const
{
    return { point[0] * m_mat.a[0][0] + point[1] * m_mat.a[1][0] +
                 point[2] * m_mat.a[2][0],
             point[0] * m_mat.a[0][1] + point[1] * m_mat.a[1][1] +
                 point[2] * m_mat.a[2][1],
             point[0] * m_mat.a[0][2] + point[1] * m_mat.a[1][2] +
                 point[2] * m_mat.a[2][2] };
}

namespace {

void
set_row(boost::qvm::mat< float, 4, 4 > &mat, int row, const vec3_t< float > &v)
{
    mat.a[row][0] = v[0];
    mat.a[row][1] = v[1];
    mat.a[row][2] = v[2];
}

} // namespace

void
matrix4x4_t::set_right(const vec3_t< float > &value)
{
    set_row(m_mat, 0, value);
}

void
matrix4x4_t::set_up(const vec3_t< float > &value)
{
    set_row(m_mat, 1, value);
}

void
matrix4x4_t::set_forward(const vec3_t< float > &value)
{
    set_row(m_mat, 2, value);
}

void
matrix4x4_t::set_position(const vec3_t< float > &value)
{
    set_row(m_mat, 3, value);
}

} // namespace pof::geometry
