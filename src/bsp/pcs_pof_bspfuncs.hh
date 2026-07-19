//****************************************************************************
//	pcs_pof_bspfuncs.h
//****************************************************************************

#if !defined(_pcs_pof_bspfuncs_h_)
#define _pcs_pof_bspfuncs_h_

#include <memory>
#include <unordered_map>

#include "model/pcs_file.hh"
#include "model/pcs_file_dstructs.hh"
#include "pof/pof_handler.hh"
#include "bsp/bsp_data_structs.hh"

geom::vec3_t< float > POFTranslate(geom::vec3_t< float > v);

struct bsp_vert
{
    geom::vec3_t< float > point{};
    std::vector< geom::vec3_t< float > > norms;
};

bool operator==(const bsp_vert &one, const bsp_vert &two);

bool Neighbor(pcs_shield_triangle &face1, pcs_shield_triangle &face2);

pcs_polygon RebuildCleanPolygon(pcs_polygon &src);

//-----------------------------------------------
// mesh and math functions
//-----------------------------------------------
void TriangulateMesh(std::vector< pcs_polygon > &polygons);
void SplitPolygon(std::vector< pcs_polygon > &polygons, int polynum,
                  geom::vec3_t< float > plane_point,
                  geom::vec3_t< float > plane_normal,
                  std::vector< pcs_polygon > &newpolys);
void SplitIntersecting(std::vector< pcs_polygon > &polygons,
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

//-----------------------------------------------
// code for writing a BSP from PMF -- new style
//-----------------------------------------------

enum node_type { SPLIT, POLY, INVALID };

struct bsp_tree_node
{
    bsp_tree_node()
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
    std::unique_ptr< bsp_tree_node > front; // front recruse
    std::unique_ptr< bsp_tree_node > back; // back recruse

    // safety variables - counted is true when calculate size has hit a node, used is true when writing has hit a node
    bool used;
    bool counted;
};

//-----------------------------------------------
// interfacable functions for generating the BSP tree/SLDC tree
//-----------------------------------------------

//shared
std::unique_ptr< bsp_tree_node > MakeTree(std::vector< pcs_polygon > &polygons,
                                          geom::vec3_t< float > &Max,
                                          geom::vec3_t< float > &Min);
void DebugPrintTree(bsp_tree_node *root, std::ostream &out);

// BSP tree functions
#define BSP_NOERRORS 0

// --------- errors raised while packing ---------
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

int CalculateTreeSize(bsp_tree_node *root, std::vector< pcs_polygon > &polygons);
int PackTreeInBSP(bsp_tree_node *root, int offset, char *buffer,
                  std::vector< pcs_polygon > &polygons,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &norms,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &verts,
                  BSP_DefPoints &dpnts, geom::vec3_t< float > geo_center,
                  int buffsize, int &error_flags);

// closely related functions for SLDC meshes

int CalcSLDCTreeSize(bsp_tree_node *root);
int PackTreeInSLDC(bsp_tree_node *root, int offset, char *buffer, int bufsz);

//-----------------------------------------------
// aux functions for generating the BSP tree
//-----------------------------------------------
std::unique_ptr< bsp_tree_node >
GenerateTreeRecursion(std::vector< pcs_polygon > &polygons, std::vector< int > &);

bool Bisect(const geom::vec3_t< float > &cmax, const geom::vec3_t< float > &cmin,
            geom::vec3_t< float > &p_point, geom::vec3_t< float > &p_norm,
            const std::vector< pcs_polygon > &polygons,
            std::vector< int > &contained, std::vector< int > &front,
            std::vector< int > &back, geom::vec3_t< float > *centera = NULL,
            geom::vec3_t< float > *centerb = NULL);
geom::vec3_t< float > PolygonCenter(pcs_polygon &polygon);
void BoundPolygon(geom::vec3_t< float > &Max, geom::vec3_t< float > &Min,
                  int polygon, std::vector< pcs_polygon > &polygons);
void MakeBound(geom::vec3_t< float > &Max, geom::vec3_t< float > &Min,
               std::vector< int > &polylist,
               std::vector< pcs_polygon > &polygons);

void AddIfNotInList(std::vector< pcs_vertex > &list, pcs_vertex &point);

//-----------------------------------------------
// functions for writing a BSP from PMF -- old style
//-----------------------------------------------

void MakeTmapPoly(BSP_TmapPoly &dst, pcs_polygon &src,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &norms,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &verts,
                  BSP_DefPoints &dpnts);
void MakeFlatPoly(BSP_FlatPoly &dst, pcs_polygon &src,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &norms,
                  std::unordered_map< geom::vec3_t< float >, int,
                                      decltype(&geom::hash_of< float >) > &verts,
                  BSP_DefPoints &dpnts);
void MakeDefPoints(BSP_DefPoints &dpnts, std::vector< bsp_vert > &pntslist);

//-----------------------------------------------
// functions for reading a BSP into PMF
//-----------------------------------------------

void BSPTransPMF(unsigned int offset, unsigned char *data, BSP_DefPoints &points,
                 std::vector< pcs_polygon > &polygons, unsigned int &upolys);

void TranslateFPoly(unsigned int offset, unsigned char *data,
                    BSP_DefPoints &points, std::vector< pcs_polygon > &polygons,
                    unsigned int &upolys);

void TranslateTPoly(unsigned int offset, unsigned char *data,
                    BSP_DefPoints &points, std::vector< pcs_polygon > &polygons,
                    unsigned int &upolys);

void InterpretSortNorm(unsigned int offset, unsigned char *data,
                       BSP_DefPoints &points,
                       std::vector< pcs_polygon > &polygons,
                       unsigned int &upolys);

//-----------------------------------------------
// functions for rendering a BSP's sortnorms and BBoxes
//-----------------------------------------------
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

#endif // _pcs_pof_bspfuncs_h_
