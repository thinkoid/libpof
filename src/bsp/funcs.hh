// -*- mode: c++; -*-

#pragma once

// POF BSP tree decompilation: walks a packed POF BSP block and emits polygons.

#include <bsp/types.hh>
#include <model/types.hh>
#include <geometry/vec3d.hh>

#include <vector>

namespace pof::bsp {

geom::vec_t POFTranslate(geom::vec_t v);

// functions for reading a BSP into PMF

void BSPTransPMF(unsigned int offset, unsigned char *data, defpoints_t &points,
                 pof::model::poly_array_t &polygons, unsigned int &upolys);

void TranslateFPoly(unsigned int offset, unsigned char *data,
                    defpoints_t &points, pof::model::poly_array_t &polygons,
                    unsigned int &upolys);

void TranslateTPoly(unsigned int offset, unsigned char *data,
                    defpoints_t &points, pof::model::poly_array_t &polygons,
                    unsigned int &upolys);

void InterpretSortNorm(unsigned int offset, unsigned char *data,
                       defpoints_t &points,
                       pof::model::poly_array_t &polygons,
                       unsigned int &upolys);

} // namespace pof::bsp
