//****************************************************************************
// COBHandler.h
// Author: Derek Meek
// Header for the COB Handler;
//****************************************************************************

#include <iostream>
#include <fstream>

#include <memory.h>
#include "cob/cob_data_structs.hh"
#include "pof/pof_handler.hh"
#include "bsp/bsp_handler.hh"
#include <cstring>
#include <string_view>

#ifndef _COBHandler_H_
#define _COBHandler_H_

// this is a bitch
struct Norm_Struct
{
    geom::vec3_t< float > **Norms;
    int **FacetAngles;
};

// -------

class COB
{
private:
    //storage variables
    COB_Header header;
    std::vector< COB_Lght > lights;
    std::vector< COB_Mat1 > materials;
    std::vector< COB_PolH > polymodels;
    std::vector< COB_Grou > groups;

    COB_Lght BinParse_Light(COB_ChunkHeader Head, char *buffer);
    bool BinParse_Material(COB_ChunkHeader Head, char *buffer, COB_Mat1 *mat);
    COB_PolH BinParse_Polys(COB_ChunkHeader Head, char *buffer);
    COB_Grou BinParse_Grous(COB_ChunkHeader Head, char *buffer);

    // no reason for internal conversion functions to be public

public:
    COB_Header &GetHeader() { return header; }
    COB_Lght &GetLight(int i) { return lights[i]; }
    COB_Mat1 &GetMat1(int i) { return materials[i]; }
    COB_PolH &GetPolymodel(int i) { return polymodels[i]; }
    COB_Grou &GetGroup(int i) { return groups[i]; }

    int Light_Count() { return lights.size(); }

    int Material_Count() { return materials.size(); }

    int PolyModel_Count() { return polymodels.size(); }

    int Group_Count() { return groups.size(); }

    void Add_Lght(COB_Lght Lght);
    bool Del_Lght(unsigned int index);

    void Add_Mat1(COB_Mat1 mat);
    bool Del_Mat1(unsigned int index);

    void Add_PolH(COB_PolH pol);
    bool Del_PolH(unsigned int index);

    void Add_Grou(COB_Grou gru);
    bool Del_Grou(unsigned int index);

    COB()
        : header{ .signature = { 'C', 'a', 'l', 'i', 'g', 'a', 'r', 'i', ' ' },
                  .version = { 'V', '0', '0', '.', '0', '1' },
                  .mode = 'B',
                  .edian = { 'L', 'H' },
                  .reserved = {},
                  .newline = '\n' }
    { }

    ~COB();
    void Reset();

    bool IndexGroups(unsigned int i, COB_Grou &gr)
    {
        if (i < groups.size()) {
            gr = groups[i];
            return true;
        }
        return false;
    }

    bool IndexPolymodel(unsigned int i, COB_PolH &pl)
    {
        if (i < polymodels.size()) {
            pl = polymodels[i];
            return true;
        }
        return false;
    }

    bool IndexMaterial(unsigned int i, COB_Mat1 &mt)
    {
        if (i < materials.size()) {
            mt = materials[i];
            return true;
        }
        return false;
    }

    bool IndexLight(unsigned int i, COB_Lght &lg)
    {
        if (i < lights.size()) {
            lg = lights[i];
            return true;
        }
        return false;
    }

    int LoadCOB(std::string filename);
    int SaveCOB(std::ofstream &OutFile, bool isScene = false); //Binary Mode
    std::ostream &WriteStats(std::ostream &os);

    // conversion functions

    int AddShields(POF &PCinst, int index, float scaler,
                   geom::vec3_t< float > &MaxBound,
                   geom::vec3_t< float > &MinBound);
    int AddInsignia(POF &PCinst, int index, float scaler);
    //int  ConvertToPOF					(POF &PCinst, float scaler = 20);
    // user should only call the above
    int FindParentGrou(int ParentID);
    void CreatePointsList(int ChunkID,
                          std::vector< geom::vec3_t< float > > &PointsList,
                          float scalar);
    int FindMatchingMatl(int ParentID, int MatNum);
    int AddChildPolys(int CurGrou,
                      std::vector< geom::vec3_t< float > > &PolyVertecies,
                      Norm_Struct &normals, char *norm_counts, POF &PCinst,
                      std::vector< BSP_FlatPoly > &FlatPolys,
                      std::vector< BSP_TmapPoly > &TexturePolys, float scaler);
};

// conversion functions
geom::vec3_t< float > TranslateToWorld(geom::vec3_t< float > point,
                                       COB_Matrix &matrix, COB_Axis &axis,
                                       float scaler);
std::string StripFileName(std::string_view fullname);

int FindPoint(geom::vec3_t< float > Point,
              std::vector< geom::vec3_t< float > > &PointsList);

void FindBoundBox(std::vector< geom::vec3_t< float > > &points,
                  geom::vec3_t< float > &Min, geom::vec3_t< float > &Max,
                  BSP_TmapPoly &tpoly);
void FindBoundBox(std::vector< geom::vec3_t< float > > &points,
                  geom::vec3_t< float > &Min, geom::vec3_t< float > &Max,
                  BSP_FlatPoly &fpoly);

// Old PCS 1[0] functions... not needed
//int GenerateBSP(vector Min, vector Max, apvector<vector> &points, apvector<BSP_FlatPoly> &FlatPolys, apvector<BSP_TmapPoly> &TexturePolys, char *buffer, int &BufferOffset, vector &MinBound, vector &MaxBound, vector GeoCent, apvector<bool> &TpolyHit);
//void RemoveDuplicateCenters(apvector<BSP_FlatPoly> &FlatPolys, apvector<BSP_TmapPoly> &TexturePolys);
//void Remove(apvector<BSP_TmapPoly> &TexturePolys, int Culled);
//void Remove(apvector<BSP_FlatPoly> &FlatPolys, int Culled);
//bool Neighbor(shield_face &face1, shield_face &face2);
//float XtoY(float x, float y);

//-------------

//std::string APStoCOBString(std::string aps);
//std::string COBStringtoAPS(std::string cstr);

#define APStoCOBString(x) x
#define COBStringtoAPS(x) x

#endif //_COBHandler_H_
