// -*- mode: c++; -*-

#pragma once

// The COB file handler: reads/edits/writes a Caligari object file and
// converts it to and from the POF model.

#include <cob/types.hh>
#include <pof/handler.hh>
#include <bsp/handler.hh>

#include <fstream>
#include <string>
#include <string_view>
#include <vector>

namespace pof::cob {

struct normals_t
{
    geom::vec3_t< float > **Norms;
    int **FacetAngles;
};


class handler_t
{
private:
    //storage variables
    header_t header;
    std::vector< light_t > lights;
    std::vector< material_t > materials;
    std::vector< polygon_t > polymodels;
    std::vector< group_t > groups;

    light_t BinParse_Light(chunk_header_t Head, char *buffer);
    bool BinParse_Material(chunk_header_t Head, char *buffer, material_t *mat);
    polygon_t BinParse_Polys(chunk_header_t Head, char *buffer);
    group_t BinParse_Grous(chunk_header_t Head, char *buffer);

    // no reason for internal conversion functions to be public

public:
    header_t &GetHeader() { return header; }
    light_t &GetLight(int i) { return lights[i]; }
    material_t &GetMat1(int i) { return materials[i]; }
    polygon_t &GetPolymodel(int i) { return polymodels[i]; }
    group_t &GetGroup(int i) { return groups[i]; }

    int Light_Count() { return lights.size(); }

    int Material_Count() { return materials.size(); }

    int PolyModel_Count() { return polymodels.size(); }

    int Group_Count() { return groups.size(); }

    void Add_Lght(light_t Lght);
    bool Del_Lght(unsigned int index);

    void Add_Mat1(material_t mat);
    bool Del_Mat1(unsigned int index);

    void Add_PolH(polygon_t pol);
    bool Del_PolH(unsigned int index);

    void Add_Grou(group_t gru);
    bool Del_Grou(unsigned int index);

    handler_t()
        : header{ .signature = { 'C', 'a', 'l', 'i', 'g', 'a', 'r', 'i', ' ' },
                  .version = { 'V', '0', '0', '.', '0', '1' },
                  .mode = 'B',
                  .edian = { 'L', 'H' },
                  .reserved = {},
                  .newline = '\n' }
    { }

    ~handler_t();
    void Reset();

    bool IndexGroups(unsigned int i, group_t &gr)
    {
        if (i < groups.size()) {
            gr = groups[i];
            return true;
        }
        return false;
    }

    bool IndexPolymodel(unsigned int i, polygon_t &pl)
    {
        if (i < polymodels.size()) {
            pl = polymodels[i];
            return true;
        }
        return false;
    }

    bool IndexMaterial(unsigned int i, material_t &mt)
    {
        if (i < materials.size()) {
            mt = materials[i];
            return true;
        }
        return false;
    }

    bool IndexLight(unsigned int i, light_t &lg)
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

    int AddShields(pof::handler_t &PCinst, int index, float scaler,
                   geom::vec3_t< float > &MaxBound,
                   geom::vec3_t< float > &MinBound);
    int AddInsignia(pof::handler_t &PCinst, int index, float scaler);
    //int  ConvertToPOF					(pof::handler_t &PCinst, float scaler = 20);
    // user should only call the above
    int FindParentGrou(int ParentID);
    void CreatePointsList(int ChunkID,
                          std::vector< geom::vec3_t< float > > &PointsList,
                          float scalar);
    int FindMatchingMatl(int ParentID, int MatNum);
    int AddChildPolys(int CurGrou,
                      std::vector< geom::vec3_t< float > > &PolyVertecies,
                      normals_t &normals, char *norm_counts, pof::handler_t &PCinst,
                      std::vector< pof::bsp::flat_poly_t > &FlatPolys,
                      std::vector< pof::bsp::tmap_poly_t > &TexturePolys, float scaler);
};

// conversion functions
geom::vec3_t< float > TranslateToWorld(geom::vec3_t< float > point,
                                       matrix_t &matrix, axis_t &axis,
                                       float scaler);
std::string StripFileName(std::string_view fullname);

int FindPoint(geom::vec3_t< float > Point,
              std::vector< geom::vec3_t< float > > &PointsList);

void FindBoundBox(std::vector< geom::vec3_t< float > > &points,
                  geom::vec3_t< float > &Min, geom::vec3_t< float > &Max,
                  pof::bsp::tmap_poly_t &tpoly);
void FindBoundBox(std::vector< geom::vec3_t< float > > &points,
                  geom::vec3_t< float > &Min, geom::vec3_t< float > &Max,
                  pof::bsp::flat_poly_t &fpoly);

} // namespace pof::cob

