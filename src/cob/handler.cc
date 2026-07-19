// -*- mode: c++; -*-
#include "cob/handler.hh"

#include <algorithm>
#include <cstdio> // file_length
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

#include <strings.h> // strncasecmp

namespace pof::cob {

template< typename T >
void
write_to_stream(std::ofstream &out, const T &value)
{
    out.write((const char *)&value, sizeof(T));
}

int
polygon_t::GetSize()
{
    int size = sizeof(matrix_t) + sizeof(axis_t) + 4 + name.name.length();
    size += (verts.size() * sizeof(geom::vec3_t< float >)) +
            (uv_verts.size() * sizeof(uv_vertex_t));
    for (unsigned int i = 0; i < fhs.size(); i++) {
        size += 5 + (fhs[i].verts.size() * sizeof(face_vertex_t));
    }
    return size;
}

int
handler_t::SaveCOB(std::ofstream &OutFile, bool isScene) //Binary Mode
{
    unsigned int i, j;
    int UChunkID = 1, itemp;
    chunk_header_t end;
    end.ChunkID = 0;
    end.ParentID = 0;
    end.MajVer = 1;
    end.MinVer = 0;
    end.size = 0;
    std::copy_n("END ", 4, end.type);

    unit_t Unit;
    Unit.flag = 2; // meters;

    Unit.head.MajVer = 0;
    Unit.head.MinVer = 1;
    Unit.head.size = 2;
    std::copy_n("Unit", 4, Unit.head.type);

    OutFile.write((const char *)&header, sizeof(header_t));

    /*
	// Scen chunk
	if (isScene)
	{
		scene_t scenedata;
		scenedata.head.ChunkID = 1;
		scenedata.head.ParentID = 0;
		scenedata.head.MajVer = 0;
		scenedata.head.MinVer = 1;
		strncpy(scenedata.head.type, "Scen", 4);

		scenedata.name.DupCount = 0;
		scenedata.name.name = "nameless";

		scenedata.selobject.DupCount = 0;
		scenedata.selobject.name = "";

		scenedata.head.size = sizeof(chunk_header_t) + 6 + scenedata.name.name.length + scenedata.selobject.name.length;

		OutFile.write((const char *)&scenedata.head, sizeof(chunk_header_t));

		OutFile.write((const char *)&scenedata.name.DupCount, sizeof(short));
		OutFile.write((const char *)&scenedata.name.name.length, sizeof(short));
		OutFile.write((const char *)scenedata.name.name.str, scenedata.name.name.length);

		OutFile.write((const char *)&scenedata.selobject.DupCount, sizeof(short));
		OutFile.write((const char *)&scenedata.selobject.name.length, sizeof(short));
		OutFile.write((const char *)scenedata.selobject.name.str, scenedata.selobject.name.length);
	}
*/
    //Groups first

    for (i = 0; i < groups.size(); i++) {
        OutFile.write((const char *)&groups[i].head, sizeof(chunk_header_t));
        OutFile.write((const char *)&groups[i].name.DupCount, sizeof(short));
        itemp = groups[i].name.name.length();
        OutFile.write((const char *)&itemp, sizeof(short));
        OutFile.write((const char *)groups[i].name.name.c_str(), itemp);
        OutFile.write((const char *)&groups[i].local_axis, sizeof(axis_t));
        OutFile.write((const char *)&groups[i].CurPos, sizeof(matrix_t));
    }

    // Lights Second
    for (i = 0; i < lights.size(); i++) {
        lights[i].head.size =
            4; // name_t DupCount and name_t::std::string length;
        lights[i].head.size += lights[i].name.name.length();
        lights[i].head.size += (sizeof(axis_t) + sizeof(matrix_t));
        lights[i].head.size += 4; //type and shadows
        if (lights[i].shadows == 1) {
            lights[i].head.size += 2; // shad_type

            if (lights[i].shad_type == 2 || lights[i].shad_type == 4) {
                lights[i].head.size += 2; //shad_res
            }
            if (lights[i].head.MinVer > 3) {
                lights[i].head.size += 2; //shad_sharpness
            }
        }
        lights[i].head.size += 22; // RGB, angle, hotspot and falloff

        OutFile.write((const char *)&lights[i].head, sizeof(chunk_header_t));
        OutFile.write((const char *)&lights[i].name.DupCount, sizeof(short));

        itemp = lights[i].name.name.length();
        OutFile.write((const char *)&itemp, sizeof(short));
        OutFile.write((const char *)lights[i].name.name.c_str(), itemp);

        OutFile.write((const char *)&lights[i].local_axis, sizeof(axis_t));
        OutFile.write((const char *)&lights[i].CurPos, sizeof(matrix_t));
        OutFile.write((const char *)&lights[i].type, sizeof(short));
        OutFile.write((const char *)&lights[i].shadows, sizeof(short));

        if (lights[i].shadows == 1) {
            OutFile.write((const char *)&lights[i].shad_type, sizeof(short));

            if (lights[i].shad_type == 2 || lights[i].shad_type == 4) {
                OutFile.write((const char *)&lights[i].shad_res, sizeof(short));
            }
            if (lights[i].head.MinVer > 3) {
                OutFile.write((const char *)&lights[i].shad_sharpness,
                              sizeof(short));
            }
        }

        OutFile.write((const char *)&lights[i].RGB,
                      sizeof(geom::vec3_t< float >)); //12
        OutFile.write((const char *)&lights[i].angle, sizeof(float)); //4
        OutFile.write((const char *)&lights[i].hotspot, sizeof(float)); //4
        OutFile.write((const char *)&lights[i].falloff, sizeof(short)); //2
    }

    // Polymodels Third
    for (i = 0; i < polymodels.size(); i++) {
        polymodels[i].head.size = 8 + polymodels[i].name.name.length() +
                                  sizeof(axis_t) + sizeof(matrix_t);
        polymodels[i].head.size += (4 + (sizeof(geom::vec3_t< float >) *
                                         polymodels[i].verts.size()));
        polymodels[i].head.size += (4 + (sizeof(uv_vertex_t) *
                                         polymodels[i].uv_verts.size()));

        for (j = 0; j < polymodels[i].fhs.size(); j++) {
            polymodels[i].head.size += 3; //flags and num_verts

            if (polymodels[i].fhs[j].flags != F_HOLE &&
                polymodels[i].fhs[j].flags != (F_HOLE | F_BACKCULL)) {
                polymodels[i].head.size += 2; //Material_index
            }
            polymodels[i].head.size += (sizeof(face_vertex_t) *
                                        polymodels[i].fhs[j].verts.size());
        }

        OutFile.write((const char *)&polymodels[i].head, sizeof(chunk_header_t));

        OutFile.write((const char *)&polymodels[i].name.DupCount, sizeof(short));

        itemp = polymodels[i].name.name.length();
        OutFile.write((const char *)&itemp, sizeof(short));
        OutFile.write((const char *)polymodels[i].name.name.c_str(), itemp);

        OutFile.write((const char *)&polymodels[i].local_axis, sizeof(axis_t));

        OutFile.write((const char *)&polymodels[i].CurPos, sizeof(matrix_t));

        write_to_stream(OutFile, (int)polymodels[i].verts.size());
        OutFile.write((const char *)&polymodels[i].verts.front(),
                      sizeof(geom::vec3_t< float >) * polymodels[i].verts.size());

        write_to_stream(OutFile, (int)polymodels[i].uv_verts.size());
        OutFile.write((const char *)&polymodels[i].uv_verts.front(),
                      sizeof(uv_vertex_t) * polymodels[i].uv_verts.size());

        write_to_stream(OutFile, (int)polymodels[i].fhs.size());

        for (j = 0; j < polymodels[i].fhs.size(); j++) {
            OutFile.write((const char *)&polymodels[i].fhs[j].flags,
                          sizeof(char));
            write_to_stream(OutFile, (short)polymodels[i].fhs[j].verts.size());

            if (polymodels[i].fhs[j].flags != F_HOLE &&
                polymodels[i].fhs[j].flags != (F_HOLE | F_BACKCULL)) {
                OutFile.write((const char *)&polymodels[i].fhs[j].Material_index,
                              sizeof(short));
            }
            OutFile.write((const char *)&polymodels[i].fhs[j].verts.front(),
                          sizeof(face_vertex_t) * polymodels[i].fhs[j].verts.size());
        }

        //Unit For this
        Unit.head.ChunkID = UChunkID;
        UChunkID++;
        Unit.head.ParentID = polymodels[i].head.ChunkID;

        //OutFile.write((const char *) &Unit, 22); //22 is 20=sizeof(chunk_header_t) + short
    }
    // Textures last

    for (i = 0; i < materials.size(); i++) {
        OutFile.write((const char *)&materials[i].head, sizeof(chunk_header_t));
        OutFile.write((const char *)&materials[i].Mat_num, sizeof(short));
        OutFile.write((const char *)&materials[i].shader_type, sizeof(char));
        OutFile.write((const char *)&materials[i].facet_type, sizeof(char));
        OutFile.write((const char *)&materials[i].autoface_angle, sizeof(char));
        OutFile.write((const char *)&materials[i].R, sizeof(float));
        OutFile.write((const char *)&materials[i].G, sizeof(float));
        OutFile.write((const char *)&materials[i].B, sizeof(float));
        OutFile.write((const char *)&materials[i].opacity, sizeof(float));
        OutFile.write((const char *)&materials[i].ambience, sizeof(float));
        OutFile.write((const char *)&materials[i].specular, sizeof(float));
        OutFile.write((const char *)&materials[i].hilight, sizeof(float));
        OutFile.write((const char *)&materials[i].refraction_index,
                      sizeof(float));
        OutFile.write((const char *)materials[i].Ext_id, sizeof(char) * 2);
        OutFile.write((const char *)&materials[i].flags, sizeof(char));

        itemp = materials[i].TexMap_Fname.length();
        OutFile.write((const char *)&itemp, sizeof(short));
        OutFile.write((const char *)materials[i].TexMap_Fname.c_str(), itemp);

        OutFile.write((const char *)&materials[i].U_offset, sizeof(float));
        OutFile.write((const char *)&materials[i].V_offset, sizeof(float));
        OutFile.write((const char *)&materials[i].U_reps, sizeof(float));
        OutFile.write((const char *)&materials[i].V_reps, sizeof(float));
    }

    OutFile.write((const char *)&end, sizeof(chunk_header_t));

    return 0;
}


int
handler_t::LoadCOB(std::string filename)
{
    std::streamoff FileSize;
    std::vector< char > Membuffer;
    char *MemWalker;

    //int fhan;
    //if ((fhan = open(filename.c_str(), O_RDONLY)) == -1)
    //	return -5; //No Such File, or No Permission
    //else
    //{
    //	close(fhan);
    //}

    std::ifstream InFile;
    InFile.open(filename.c_str(), std::ios::in | std::ios::binary);
    if (!InFile)
        return -5;
    InFile.seekg(0, std::ios::end);
    FileSize = InFile.tellg();
    InFile.seekg(0, std::ios::beg);

    if (FileSize >= std::numeric_limits< unsigned int >::max())
        return -7;

    Membuffer.resize(static_cast< unsigned int >(FileSize));
    MemWalker = Membuffer.data();
    InFile.read(Membuffer.data(), FileSize);
    InFile.close();

    chunk_header_t CHead;
    material_t temp_mat;

    memcpy(&header, MemWalker, sizeof(header_t));
    MemWalker += sizeof(header_t);

    if (strncasecmp(header.signature, "Caligari ", 9))
        return -1; // Signature Fail

    if (strncasecmp(header.version, "V00.01", 6))
        return -2; // Version Fail

    if (header.mode != 'B')
        return -3; // Mode Fail

    if (strncasecmp(header.edian, "LH", 2))
        return -4; // Endian Fail

    while (1) {
        if (MemWalker - Membuffer.data() >= FileSize)
            break; //hit filesize end

        memcpy(&CHead, MemWalker, sizeof(chunk_header_t));
        MemWalker += sizeof(chunk_header_t);

        //cout << CHead.type[0] << CHead.type[1] << CHead.type[2] << CHead.type[3]; //being safe - no null terminator
        //cout << " | " << CHead.MajVer << " | " << CHead.MinVer << " | " << CHead.size << " | ";
        //cout << CHead.ParentID << " | " << CHead.ChunkID << endl;

        if (!strncasecmp(CHead.type, "END ", 4))
            break; // EOF

        else if (!strncasecmp(CHead.type, "Grou", 4)) {
            Add_Grou(BinParse_Grous(CHead, MemWalker));
            MemWalker += CHead.size;
        }

        else if (!strncasecmp(CHead.type, "Lght", 4)) {
            Add_Lght(BinParse_Light(CHead, MemWalker));
            MemWalker += CHead.size;
        }

        else if (!strncasecmp(CHead.type, "Mat1", 4)) {
            if (BinParse_Material(
                    CHead, MemWalker,
                    &temp_mat)) // only want Mat1's that are Textures..
            //it will return false it it's not
            {
                Add_Mat1(temp_mat);
            } //dont need an else condition.. because if &temp_mat isn't a texture type it doesn't allocate any resources
            MemWalker += CHead.size;
        }

        else if (!strncasecmp(CHead.type, "PolH", 4)) {
            Add_PolH(BinParse_Polys(CHead, MemWalker));

            MemWalker += CHead.size;
        }
        else // A Chunk i ignore
        {
            MemWalker += CHead.size;
        }
    }

    return 0; // No Error
}

std::string
Parse_COBBString(char *&localptr)
{
    std::string retval;
    short len;

    memcpy(&len, localptr, sizeof(short));
    localptr += sizeof(short);

    std::vector< char > str(len + 1);

    memcpy(str.data(), localptr, len);
    localptr += len;

    str[len] = '\0';

    retval = str.data();
    return retval;
}


light_t
handler_t::BinParse_Light(chunk_header_t Head, char *buffer)
{
    light_t MyLight;
    MyLight.head = Head;
    char *localptr = buffer;

    memcpy(&MyLight.name.DupCount, localptr, sizeof(short));
    localptr += sizeof(short);

    MyLight.name.name = Parse_COBBString(localptr);

    memcpy(&MyLight.local_axis, localptr, sizeof(axis_t));
    localptr += sizeof(axis_t);

    memcpy(&MyLight.CurPos, localptr, sizeof(matrix_t));
    localptr += sizeof(matrix_t);

    memcpy(&MyLight.type, localptr, sizeof(short));
    localptr += sizeof(short);

    memcpy(&MyLight.shadows, localptr, sizeof(short));
    localptr += sizeof(short);

    if (MyLight.shadows == 1) {
        memcpy(&MyLight.shad_type, localptr, sizeof(short));
        localptr += sizeof(short);

        if (MyLight.shad_type == 2 || MyLight.shad_type == 4) {
            memcpy(&MyLight.shad_res, localptr, sizeof(short));
            localptr += sizeof(short);
        }
        else
            MyLight.shad_res = 0;

        if (MyLight.head.MinVer > 3) {
            memcpy(&MyLight.shad_sharpness, localptr, sizeof(short));
            localptr += sizeof(short);
        }
        else
            MyLight.shad_sharpness = 0;
    }
    else {
        MyLight.shad_res = 0;
        MyLight.shad_sharpness = 0;
        MyLight.shad_type = 0;
    }

    memcpy(&MyLight.RGB, localptr, sizeof(geom::vec3_t< float >));
    localptr += sizeof(geom::vec3_t< float >);

    memcpy(&MyLight.angle, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&MyLight.hotspot, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&MyLight.falloff, localptr, sizeof(short));
    localptr += sizeof(short);

    return MyLight;
}


bool
handler_t::BinParse_Material(chunk_header_t Head, char *buffer, material_t *mat)
{
    mat->head = Head;

    char *localptr = buffer;

    memcpy(&mat->Mat_num, localptr, sizeof(short));
    localptr += sizeof(short);

    memcpy(&mat->shader_type, localptr, 1);
    localptr++;

    memcpy(&mat->facet_type, localptr, 1);
    localptr++;

    memcpy(&mat->autoface_angle, localptr, 1);
    localptr++;

    memcpy(&mat->R, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->G, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->B, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->opacity, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->ambience, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->specular, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->hilight, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->refraction_index, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->Ext_id, localptr, 2);
    localptr += 2;

    memcpy(&mat->flags, localptr, 1);
    localptr++;

    if (strncasecmp("t:", mat->Ext_id, 2))
        return false; // Not a valid material;

    mat->TexMap_Fname = Parse_COBBString(localptr);

    memcpy(&mat->U_offset, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->V_offset, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->U_reps, localptr, sizeof(float));
    localptr += sizeof(float);

    memcpy(&mat->V_reps, localptr, sizeof(float));
    localptr += sizeof(float);

    return true;
}


polygon_t
handler_t::BinParse_Polys(chunk_header_t Head, char *buffer)
{
    polygon_t polh;
    char *localptr = buffer;

    polh.head = Head;

    memcpy(&polh.name.DupCount, localptr, sizeof(short));
    localptr += sizeof(short);

    polh.name.name = Parse_COBBString(localptr);

    memcpy(&polh.local_axis, localptr,
           sizeof(axis_t)); // the center component is the absolute location
    localptr += sizeof(axis_t);

    memcpy(&polh.CurPos, localptr, sizeof(matrix_t));
    localptr += sizeof(matrix_t);

    // Poly Verts
    unsigned int num_verticies;
    memcpy(&num_verticies, localptr, sizeof(int));
    localptr += sizeof(int);

    polh.verts.resize(num_verticies);

    // woohoo blit the memory in one op :)
    memcpy(&polh.verts.front(), localptr,
           (sizeof(geom::vec3_t< float >) * num_verticies));
    localptr += (sizeof(geom::vec3_t< float >) * num_verticies);
    // end Poly Verts

    // UV Verts
    unsigned int num_uv_verts;
    memcpy(&num_uv_verts, localptr, sizeof(int));
    localptr += sizeof(int);

    polh.uv_verts.resize(num_uv_verts);

    // woohoo blit the memory in one op :)
    memcpy(&polh.uv_verts.front(), localptr, (sizeof(uv_vertex_t) * num_uv_verts));
    localptr += (sizeof(uv_vertex_t) * num_uv_verts);
    // end UV Verts

    unsigned int num_faces_or_holes;
    memcpy(&num_faces_or_holes, localptr, sizeof(int));
    localptr += sizeof(int);

    polh.fhs.resize(num_faces_or_holes);

    for (unsigned int i = 0; i < num_faces_or_holes; i++) {
        memcpy(&polh.fhs[i].flags, localptr, 1);
        localptr++;

        unsigned int num_verts;
        memcpy(&num_verts, localptr, sizeof(short));
        localptr += sizeof(short);

        if (polh.fhs[i].flags != F_HOLE &&
            polh.fhs[i].flags != (F_HOLE | F_BACKCULL)) {
            memcpy(&polh.fhs[i].Material_index, localptr, sizeof(short));
            localptr += sizeof(short);
        }
        else
            polh.fhs[i].Material_index = -1; //give it a value

        polh.fhs[i].verts.resize(num_verts);

        memcpy(&polh.fhs[i].verts.front(), localptr,
               sizeof(face_vertex_t) * num_verts);
        localptr += (sizeof(face_vertex_t) * num_verts);
    }
    return polh;
}


group_t
handler_t::BinParse_Grous(chunk_header_t Head, char *buffer)
{
    group_t group;
    char *localptr = buffer;

    group.head = Head;

    // Read the name
    memcpy(&group.name.DupCount, localptr, sizeof(short));
    localptr += sizeof(short);

    group.name.name = Parse_COBBString(localptr);

    //Read The Local Axis

    memcpy(&group.local_axis, localptr,
           sizeof(axis_t)); // the center component is the absolute location
    localptr += sizeof(axis_t);

    //Read the CurPos

    memcpy(&group.CurPos, localptr, sizeof(matrix_t));
    localptr += sizeof(matrix_t);

    return group;
}

void
handler_t::Add_Lght(light_t Lght)
{
    lights.push_back(Lght);
}

bool
handler_t::Del_Lght(unsigned int index)
{
    if (index >= lights.size())
        return false;
    lights.erase(lights.begin() + index);
    return true;
}


void
handler_t::Add_Mat1(material_t mat)
{
    materials.push_back(mat);
}

bool
handler_t::Del_Mat1(unsigned int index)
{
    if (index >= materials.size())
        return false;
    materials.erase(materials.begin() + index);
    return true;
}


void
handler_t::Add_PolH(polygon_t pol)
{
    polymodels.push_back(pol);
}

bool
handler_t::Del_PolH(unsigned int index)
{
    if (index >= polymodels.size())
        return false;
    polymodels.erase(polymodels.begin() + index);
    return true;
}

void
handler_t::Add_Grou(group_t gru)
{
    groups.push_back(gru);
}

bool
handler_t::Del_Grou(unsigned int index)
{
    if (index >= groups.size())
        return false;
    groups.erase(groups.begin() + index);
    return true;
}

void
FindParent_Grou(group_t *groups, int num, int &index, int &type, int SearchId)
{
    index = type = -1;

    for (int i = 0; i < num && SearchId != 0; i++) {
        if (groups[i].head.ChunkID == SearchId) {
            index = i;
            type = 1;
            break;
        }
    }
}

void
FindParent_Lght(light_t *Lights, int num, int &index, int &type, int SearchId)
{
    index = type = -1;

    for (int i = 0; i < num && SearchId != 0; i++) {
        if (Lights[i].head.ChunkID == SearchId) {
            index = i;
            type = 2;
            break;
        }
    }
}

void
FindParent_PolH(polygon_t *Polhs, int num, int &index, int &type, int SearchId)
{
    index = type = -1;

    for (int i = 0; i < num && SearchId != 0; i++) {
        if (Polhs[i].head.ChunkID == SearchId) {
            index = i;
            type = 3;
            break;
        }
    }
}



std::ostream &
handler_t::WriteStats(std::ostream &os)
{
    unsigned int i;

    for (i = 0; i < materials.size(); i++) {
        os << "@Texture[" << i
           << "]: " << materials[i].TexMap_Fname << std::endl;
        os << "     +ParentID: " << materials[i].head.ParentID
           << ", ChunkID: " << materials[i].head.ChunkID << std::endl;
        os << "     +U_reps: " << materials[i].U_reps
           << ", V_reps: " << materials[i].V_reps << std::endl;
    }

    for (i = 0; i < lights.size(); i++) {
        os << "@Light[" << i << "]: " << lights[i].name.name
           << std::endl;
        os << "     +ParentID: " << lights[i].head.ParentID
           << ", ChunkID: " << lights[i].head.ChunkID << std::endl;
    }

    for (i = 0; i < polymodels.size(); i++) {
        os << "@PolyModel[" << i
           << "]: " << polymodels[i].name.name
           << " #Faces: " << polymodels[i].fhs.size() << std::endl;
        os << "     +ParentID: " << polymodels[i].head.ParentID
           << ", ChunkID: " << polymodels[i].head.ChunkID << std::endl;
        os << "     +NumVerticies: " << polymodels[i].verts.size() << std::endl;
        os << "     +NumUVVerts: " << polymodels[i].uv_verts.size() << std::endl;

        for (unsigned int j = 0; j < polymodels[i].fhs.size(); j++) {
            if (polymodels[i].fhs[j].flags != F_HOLE &&
                polymodels[i].fhs[j].flags != (F_HOLE | F_BACKCULL)) {
                os << "     $Verts[" << j
                   << "]: Material Index: " << polymodels[i].fhs[j].Material_index
                   << std::endl;
            }
        }
    }

    for (i = 0; i < groups.size(); i++) {
        os << "@Group[" << i << "]: " << groups[i].name.name
           << std::endl;
        os << "     +ParentID: " << groups[i].head.ParentID
           << ", ChunkID: " << groups[i].head.ChunkID << std::endl;
    }

    return os;
}


handler_t::~handler_t()
{
    Reset();
}

void
handler_t::Reset()
{
    materials.clear();
    groups.clear();
    lights.clear();
    polymodels.clear();
}

int
handler_t::FindParentGrou(int ParentID)
{
    for (unsigned int i = 0; i < groups.size(); i++) {
        if (ParentID == groups[i].head.ChunkID)
            return i;
    }
    return -1;
}


std::string
StripFileName(std::string_view fullname)
//takes fullname of a fill including path - ie d:\textures\sometexture.tga
//and gets just sometexture from it
// [cobs store them the first way, pofs the second]
{
    const auto separator = fullname.find_last_of("\\/");
    const auto start = separator == std::string_view::npos ? 0 : separator + 1;
    const auto extension = fullname.find_last_of('.');
    const auto end = extension == std::string_view::npos || extension < start
                         ? fullname.size()
                         : extension;
    return std::string(fullname.substr(start, end - start));
}


int
handler_t::FindMatchingMatl(int ParentID, int MatNum)
// finds the material index with the correct matnum and parent ID in the
// COB::materials array
{
    for (unsigned int i = 0; i < materials.size(); i++) {
        if (materials[i].head.ParentID == ParentID &&
            materials[i].Mat_num == MatNum)
            return i; // found it :)
    }
    return -1; //not found, probably a non-texture map texture went here, so we ignore this
}

geom::vec3_t< float >
TranslateToWorld(geom::vec3_t< float > point, matrix_t &matrix, axis_t &axis,
                 float scaler)
// PreCondition:	point contains a coordinate
//					matrix contains the translation matrix
//					scaler contains the scaling factor for COB to POF conversion
// PostCondition:	returns the Standard OGL world coordinate [translation applied and axis switched]
{
    geom::vec3_t< float > outvector, tempvec = point;
    std::ofstream Points;
    double x, y, z;

    // Local Axis to World Axis - i checked this work, if the local axis are not defined (tempvec == point) is true
    // ok these math is correct.. but it causes problems - in other words IT'S NOT NEEDED, here for REFERENCE
    /*tempvec[0] = (point[0] * axis.XAxisDirection[0]) +
				(point[1] * axis.YAxisDirection[0]) +
				(point[2] * axis.ZAxisDirection[0]) +
				+ axis.center[0];
	tempvec[1] = (point[0] * axis.XAxisDirection[1]) +
				(point[1] * axis.YAxisDirection[1]) +
				(point[2] * axis.ZAxisDirection[1]) +
				+ axis.center[1];
	tempvec[2] = (point[0] * axis.XAxisDirection[2]) +
				(point[1] * axis.YAxisDirection[2]) +
				(point[2] * axis.ZAxisDirection[2]) +
				+ axis.center[1];*/

    // a little matrix algebra here.. thank god for PreCalculus
    /*
	[x][R0-0 R0-1 R0-2 R0-3]
	[y][R1-0 R1-1 R2-2 R2-3]
	[z][R2-0 R2-1 R2-2 R2-3]
	[1][0    0    0    1   ]
	*/
    x = (double(tempvec[0]) * double(matrix.RowOne[0])) +
        (double(tempvec[1]) * double(matrix.RowOne[1])) +
        (double(tempvec[2]) * double(matrix.RowOne[2])) +
        double(matrix.RowOne[3]);

    y = (double(tempvec[0]) * double(matrix.RowTwo[0])) +
        (double(tempvec[1]) * double(matrix.RowTwo[1])) +
        (double(tempvec[2]) * double(matrix.RowTwo[2])) +
        double(matrix.RowTwo[3]);

    z = (double(tempvec[0]) * double(matrix.RowThree[0])) +
        (double(tempvec[1]) * double(matrix.RowThree[1])) +
        (double(tempvec[2]) * double(matrix.RowThree[2])) +
        double(matrix.RowThree[3]);

    //translate into FreeSpace 2 world coordinates and scale by scaler
    outvector[0] = float(y * double(scaler));
    outvector[1] = float(z * double(scaler));
    outvector[2] = float(x * double(scaler));

    return outvector;
}

} // namespace pof::cob
