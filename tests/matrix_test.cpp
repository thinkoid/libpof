#include "matrix.h"

#include <cassert>

namespace {

void
assert_vector(const vector3d &actual, const vector3d &expected)
{
    assert(actual.x == expected.x);
    assert(actual.y == expected.y);
    assert(actual.z == expected.z);
}

} // namespace

int
main()
{
    const vector3d point(1.0f, 2.0f, 3.0f);

    matrix_4x4 matrix;
    assert_vector(matrix * point, point);

    matrix.Translate(vector3d(4.0f, 5.0f, 6.0f));
    assert_vector(matrix * point, vector3d(5.0f, 7.0f, 9.0f));

    matrix.PushMatrix();
    matrix.LoadIdentity();
    matrix.set_right(vector3d(0.0f, 1.0f, 0.0f));
    matrix.set_up(vector3d(1.0f, 0.0f, 0.0f));
    assert_vector(matrix.multiply_rot(point), vector3d(2.0f, 1.0f, 3.0f));

    matrix.PopMatrix();
    assert_vector(matrix * point, vector3d(5.0f, 7.0f, 9.0f));

    m4x4 value;
    value.vals[0][0] = 2.0f;
    m4x4 copy = value;
    assert(copy.vals[0][0] == 2.0f);
    assert(copy.vals[3][3] == 0.0f);
}
