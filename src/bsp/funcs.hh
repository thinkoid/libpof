// -*- mode: c++; -*-
#pragma once

// POF BSP tree construction, packing, and rendering.

#include "bsp/types.hh"
#include "model/pcs_file.hh"
#include "model/pcs_file_types.hh"
#include "pof/handler.hh"

#include <memory>
#include <unordered_map>

namespace pof::bsp {

geom::vec3_t< float > POFTranslate(geom::vec3_t< float > v);

struct vertex_t
{
    geom::vec3_t< float > point{};
    std::vector< geom::vec3_t< float > > norms;
};

bool operator==(const vertex_t &one, const vertex_t &two);


pof::model::polygon_t RebuildCleanPolygon(pof::model::polygon_t &src);

// mesh and math functions
void TriangulateMesh(std::vector< pof::model::polygon_t > &polygons);
void SplitPolygon(std::vector< pof::model::polygon_t > &polygons, int polynum,
                  geom::vec3_t< float > plane_point,
                  geom::vec3_t< float > plane_normal,
                  std::vector< pof::model::polygon_t > &newpolys);
void SplitIntersecting(std::vector< pof::model::polygon_t > &polygons,
                       geom::vec3_t< float > plane_point,
                       geom::vec3_t< float > plane_normal);
float FindIntersection(geom::vec3_t< float > &intersect, geom::vec3_t< float > p1,
                       geom::vec3_t< float > p2,
                       geom::vec3_t< float > plane_point,
                       geom::vec3_t< float > plane_normal);
float DistanceToPlane(geom::vec3_t< float > point,
                      geom::vec3_t< float > plane_point,
                      geom::vec3_t< float > plane_normal);
bool InFrontofPlane(geom::vec3_t< float > point,
                    geom::vec3_t< float > plane_point,
                    geom::vec3_t< float > plane_normal);

// code for writing a BSP from PMF -- new style

enum node_type { SPLIT, POLY, INVALID };

struct tree_node_t
{
    tree_node_t()
        : Type(INVALID)
        , used(false)
        , counted(false) { };
    node_type Type;

    // used by SPLIT only
    geom::vec3_t< float > normal{};
    geom::vec3_t< float > point{};

    // used by POLY only
    std::vector< int > poly_num;

    // used by BOTH
    geom::vec3_t< float > bound_min{};
    geom::vec3_t< float > bound_max{};

    // tree
    std::unique_ptr< tree_node_t > front; // front recruse
    std::unique_ptr< tree_node_t > back; // back recruse

    // safety variables - counted is true when calculate size has hit a node, used is true when writing has hit a node
    bool used;
    bool counted;
};

// interfacable functions for generating the BSP tree/SLDC tree

//shared
std::unique_ptr< tree_node_t > MakeTree(std::vector< pof::model::polygon_t > &polygons,
                                          geom::vec3_t< float > &Max,
                                          geom::vec3_t< float > &Min);
void DebugPrintTree(tree_node_t *root, std::ostream &out);

// BSP tree functions
#define BSP_NOERRORS 0

// errors raised while packing
// raised if it detects less than 7 bytes free in buffer at start of a call
#define BSP_PACK_PREOVERFLOW 0x00000001
// raised if it detects a double usage of a node
#define BSP_PACK_DOUBLEUSE 0x00000002
// raised if it detects an attempt to use an uncounted node
#define BSP_PACK_UNCOUNTED 0x00000004
// raised if it detects an overflow in a polygon after-writing
#define BSP_PACK_POLYOVERFLOW 0x00000008
// raised if it detects an overflow in a split after-writing
#define BSP_PACK_SPLITOVERFLOW 0x00000010
// raised if it detects an overflow in a polygon before writing
#define BSP_PACK_PREPOLYOVERFLOW 0x00000020
// raised if it detects an overflow in a split before writing
#define BSP_PACK_PRESPLITOVERFLOW 0x00000040

int CalculateTreeSize(tree_node_t *root, std::vector< pof::model::polygon_t > &polygons);
int PackTreeInBSP(tree_node_t *root, int offset, char *buffer,
                  std::vector< pof::model::polygon_t > &polygons,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &norms,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &verts,
                  defpoints_t &dpnts, geom::vec3_t< float > geo_center,
                  int buffsize, int &error_flags);

// closely related functions for SLDC meshes

int CalcSLDCTreeSize(tree_node_t *root);
int PackTreeInSLDC(tree_node_t *root, int offset, char *buffer, int bufsz);

// aux functions for generating the BSP tree
std::unique_ptr< tree_node_t >
GenerateTreeRecursion(std::vector< pof::model::polygon_t > &polygons, std::vector< int > &);

bool Bisect(const geom::vec3_t< float > &cmax, const geom::vec3_t< float > &cmin,
            geom::vec3_t< float > &p_point, geom::vec3_t< float > &p_norm,
            const std::vector< pof::model::polygon_t > &polygons,
            std::vector< int > &contained, std::vector< int > &front,
            std::vector< int > &back, geom::vec3_t< float > *centera = NULL,
            geom::vec3_t< float > *centerb = NULL);
geom::vec3_t< float > PolygonCenter(pof::model::polygon_t &polygon);
void BoundPolygon(geom::vec3_t< float > &Max, geom::vec3_t< float > &Min,
                  int polygon, std::vector< pof::model::polygon_t > &polygons);
void MakeBound(geom::vec3_t< float > &Max, geom::vec3_t< float > &Min,
               std::vector< int > &polylist,
               std::vector< pof::model::polygon_t > &polygons);

void AddIfNotInList(std::vector< pof::model::vertex_t > &list, pof::model::vertex_t &point);

// functions for writing a BSP from PMF -- old style

void MakeTmapPoly(tmap_poly_t &dst, pof::model::polygon_t &src,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &norms,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &verts,
                  defpoints_t &dpnts);
void MakeFlatPoly(flat_poly_t &dst, pof::model::polygon_t &src,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &norms,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &verts,
                  defpoints_t &dpnts);
void MakeDefPoints(defpoints_t &dpnts, std::vector< vertex_t > &pntslist);

// functions for reading a BSP into PMF

void BSPTransPMF(unsigned int offset, unsigned char *data, defpoints_t &points,
                 std::vector< pof::model::polygon_t > &polygons, unsigned int &upolys);

void TranslateFPoly(unsigned int offset, unsigned char *data,
                    defpoints_t &points, std::vector< pof::model::polygon_t > &polygons,
                    unsigned int &upolys);

void TranslateTPoly(unsigned int offset, unsigned char *data,
                    defpoints_t &points, std::vector< pof::model::polygon_t > &polygons,
                    unsigned int &upolys);

void InterpretSortNorm(unsigned int offset, unsigned char *data,
                       defpoints_t &points,
                       std::vector< pof::model::polygon_t > &polygons,
                       unsigned int &upolys);

// functions for rendering a BSP's sortnorms and BBoxes
void RenderBSP(unsigned int offset, unsigned char *data,
               geom::vec3_t< float > obj_center);
void RenderSortnorm(unsigned int offset, unsigned char *data,
                    geom::vec3_t< float > obj_center);
void RenderBBox(unsigned int offset, unsigned char *data,
                geom::vec3_t< float > obj_center);
void RenderUntextured(unsigned int offset, unsigned char *data,
                      geom::vec3_t< float > obj_center);
void RenderTextured(unsigned int offset, unsigned char *data,
                    geom::vec3_t< float > obj_center);
void OpenGL_RenderBox(geom::vec3_t< float > min, geom::vec3_t< float > max);


} // namespace pof::bsp
