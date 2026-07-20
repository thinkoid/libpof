#include "geometry/vec3d.hh"
#include "geometry/transform.hh"
#include "model/types.hh"

#include <cassert>
#include <type_traits>

static_assert(std::is_same_v< geom::vec_t, std::array< float, 3 > >);

namespace {

void
assert_vector(const geom::vec_t &actual, const geom::vec_t &expected)
{
    assert(actual == expected);
}

} // namespace

int
main()
{
    geom::vec_t value{ 1.0f, 2.0f, 3.0f };
    assert(value[0] == 1.0f);
    assert(value[1] == 2.0f);
    assert(value[2] == 3.0f);

    value[1] = 4.0f;
    assert(value[1] == 4.0f);

    geom::vec_t arithmetic{ 1.0f, 2.0f, 3.0f };
    arithmetic += geom::vec_t{ 3.0f, 2.0f, 1.0f };
    assert((arithmetic == geom::vec_t{ 4.0f, 4.0f, 4.0f }));
    assert((arithmetic - geom::vec_t{ 1.0f, 2.0f, 3.0f } ==
            geom::vec_t{ 3.0f, 2.0f, 1.0f }));
    arithmetic *= 2.0f;
    assert((arithmetic == geom::vec_t{ 8.0f, 8.0f, 8.0f }));
    assert((arithmetic / 4.0f == geom::vec_t{ 2.0f, 2.0f, 2.0f }));
    assert((0.5f * arithmetic == geom::vec_t{ 4.0f, 4.0f, 4.0f }));

    assert(geom::hash_of(value) == geom::hash_of(value));

    assert_vector(geom::cross({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }),
                  { 0.0f, 0.0f, 1.0f });

    geom::vec_t min{ -1.0f, -1.0f, -1.0f };
    geom::vec_t max{ 1.0f, 1.0f, 1.0f };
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
