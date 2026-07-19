// -*- mode: c++; -*-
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

    // A default matrix is the identity.
    geom::matrix4x4_t identity;
    assert_vector(identity * point, point);

    // Translation lives in row 3 and is added by the full transform.
    geom::matrix4x4_t translate;
    translate.set_position(geom::vec3_t< float >{ 4.0f, 5.0f, 6.0f });
    assert_vector(translate * point, geom::vec3_t< float >{ 5.0f, 7.0f, 9.0f });

    // multiply_rot ignores translation and uses the basis rows only; here the
    // right and up axes are swapped, so x and y trade places.
    geom::matrix4x4_t rotate;
    rotate.set_right(geom::vec3_t< float >{ 0.0f, 1.0f, 0.0f });
    rotate.set_up(geom::vec3_t< float >{ 1.0f, 0.0f, 0.0f });
    assert_vector(rotate.multiply_rot(point),
                  geom::vec3_t< float >{ 2.0f, 1.0f, 3.0f });

    // Inverting a pure translation negates it.
    geom::matrix4x4_t inverse;
    inverse.set_position(geom::vec3_t< float >{ 4.0f, 5.0f, 6.0f });
    inverse.invert();
    assert_vector(inverse * point, geom::vec3_t< float >{ -3.0f, -3.0f, -3.0f });
}
