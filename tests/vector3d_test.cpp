#include "vector3d.h"
#include "matrix3d.h"
#include "pcs_file_dstructs.h"

#include <cassert>
#include <limits>
#include <numbers>
#include <type_traits>

static_assert(std::is_same_v< vec3_t< float >, std::array< float, 3 > >);
static_assert(std::is_same_v< vec3_t< double >, std::array< double, 3 > >);

namespace {

void
assert_vector(const vec3_t< float > &actual, const vec3_t< float > &expected)
{
    assert(actual == expected);
}

} // namespace

int
main()
{
    vec3_t< float > value{ 1.0f, 2.0f, 3.0f };
    assert(value[0] == 1.0f);
    assert(value[1] == 2.0f);
    assert(value[2] == 3.0f);

    value[1] = 4.0f;
    assert(value[1] == 4.0f);
    assert(no_nan(value));
    assert(!no_nan(vec3_t< float >{ std::numeric_limits< float >::quiet_NaN(),
                                    0.0f, 0.0f }));

    assert_vector(CrossProduct({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }),
                  { 0.0f, 0.0f, 1.0f });
    assert_vector(FigureNormal({ 1.0f, 0.0f, 0.0f }, {}, { 0.0f, 1.0f, 0.0f }),
                  { 0.0f, 0.0f, 1.0f });
    assert(std::fabs(Angle({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }) -
                     std::numbers::pi_v< float > / 2.0f) < 1e-6f);

    const vec3_t< float > vectors[]{ { 1.0f, 2.0f, 3.0f }, { 3.0f, 4.0f, 5.0f } };
    assert_vector(AverageVectors(vectors), { 2.0f, 3.0f, 4.0f });

    const vec3_t< float > direction{ 2.0f, 0.0f, 0.0f };
    assert(point_line_distance({ 2.0f, 3.0f, 0.0f }, {}, direction) == 3.0f);
    assert_vector(direction, { 2.0f, 0.0f, 0.0f });

    const vec3_t< float > triangle[]{ {},
                                      { 1.0f, 0.0f, 0.0f },
                                      { 0.0f, 1.0f, 0.0f } };
    assert(point_face({ 0.25f, 0.25f, 0.0f }, triangle, { 0.0f, 0.0f, 1.0f }));
    assert(!point_face({ 1.0f, 1.0f, 0.0f }, triangle, { 0.0f, 0.0f, 1.0f }));

    bobboau::matrix basis({ 1.0f, 2.0f, 3.0f }, { 4.0f, 5.0f, 6.0f },
                          { 7.0f, 8.0f, 9.0f });
    bobboau::matrix copy = basis;
    copy.a2d[0][0] = 10.0f;
    assert(basis.a2d[0][0] == 1.0f);
    assert(copy.a2d[0][0] == 10.0f);

    matrix identity;
    assert_vector(identity * value, value);

    matrix rows({ 1.0f, 2.0f, 3.0f }, { 4.0f, 5.0f, 6.0f }, { 7.0f, 8.0f, 9.0f });
    matrix rows_copy = rows;
    rows_copy.a2d[0][0] = 10.0f;
    assert(rows.a2d[0][0] == 1.0f);
    assert(rows_copy.a2d[0][0] == 10.0f);

    header_data header;
    assert(header.MOI[0][0] == 1.0f);
    assert(header.MOI[1][1] == 1.0f);
    assert(header.MOI[2][2] == 1.0f);
    header_data header_copy = header;
    header_copy.MOI[0][0] = 2.0f;
    assert(header.MOI[0][0] == 1.0f);
    assert(header_copy.MOI[0][0] == 2.0f);
}
