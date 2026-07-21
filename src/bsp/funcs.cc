// -*- mode: c++; -*-
#include <bsp/funcs.hh>
#include <bsp/reader.hh>

namespace pof::bsp {

geom::vec_t
POFTranslate(geom::vec_t v)
{
    v[0] = -v[0];
    return v;
}

namespace {

// Sortnorm branches nest with the tree's depth (sequential chunks are a loop,
// not recursion), so this bounds real trees generously while stopping a
// malformed cyclic offset from recursing forever.
constexpr int max_bsp_depth = 4096;

void
append_poly(pof::model::poly_array_t &polygons, unsigned int &upolys,
            const pof::model::poly_t &poly)
{
    if (upolys >= polygons.size())
        polygons.resize(polygons.size() * 2);
    polygons[upolys] = poly;
    upolys++;
}

// `r` is positioned just past the block header, at the polygon body.
void
read_flat_poly(reader &r, const defpoints_t &points,
               pof::model::poly_array_t &polygons, unsigned int &upolys)
{
    flat_poly_t fpoly;
    fpoly.read(r);

    pof::model::poly_t poly;
    poly.norm = POFTranslate(fpoly.normal);
    poly.center = POFTranslate(fpoly.center);
    poly.radius = fpoly.radius;
    poly.texture_id = -1;
    poly.red = fpoly.red;
    poly.green = fpoly.green;
    poly.blue = fpoly.blue;
    poly.verts.resize(fpoly.nverts);

    for (int i = 0; i < fpoly.nverts; i++) {
        poly.verts[i].point =
            POFTranslate(points.vertex_data[fpoly.verts[i].vertnum]);
        poly.verts[i].norm =
            POFTranslate(points.normals[fpoly.verts[i].normnum]);
        poly.verts[i].u = 0;
        poly.verts[i].v = 0;
    }

    append_poly(polygons, upolys, poly);
}

void
read_tmap_poly(reader &r, const defpoints_t &points,
               pof::model::poly_array_t &polygons, unsigned int &upolys)
{
    tmap_poly_t tpoly;
    tpoly.read(r);

    pof::model::poly_t poly;
    poly.norm = POFTranslate(tpoly.normal);
    poly.center = POFTranslate(tpoly.center);
    poly.radius = tpoly.radius;
    poly.texture_id = tpoly.tmap_num;
    poly.verts.resize(tpoly.nverts);

    for (int i = 0; i < tpoly.nverts; i++) {
        poly.verts[i].point =
            POFTranslate(points.vertex_data[tpoly.verts[i].vertnum]);
        poly.verts[i].norm =
            POFTranslate(points.normals[tpoly.verts[i].normnum]);
        poly.verts[i].u = tpoly.verts[i].u;
        poly.verts[i].v = tpoly.verts[i].v;
    }

    append_poly(polygons, upolys, poly);
}

void
walk(std::span< const std::byte > data, std::uint32_t offset,
     defpoints_t &points, pof::model::poly_array_t &polygons,
     unsigned int &upolys, int depth)
{
    if (depth > max_bsp_depth)
        throw parse_error("bsp: tree too deep");

    // Sequential chunks (defpoints, polys, boundbox) advance this loop; only
    // sortnorm branches recurse.
    for (;;) {
        reader r{ data, offset };
        block_header_t hdr;
        hdr.read(r); // r is now at the chunk body

        switch (hdr.id) {
        case 0: // end of tree
            return;

        case 1: // DEFPOINTS
            points.read(r, offset);
            break;

        case 2: // FLATPOLY
            read_flat_poly(r, points, polygons, upolys);
            break;

        case 3: // TMAPPOLY
            read_tmap_poly(r, points, polygons, upolys);
            break;

        case 4: { // SORTNORM
            sort_norm_t snorm;
            snorm.read(r);

            const int branches[] = {
                snorm.front_offset, snorm.back_offset, snorm.prelist_offset,
                snorm.postlist_offset, snorm.online_offset,
            };
            for (int branch : branches)
                if (branch)
                    walk(data, offset + static_cast< std::uint32_t >(branch),
                         points, polygons, upolys, depth + 1);
            return; // sortnorm has no sequential successor
        }

        case 5: // BOUNDBOX
            break;

        default:
            return;
        }

        if (hdr.size <= 0)
            throw parse_error("bsp: non-positive chunk size");
        offset += static_cast< std::uint32_t >(hdr.size);
    }
}

} // namespace

void
BSPTransPMF(std::span< const std::byte > data, std::uint32_t offset,
            defpoints_t &points, pof::model::poly_array_t &polygons,
            unsigned int &upolys)
{
    walk(data, offset, points, polygons, upolys, 0);
}

} // namespace pof::bsp
