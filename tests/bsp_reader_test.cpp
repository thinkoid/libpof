// -*- mode: c++; -*-
// Characterization test for the BSP tree walker. Hand-builds a small BSP blob
// -- a DEFPOINTS chunk defining two vertices and their normals, one FLATPOLY
// referencing them, and an EOF chunk -- then checks the polygon BSPTransPMF
// produces. Pins vertex/normal indexing and the POFTranslate x-flip so the
// reader rewrite has to reproduce the exact geometry.

#include <bsp/funcs.hh>
#include <bsp/types.hh>
#include <model/types.hh>

#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace {

struct blob_builder
{
    std::vector< std::byte > bytes;

    void u8(std::uint8_t v) { bytes.push_back(std::byte{ v }); }
    void u16(std::uint16_t v)
    {
        u8(v & 0xff);
        u8((v >> 8) & 0xff);
    }
    void u32(std::uint32_t v)
    {
        for (int i = 0; i < 4; ++i)
            u8((v >> (8 * i)) & 0xff);
    }
    void i32(std::int32_t v) { u32(std::bit_cast< std::uint32_t >(v)); }
    void f32(float v) { u32(std::bit_cast< std::uint32_t >(v)); }
    void vec3(float a, float b, float c)
    {
        f32(a);
        f32(b);
        f32(c);
    }
};

} // namespace

int
main()
{
    blob_builder b;

    // DEFPOINTS chunk @ 0
    b.i32(1);  // id = DEFPOINTS
    b.i32(70); // size (whole chunk)
    b.i32(2);  // n_verts
    b.i32(2);  // n_norms
    b.i32(22); // offset from chunk start to vertex data
    b.u8(1);
    b.u8(1); // norm_counts: one normal per vertex
    b.vec3(1, 0, 0);
    b.vec3(0, 0, 1); // vertex 0, normal 0
    b.vec3(0, 1, 0);
    b.vec3(0, 0, -1); // vertex 1, normal 1

    // SORTNORM chunk @ 70 -- branches to the FLATPOLY via front_offset
    b.i32(4);  // id = SORTNORM
    b.i32(80); // size
    b.vec3(0, 0, 1);
    b.vec3(0, 0, 0);
    b.i32(0);  // reserved
    b.i32(80); // front_offset -> 70 + 80 = 150 (the FLATPOLY)
    b.i32(0);  // back_offset
    b.i32(0);  // prelist_offset
    b.i32(0);  // postlist_offset
    b.i32(0);  // online_offset
    b.vec3(-1, -1, -1);
    b.vec3(1, 1, 1);

    // FLATPOLY chunk @ 150
    b.i32(2);  // id = FLATPOLY
    b.i32(56); // size = 44 + 4 * nverts
    b.vec3(0, 0, 1);
    b.vec3(0, 0, 0);
    b.f32(1.0f);
    b.i32(3); // nverts
    b.u8(255);
    b.u8(0);
    b.u8(0);
    b.u8(0); // red, green, blue, pad
    b.u16(0);
    b.u16(0); // vert 0: vertnum 0, normnum 0
    b.u16(1);
    b.u16(1); // vert 1: vertnum 1, normnum 1
    b.u16(1);
    b.u16(0); // vert 2: vertnum 1, normnum 0

    // EOF chunk @ 206
    b.i32(0);
    b.i32(8);

    assert(b.bytes.size() == 214);

    pof::bsp::defpoints_t points;
    pof::model::poly_array_t polygons(10);
    unsigned int upolys = 0;

    pof::bsp::BSPTransPMF(std::span< const std::byte >{ b.bytes }, 0u, points,
                          polygons, upolys);

    assert(upolys == 1);

    const auto &p = polygons[0];
    assert(p.texture_id == -1);
    assert(p.verts.size() == 3);

    // POFTranslate negates x; vertnum/normnum index the decoded arrays.
    assert((p.verts[0].point == geom::vec_t{ -1, 0, 0 }));
    assert((p.verts[1].point == geom::vec_t{ 0, 1, 0 }));
    assert((p.verts[2].point == geom::vec_t{ 0, 1, 0 }));
    assert((p.verts[1].norm == geom::vec_t{ 0, 0, -1 }));
    assert((p.verts[2].norm == geom::vec_t{ 0, 0, 1 }));

    return 0;
}
