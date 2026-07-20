// -*- mode: c++; -*-
#include <geometry/transform.hh>

#include <cassert>
#include <cmath>
#include <numbers>

namespace pof::geometry {

transform_t
basis_to_x_axis(vec3_t< float > axis)
{
    axis = unit_from(axis);

    vec3_t< float > perpendicular{ 1.0f, 0.0f, 0.0f };
    perpendicular -= dot(perpendicular, axis) / dot(axis, axis) * axis;
    if (perpendicular == vec3_t< float >{}) {
        perpendicular = { 0.0f, 1.0f, 0.0f };
        perpendicular -= dot(perpendicular, axis) / dot(axis, axis) * axis;
    }
    perpendicular = unit_from(perpendicular);

    return mat3_from_rows(axis, perpendicular,
                          unit_from(cross(axis, perpendicular)));
}

transform_t
rotation_about_x(float angle_degrees)
{
    transform_t result{};
    if (std::fabs(angle_degrees - std::round(angle_degrees)) < 1.0e-4f &&
        static_cast< int >(std::round(angle_degrees)) % 90 == 0) {
        const int quarter_turns = static_cast< int >(std::round(angle_degrees)) /
                                  90;
        const int quarters = (quarter_turns % 4 + 4) % 4;
        switch (quarters) {
        case 0:
            result.a[1][1] = 1.0f;
            break;
        case 1:
            result.a[2][1] = 1.0f;
            break;
        case 2:
            result.a[1][1] = -1.0f;
            break;
        case 3:
            result.a[2][1] = -1.0f;
            break;
        }
    }
    else {
        const float angle = angle_degrees * std::numbers::pi_v< float > / 180.0f;
        result.a[1][1] = std::cos(angle);
        result.a[2][1] = std::sin(angle);
    }
    result.a[2][2] = result.a[1][1];
    result.a[1][2] = -result.a[2][1];
    result.a[0][0] = 1.0f;
    return result;
}

transform_t
transform_from_4x4(std::span< const float > values)
{
    assert(values.size() >= 16);
    return mat3_from_rows(vec3_t< float >{ values[0], values[1], values[2] },
                          vec3_t< float >{ values[4], values[5], values[6] },
                          vec3_t< float >{ values[8], values[9], values[10] });
}

float
mean_scale(const transform_t &transform)
{
    const vec3_t< float > origin{};
    return (dist(origin, transform * vec3_t< float >{ 1.0f, 0.0f, 0.0f }) +
            dist(origin, transform * vec3_t< float >{ 0.0f, 1.0f, 0.0f }) +
            dist(origin, transform * vec3_t< float >{ 0.0f, 0.0f, 1.0f })) /
           3.0f;
}

} // namespace pof::geometry
