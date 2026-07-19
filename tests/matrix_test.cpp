#include "geometry/matrix.hh"

#include <cassert>

namespace {

void
assert_vector(const geom::vec3_t< float > &actual,
              const geom::vec3_t< float > &expected)
{
    assert(actual[0] == expected[0]);
    assert(actual[1] == expected[1]);
    assert(actual[2] == expected[2]);
}

} // namespace

int
main()
{
    const geom::vec3_t< float > point{ 1.0f, 2.0f, 3.0f };

    matrix_4x4 matrix;
    assert_vector(matrix * point, point);

    matrix.Translate(geom::vec3_t< float >{ 4.0f, 5.0f, 6.0f });
    assert_vector(matrix * point, geom::vec3_t< float >{ 5.0f, 7.0f, 9.0f });

    matrix.PushMatrix();
    matrix.LoadIdentity();
    matrix.set_right(geom::vec3_t< float >{ 0.0f, 1.0f, 0.0f });
    matrix.set_up(geom::vec3_t< float >{ 1.0f, 0.0f, 0.0f });
    assert_vector(matrix.multiply_rot(point),
                  geom::vec3_t< float >{ 2.0f, 1.0f, 3.0f });

    matrix.PopMatrix();
    assert_vector(matrix * point, geom::vec3_t< float >{ 5.0f, 7.0f, 9.0f });

    m4x4 value;
    value.vals[0][0] = 2.0f;
    m4x4 copy = value;
    assert(copy.vals[0][0] == 2.0f);
    assert(copy.vals[3][3] == 0.0f);
}
