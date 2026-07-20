// -*- mode: c++; -*-

#pragma once

// The BSP/IDTA data handler: reads and writes the blocks of a POF BSP tree.

#include <bsp/types.hh>

#include <ios>
#include <string>
#include <vector>

namespace pof::bsp {

class handler_t
{
public:
    std::vector< bound_box_t > bounders;
    std::vector< defpoints_t > points;
    std::vector< flat_poly_t > fpolys;
    std::vector< sort_norm_t > snorms;
    std::vector< tmap_poly_t > tpolys;

    int numbounders, numpoints, numfpolys, numsnorms, numtpolys;
    void Clear()
    {
        bounders.clear();
        points.clear();
        fpolys.clear();
        snorms.clear();
        tpolys.clear();
    }

    handler_t() { Clear(); }
    handler_t(char *buffer, int size)
    {
        Clear();
        DataIn(buffer, size);
    }
    //~BSP();

    std::string DataIn(char *buffer, int size);
    std::ostream &BSPDump(
        std::ostream &os); // dumps human readable handler_t information into ostream;

    int Count_Bounding() { return bounders.size(); }

    int Count_Points() { return points.size(); }

    int Count_FlatPolys() { return fpolys.size(); }

    int Count_SortNorms() { return snorms.size(); }

    int Count_TmapPolys() { return tpolys.size(); }


    void Add_BoundBox(bound_box_t bound);
    bool Del_BoundBox(int index);

    void Add_DefPoints(defpoints_t pnts);
    bool Del_DefPoints(int index);

    void Add_FlatPoly(flat_poly_t fpol);
    bool Del_FlatPoly(int index);

    void Add_SortNorm(sort_norm_t sn);
    bool Del_SortNorm(int index);

    void Add_TmapPoly(tmap_poly_t tpol);
    bool Del_TmapPoly(int index);
};

// geom's vec3 stream operator would otherwise be hidden by these overloads.
using geom::operator<<;

std::ostream &operator<<(std::ostream &os, tmap_poly_t tpoly);
std::ostream &operator<<(std::ostream &os, flat_poly_t fpoly);
bool operator==(tmap_poly_t &a, tmap_poly_t &b);
bool operator==(flat_poly_t &a, flat_poly_t &b);


} // namespace pof::bsp
