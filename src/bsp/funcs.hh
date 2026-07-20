// -*- mode: c++; -*-

#pragma once

// POF BSP tree decompilation: walks a packed POF BSP block and emits polygons.

#include <bsp/reader.hh> // for parse_error, which BSPTransPMF may throw
#include <bsp/types.hh>
#include <model/types.hh>
#include <geometry/vec3d.hh>

#include <cstddef>
#include <cstdint>
#include <span>

namespace pof::bsp {

geom::vec_t POFTranslate(geom::vec_t v);

// Walk the BSP tree in `data` starting at `offset`, appending decoded polygons.
// `upolys` counts the filled slots of `polygons`, which is grown as needed.
// Throws parse_error on malformed input.
void BSPTransPMF(std::span< const std::byte > data, std::uint32_t offset,
                 defpoints_t &points, pof::model::poly_array_t &polygons,
                 unsigned int &upolys);

} // namespace pof::bsp
