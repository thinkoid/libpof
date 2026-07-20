// -*- mode: c++; -*-
#include <bsp/funcs.hh>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>

#undef max

namespace pof::bsp {

geom::vec3_t< float >
POFTranslate(geom::vec3_t< float > v)
{
    v[0] = -v[0];
    return v;
}

// DIRTY BSP FUNCTIONS - DON'T READ OR YOU'LL HURT YOUR EYE! AAAARGGGGGHHHHHH
// PARSING

void
BSPTransPMF(unsigned int offset, unsigned char *data, defpoints_t &points,
            std::vector< pof::model::polygon_t > &polygons, unsigned int &upolys)
{
    block_header_t blkhdr;
    unsigned char *curpos = data + offset;
    //bound_box_t *bbox;

    blkhdr.Read((char *)curpos);

    switch (blkhdr.id) {
    case 0: // End of Tree
        break;

    case 1: // DEFPOINTS
        points.Read((char *)curpos + blkhdr.MySize(), blkhdr); // interpret block
        BSPTransPMF(offset + blkhdr.size, data, points, polygons,
                    upolys); // continue traversal
        break;

    case 2: // Untextured Poly
        TranslateFPoly(offset, data, points, polygons,
                       upolys); // interpret and continue
        break;

    case 3: // Textured Poly
        TranslateTPoly(offset, data, points, polygons,
                       upolys); // interpret and continue
        break;

    case 4: // Sortnorm
        InterpretSortNorm(offset, data, points, polygons,
                          upolys); // interpret and continue
        break;

    case 5: //boundbox
        BSPTransPMF(offset + blkhdr.size, data, points, polygons,
                    upolys); // continue traversal
        break;
    default:
        break;
    }
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
TranslateFPoly(unsigned int offset, unsigned char *data, defpoints_t &points,
               std::vector< pof::model::polygon_t > &polygons, unsigned int &upolys)
{
    block_header_t blkhdr;
    unsigned char *curpos = data + offset;
    blkhdr.Read((char *)curpos);

    pof::model::polygon_t temp_poly;

    flat_poly_t fpoly;
    fpoly.Read((char *)curpos + blkhdr.MySize(), blkhdr);

    temp_poly.norm = POFTranslate(fpoly.normal);
    temp_poly.texture_id = -1;
    temp_poly.verts.resize(fpoly.nverts);

    for (int i = 0; i < fpoly.nverts; i++) {
        temp_poly.verts[i].point = POFTranslate(
            points.vertex_data[fpoly.verts[i].vertnum].vertex);
        temp_poly.verts[i].norm = POFTranslate(
            points.normals[fpoly.verts[i].normnum]);

        temp_poly.verts[i].u = 0;
        temp_poly.verts[i].v = 0;
    }

    if (upolys >= polygons.size()) {
        polygons.resize(polygons.size() * 2);
    }
    polygons[upolys] = temp_poly;
    upolys++;

    BSPTransPMF(offset + blkhdr.size, data, points, polygons,
                upolys); // continue traversal
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
TranslateTPoly(unsigned int offset, unsigned char *data, defpoints_t &points,
               std::vector< pof::model::polygon_t > &polygons, unsigned int &upolys)
{
    block_header_t blkhdr;
    unsigned char *curpos = data + offset;
    blkhdr.Read((char *)curpos);

    tmap_poly_t tpoly;
    pof::model::polygon_t temp_poly;

    tpoly.Read((char *)curpos + blkhdr.MySize(), blkhdr);
    // 2^32-1 = 4294967295
    // 2^8-1 = 255

    temp_poly.norm = POFTranslate(tpoly.normal);
    temp_poly.texture_id = tpoly.tmap_num;
    temp_poly.verts.resize(tpoly.nverts);
    //norm = tpoly.normal

    for (int i = 0; i < tpoly.nverts; i++) {
        temp_poly.verts[i].point = POFTranslate(
            points.vertex_data[tpoly.verts[i].vertnum].vertex);
        temp_poly.verts[i].norm = POFTranslate(
            points.normals[tpoly.verts[i].normnum]);

        temp_poly.verts[i].u = tpoly.verts[i].u;
        temp_poly.verts[i].v = tpoly.verts[i].v;
    }

    if (upolys >= polygons.size()) {
        polygons.resize(polygons.size() * 2);
    }
    polygons[upolys] = temp_poly;
    upolys++;

    BSPTransPMF(offset + blkhdr.size, data, points, polygons,
                upolys); // continue traversal
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
InterpretSortNorm(unsigned int offset, unsigned char *data, defpoints_t &points,
                  std::vector< pof::model::polygon_t > &polygons, unsigned int &upolys)
{
    block_header_t blkhdr;
    sort_norm_t snorm;
    unsigned char *curpos = data + offset;

    blkhdr.Read((char *)curpos);

    snorm.Read((char *)curpos + blkhdr.MySize(), blkhdr);

    if (snorm.front_offset)
        BSPTransPMF(offset + snorm.front_offset, data, points, polygons,
                    upolys); // continue traversal

    if (snorm.back_offset)
        BSPTransPMF(offset + snorm.back_offset, data, points, polygons,
                    upolys); // continue traversal

    if (snorm.prelist_offset)
        BSPTransPMF(offset + snorm.prelist_offset, data, points, polygons,
                    upolys); // continue traversal

    if (snorm.postlist_offset)
        BSPTransPMF(offset + snorm.postlist_offset, data, points, polygons,
                    upolys); // continue traversal

    if (snorm.online_offset)
        BSPTransPMF(offset + snorm.online_offset, data, points, polygons,
                    upolys); // continue traversal

    // No tail recursion on sortnorms
}

} // namespace pof::bsp
