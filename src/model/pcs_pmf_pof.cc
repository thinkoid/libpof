// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format: Load/Save function to POF

#include "model/pcs_file.hh"
#include "pof/handler.hh"
#include "bsp/handler.hh"
#include "bsp/funcs.hh"
#include "app/pcs2.hh"

#include <algorithm>
#include <cfloat>
#include <fstream>
#include <memory>

namespace pof::model {

// shield-triangle adjacency helper, local to this translation unit
static bool Neighbor(shield_triangle_t &face1, shield_triangle_t &face2);

// Parallax Object File (POF) Saver

int
model_t::SaveToPOF(std::string filename, AsyncProgress *progress)
{
    model_t::BSP_MAX_DEPTH = 0;
    model_t::BSP_NODE_POLYS = 1;
    model_t::BSP_TREE_TIME = 0;
    model_t::BSP_COMPILE_ERROR = false;
    pof::handler_t poffile;
    unsigned int i, j, k, l;
    progress->setTarget(6 + light_arrays.size() + ai_paths.size() +
                        insignia.size() + shield_mesh.size() + thrusters.size() +
                        docking.size() + turrets.size() + weapons.size() +
                        special.size() + eyes.size() + model_info.size() +
                        subobjects.size() + textures.size());
    char cstringtemp[256];

    // Update Progress
    progress->incrementWithMessage("Writing Header Pt1");

    // --------- convert cross sections ---------
    std::vector< pof::cross_section_t > sections;
    sections.resize(header.cross_sections.size());

    for (i = 0; i < header.cross_sections.size(); i++) {
        sections[i].depth = header.cross_sections[i].depth;
        sections[i].radius = header.cross_sections[i].radius;
    }
    poffile.HDR2_Set_CrossSections(header.cross_sections.size(), sections);

    // Update Progress
    progress->incrementWithMessage("Writing Header Pt2");

    // --------- ACEN ---------
    poffile.ACEN_Set_acen(pof::bsp::POFTranslate(autocentering));

    // Update Progress
    progress->incrementWithMessage("Writing Acen");
    // --------- TXTR ---------

    // Update Progress
    progress->incrementWithMessage("Writing Textures");
    for (i = 0; i < textures.size(); i++)
        poffile.TXTR_AddTexture(textures[i]);

    // --------- Sub object Consversion ---------

    wxLongLong time = wxGetLocalTimeMillis();
    bool bsp_compiled = false;
    header.max_radius = 0.0f;
    for (i = 0; i < subobjects.size(); i++) {
        // Update Progress
        //if (subobjects[i].name == "debris08")
        //	sprintf(cstringtemp, "Submodel %d: %s SENTINAL!", i, subobjects[i].name.c_str());
        //else
        sprintf(cstringtemp, "Submodel %d: %s", i, subobjects[i].name.c_str());
        progress->incrementWithMessage(cstringtemp);

        //memset((char *)&obj, 0, sizeof(OBJ2)); this is NO LONGER ALLOWED - obj2 now contains an class w/ vtable
        auto obj = std::make_unique< pof::object_chunk_t >();
        obj->submodel_number = i;
        if (!PMFObj_to_POFObj2(i, *obj, bsp_compiled, header.max_radius)) {
            return 2; // error occured in bsp splitting!
        }
        poffile.OBJ2_Add(
            *obj); // takes over object management - including pointers
    }
    time = wxGetLocalTimeMillis() - time;

    // we succeeded in compiling - let's cache the result
    can_bsp_cache = true;
    bsp_cache.resize(subobjects.size());
    for (i = 0; i < subobjects.size(); i++)
        poffile.OBJ2_Get_BSPData(i, bsp_cache[i].bsp_data);

    // --------- ---------------------- ---------

    int idx = GetModelInfoCount();
    char cstrtmp[256];
    wxString strtmp = PCS2_VERSION;
    sprintf(
        cstrtmp,
        "PMFSaveToPOF: Compiled on %s with %s\nmax BSP depth was %d\nmost polys in a single node was %d\nTotal Compile time was %ldms, tree generation time was %ldms",
        std::string(strtmp.mb_str()).c_str(),
        std::string(PCS2_COMP_VERSION.mb_str()).c_str(), model_t::BSP_MAX_DEPTH,
        model_t::BSP_NODE_POLYS, time.ToLong(),
        model_t::BSP_TREE_TIME.ToLong());

    bool found = false;
    for (i = 0; i < model_info.size() && !found; i++) {
        if (strstr(model_info[i].c_str(), "PMFSaveToPOF") != NULL) {
            found = true;
            if (bsp_compiled) // update the string
                model_info[i] = cstrtmp;
        }
    }

    if (!found)
        AddModelInfo(cstrtmp);

    j = 0;
    for (i = 0; i < model_info.size(); i++)
        j += model_info[i].length() + 1;

    std::vector< char > pinf(j, '\0');
    j = 0;

    for (i = 0; i < model_info.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing String %d", i);
        progress->incrementWithMessage(cstringtemp);

        std::ranges::copy(model_info[i], pinf.begin() + j);
        j += model_info[i].length() + 1;
    }
    poffile.PINF_Set(pinf.data(), j);

    if (found)
        model_info.resize(idx); // back down to size

    // ---------  EYE ---------

    for (i = 0; i < eyes.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Eye %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.EYE_Add_Eye(eyes[i].sobj_number,
                            pof::bsp::POFTranslate(eyes[i].sobj_offset),
                            pof::bsp::POFTranslate(eyes[i].normal));
    }

    // --------- SPCL ---------

    for (i = 0; i < special.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Special %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.SPCL_AddSpecial(special[i].name, special[i].properties,
                                pof::bsp::POFTranslate(special[i].point),
                                special[i].radius);
    }

    k = l = 0;
    // --------- weapons (GPNT/MPNT) ---------
    for (i = 0; i < weapons.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Weapon %d", i);
        progress->incrementWithMessage(cstringtemp);
        if (weapons[i].type == GUN) {
            poffile.GPNT_AddSlot();

            for (j = 0; j < weapons[i].muzzles.size(); j++) {
                poffile.GPNT_AddPoint(k,
                                      pof::bsp::POFTranslate(weapons[i].muzzles[j].point),
                                      pof::bsp::POFTranslate(weapons[i].muzzles[j].norm));
            }
            k++;
        }
        else {
            poffile.MPNT_AddSlot();

            for (j = 0; j < weapons[i].muzzles.size(); j++) {
                poffile.MPNT_AddPoint(l,
                                      pof::bsp::POFTranslate(weapons[i].muzzles[j].point),
                                      pof::bsp::POFTranslate(weapons[i].muzzles[j].norm));
            }
            l++;
        }
    }

    // --------- turrets TGUN/TMIS ---------
    k = l = 0;

    for (i = 0; i < turrets.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Turret %d", i);
        progress->incrementWithMessage(cstringtemp);
        if (turrets[i].type == GUN) {
            poffile.TGUN_Add_Bank(turrets[i].sobj_parent,
                                  turrets[i].sobj_par_phys,
                                  pof::bsp::POFTranslate(turrets[i].turret_normal));
            for (j = 0; j < turrets[i].fire_points.size(); j++) {
                poffile.TGUN_Add_FirePoint(
                    k, pof::bsp::POFTranslate(turrets[i].fire_points[j]));
            }
            k++;
        }
        else {
            poffile.TMIS_Add_Bank(turrets[i].sobj_parent,
                                  turrets[i].sobj_par_phys,
                                  pof::bsp::POFTranslate(turrets[i].turret_normal));
            for (j = 0; j < turrets[i].fire_points.size(); j++) {
                poffile.TMIS_Add_FirePoint(
                    l, pof::bsp::POFTranslate(turrets[i].fire_points[j]));
            }
            l++;
        }
    }

    // --------- docking ---------
    for (i = 0; i < docking.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Docking %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.DOCK_Add_Dock(docking[i].properties);

        for (j = 0; j < docking[i].dockpoints.size(); j++) {
            poffile.DOCK_Add_Point(i,
                                   pof::bsp::POFTranslate(docking[i].dockpoints[j].point),
                                   pof::bsp::POFTranslate(docking[i].dockpoints[j].norm));
        }

        for (j = 0; j < docking[i].paths.size(); j++) {
            poffile.DOCK_Add_SplinePath(i, docking[i].paths[j]);
        }
    }

    // --------- thrusters ---------
    for (i = 0; i < thrusters.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Thruster %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.FUEL_Add_Thruster(thrusters[i].properties);

        for (j = 0; j < thrusters[i].points.size(); j++) {
            poffile.FUEL_Add_GlowPoint(i, thrusters[i].points[j].radius,
                                       pof::bsp::POFTranslate(thrusters[i].points[j].pos),
                                       pof::bsp::POFTranslate(thrusters[i].points[j].norm));
        }
    }

    // --------- shield_mesh ---------
    int fcs[3], nbs[3];
    std::vector< geom::vec3_t< float > > points(shield_mesh.size() * 3);
    geom::vec3_t< float > shldtvect{};

    // make points list
    l = 0;
    for (i = 0; i < shield_mesh.size(); i++) {
        for (j = 0; j < 3; j++) {
            bool found_corner = false;
            for (auto &p : points) {
                if (p == pof::bsp::POFTranslate(shield_mesh[i].corners[j])) {
                    found_corner = true;
                    break;
                }
            }
            if (!found_corner) {
                if (l >= points.size())
                    points.resize(points.size() * 2);
                points[l] = pof::bsp::POFTranslate(shield_mesh[i].corners[j]);
                l++;
            }
        }
    }
    points.resize(l);

    // translate shield mesh
    for (i = 0; i < shield_mesh.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Shield Tri %d", i);
        progress->incrementWithMessage(cstringtemp);
        // adds points to list if need, determine fcs[]
        for (j = 0; j < 3; j++) {
            shldtvect = pof::bsp::POFTranslate(shield_mesh[i].corners[j]);
            const auto point = std::ranges::find(points, shldtvect);
            fcs[j] = point == points.end()
                         ? -1
                         : static_cast< int >(point - points.begin());
        }

        // determine neighbors (nbs[])
        j = 0;
        for (k = 0; k < shield_mesh.size() && j < 3; k++) {
            if (Neighbor(shield_mesh[i], shield_mesh[k]) && i != k) {
                nbs[j] = k;
                j++;
            }
        }
        // add
        poffile.SHLD_Add_Face(pof::bsp::POFTranslate(shield_mesh[i].face_normal), fcs, nbs);
    }

    // add points
    // Update Progress
    progress->incrementWithMessage("Writing Shield Points");
    for (i = 0; i < points.size(); i++)
        poffile.SHLD_Add_Vertex(points[i]);

    progress->incrementWithMessage("Writing Shield Collision Tree");
    // --------------- generate shield collision tree ----------------
    if (poffile.SHLD_Count_Faces() > 0) {
        std::vector< polygon_t > shldmesh(poffile.SHLD_Count_Faces());

        // make a polygon_t mesh from the shields
        for (i = 0; i < shldmesh.size(); i++) {
            shldmesh[i].verts.resize(3);

            poffile.SHLD_Get_Face(i, shldmesh[i].norm, fcs, nbs);

            for (j = 0; j < 3; j++) {
                poffile.SHLD_Get_Vertex(fcs[j], shldmesh[i].verts[j].point);
                shldmesh[i].verts[j].norm = shldmesh[i].norm;
            }

            shldmesh[i].centeroid = pof::bsp::PolygonCenter(shldmesh[i]);
        }

        // make the tree
        geom::vec3_t< float > smin{}, smax{};
        std::unique_ptr< pof::bsp::tree_node_t > shld_root = pof::bsp::MakeTree(shldmesh, smax,
                                                              smin);

        // pack the tree
        int sldc_size = pof::bsp::CalcSLDCTreeSize(shld_root.get());
        std::vector< char > sldc;
        sldc.resize(sldc_size);

        pof::bsp::PackTreeInSLDC(shld_root.get(), 0, &sldc.front(), sldc_size);

        poffile.SLDC_SetTree(
            std::move(sldc)); // POFHandler will steal our copy of the buffer
    }

    // --------- insignia ---------

    geom::vec3_t< float > uv{}, vv{};
    float *u = (float *)&uv, *v = (float *)&vv;
    for (i = 0; i < insignia.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Insignia %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.INSG_Add_insignia(insignia[i].lod,
                                  pof::bsp::POFTranslate(insignia[i].offset));

        for (j = 0; j < insignia[i].faces.size(); j++) {
            for (k = 0; k < 3; k++) {
                while ((l = poffile.INST_Find_Vert(
                            i, pof::bsp::POFTranslate(insignia[i].faces[j].verts[k]))) ==
                       (unsigned)-1) {
                    poffile.INSG_Add_Insig_Vertex(
                        i, pof::bsp::POFTranslate(insignia[i].faces[j].verts[k]));
                }
                fcs[k] = l;
                u[k] = insignia[i].faces[j].u[k];
                v[k] = insignia[i].faces[j].v[k];
            }
            poffile.INSG_Add_Insig_Face(i, fcs, uv, vv);
        }
    }

    // --------- ai_paths ---------
    for (i = 0; i < ai_paths.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Path %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.PATH_Add_Path(ai_paths[i].name, ai_paths[i].parent);

        for (j = 0; j < ai_paths[i].verts.size(); j++) {
            poffile.PATH_Add_Vert(i, pof::bsp::POFTranslate(ai_paths[i].verts[j].pos),
                                  ai_paths[i].verts[j].radius);
        }
    }

    // --------- light arrays ---------
    glow_array_t *gla;
    for (i = 0; i < light_arrays.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Writing Glow %d", i);
        progress->incrementWithMessage(cstringtemp);
        gla = &light_arrays[i];
        poffile.GLOW_Add_LightGroup(gla->disp_time, gla->on_time, gla->off_time,
                                    gla->obj_parent, gla->LOD, gla->type,
                                    gla->properties);
        for (j = 0; j < gla->lights.size(); j++) {
            poffile.GLOW_Add_GlowPoint(i, gla->lights[j].radius,
                                       pof::bsp::POFTranslate(gla->lights[j].pos),
                                       pof::bsp::POFTranslate(gla->lights[j].norm));
        }
    }

    // --------- HDR2 ---------

    // let's make new BBoxes based on the subobjects
    geom::vec3_t< float > minbox{}, maxbox{}, tmpmin{}, tmpmax{};
    poffile.OBJ2_Get_BoundingMax(0, maxbox);
    poffile.OBJ2_Get_BoundingMin(0, minbox);

    for (i = 1; i < poffile.OBJ2_Count(); i++) {
        geom::vec3_t< float > sobj_offset(pof::bsp::POFTranslate(OffsetFromParent(i)));
        poffile.OBJ2_Get_BoundingMax(i, tmpmax);
        poffile.OBJ2_Get_BoundingMin(i, tmpmin);
        geom::expand_bounds(minbox, maxbox, tmpmax + sobj_offset);
        geom::expand_bounds(minbox, maxbox, tmpmin + sobj_offset);
    }

    for (i = 0; i < poffile.SHLD_Count_Vertices(); i++) {
        poffile.SHLD_Get_Vertex(i, tmpmax);
        geom::expand_bounds(minbox, maxbox, tmpmax);
    }

    // update our bounding boxes
    //axis doesn't matter on the bounding boxes - it's all negative/positive values! i'm a faqing moron
    poffile.HDR2_Set_MinBound(
        header.min_bounding_overridden ? header.min_bounding_override : minbox);
    poffile.HDR2_Set_MaxBound(
        header.max_bounding_overridden ? header.max_bounding_override : maxbox);
    this->header.max_bounding = minbox;
    this->header.min_bounding = maxbox;

    poffile.HDR2_Set_MaxRadius(header.max_radius_overridden
                                   ? header.max_radius_override
                                   : header.max_radius);
    poffile.HDR2_Set_Details(header.detail_levels.size(), header.detail_levels);
    poffile.HDR2_Set_Debris(header.debris_pieces.size(), header.debris_pieces);
    poffile.HDR2_Set_Mass(header.mass);
    poffile.HDR2_Set_MassCenter(pof::bsp::POFTranslate(header.mass_center));
    poffile.HDR2_Set_MomentInertia(header.MOI);
    poffile.HDR2_Set_SOBJCount(GetSOBJCount());

    std::ofstream out(filename.c_str(), std::ios::out | std::ios::binary);

    if (!poffile.SavePOF(out))
        return 1;

    return 0;
}

// Parallax Object File (POF) Loader

int
model_t::LoadFromPOF(std::string filename, AsyncProgress *progress)
{
    this->Reset();
    char cstringtemp[256];
    progress->setMessage("Opening and Reading POF");
    progress->Notify();

    std::ifstream infile(filename.c_str(), std::ios::in | std::ios::binary);
    if (!infile)
        return 1;

    pof::handler_t poffile(infile);
    progress->setTarget(4 + poffile.SPCL_Count() + poffile.GPNT_SlotCount() +
                        poffile.MPNT_SlotCount() + poffile.TGUN_Count_Banks() +
                        poffile.TMIS_Count_Banks() + poffile.DOCK_Count_Docks() +
                        poffile.FUEL_Count_Thrusters() +
                        poffile.INSG_Count_Insignia() +
                        poffile.PATH_Count_Paths() +
                        poffile.GLOW_Count_LightGroups() + poffile.OBJ2_Count());

    // Update Progress
    progress->incrementWithMessage("Getting Header");

    header.max_radius = poffile.HDR2_Get_MaxRadius();
    header.max_radius_override = header.max_radius;
    header.min_bounding = poffile.HDR2_Get_MinBound();
    header.max_bounding = poffile.HDR2_Get_MaxBound();
    POFTranslateBoundingBoxes(header.min_bounding, header.max_bounding);
    header.min_bounding_override = header.min_bounding;
    header.max_bounding_override = header.max_bounding;

    unsigned int i, j, k;
    int scratch; // useless variable - for legacy remnant argument
    poffile.HDR2_Get_Details(scratch, header.detail_levels);
    poffile.HDR2_Get_Debris(scratch, header.debris_pieces);

    header.mass = poffile.HDR2_Get_Mass();
    header.mass_center = pof::bsp::POFTranslate(poffile.HDR2_Get_MassCenter());
    poffile.HDR2_Get_MomentInertia(header.MOI);

    // --------- convert cross sections ---------
    std::vector< pof::cross_section_t > sections;
    poffile.HDR2_Get_CrossSections(scratch, sections);

    if (scratch != -1) {
        header.cross_sections.resize(scratch);

        for (i = 0; i < header.cross_sections.size(); i++) {
            header.cross_sections[i].depth = sections[i].depth;
            header.cross_sections[i].radius = sections[i].radius;
        }
    }
    // --------- ACEN ---------
    // Update Progress
    progress->incrementWithMessage("Getting ACEN, TXTR, PINF, EYE");
    autocentering = pof::bsp::POFTranslate(poffile.ACEN_Get_acen());

    // --------- TXTR ---------
    textures.resize(poffile.TXTR_Count_Textures());
    std::string tmp_test;
    for (i = 0; i < textures.size(); i++) {
        tmp_test = poffile.TXTR_GetTextures(i);
        textures[i] = tmp_test;
    }

    // --------- ---------------------- ---------

    model_info = poffile.PINF_Get();

    can_bsp_cache = false;
    for (i = 0; i < model_info.size(); i++) {
        if (strstr(model_info[i].c_str(), PCS2_COMP_VERSION.mb_str())) {
            can_bsp_cache = true;
            break;
        }
    }

    // ---------  EYE ---------
    eyes.resize(poffile.EYE_Count_Eyes());

    for (i = 0; i < eyes.size(); i++) {
        poffile.EYE_Get_Eye(i, eyes[i].sobj_number, eyes[i].sobj_offset,
                            eyes[i].normal);
        eyes[i].sobj_offset = pof::bsp::POFTranslate(eyes[i].sobj_offset);
        eyes[i].normal = pof::bsp::POFTranslate(eyes[i].normal);
    }

    // --------- SPCL ---------
    special.resize(poffile.SPCL_Count());

    for (i = 0; i < special.size(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Special %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.SPCL_Get_Special(i, special[i].name, special[i].properties,
                                 special[i].point, special[i].radius);
        special[i].point = pof::bsp::POFTranslate(special[i].point);
    }

    // --------- weapons (GPNT/MPNT) ---------
    weapons.resize(poffile.GPNT_SlotCount() + poffile.MPNT_SlotCount());

    for (i = 0; i < poffile.GPNT_SlotCount(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Gun Point %d", i);
        progress->incrementWithMessage(cstringtemp);
        weapons[i].type = GUN;
        weapons[i].muzzles.resize(poffile.GPNT_PointCount(i));

        for (j = 0; j < poffile.GPNT_PointCount(i); j++) {
            poffile.GPNT_GetPoint(i, j, weapons[i].muzzles[j].point,
                                  weapons[i].muzzles[j].norm);
            weapons[i].muzzles[j].point = pof::bsp::POFTranslate(
                weapons[i].muzzles[j].point);
            weapons[i].muzzles[j].norm = pof::bsp::POFTranslate(weapons[i].muzzles[j].norm);
        }
    }

    k = poffile.GPNT_SlotCount();
    for (i = 0; i < poffile.MPNT_SlotCount(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Missile Point %d", i);
        progress->incrementWithMessage(cstringtemp);
        weapons[i + k].type = MISSILE;
        weapons[i + k].muzzles.resize(poffile.MPNT_PointCount(i));

        for (j = 0; j < poffile.MPNT_PointCount(i); j++) {
            poffile.MPNT_GetPoint(i, j, weapons[i + k].muzzles[j].point,
                                  weapons[i + k].muzzles[j].norm);
            weapons[i + k].muzzles[j].point = pof::bsp::POFTranslate(
                weapons[i + k].muzzles[j].point);
            weapons[i + k].muzzles[j].norm = pof::bsp::POFTranslate(
                weapons[i + k].muzzles[j].norm);
        }
    }

    // --------- turrets TGUN/TMIS ---------
    turrets.resize(poffile.TGUN_Count_Banks() + poffile.TMIS_Count_Banks());

    for (i = 0; i < poffile.TGUN_Count_Banks(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Gun Turret %d", i);
        progress->incrementWithMessage(cstringtemp);
        turrets[i].type = GUN;
        poffile.TGUN_Get_Bank(i, turrets[i].sobj_parent, turrets[i].sobj_par_phys,
                              turrets[i].turret_normal);

        turrets[i].turret_normal = pof::bsp::POFTranslate(turrets[i].turret_normal);

        turrets[i].fire_points.resize(poffile.TGUN_Count_Points(i));

        for (j = 0; j < poffile.TGUN_Count_Points(i); j++) {
            poffile.TGUN_Get_FirePoint(i, j, turrets[i].fire_points[j]);
            turrets[i].fire_points[j] = pof::bsp::POFTranslate(turrets[i].fire_points[j]);
        }
    }

    k = poffile.TGUN_Count_Banks();
    for (i = 0; i < poffile.TMIS_Count_Banks(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Missile Turret %d", i);
        progress->incrementWithMessage(cstringtemp);
        turrets[i + k].type = GUN;
        poffile.TMIS_Get_Bank(i, turrets[i + k].sobj_parent,
                              turrets[i + k].sobj_par_phys,
                              turrets[i + k].turret_normal);

        turrets[i + k].turret_normal = pof::bsp::POFTranslate(turrets[i + k].turret_normal);

        turrets[i + k].fire_points.resize(poffile.TMIS_Count_Points(i));

        for (j = 0; j < poffile.TMIS_Count_Points(i); j++) {
            poffile.TMIS_Get_FirePoint(i, j, turrets[i + k].fire_points[j]);
            turrets[i + k].fire_points[j] = pof::bsp::POFTranslate(
                turrets[i + k].fire_points[j]);
        }
    }

    // --------- docking ---------
    docking.resize(poffile.DOCK_Count_Docks());

    for (i = 0; i < poffile.DOCK_Count_Docks(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Docking Point %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.DOCK_Get_DockProps(i, docking[i].properties);

        docking[i].dockpoints.resize(poffile.DOCK_Count_Points(i));

        for (j = 0; j < poffile.DOCK_Count_Points(i); j++) {
            poffile.DOCK_Get_Point(i, j, docking[i].dockpoints[j].point,
                                   docking[i].dockpoints[j].norm);
            docking[i].dockpoints[j].point = pof::bsp::POFTranslate(
                docking[i].dockpoints[j].point);
            docking[i].dockpoints[j].norm = pof::bsp::POFTranslate(
                docking[i].dockpoints[j].norm);
        }

        docking[i].paths.resize(poffile.DOCK_Count_SplinePaths(i));

        for (j = 0; j < poffile.DOCK_Count_SplinePaths(i); j++) {
            poffile.DOCK_Get_SplinePath(i, j, docking[i].paths[j]);
        }
    }

    // --------- thrusters ---------
    thrusters.resize(poffile.FUEL_Count_Thrusters());

    for (i = 0; i < poffile.FUEL_Count_Thrusters(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Thruster %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.FUEL_Get_ThrusterProps(i, thrusters[i].properties);

        thrusters[i].points.resize(poffile.FUEL_Count_Glows(i));
        for (j = 0; j < poffile.FUEL_Count_Glows(i); j++) {
            poffile.FUEL_Get_GlowPoint(i, j, thrusters[i].points[j].radius,
                                       thrusters[i].points[j].pos,
                                       thrusters[i].points[j].norm);
            thrusters[i].points[j].pos = pof::bsp::POFTranslate(thrusters[i].points[j].pos);
            thrusters[i].points[j].norm = pof::bsp::POFTranslate(
                thrusters[i].points[j].norm);
        }
    }

    // --------- shield_mesh ---------
    // Update Progress
    progress->incrementWithMessage("Getting Shields");
    shield_mesh.resize(poffile.SHLD_Count_Faces());
    int fcs[3], nbs[3];
    for (i = 0; i < shield_mesh.size(); i++) {
        poffile.SHLD_Get_Face(i, shield_mesh[i].face_normal, fcs, nbs);

        shield_mesh[i].face_normal = pof::bsp::POFTranslate(shield_mesh[i].face_normal);

        for (j = 0; j < 3; j++) {
            poffile.SHLD_Get_Vertex(fcs[j], shield_mesh[i].corners[j]);
            shield_mesh[i].corners[j] = pof::bsp::POFTranslate(shield_mesh[i].corners[j]);
        }
    }

    // --------- insignia ---------
    insignia.resize(poffile.INSG_Count_Insignia());

    geom::vec3_t< float > uv{}, vv{};
    float *u = (float *)&uv, *v = (float *)&vv;

    for (i = 0; i < poffile.INSG_Count_Insignia(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Insignia %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.INSG_Get_Insignia(i, insignia[i].lod, insignia[i].offset);

        insignia[i].offset = pof::bsp::POFTranslate(insignia[i].offset);

        insignia[i].faces.resize(poffile.INSG_Count_Faces(i));

        for (j = 0; j < poffile.INSG_Count_Faces(i); j++) {
            poffile.INSG_Get_Insig_Face(i, j, fcs, uv, vv);

            for (k = 0; k < 3; k++) {
                poffile.INSG_Get_Insig_Vertex(i, fcs[k],
                                              insignia[i].faces[j].verts[k]);
                insignia[i].faces[j].verts[k] = pof::bsp::POFTranslate(
                    insignia[i].faces[j].verts[k]);

                insignia[i].faces[j].u[k] = u[k];
                insignia[i].faces[j].v[k] = v[k];
            }
        }
    }

    // --------- ai_paths ---------
    ai_paths.resize(poffile.PATH_Count_Paths());
    for (i = 0; i < poffile.PATH_Count_Paths(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Path %d", i);
        progress->incrementWithMessage(cstringtemp);
        poffile.PATH_Get_Path(i, ai_paths[i].name, ai_paths[i].parent);

        ai_paths[i].verts.resize(poffile.PATH_Count_Verts(i));

        for (j = 0; j < poffile.PATH_Count_Verts(i); j++) {
            poffile.PATH_Get_Vert(i, j, ai_paths[i].verts[j].pos,
                                  ai_paths[i].verts[j].radius);
            ai_paths[i].verts[j].pos = pof::bsp::POFTranslate(ai_paths[i].verts[j].pos);
        }
    }

    // --------- light arrays ---------
    light_arrays.resize(poffile.GLOW_Count_LightGroups());
    glow_array_t *gla;

    for (i = 0; i < poffile.GLOW_Count_LightGroups(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Glow Array %d", i);
        progress->incrementWithMessage(cstringtemp);
        gla = &light_arrays[i];
        poffile.GLOW_Get_Group(i, gla->disp_time, gla->on_time, gla->off_time,
                               gla->obj_parent, gla->LOD, gla->type,
                               gla->properties);
        gla->lights.resize(poffile.GLOW_Count_Glows(i));

        for (j = 0; j < poffile.GLOW_Count_Glows(i); j++) {
            poffile.GLOW_Get_GlowPoint(i, j, gla->lights[j].radius,
                                       gla->lights[j].pos, gla->lights[j].norm);
            gla->lights[j].pos = pof::bsp::POFTranslate(gla->lights[j].pos);
            gla->lights[j].norm = pof::bsp::POFTranslate(gla->lights[j].norm);
        }
    }

    // --------- Sub object Consversion ---------
    subobjects.resize(poffile.OBJ2_Count());

    if (can_bsp_cache)
        bsp_cache.resize(poffile.OBJ2_Count());
    for (i = 0; i < poffile.OBJ2_Count(); i++) {
        // Update Progress
        sprintf(cstringtemp, "Getting Object %d", i);
        progress->incrementWithMessage(cstringtemp);

        sobj_t *obj = &subobjects[i];
        poffile.OBJ2_Get_Parent(i, obj->parent_sobj);
        poffile.OBJ2_Get_Radius(i, obj->radius);
        obj->radius_override = obj->radius;

        poffile.OBJ2_Get_Offset(i, obj->offset);
        obj->offset = pof::bsp::POFTranslate(obj->offset);

        poffile.OBJ2_Get_GeoCenter(i, obj->geometric_center);
        obj->geometric_center = pof::bsp::POFTranslate(obj->geometric_center);

        poffile.OBJ2_Get_BoundingMin(i, obj->bounding_box_min_point);

        poffile.OBJ2_Get_BoundingMax(i, obj->bounding_box_max_point);

        POFTranslateBoundingBoxes(obj->bounding_box_min_point,
                                  obj->bounding_box_max_point);
        obj->bounding_box_min_point_override = obj->bounding_box_min_point;
        obj->bounding_box_max_point_override = obj->bounding_box_max_point;

        poffile.OBJ2_Get_Name(i, obj->name);
        poffile.OBJ2_Get_Props(i, obj->properties);
        int type;
        poffile.OBJ2_Get_MoveType(i, type); // -1 = none, 1 = rotate
        switch (type) {
        case 1:
            obj->movement_type = ROTATE;
            break;
        default:
            obj->movement_type = MNONE;
        }
        poffile.OBJ2_Get_MoveAxis(i, type); // -1 = none, 1 = X, 2 = Z, 3 = Y
        switch (type) {
        case 0:
            obj->movement_axis = MV_X;
            break;
        case 1:
            obj->movement_axis = MV_Z;
            break;
        case 2:
            obj->movement_axis = MV_Y;
            break;
        default:
            obj->movement_axis = ANONE;
        }

        // fast method
        int bspsz;
        char *bspdata = NULL;
        poffile.OBJ2_Get_BSPDataPtr(i, bspsz, bspdata);

        //OBJ2_Get_BSPData

        obj->polygons.resize(100); // good starting size;

        unsigned int used_polygons = 0;
        pof::bsp::defpoints_t points;
        pof::bsp::BSPTransPMF(0, (unsigned char *)bspdata, points, obj->polygons,
                    used_polygons);
        obj->polygons.resize(used_polygons); // resize to exact size

        if (can_bsp_cache)
            poffile.OBJ2_Get_BSPData(i, bsp_cache[i].bsp_data);

        //if (bspdata)
        //	delete[] bspdata;
        //bspdata = NULL;
    }
    Transform(geom::identity_mat3< float >(), geom::vec3_t< float >{});
    header.max_radius_overridden = std::fabs(header.max_radius -
                                             header.max_radius_override) >
                                   0.0001f;
    header.max_bounding_overridden = header.max_bounding !=
                                     header.max_bounding_override;
    header.min_bounding_overridden = header.min_bounding !=
                                     header.min_bounding_override;
    for (auto &sobj : subobjects) {
        sobj.radius_overridden = std::fabs(sobj.radius - sobj.radius_override) >
                                 0.0001f;
        sobj.bounding_box_min_point_overridden =
            sobj.bounding_box_min_point != sobj.bounding_box_min_point_override;
        sobj.bounding_box_max_point_overridden =
            sobj.bounding_box_max_point != sobj.bounding_box_max_point_override;
    }
    return 0;
}

// Parallax Object File (POF) Conversion Auxiliery Functions

bool
Neighbor(shield_triangle_t &face1, shield_triangle_t &face2)
{
    int CommonVerts = 0;

    if (face1.corners[0] == face2.corners[0] ||
        face1.corners[0] == face2.corners[1] ||
        face1.corners[0] == face2.corners[2])
        CommonVerts++;

    if (face1.corners[1] == face2.corners[0] ||
        face1.corners[1] == face2.corners[1] ||
        face1.corners[1] == face2.corners[2])
        CommonVerts++;

    if (face1.corners[2] == face2.corners[0] ||
        face1.corners[2] == face2.corners[1] ||
        face1.corners[2] == face2.corners[2])
        CommonVerts++;

    return (CommonVerts > 1 &&
            CommonVerts < 3); // if CV=3 we're looking at ourself :D
}


bool
model_t::PMFObj_to_POFObj2(int src_num, pof::object_chunk_t &dst, bool &bsp_compiled,
                             float &model_radius)
{
    sobj_t &src = subobjects[src_num];

    dst.submodel_parent = src.parent_sobj;
    dst.offset = pof::bsp::POFTranslate(src.offset);
    dst.geometric_center = pof::bsp::POFTranslate(src.geometric_center);
    dst.submodel_name = src.name;
    dst.properties = src.properties;

    switch (src.movement_type) {
    case ROTATE:
        dst.movement_type = 1;
        break;
    default:
        dst.movement_type = -1;
    }
    switch (src.movement_axis) {
    case MV_X:
        dst.movement_axis = 0;
        break;
    case MV_Z:
        dst.movement_axis = 1;
        break;
    case MV_Y:
        dst.movement_axis = 2;
        break;
    default:
        dst.movement_axis = -1;
    }

    dst.reserved = 0;

    if (!can_bsp_cache || bsp_cache[src_num].changed) {
        // convert them to POF axis
        std::vector< polygon_t > clean_list = src.polygons;
        for (size_t i = 0; i < clean_list.size(); i++) {
            clean_list[i].norm = pof::bsp::POFTranslate(clean_list[i].norm);
            for (size_t j = 0; j < clean_list[i].verts.size(); j++) {
                clean_list[i].verts[j].point = pof::bsp::POFTranslate(
                    clean_list[i].verts[j].point);
                clean_list[i].verts[j].norm = pof::bsp::POFTranslate(
                    clean_list[i].verts[j].norm);
            }
            clean_list[i].centeroid = pof::bsp::PolygonCenter(clean_list[i]);
        }

        // BSP Compilation!
        // assemble points list
        std::vector< pof::bsp::vertex_t > points_list;
        std::vector< geom::vec3_t< float > > pnts;
        std::unordered_map< geom::vec3_t< float >, int,
                            decltype(&geom::hash_of< float >) >
            point_to_index(0, geom::hash_of< float >);
        std::unordered_map< geom::vec3_t< float >, int,
                            decltype(&geom::hash_of< float >) >
            normal_to_index(0, geom::hash_of< float >);
        for (size_t i = 0; i < pnts.size(); i++) {
            point_to_index.insert(std::make_pair(pnts[i], i));
        }
        pof::bsp::vertex_t temp;
        points_list.reserve(clean_list.size());
        for (size_t i = 0; i < clean_list.size(); i++) {
            for (size_t j = 0; j < clean_list[i].verts.size(); j++) {
                auto point = point_to_index.find(clean_list[i].verts[j].point);
                if (point == point_to_index.end()) {
                    point_to_index.insert(std::make_pair(
                        clean_list[i].verts[j].point, points_list.size()));
                    points_list.emplace_back();
                    points_list.back().point = clean_list[i].verts[j].point;
                    pnts.push_back(points_list.back().point);
                }
                auto normal = normal_to_index.find(clean_list[i].verts[j].norm);
                if (normal == normal_to_index.end()) {
                    points_list[normal_to_index.size() / 128].norms.push_back(
                        clean_list[i].verts[j].norm);
                    normal_to_index.insert(std::make_pair(
                        clean_list[i].verts[j].norm, normal_to_index.size()));
                }
            }
        }

        // create our defpoints
        pof::bsp::defpoints_t points;
        pof::bsp::MakeDefPoints(points, points_list);
        geom::vec3_t< float > AvgNormal{};

        // create tree
        std::unique_ptr< pof::bsp::tree_node_t > root = pof::bsp::MakeTree(
            clean_list, dst.bounding_box_max_point, dst.bounding_box_min_point);

        // allocate buffer and write the defpoints
        dst.bsp_data.resize(points.head.size +
                            pof::bsp::CalculateTreeSize(root.get(), clean_list));

        if (points.Write(&dst.bsp_data.front()) != points.head.size)
            return false; // calculation error

        // pack the tree
        int error_flags = 0;
        pof::bsp::PackTreeInBSP(root.get(), points.head.size, &dst.bsp_data.front(),
                      clean_list, normal_to_index, point_to_index, points,
                      dst.geometric_center, dst.bsp_data.size(), error_flags);

        // we got errors!
        if (error_flags != BSP_NOERRORS)
            return false;

        // update the bsp_compiled to be true
        bsp_compiled = true;

        // update the BSP cache with the new result
        if (can_bsp_cache) {
            // clear the saved - stale cache
            bsp_cache[src_num].decache();
            bsp_cache[src_num].bsp_data = dst.bsp_data;
            bsp_cache[src_num].changed = false;
        }
    }
    else // Used cached copy!
    {
        dst.bsp_data = bsp_cache[src_num].bsp_data;
    }
    dst.radius = 0.0f;
    dst.bounding_box_max_point = geom::vec3_t< float >{ -FLT_MAX, -FLT_MAX,
                                                        -FLT_MAX };
    dst.bounding_box_min_point = geom::vec3_t< float >{ FLT_MAX, FLT_MAX,
                                                        FLT_MAX };

    geom::vec3_t< float > global_offset(OffsetFromParent(src_num));
    for (unsigned int i = 0; i < src.polygons.size(); i++) {
        for (unsigned int j = 0; j < src.polygons[i].verts.size(); j++) {
            geom::expand_bounds(dst.bounding_box_min_point,
                                dst.bounding_box_max_point,
                                src.polygons[i].verts[j].point);
            float norm = geom::mag(src.polygons[i].verts[j].point);
            if (norm > dst.radius) {
                dst.radius = norm;
            }
            float global_norm = geom::mag(src.polygons[i].verts[j].point +
                                          global_offset);
            if (global_norm > model_radius) {
                model_radius = global_norm;
            }
        }
    }
    if (dst.radius == 0.0f) {
        dst.bounding_box_max_point = geom::vec3_t< float >{};
        dst.bounding_box_min_point = geom::vec3_t< float >{};
    }
    if (src.radius_overridden) {
        dst.radius = src.radius_override;
    }
    if (src.bounding_box_min_point_overridden) {
        dst.bounding_box_min_point = src.bounding_box_min_point_override;
    }
    if (src.bounding_box_max_point_overridden) {
        dst.bounding_box_max_point = src.bounding_box_max_point_override;
    }
    POFTranslateBoundingBoxes(dst.bounding_box_min_point,
                              dst.bounding_box_max_point);
    return true;
}

} // namespace pof::model
