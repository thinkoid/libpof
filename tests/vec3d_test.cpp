#include "geometry/vec3d.hh"
#include "geometry/transform.hh"
#include "model/types.hh"

#include <cassert>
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

    geom::vec3_t< float > min{ -1.0f, -1.0f, -1.0f };
    geom::vec3_t< float > max{ 1.0f, 1.0f, 1.0f };
    geom::expand_bounds(min, max, { -2.0f, 3.0f, 0.5f });
    assert_vector(min, { -2.0f, -1.0f, -1.0f });
    assert_vector(max, { 1.0f, 3.0f, 1.0f });

    const geom::transform_t identity = geom::identity_mat3< float >();
    assert_vector(identity * value, value);

    pof::model::header_data header;
    assert(header.MOI[0][0] == 1.0f);
    assert(header.MOI[1][1] == 1.0f);
    assert(header.MOI[2][2] == 1.0f);
    pof::model::header_data header_copy = header;
    header_copy.MOI[0][0] = 2.0f;
    assert(header.MOI[0][0] == 1.0f);
    assert(header_copy.MOI[0][0] == 2.0f);
}
