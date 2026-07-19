//****************************************************************************
//	pcs_pof_bspfuncs.cpp
//****************************************************************************

#include "bsp/pcs_pof_bspfuncs.hh"
#include <algorithm>
#include <cmath>
#include <limits>
#include <wx/stopwatch.h>

#undef max

geom::vec3_t< float >
POFTranslate(geom::vec3_t< float > v)
{
    v[0] = -v[0];
    return v;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

bool
operator==(const bsp_vert &one, const bsp_vert &two)
{
    return one.point == two.point;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

pcs_polygon
RebuildCleanPolygon(pcs_polygon &src)
{
    pcs_polygon dst;

    if (src.verts.size() < 3)
        return dst; // not really a valid polygon
    int used = 1;
    dst.norm = src.norm;
    dst.texture_id = src.texture_id;
    dst.verts.resize(src.verts.size());
    dst.verts[0] = src.verts[0];
    geom::vec3_t< float > last_point = src.verts[0].point;

    for (unsigned int i = 1; i < src.verts.size(); i++) {
        if (i < src.verts.size() - 1) {
            if (geom::dist(last_point, src.verts[i].point) > 0.01) {
                dst.verts[used] = src.verts[i];
                used++;
            }
        }
        else {
            if (geom::dist(last_point, src.verts[i].point) > 0.01 &&
                geom::dist(src.verts[i].point, src.verts[0].point) > 0.01) {
                dst.verts[used] = src.verts[i];
                used++;
            }
        }
    }
    dst.verts.resize(used);
    return dst;
}
//****************************************************************************
// New BSP Functions... beware
//****************************************************************************

int
PackTreeInBSP(bsp_tree_node *root, int offset, char *buffer,
              std::vector< pcs_polygon > &polygons,
              std::unordered_map< geom::vec3_t< float >, int,
                                  decltype(&geom::hash_of< float >) > &norms,
              std::unordered_map< geom::vec3_t< float >, int,
                                  decltype(&geom::hash_of< float >) > &verts,
              BSP_DefPoints &dpnts, geom::vec3_t< float > geo_center,
              int buffsize, int &error_flags)
{
    // ----------- error detection ---------------
    // abort if error detected
    if (error_flags != BSP_NOERRORS)
        return 0;

    // we're going to write off the end of the buffer gauranteed (smallest element is EOF - 8 bytes
    if (offset >= buffsize - 7) {
        error_flags |= BSP_PACK_PREOVERFLOW;
        return 0;
    }
    // either we're written this node already, or it didn't get counted in size calculation.. this is bad, skip
    if (root != NULL && root->used == true) {
        error_flags |= BSP_PACK_DOUBLEUSE;
        return 0;
    }

    if (root != NULL && root->counted == false) {
        error_flags |= BSP_PACK_UNCOUNTED;
        return 0;
    }

    // ----------- finish error detection ---------------
    int size = 0;
    BSP_BlockHeader EndOfFile;
    EndOfFile.id = 0;
    EndOfFile.size = 0;

    BSP_BoundBox Bounding;
    Bounding.head.id = 5;
    Bounding.head.size = Bounding.MySize();

    BSP_TmapPoly tpoly;
    BSP_FlatPoly fpoly;

    BSP_SortNorm snorm;

    if (root == NULL) {
        EndOfFile.Write(buffer + offset);
        return 8;
    }
    switch (root->Type) {
    case POLY:
        // write BBOX
        Bounding.max_point = root->bound_max;
        Bounding.min_point = root->bound_min;
        Bounding.Write(buffer + offset + size);
        size += Bounding.MySize();

        if (offset + CalculateTreeSize(root, polygons) > buffsize) {
            error_flags |= BSP_PACK_PREPOLYOVERFLOW;
            return 0;
        }
        // Size is BBOX (32 bytes) + Poly (variable on type and count) + EOF ( 8 bytes)

        // write POLY
        for (unsigned int i = 0; i < root->poly_num.size(); i++) {
            if (polygons[root->poly_num[i]].texture_id == -1) {
                MakeFlatPoly(fpoly, polygons[root->poly_num[i]], norms, verts,
                             dpnts);

                fpoly.Write(buffer + offset + size);
                size += fpoly.MySize();
            }
            else {
                MakeTmapPoly(tpoly, polygons[root->poly_num[i]], norms, verts,
                             dpnts);

                tpoly.Write(buffer + offset + size);
                size += tpoly.MySize();
            }
        }
        // write EOF
        EndOfFile.Write(buffer + offset + size);
        size += EndOfFile.MySize();
        root->used = true;

        if (offset + size > buffsize) {
            error_flags |= BSP_PACK_POLYOVERFLOW;
        }
        return size;

    default: //SPLIT
        size = 80;
        snorm.head.id = 4;
        snorm.head.size = snorm.MySize();
        snorm.plane_point = root->point;
        snorm.plane_normal = root->normal;
        snorm.max_bounding_box_point = root->bound_max;
        snorm.min_bounding_box_point = root->bound_min;

        if (offset + CalculateTreeSize(root, polygons) > buffsize) {
            error_flags |= BSP_PACK_PRESPLITOVERFLOW;
            return 0;
        }

        snorm.prelist_offset = size;
        size += PackTreeInBSP(NULL, offset + size, buffer, polygons, norms, verts,
                              dpnts, geo_center, buffsize, error_flags);

        snorm.postlist_offset = size;
        size += PackTreeInBSP(NULL, offset + size, buffer, polygons, norms, verts,
                              dpnts, geo_center, buffsize, error_flags);

        snorm.online_offset = size;
        size += PackTreeInBSP(NULL, offset + size, buffer, polygons, norms, verts,
                              dpnts, geo_center, buffsize, error_flags);

        snorm.front_offset = size;
        size += PackTreeInBSP(root->front.get(), offset + size, buffer, polygons,
                              norms, verts, dpnts, geo_center, buffsize,
                              error_flags);

        snorm.back_offset = size;
        size += PackTreeInBSP(root->back.get(), offset + size, buffer, polygons,
                              norms, verts, dpnts, geo_center, buffsize,
                              error_flags);

        snorm.Write(buffer + offset);

        // write a trailing BSP::EOF to make ourselves safe

        //EndOfFile.Write(buffer+offset+size);
        //size += EndOfFile.MySize();

        root->used = true;
        if (offset + size > buffsize) {
            error_flags |= BSP_PACK_SPLITOVERFLOW;
        }
        return size;
    }
    return 0;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

int
CalculateTreeSize(bsp_tree_node *root, std::vector< pcs_polygon > &polygons)
{
    if (root == NULL)
        return 8; // size of an BSP::EOF

    int ret_size = 0;
    switch (root->Type) {
    case POLY:
        // Size is BBOX (32 bytes) + Poly (variable on type and count) + EOF ( 8 bytes)
        ret_size += 32;
        for (unsigned int i = 0; i < root->poly_num.size(); i++) {
            if (polygons[root->poly_num[i]].texture_id == -1)
                ret_size +=
                    44 +
                    4 * polygons[root->poly_num[i]].verts.size(); // Fplatpoly
            else
                ret_size +=
                    44 + 12 * polygons[root->poly_num[i]].verts.size(); //Tmappoly
        }
        ret_size += 8;
        root->counted = true;
        return ret_size;

    default: //SPLIT
        root->counted = true;
        return 104 + CalculateTreeSize(root->front.get(), polygons) +
               CalculateTreeSize(
                   root->back.get(),
                   polygons); // 80 + 3*8 bytes for pre/post/onlist EOFs
    }
    return 0;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

int
CalcSLDCTreeSize(bsp_tree_node *root)
{
    if (root == NULL)
        return 0;
    switch (root->Type) {
    case POLY:
        return 33 + root->poly_num.size() * sizeof(int);

    default: //SPLIT
        return 37 + CalcSLDCTreeSize(root->front.get()) +
               CalcSLDCTreeSize(root->back.get());
    }
    return 0;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

int
PackTreeInSLDC(bsp_tree_node *root, int offset, char *buffer, int bufsz)
{
    if (root == NULL)
        return 0;

    int size = 0, szt;
    SLDC_node_head head;
    SLDC_node_split split;
    switch (root->Type) {
    case POLY:
        head.size = 33 + root->poly_num.size() * sizeof(int);
        head.type = 1;

        // write head
        memcpy((buffer + offset + size), (char *)&head.type, sizeof(char));
        size += sizeof(char);

        memcpy((buffer + offset + size), (char *)&head.size, sizeof(int));
        size += sizeof(int);

        //write bbox
        memcpy((buffer + offset + size), (char *)&root->bound_min,
               sizeof(geom::vec3_t< float >));
        size += sizeof(geom::vec3_t< float >);

        memcpy((buffer + offset + size), (char *)&root->bound_max,
               sizeof(geom::vec3_t< float >));
        size += sizeof(geom::vec3_t< float >);

        // write polygon index list
        szt = root->poly_num.size();
        memcpy((buffer + offset + size), (char *)&szt, sizeof(int));
        size += sizeof(int);

        for (unsigned int i = 0; i < root->poly_num.size(); i++) {
            szt = root->poly_num[i];
            memcpy((buffer + offset + size), (char *)&szt, sizeof(int));
            size += sizeof(int);
        }
        return head.size;

    default: //SPLIT
        size = 37;
        split.header.type = 0;
        split.header.size = size;
        split.bound_min = root->bound_min;
        split.bound_max = root->bound_max;

        split.front_offset = size;
        size += PackTreeInSLDC(root->front.get(), offset + size, buffer, bufsz);

        split.back_offset = size;
        size += PackTreeInSLDC(root->back.get(), offset + size, buffer, bufsz);

        szt = 0;
        // write head
        memcpy((buffer + offset + szt), (char *)&split.header.type, sizeof(char));
        szt += sizeof(char);

        memcpy((buffer + offset + szt), (char *)&split.header.size, sizeof(int));
        szt += sizeof(int);

        //write bbox
        memcpy((buffer + offset + szt), (char *)&split.bound_min,
               sizeof(geom::vec3_t< float >));
        szt += sizeof(geom::vec3_t< float >);

        memcpy((buffer + offset + szt), (char *)&split.bound_max,
               sizeof(geom::vec3_t< float >));
        szt += sizeof(geom::vec3_t< float >);

        // write offsets
        memcpy((buffer + offset + szt), (char *)&split.front_offset, sizeof(int));
        szt += sizeof(int);

        memcpy((buffer + offset + szt), (char *)&split.back_offset, sizeof(int));
        szt += sizeof(int);

        return size;
    }
    return 0;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
DebugPrintTree(bsp_tree_node *root, std::ostream &out)
{
    if (root == NULL)
        return;
    switch (root->Type) {
    case POLY:
        out << "BBOX MAX" << root->bound_max << ", MIN" << root->bound_min
            << std::endl;
        for (unsigned int i = 0; i < root->poly_num.size(); i++)
            out << "POLYGON " << root->poly_num[i] << std::endl;
        out << "END" << std::endl;
        break;

    default: //SPLIT
        out << "SPLIT MAX" << root->bound_max << ", MIN" << root->bound_min
            << std::endl;
        out << "  +Plane Point" << root->point << ", Normal" << root->normal
            << std::endl;
        if (root->front) {
            out << "  @Front" << std::endl;
            DebugPrintTree(root->front.get(), out);
        }
        if (root->back) {
            out << "  @Back" << std::endl;
            DebugPrintTree(root->back.get(), out);
        }
        break;
    }
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

std::unique_ptr< bsp_tree_node >
MakeTree(std::vector< pcs_polygon > &polygons, geom::vec3_t< float > &Max,
         geom::vec3_t< float > &Min)
{
    std::vector< int > polylist(polygons.size());
    for (unsigned int i = 0; i < polylist.size(); i++) {
        polylist[i] = i;
    }
    MakeBound(Max, Min, polylist, polygons);

    // we want to give padding so as to not make the outermost bounding regions too tight
    Max = Max + geom::vec3_t< float >{ 0.1f, 0.1f, 0.1f };
    Min = Min - geom::vec3_t< float >{ 0.1f, 0.1f, 0.1f };

    if (polygons.empty()) {
        return std::unique_ptr< bsp_tree_node >((bsp_tree_node *)NULL);
    }

    wxLongLong time = wxGetLocalTimeMillis();
    PCS_Model::BSP_CUR_DEPTH = 0;
    std::unique_ptr< bsp_tree_node > node = GenerateTreeRecursion(polygons,
                                                                  polylist);

    PCS_Model::BSP_TREE_TIME += (wxGetLocalTimeMillis() - time).ToLong();
    return node;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

class polylist_comparator
{
public:
    polylist_comparator(const std::vector< pcs_polygon > *polygons_in,
                        int axis_in)
        : polygons(polygons_in)
        , axis(axis_in)
    { }
    bool operator()(int a, int b)
    {
        return (*polygons)[a].centeroid[axis] < (*polygons)[b].centeroid[axis];
    }

private:
    const std::vector< pcs_polygon > *polygons;
    int axis;
};

std::unique_ptr< bsp_tree_node >
GenerateTreeRecursion(std::vector< pcs_polygon > &polygons,
                      std::vector< int > &contained)
{
    PCS_Model::BSP_CUR_DEPTH++;
    if (PCS_Model::BSP_MAX_DEPTH < PCS_Model::BSP_CUR_DEPTH)
        PCS_Model::BSP_MAX_DEPTH = PCS_Model::BSP_CUR_DEPTH;
    if (PCS_Model::BSP_CUR_DEPTH > 500) {
        PCS_Model::BSP_COMPILE_ERROR = true;
        return std::unique_ptr< bsp_tree_node >(
            (bsp_tree_node *)NULL); //WHOA wtf infinite recursion!
    }
    std::unique_ptr< bsp_tree_node > node(new bsp_tree_node);
    MakeBound(node->bound_max, node->bound_min, contained, polygons);
    if (contained.size() == 1) {
        //we're a polygon.. w00t
        node->Type = POLY;
        node->poly_num = contained;
    }
    else {
        // we're a sortnorm
        geom::vec3_t< float > cmax = polygons[contained[0]].centeroid;
        geom::vec3_t< float > cmin = polygons[contained[0]].centeroid;
        for (std::vector< int >::iterator it = contained.begin() + 1;
             it < contained.end(); ++it) {
            geom::expand_bounds(cmin, cmax, polygons[*it].centeroid);
        }
        std::vector< int > front, back;
        if (!Bisect(cmax, cmin, node->point, node->normal, polygons, contained,
                    front, back)) {
            node->Type = POLY;
            node->poly_num = contained;
        }
        else {
            node->Type = SPLIT;
            node->front = GenerateTreeRecursion(polygons, front);
            node->back = GenerateTreeRecursion(polygons, back);
        }
    }
    PCS_Model::BSP_CUR_DEPTH--;
    return node;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

bool
Bisect(const geom::vec3_t< float > &cmax, const geom::vec3_t< float > &cmin,
       geom::vec3_t< float > &p_point, geom::vec3_t< float > &p_norm,
       const std::vector< pcs_polygon > &polygons, std::vector< int > &contained,
       std::vector< int > &front, std::vector< int > &back,
       geom::vec3_t< float > *centera, geom::vec3_t< float > *centerb)
{
    float x, y, z;
    geom::vec3_t< float > difference{};
    if (centera == NULL || centerb == NULL) {
        x = std::fabs(cmax[0] - cmin[0]);
        y = std::fabs(cmax[1] - cmin[1]);
        z = std::fabs(cmax[2] - cmin[2]);

        difference = geom::vec3_t< float >{ x, y, z };
        difference = difference / 2;
        p_point = cmin + (difference);
    }
    else {
        x = std::fabs((*centera)[0] - (*centerb)[0]);
        y = std::fabs((*centera)[1] - (*centerb)[1]);
        z = std::fabs((*centera)[2] - (*centerb)[2]);

        difference = *centera + *centerb;
        p_point = difference / 2;
    }

    int axis;

    if (x >= y && x >= z) {
        axis = 0;
        p_norm = { 1.0f, 0.0f, 0.0f }; // facing +X
    }
    else if (y >= z) {
        axis = 1;
        p_norm = { 0.0f, 1.0f, 0.0f };
    }
    else {
        axis = 2;
        p_norm = { 0.0f, 0.0f, 1.0f };
    }
    if (difference[axis] <
        10 * std::numeric_limits< float >::epsilon() *
            std::max(std::fabs(cmax[axis]), std::fabs(cmin[axis]))) {
        return false;
    }
    polylist_comparator comparator(&polygons, axis);
    std::sort(contained.begin(), contained.end(), comparator);
    int median = contained.size() / 2;
    const pcs_polygon &before = polygons[contained[median - 1]];
    const pcs_polygon &after = polygons[contained[median]];
    float split = (before.centeroid[axis] + after.centeroid[axis]) / 2;
    p_point[axis] = split;
    front.assign(contained.begin(), contained.begin() + median);
    back.assign(contained.begin() + median, contained.end());
    return true;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
TriangulateMesh(std::vector< pcs_polygon > &polygons)
{
    std::vector< pcs_polygon > temp, new_polygons;
    unsigned int oldsize, i, j;
    for (i = 0; i < polygons.size(); i++) {
        if (polygons[i].verts.size() > 3) {
            temp.resize(polygons[i].verts.size() - 2);

            // split up into triangles
            for (j = 0; j < temp.size() - 2; j++) {
                temp[j].verts.resize(3);
                temp[j].norm = polygons[i].norm;
                temp[j].texture_id = polygons[i].texture_id;
                temp[j].verts[0] = polygons[i].verts[0];
                temp[j].verts[1] = polygons[i].verts[1 + j];
                temp[j].verts[2] = polygons[i].verts[2 + j];
            }
            // replace this polygon with the first triangle
            polygons[i] = temp[0];

            // place the rest of the triangles into the new polygon list
            oldsize = new_polygons.size();
            new_polygons.resize(new_polygons.size() + temp.size() - 1);
            for (j = 0; j < temp.size() - 1; j++) {
                new_polygons[oldsize + j] = temp[j + 1];
            }
        }
    }

    oldsize = polygons.size();
    polygons.resize(oldsize + new_polygons.size());
    for (i = 0; i < new_polygons.size(); i++) {
        polygons[oldsize + i] = new_polygons[i];
    }
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

/*
Math Notes

Point on Plane - P0 = (X0, Y0, Z0)
Normal = N = <A,B,C>
Euclidian: AX0, BY0, CZ0 + D = 0

  */

float
FindIntersection(geom::vec3_t< float > &intersect, geom::vec3_t< float > p1,
                 geom::vec3_t< float > p2, geom::vec3_t< float > plane_point,
                 geom::vec3_t< float > plane_normal)
{
    float den = plane_normal[0] * (p1[0] - p2[0]) +
                plane_normal[1] * (p1[1] - p2[1]) +
                plane_normal[2] * (p1[2] - p2[2]);
    if (den == 0)
        return 0.0; // perpendicular to the normal
    float d = -(plane_point[0] * plane_normal[0] +
                plane_point[1] * plane_normal[1] +
                plane_point[2] * plane_normal[2]);
    float num = plane_normal[0] * p1[0] + plane_normal[1] * p1[1] +
                plane_normal[2] * p1[2] + d;

    geom::vec3_t< float > temp(p2 - p1);
    temp = temp * (num / den);
    intersect = p1 + temp;

    //colinear check
    //geom::vec3_t<float> tempa = geom::unit_from(p2-p1), tempb = geom::unit_from(intersect-p1);
    return (num / den);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
AddIfNotInList(std::vector< pcs_vertex > &list, pcs_vertex &point)
{
    int idx;
    for (unsigned int i = 0; i < list.size(); i++) {
        if (list[i].point == point.point)
            return;
    }
    idx = list.size();
    list.resize(idx + 1);
    list[idx] = point;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
SplitPolygon(std::vector< pcs_polygon > &polygons, int polynum,
             geom::vec3_t< float > plane_point,
             geom::vec3_t< float > plane_normal,
             std::vector< pcs_polygon > &newpolys)
{
    std::vector< pcs_polygon > splitpolys(2); // 0 = front vert, 1 = back vert
    std::vector< int > pairs;
    std::vector< pcs_vertex > points;
    pairs.resize(polygons[polynum].verts.size() * 2);
    pcs_vertex temp;
    unsigned int i, j = 0;
    float uvdelta;

    for (i = 0; i < polygons[polynum].verts.size() * 2; i += 2) {
        pairs[i] = j % polygons[polynum].verts.size();
        pairs[i + 1] = (j + 1) % polygons[polynum].verts.size();
        j++;
    }

    float dtempa, dtempb;
    // compile the new list of points
    for (i = 0; i < pairs.size(); i += 2) {
        dtempa = DistanceToPlane(polygons[polynum].verts[pairs[i]].point,
                                 plane_point, plane_normal);
        dtempb = DistanceToPlane(polygons[polynum].verts[pairs[i + 1]].point,
                                 plane_point, plane_normal);
        if ((dtempa <= 0.0001 && dtempa >= -0.0001) ||
            (dtempb <= 0.0001 && dtempb >= -0.0001))
        // one of these points lays on the plane... add them both without modification
        {
            AddIfNotInList(points, polygons[polynum].verts[pairs[i]]);
            AddIfNotInList(points, polygons[polynum].verts[pairs[i + 1]]);
        }
        else // neither of them was not on the plane.. are they on the same side?
        {
            if (InFrontofPlane(polygons[polynum].verts[pairs[i]].point,
                               plane_point, plane_normal) ==
                InFrontofPlane(polygons[polynum].verts[pairs[i + 1]].point,
                               plane_point, plane_normal))
            // both on same side - add them
            {
                AddIfNotInList(points, polygons[polynum].verts[pairs[i]]);
                AddIfNotInList(points, polygons[polynum].verts[pairs[i + 1]]);
            }
            else
            // different sides - cut and add
            {
                uvdelta = FindIntersection(
                    temp.point, polygons[polynum].verts[pairs[i]].point,
                    polygons[polynum].verts[pairs[i + 1]].point, plane_point,
                    plane_normal);
                temp.norm = polygons[polynum].norm;
                temp.u = uvdelta * (polygons[polynum].verts[pairs[i]].u -
                                    polygons[polynum].verts[pairs[i + 1]].u);
                temp.v = uvdelta * (polygons[polynum].verts[pairs[i]].v -
                                    polygons[polynum].verts[pairs[i + 1]].v);

                AddIfNotInList(points, polygons[polynum].verts[pairs[i]]);
                AddIfNotInList(points, temp);
                AddIfNotInList(points, polygons[polynum].verts[pairs[i + 1]]);
            }
        }
    }

    // split the polygons with the list we have

    int in = 0;
    for (i = 0; i < points.size(); i++) {
        dtempa = DistanceToPlane(points[i].point, plane_point, plane_normal);
        if (dtempa <= 0.0001 && dtempa >= -0.0001)
        // there WILL be two points in the list this is true for
        {
            AddIfNotInList(splitpolys[0].verts, points[i]);
            AddIfNotInList(splitpolys[1].verts, points[i]);

            if (in == 0)
                in = 1;
            else
                in = 0;
        }
        else {
            AddIfNotInList(splitpolys[in].verts, points[i]);
        }
    }

    // triangle our new polylist
    TriangulateMesh(splitpolys);

    // replace our current poly with polygon zero - add the others
    polygons[polynum] = splitpolys[0];
    in = newpolys.size();
    newpolys.resize(in + splitpolys.size());
    for (i = 1; i < splitpolys.size(); i++) {
        newpolys[in + i] = splitpolys[i];
    }
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

float
DistanceToPlane(geom::vec3_t< float > point, geom::vec3_t< float > plane_point,
                geom::vec3_t< float > plane_normal)
{
    float d = -(plane_point[0] * plane_normal[0] +
                plane_point[1] * plane_normal[1] +
                plane_point[2] * plane_normal[2]);

    return (point[0] * plane_normal[0] + point[1] * plane_normal[1] +
            point[2] * plane_normal[2] + d) /
           sqrt(plane_normal[0] * plane_normal[0] +
                plane_normal[1] * plane_normal[1] +
                plane_normal[2] * plane_normal[2]);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

bool
InFrontofPlane(geom::vec3_t< float > point, geom::vec3_t< float > plane_point,
               geom::vec3_t< float > plane_normal)
{
    return DistanceToPlane(point, plane_point, plane_normal) >= 0;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

bool
Intersects(pcs_polygon &polygon, geom::vec3_t< float > plane_point,
           geom::vec3_t< float > plane_normal)
{
    if (polygon.verts.size() < 3)
        return false; // um.. this is a line not a polygon

    bool infront = InFrontofPlane(polygon.verts[0].point, plane_point,
                                  plane_normal);

    for (unsigned int i = 1; i < polygon.verts.size(); i++) {
        if (DistanceToPlane(polygon.verts[i].point, plane_point, plane_normal) !=
                0 && // if it's on the plane we don't care
            infront !=
                InFrontofPlane(polygon.verts[i].point, plane_point, plane_normal))
            return true;
    }

    return false;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

// Please only call this on triangulated meshes.. that makes the rest of my coding easier
void
SplitIntersecting(std::vector< pcs_polygon > &polygons,
                  geom::vec3_t< float > plane_point,
                  geom::vec3_t< float > plane_normal)
{
    std::vector< pcs_polygon > newpolys;
    unsigned int i;
    for (i = 0; i < polygons.size(); i++) {
        if (Intersects(polygons[i], plane_point, plane_normal)) {
            SplitPolygon(polygons, i, plane_point, plane_normal, newpolys);
        }
    }
    // add new polygons

    int in = polygons.size();
    polygons.resize(in + newpolys.size());
    for (i = 1; i < newpolys.size(); i++) {
        polygons[in + i] = newpolys[i];
    }
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

geom::vec3_t< float >
PolygonCenterFallback(pcs_polygon &polygon)
{
    geom::vec3_t< float > empty{};

    for (unsigned int i = 0; i < polygon.verts.size(); i++) {
        empty += polygon.verts[i].point;
    }

    empty = empty / float(polygon.verts.size());
    return empty;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

geom::vec3_t< float >
PolygonCenter(pcs_polygon &polygon)
{
    float TotalArea = 0, triarea;
    geom::vec3_t< float > Centroid{}, midpoint{};

    for (unsigned int i = 0; i < polygon.verts.size() - 2; i++) {
        midpoint = polygon.verts[i].point + polygon.verts[i + 1].point +
                   polygon.verts[i + 2].point;
        midpoint = midpoint / 3;

        // Area of Triangle defined by P1, P2, P3 = geom::vec3_t<float>{crossProduct(p2-p1, p3-p1)}.magnitude()/2

        triarea = geom::mag(
            geom::cross(polygon.verts[i + 1].point - polygon.verts[i].point,
                        polygon.verts[i + 2].point -
                            polygon.verts[i].point)); // this needs to be area * 2
        if (triarea == 0) {
            return PolygonCenterFallback(polygon);
            //exit(1); //panic
        }
        midpoint = triarea * midpoint;
        TotalArea += triarea;
        Centroid += midpoint;
    }

    Centroid = float(1.0 / TotalArea) * Centroid;
    return Centroid;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
BoundPolygon(geom::vec3_t< float > &Max, geom::vec3_t< float > &Min, int polygon,
             std::vector< pcs_polygon > &polygons)
{
    if (polygon < 0 || (unsigned)polygon > polygons.size() ||
        polygons[polygon].verts.size() < 1)
        return;
    Min = Max = polygons[polygon].verts[0].point;
    geom::vec3_t< float > minbuf{ -0.01f, -0.01f, -0.01f };
    geom::vec3_t< float > maxbuf{ 0.01f, 0.01f, 0.01f };
    for (unsigned int i = 1; i < polygons[polygon].verts.size(); i++) {
        geom::expand_bounds(Min, Max, polygons[polygon].verts[i].point);
    }

    // add some buffer space
    Max = Max + maxbuf;
    Min = Min + minbuf;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
MakeBound(geom::vec3_t< float > &Max, geom::vec3_t< float > &Min,
          std::vector< int > &polylist, std::vector< pcs_polygon > &polygons)
{
    if (polylist.size() < 1 || polygons.size() < 1)
        return;

    BoundPolygon(Max, Min, polylist[0], polygons);
    geom::vec3_t< float > pmin{}, pmax{};
    geom::vec3_t< float > minbuf{ -0.01f, -0.01f, -0.01f };
    geom::vec3_t< float > maxbuf{ 0.01f, 0.01f, 0.01f };
    for (unsigned int i = 1; i < polylist.size(); i++) {
        BoundPolygon(pmax, pmin, polylist[i], polygons);
        geom::expand_bounds(Min, Max, pmax);
        geom::expand_bounds(Min, Max, pmin);
    }
    // add some buffer space
    Max = Max + maxbuf;
    Min = Min + minbuf;
}

//****************************************************************************
// BSP Functions... beware
//****************************************************************************

void
MakeDefPoints(BSP_DefPoints &dpnts, std::vector< bsp_vert > &pntslist)
{
    dpnts.head.id = 1;
    dpnts.n_verts = pntslist.size();
    dpnts.n_norms = 0;
    dpnts.offset = 20 + pntslist.size();

    dpnts.norm_counts.resize(pntslist.size());
    dpnts.vertex_data.resize(pntslist.size());

    for (unsigned int i = 0; i < pntslist.size(); i++) {
        dpnts.norm_counts[i] = (unsigned char)pntslist[i].norms.size();
        dpnts.vertex_data[i].vertex = pntslist[i].point;

        dpnts.vertex_data[i].norms.resize(pntslist[i].norms.size());
        dpnts.n_norms += pntslist[i].norms.size();
        for (unsigned int j = 0; j < pntslist[i].norms.size(); j++) {
            dpnts.vertex_data[i].norms[j] = pntslist[i].norms[j];
        }
    }

    // last thing
    dpnts.head.size = dpnts.MySize();
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
MakeFlatPoly(BSP_FlatPoly &dst, pcs_polygon &src,
             std::unordered_map< geom::vec3_t< float >, int,
                                 decltype(&geom::hash_of< float >) > &norms,
             std::unordered_map< geom::vec3_t< float >, int,
                                 decltype(&geom::hash_of< float >) > &verts,
             BSP_DefPoints &dpnts)
{
    dst.head.id = 2;
    dst.normal = src.norm;
    dst.nverts = src.verts.size();
    dst.green = dst.blue = dst.pad = 0;
    dst.red = 0xFF;

    dst.verts.resize(dst.nverts);
    std::vector< geom::vec3_t< float > > vertices;
    vertices.reserve(dst.nverts);

    for (unsigned int i = 0; i < (unsigned)dst.nverts; i++) {
        vertices.push_back(src.verts[i].point);
        dst.verts[i].vertnum = verts[src.verts[i].point];
        dst.verts[i].normnum = norms[src.verts[i].norm];
    }
    dst.center = src.centeroid;

    // recalculate these just for accracy
    dst.center = dst.MyCenter(vertices);
    dst.radius = dst.MyRadius(dst.center, vertices);

    // last thing
    dst.head.size = dst.MySize();
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
MakeTmapPoly(BSP_TmapPoly &dst, pcs_polygon &src,
             std::unordered_map< geom::vec3_t< float >, int,
                                 decltype(&geom::hash_of< float >) > &norms,
             std::unordered_map< geom::vec3_t< float >, int,
                                 decltype(&geom::hash_of< float >) > &verts,
             BSP_DefPoints &dpnts)
{
    dst.head.id = 3;
    dst.normal = src.norm;
    dst.nverts = src.verts.size();
    dst.tmap_num = src.texture_id;
    std::vector< geom::vec3_t< float > > vertices;
    vertices.reserve(dst.nverts);

    dst.verts.resize(dst.nverts);
    for (int i = 0; i < dst.nverts; i++) {
        vertices.push_back(src.verts[i].point);
        dst.verts[i].vertnum = verts[src.verts[i].point];
        dst.verts[i].normnum = norms[src.verts[i].norm];
        dst.verts[i].u = src.verts[i].u;
        dst.verts[i].v = src.verts[i].v;
    }

    // recalculate these just for accracy
    dst.center = dst.MyCenter(vertices);
    dst.radius = dst.MyRadius(dst.center, vertices);

    // last thing
    dst.head.size = dst.MySize();
}

//****************************************************************************
// DIRTY BSP FUNCTIONS - DON'T READ OR YOU'LL HURT YOUR EYE! AAAARGGGGGHHHHHH
// PARSING
//****************************************************************************

void
BSPTransPMF(unsigned int offset, unsigned char *data, BSP_DefPoints &points,
            std::vector< pcs_polygon > &polygons, unsigned int &upolys)
{
    BSP_BlockHeader blkhdr;
    unsigned char *curpos = data + offset;
    //BSP_BoundBox *bbox;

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
TranslateFPoly(unsigned int offset, unsigned char *data, BSP_DefPoints &points,
               std::vector< pcs_polygon > &polygons, unsigned int &upolys)
{
    BSP_BlockHeader blkhdr;
    unsigned char *curpos = data + offset;
    blkhdr.Read((char *)curpos);

    geom::vec3_t< float > point{}, norm{};
    pcs_polygon temp_poly;

    BSP_FlatPoly fpoly;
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
TranslateTPoly(unsigned int offset, unsigned char *data, BSP_DefPoints &points,
               std::vector< pcs_polygon > &polygons, unsigned int &upolys)
{
    BSP_BlockHeader blkhdr;
    unsigned char *curpos = data + offset;
    blkhdr.Read((char *)curpos);

    geom::vec3_t< float > point{}, norm{};

    BSP_TmapPoly tpoly;
    pcs_polygon temp_poly;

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
InterpretSortNorm(unsigned int offset, unsigned char *data, BSP_DefPoints &points,
                  std::vector< pcs_polygon > &polygons, unsigned int &upolys)
{
    BSP_BlockHeader blkhdr;
    BSP_SortNorm snorm;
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

//-----------------------------------------------
// functions for rendering a BSP's sortnorms and BBoxes
//-----------------------------------------------

//#define __BSP_DEBUG_DRAWNORMS_
void
RenderBSP(unsigned int offset, unsigned char *data,
          geom::vec3_t< float > obj_center)
{
    BSP_BlockHeader blkhdr;
    unsigned char *curpos = data + offset;
    //BSP_BoundBox *bbox;

    blkhdr.Read((char *)curpos);

    switch (blkhdr.id) {
    case 0: // End of Tree
        break;

    case 1: // DEFPOINTS
        // skip, don't need the contents
        RenderBSP(offset + blkhdr.size, data, obj_center); // continue traversal
        break;

    case 2: // Untextured Poly
        RenderUntextured(offset, data, obj_center);
        break;

    case 3: // Textured Poly
        RenderTextured(offset, data, obj_center);
        break;

    case 4: // Sortnorm
        RenderSortnorm(offset, data, obj_center); // interpret and continue
        break;

    case 5: //boundbox
        RenderBBox(offset, data, obj_center); // continue traversal
        break;

    default:
        break;
    }
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
RenderUntextured(unsigned int offset, unsigned char *data,
                 geom::vec3_t< float > obj_center)
{
    BSP_BlockHeader blkhdr;
    unsigned char *curpos = data + offset;
    blkhdr.Read((char *)curpos);

#if defined(__BSP_DEBUG_DRAWNORMS_)
    BSP_FlatPoly fpoly;
    fpoly.Read((char *)curpos + blkhdr.MySize(), blkhdr);

    // just rendering a point a line along the norm for now - just need center and normal
    glColor3f(0.5, 0.5, 1.0);
    geom::vec3_t< float > point = POFTranslate(fpoly.center);
    geom::vec3_t< float > norm = point + (POFTranslate(fpoly.normal) * 5);

    glBegin(GL_POINTS);
    glVertex3fv((float *)&point);
    glEnd();

    glBegin(GL_LINE_STRIP);
    glVertex3fv((float *)&point);
    glVertex3fv((float *)&norm);
    glEnd();
    // tail recurse
    fpoly.Destroy();
#endif
    RenderBSP(offset + blkhdr.size, data, obj_center);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
RenderTextured(unsigned int offset, unsigned char *data,
               geom::vec3_t< float > obj_center)
{
    BSP_BlockHeader blkhdr;
    unsigned char *curpos = data + offset;
    blkhdr.Read((char *)curpos);

#if defined(__BSP_DEBUG_DRAWNORMS_)
    BSP_TmapPoly tpoly;
    tpoly.Read((char *)curpos + blkhdr.MySize(), blkhdr);

    // just rendering a point a line along the norm for now - just need center and normal

    glColor3f(0.5, 0.5, 1.0);
    geom::vec3_t< float > point = POFTranslate(tpoly.center);
    geom::vec3_t< float > norm = point + (POFTranslate(tpoly.normal) * 5);

    glBegin(GL_POINTS);
    glVertex3fv((float *)&point);
    glEnd();

    glBegin(GL_LINE_STRIP);
    glVertex3fv((float *)&point);
    glVertex3fv((float *)&norm);
    glEnd();
    // tail recurse
    tpoly.Destroy();
#endif
    RenderBSP(offset + blkhdr.size, data, obj_center);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
RenderSortnorm(unsigned int offset, unsigned char *data,
               geom::vec3_t< float > obj_center)
{
    BSP_BlockHeader blkhdr;
    BSP_SortNorm snorm;
    unsigned char *curpos = data + offset;

    blkhdr.Read((char *)curpos);

    snorm.Read((char *)curpos + blkhdr.MySize(), blkhdr);

    // draw a cube defined by the bounding region
    glColor3f(1.0, 0.0, 0.0);
    OpenGL_RenderBox(POFTranslate(snorm.min_bounding_box_point),
                     POFTranslate(snorm.max_bounding_box_point));

    // continue traversal
    if (snorm.front_offset)
        RenderBSP(offset + snorm.front_offset, data,
                  obj_center); // continue traversal

    if (snorm.back_offset)
        RenderBSP(offset + snorm.back_offset, data,
                  obj_center); // continue traversal

    if (snorm.prelist_offset)
        RenderBSP(offset + snorm.prelist_offset, data,
                  obj_center); // continue traversal

    if (snorm.postlist_offset)
        RenderBSP(offset + snorm.postlist_offset, data,
                  obj_center); // continue traversal

    if (snorm.online_offset)
        RenderBSP(offset + snorm.online_offset, data,
                  obj_center); // continue traversal

    // No tail recursion on sortnorms
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
RenderBBox(unsigned int offset, unsigned char *data,
           geom::vec3_t< float > obj_center)
{
    BSP_BlockHeader blkhdr;
    BSP_BoundBox bbox;
    unsigned char *curpos = data + offset;

    blkhdr.Read((char *)curpos);
    bbox.Read((char *)curpos + blkhdr.MySize(), blkhdr);

    if (blkhdr.id != 5)
        return;

    glColor3f(0.0, 1.0, 0.0);
    OpenGL_RenderBox(POFTranslate(bbox.min_point), POFTranslate(bbox.max_point));

    // tail recurse
    RenderBSP(offset + blkhdr.size, data, obj_center);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

void
OpenGL_RenderBox(geom::vec3_t< float > min, geom::vec3_t< float > max)
{
    geom::vec3_t< float > points[8]{};

    points[0] = geom::vec3_t< float >{ max[0], max[1], max[2] };
    points[1] = geom::vec3_t< float >{ max[0], max[1], min[2] };
    points[2] = geom::vec3_t< float >{ min[0], max[1], min[2] };
    points[3] = geom::vec3_t< float >{ min[0], max[1], max[2] };
    points[4] = geom::vec3_t< float >{ max[0], min[1], max[2] };
    points[5] = geom::vec3_t< float >{ max[0], min[1], min[2] };
    points[6] = geom::vec3_t< float >{ min[0], min[1], min[2] };
    points[7] = geom::vec3_t< float >{ min[0], min[1], max[2] };

    int polygons[6][4] = { { 3, 0, 4, 7 }, { 0, 1, 5, 4 }, { 0, 1, 2, 3 },
                           { 4, 5, 6, 7 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 } };

    for (int i = 0; i < 6; i++) {
        glBegin(GL_LINE_STRIP);
        glVertex3fv((float *)&points[polygons[i][0]]);
        glVertex3fv((float *)&points[polygons[i][1]]);
        glVertex3fv((float *)&points[polygons[i][2]]);
        glVertex3fv((float *)&points[polygons[i][3]]);
        glVertex3fv((float *)&points[polygons[i][0]]);

        glEnd();
    }
}
