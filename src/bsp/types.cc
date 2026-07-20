// -*- mode: c++; -*-
#include <bsp/types.hh>
#include <bsp/reader.hh>

namespace pof::bsp {

void
block_header_t::read(reader &r)
{
    id = r.i32();
    size = r.i32();
}

void
defpoints_t::read(reader &r, std::size_t chunk_start)
{
    n_verts = r.i32();
    n_norms = r.i32();
    offset = r.i32();

    norm_counts.resize(n_verts);
    for (auto &count : norm_counts)
        count = r.u8();

    // The vertex data lives at a chunk-relative offset, past the norm counts.
    r.seek(chunk_start + offset);

    vertex_data.resize(n_verts);
    normals.clear();
    for (int i = 0; i < n_verts; i++) {
        vertex_data[i] = r.vec3();
        // Each vertex is followed by its normals; flatten them in order.
        for (int n = 0; n < int(norm_counts[i]); n++)
            normals.push_back(r.vec3());
    }
}

void
flat_vertex_t::read(reader &r)
{
    vertnum = r.u16();
    normnum = r.u16();
}

void
flat_poly_t::read(reader &r)
{
    normal = r.vec3();
    center = r.vec3();
    radius = r.f32();
    nverts = r.i32();
    red = r.u8();
    green = r.u8();
    blue = r.u8();
    pad = r.u8();

    verts.resize(nverts);
    for (auto &vert : verts)
        vert.read(r);
}

void
tmap_vertex_t::read(reader &r)
{
    vertnum = r.u16();
    normnum = r.u16();
    u = r.f32();
    v = r.f32();
}

void
tmap_poly_t::read(reader &r)
{
    normal = r.vec3();
    center = r.vec3();
    radius = r.f32();
    nverts = r.i32();
    tmap_num = r.i32();

    verts.resize(nverts);
    for (auto &vert : verts)
        vert.read(r);
}

void
sort_norm_t::read(reader &r)
{
    plane_normal = r.vec3();
    plane_point = r.vec3();
    reserved = r.i32();
    front_offset = r.i32();
    back_offset = r.i32();
    prelist_offset = r.i32();
    postlist_offset = r.i32();
    online_offset = r.i32();
    min_bounding_box_point = r.vec3();
    max_bounding_box_point = r.vec3();
}

} // namespace pof::bsp
