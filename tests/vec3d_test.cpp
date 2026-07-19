#include "geometry/vec3d.hh"
#include "geometry/transform.hh"
#include "model/pcs_file_types.hh"

#include <cassert>
#include <cmath>
#include <limits>
#include <numbers>
#include <type_traits>

static_assert(std::is_same_v< geom::vec3_t< float >, std::array< float, 3 > >);
static_assert(std::is_same_v< geom::vec3_t< double >, std::array< double, 3 > >);

namespace {

void
assert_vector(const geom::vec3_t< float > &actual,
              const geom::vec3_t< float > &expected)
{
    assert(actual == expected);
}

void
assert_near(float actual, float expected)
{
    assert(std::fabs(actual - expected) < 1e-6f);
}

} // namespace

int
main()
{
    geom::vec3_t< float > value{ 1.0f, 2.0f, 3.0f };
    assert(value[0] == 1.0f);
    assert(value[1] == 2.0f);
    assert(value[2] == 3.0f);

    value[1] = 4.0f;
    assert(value[1] == 4.0f);
    assert(!geom::is_nan(value));
    for (std::size_t component = 0; component < 3; ++component) {
        geom::vec3_t< float > with_nan{};
        with_nan[component] = std::numeric_limits< float >::quiet_NaN();
        assert(geom::is_nan(with_nan));
    }

    geom::vec3_t< double > arithmetic{ 1.0, 2.0, 3.0 };
    arithmetic += geom::vec3_t< double >{ 3.0, 2.0, 1.0 };
    assert((arithmetic == geom::vec3_t< double >{ 4.0, 4.0, 4.0 }));
    assert((arithmetic - geom::vec3_t< double >{ 1.0, 2.0, 3.0 } ==
            geom::vec3_t< double >{ 3.0, 2.0, 1.0 }));
    arithmetic *= 2.0;
    assert((arithmetic == geom::vec3_t< double >{ 8.0, 8.0, 8.0 }));
    assert((arithmetic / 4.0 == geom::vec3_t< double >{ 2.0, 2.0, 2.0 }));
    assert((0.5 * arithmetic == geom::vec3_t< double >{ 4.0, 4.0, 4.0 }));

    assert(geom::hash_of(value) == geom::hash_of(value));

    assert_vector(geom::cross({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }),
                  { 0.0f, 0.0f, 1.0f });
    assert_vector(geom::normal_to({ 1.0f, 0.0f, 0.0f }, {}, { 0.0f, 1.0f, 0.0f }),
                  { 0.0f, 0.0f, 1.0f });
    assert(std::fabs(geom::angle({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }) -
                     std::numbers::pi_v< float > / 2.0f) < 1e-6f);

    const geom::vec3_t< float > vectors[]{ { 1.0f, 2.0f, 3.0f },
                                           { 3.0f, 4.0f, 5.0f } };
    assert_vector(geom::avg(vectors), { 2.0f, 3.0f, 4.0f });

    const geom::vec3_t< float > direction{ 2.0f, 0.0f, 0.0f };
    assert(geom::signed_dist_to_ray({ 2.0f, 3.0f, 0.0f }, {}, direction) == 3.0f);
    assert(geom::signed_dist_to_ray({ -2.0f, 3.0f, 0.0f }, {}, direction) ==
           -3.0f);
    assert_vector(direction, { 2.0f, 0.0f, 0.0f });

    geom::vec3_t< float > min{ -1.0f, -1.0f, -1.0f };
    geom::vec3_t< float > max{ 1.0f, 1.0f, 1.0f };
    geom::expand_bounds(min, max, { -2.0f, 3.0f, 0.5f });
    assert_vector(min, { -2.0f, -1.0f, -1.0f });
    assert_vector(max, { 1.0f, 3.0f, 1.0f });
    assert_near(geom::bounding_radius({ -1.0f, -2.0f, -3.0f },
                                      { 4.0f, 1.0f, 2.0f }, {}),
                std::sqrt(29.0f));

    bool intersects = false;
    assert_vector(geom::intersect({ 0.0f, 0.0f, 2.0f }, { 0.0f, 0.0f, 1.0f }, {},
                                  { 0.0f, 0.0f, 1.0f }, &intersects),
                  { 0.0f, 0.0f, 2.0f });
    assert(intersects);
    assert_vector(geom::project_onto_line({ 2.0f, 3.0f, 0.0f }, {}, direction),
                  { 2.0f, 0.0f, 0.0f });
    assert_vector(geom::closest_on_first_line({}, { 1.0f, 0.0f, 0.0f },
                                              { 2.0f, 1.0f, 1.0f },
                                              { 0.0f, 1.0f, 0.0f }),
                  { 2.0f, 0.0f, 0.0f });

    const geom::vec3_t< float > triangle[]{ {},
                                            { 1.0f, 0.0f, 0.0f },
                                            { 0.0f, 1.0f, 0.0f } };
    assert(
        geom::point_face({ 0.25f, 0.25f, 0.0f }, triangle, { 0.0f, 0.0f, 1.0f }));
    assert(
        !geom::point_face({ 1.0f, 1.0f, 0.0f }, triangle, { 0.0f, 0.0f, 1.0f }));

    const geom::mat3_t< float > basis = geom::mat3_from_rows(
        geom::vec3_t< float >{ 1.0f, 2.0f, 3.0f },
        geom::vec3_t< float >{ 4.0f, 5.0f, 6.0f },
        geom::vec3_t< float >{ 7.0f, 8.0f, 9.0f });
    geom::mat3_t< float > copy = basis;
    copy.a[0][0] = 10.0f;
    assert(basis.a[0][0] == 1.0f);
    assert(copy.a[0][0] == 10.0f);

    const geom::mat3_t< float > diagonal = geom::mat3_from_rows(
        geom::vec3_t< float >{ 2.0f, 0.0f, 0.0f },
        geom::vec3_t< float >{ 0.0f, 4.0f, 0.0f },
        geom::vec3_t< float >{ 0.0f, 0.0f, 5.0f });
    const geom::mat3_t< float > inverse = boost::qvm::inverse(diagonal);
    assert_near(inverse.a[0][0], 0.5f);
    assert_near(inverse.a[1][1], 0.25f);
    assert_near(inverse.a[2][2], 0.2f);

    const geom::transform_t identity = geom::identity_mat3< float >();
    assert_vector(identity * value, value);

    const geom::transform_t rows = geom::mat3_from_rows(
        geom::vec3_t< float >{ 1.0f, 2.0f, 3.0f },
        geom::vec3_t< float >{ 4.0f, 5.0f, 6.0f },
        geom::vec3_t< float >{ 7.0f, 8.0f, 9.0f });
    geom::transform_t rows_copy = rows;
    rows_copy.a[0][0] = 10.0f;
    assert(rows.a[0][0] == 1.0f);
    assert(rows_copy.a[0][0] == 10.0f);

    assert_vector(geom::rotation_about_x(90.0f) *
                      geom::vec3_t< float >{ 0.0f, 1.0f, 0.0f },
                  { 0.0f, 0.0f, 1.0f });
    assert_vector(geom::rotation_about_x(-450.0f) *
                      geom::vec3_t< float >{ 0.0f, 1.0f, 0.0f },
                  { 0.0f, 0.0f, -1.0f });

    const geom::transform_t to_x = geom::basis_to_x_axis({ 0.0f, 1.0f, 0.0f });
    assert_vector(to_x * geom::vec3_t< float >{ 0.0f, 1.0f, 0.0f },
                  { 1.0f, 0.0f, 0.0f });

    const std::array< float, 16 > transform_4x4{ 1.0f, 2.0f,  3.0f,  4.0f,
                                                 5.0f, 6.0f,  7.0f,  8.0f,
                                                 9.0f, 10.0f, 11.0f, 12.0f,
                                                 0.0f, 0.0f,  0.0f,  1.0f };
    const geom::transform_t extracted = geom::transform_from_4x4(transform_4x4);
    assert_vector(extracted * geom::vec3_t< float >{ 1.0f, 0.0f, 0.0f },
                  { 1.0f, 5.0f, 9.0f });
    assert_near(geom::mean_scale(diagonal), 11.0f / 3.0f);

    pof::model::header_data header;
    assert(header.MOI[0][0] == 1.0f);
    assert(header.MOI[1][1] == 1.0f);
    assert(header.MOI[2][2] == 1.0f);
    pof::model::header_data header_copy = header;
    header_copy.MOI[0][0] = 2.0f;
    assert(header.MOI[0][0] == 1.0f);
    assert(header_copy.MOI[0][0] == 2.0f);
}
