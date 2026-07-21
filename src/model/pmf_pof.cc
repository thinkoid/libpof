// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format: Load/Save function to POF

#include <model/file.hh>
#include <model/versions.hh>
#include <pof/handler.hh>
#include <bsp/funcs.hh>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <span>

namespace pof::model {

// Parallax Object File (POF) Loader

int
model_t::LoadFromPOF(std::string filename)
{
    this->Reset();

    std::ifstream infile(filename.c_str(), std::ios::in | std::ios::binary);
    if (!infile)
        return 1;

    pof::handler_t poffile(infile);

    pof_version = poffile.version;


    header.max_radius = poffile.HDR2_Get_MaxRadius();
    header.min_bounding = poffile.HDR2_Get_MinBound();
    header.max_bounding = poffile.HDR2_Get_MaxBound();
    POFTranslateBoundingBoxes(header.min_bounding, header.max_bounding);

    unsigned int i, j, k;
    int scratch; // useless variable - for legacy remnant argument
    poffile.HDR2_Get_Details(scratch, header.detail_levels);
    poffile.HDR2_Get_Debris(scratch, header.debris_pieces);

    header.obj_flags = poffile.HDR2_Get_ObjFlags();
    header.mass = poffile.HDR2_Get_Mass();
    header.mass_center = pof::bsp::POFTranslate(poffile.HDR2_Get_MassCenter());
    poffile.HDR2_Get_MomentInertia(header.MOI);

    header.lights.resize(poffile.HDR2_Count_Lights());
    for (i = 0; i < header.lights.size(); i++) {
        poffile.HDR2_Get_Light(i, header.lights[i].point,
                               header.lights[i].type);
        header.lights[i].point = pof::bsp::POFTranslate(header.lights[i].point);
    }

    // convert cross sections
    std::vector< pof::cross_section_t > sections;
    poffile.HDR2_Get_CrossSections(scratch, sections);

    if (scratch != -1) {
        header.cross_sections.resize(scratch);

        for (i = 0; i < header.cross_sections.size(); i++) {
            header.cross_sections[i].depth = sections[i].depth;
            header.cross_sections[i].radius = sections[i].radius;
        }
    }
    // ACEN
    autocentering = pof::bsp::POFTranslate(poffile.ACEN_Get_acen());
    has_autocenter = poffile.ACEN_Present();

    // TXTR
    textures.resize(poffile.TXTR_Count_Textures());
    std::string tmp_test;
    for (i = 0; i < textures.size(); i++) {
        tmp_test = poffile.TXTR_GetTextures(i);
        textures[i] = tmp_test;
    }


    model_info = poffile.PINF_Get();

    can_bsp_cache = false;
    for (i = 0; i < model_info.size(); i++) {
        if (strstr(model_info[i].c_str(), PCS2_COMP_VERSION.c_str())) {
            can_bsp_cache = true;
            break;
        }
    }

    // EYE
    eyes.resize(poffile.EYE_Count_Eyes());

    for (i = 0; i < eyes.size(); i++) {
        poffile.EYE_Get_Eye(i, eyes[i].sobj_number, eyes[i].sobj_offset,
                            eyes[i].norm);
        eyes[i].sobj_offset = pof::bsp::POFTranslate(eyes[i].sobj_offset);
        eyes[i].norm = pof::bsp::POFTranslate(eyes[i].norm);
    }

    // SPCL
    special.resize(poffile.SPCL_Count());

    for (i = 0; i < special.size(); i++) {
        poffile.SPCL_Get_Special(i, special[i].name, special[i].properties,
                                 special[i].point, special[i].radius);
        special[i].point = pof::bsp::POFTranslate(special[i].point);
    }

    // weapons (GPNT/MPNT)
    weapons.resize(poffile.GPNT_SlotCount() + poffile.MPNT_SlotCount());

    for (i = 0; i < poffile.GPNT_SlotCount(); i++) {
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

    // turrets TGUN/TMIS
    turrets.resize(poffile.TGUN_Count_Banks() + poffile.TMIS_Count_Banks());

    for (i = 0; i < poffile.TGUN_Count_Banks(); i++) {
        turrets[i].type = GUN;
        poffile.TGUN_Get_Bank(i, turrets[i].parent, turrets[i].physical_parent,
                              turrets[i].norm);

        turrets[i].norm = pof::bsp::POFTranslate(turrets[i].norm);

        turrets[i].fire_points.resize(poffile.TGUN_Count_Points(i));

        for (j = 0; j < poffile.TGUN_Count_Points(i); j++) {
            poffile.TGUN_Get_FirePoint(i, j, turrets[i].fire_points[j]);
            turrets[i].fire_points[j] = pof::bsp::POFTranslate(turrets[i].fire_points[j]);
        }
    }

    k = poffile.TGUN_Count_Banks();
    for (i = 0; i < poffile.TMIS_Count_Banks(); i++) {
        turrets[i + k].type = GUN;
        poffile.TMIS_Get_Bank(i, turrets[i + k].parent,
                              turrets[i + k].physical_parent,
                              turrets[i + k].norm);

        turrets[i + k].norm = pof::bsp::POFTranslate(turrets[i + k].norm);

        turrets[i + k].fire_points.resize(poffile.TMIS_Count_Points(i));

        for (j = 0; j < poffile.TMIS_Count_Points(i); j++) {
            poffile.TMIS_Get_FirePoint(i, j, turrets[i + k].fire_points[j]);
            turrets[i + k].fire_points[j] = pof::bsp::POFTranslate(
                turrets[i + k].fire_points[j]);
        }
    }

    // docking
    docking.resize(poffile.DOCK_Count_Docks());

    for (i = 0; i < poffile.DOCK_Count_Docks(); i++) {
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

    // thrusters
    thrusters.resize(poffile.FUEL_Count_Thrusters());

    for (i = 0; i < poffile.FUEL_Count_Thrusters(); i++) {
        poffile.FUEL_Get_ThrusterProps(i, thrusters[i].properties);

        thrusters[i].glow_points.resize(poffile.FUEL_Count_Glows(i));
        for (j = 0; j < poffile.FUEL_Count_Glows(i); j++) {
            poffile.FUEL_Get_GlowPoint(i, j, thrusters[i].glow_points[j].radius,
                                       thrusters[i].glow_points[j].pos,
                                       thrusters[i].glow_points[j].norm);
            thrusters[i].glow_points[j].pos = pof::bsp::POFTranslate(thrusters[i].glow_points[j].pos);
            thrusters[i].glow_points[j].norm = pof::bsp::POFTranslate(
                thrusters[i].glow_points[j].norm);
        }
    }

    // shield_mesh: the vertex table and the triangles' indices are both file
    // data (SHLD is a flat array, no BSP walk), so they are kept as stored
    // rather than resolved.
    shield_mesh.verts.resize(poffile.SHLD_Count_Vertices());
    for (i = 0; i < shield_mesh.verts.size(); i++) {
        poffile.SHLD_Get_Vertex(i, shield_mesh.verts[i]);
        shield_mesh.verts[i] = pof::bsp::POFTranslate(shield_mesh.verts[i]);
    }

    shield_mesh.tris.resize(poffile.SHLD_Count_Faces());
    int fcs[3];
    for (i = 0; i < shield_mesh.tris.size(); i++) {
        auto &tri = shield_mesh.tris[i];
        poffile.SHLD_Get_Face(i, tri.norm, fcs, tri.neighbors);
        tri.norm = pof::bsp::POFTranslate(tri.norm);
        for (j = 0; j < 3; j++)
            tri.verts[j] = fcs[j];
    }

    // insignia
    insignia.resize(poffile.INSG_Count_Insignia());

    geom::vec_t uv{}, vv{};
    float *u = (float *)&uv, *v = (float *)&vv;

    for (i = 0; i < poffile.INSG_Count_Insignia(); i++) {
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

    // ai_paths
    ai_paths.resize(poffile.PATH_Count_Paths());
    for (i = 0; i < poffile.PATH_Count_Paths(); i++) {
        poffile.PATH_Get_Path(i, ai_paths[i].name, ai_paths[i].parent);

        ai_paths[i].verts.resize(poffile.PATH_Count_Verts(i));

        for (j = 0; j < poffile.PATH_Count_Verts(i); j++) {
            poffile.PATH_Get_Vert(i, j, ai_paths[i].verts[j].pos,
                                  ai_paths[i].verts[j].radius);
            ai_paths[i].verts[j].pos = pof::bsp::POFTranslate(ai_paths[i].verts[j].pos);
            poffile.PATH_Get_Turrets(i, j, ai_paths[i].verts[j].turrets);
        }
    }

    // light arrays
    light_arrays.resize(poffile.GLOW_Count_LightGroups());
    glow_bank_t *gla;

    for (i = 0; i < poffile.GLOW_Count_LightGroups(); i++) {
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

    // Sub object Consversion
    subobjects.resize(poffile.OBJ2_Count());

    if (can_bsp_cache)
        bsp_cache.resize(poffile.OBJ2_Count());
    for (i = 0; i < poffile.OBJ2_Count(); i++) {

        sobj_t *obj = &subobjects[i];
        poffile.OBJ2_Get_Parent(i, obj->parent_sobj);
        poffile.OBJ2_Get_Radius(i, obj->radius);

        poffile.OBJ2_Get_Offset(i, obj->offset);
        obj->offset = pof::bsp::POFTranslate(obj->offset);

        poffile.OBJ2_Get_GeoCenter(i, obj->geometric_center);
        obj->geometric_center = pof::bsp::POFTranslate(obj->geometric_center);

        poffile.OBJ2_Get_BoundingMin(i, obj->bounding_box_min_point);

        poffile.OBJ2_Get_BoundingMax(i, obj->bounding_box_max_point);

        POFTranslateBoundingBoxes(obj->bounding_box_min_point,
                                  obj->bounding_box_max_point);

        poffile.OBJ2_Get_Name(i, obj->name);
        poffile.OBJ2_Get_Props(i, obj->properties);

        // The file's own encodings, kept as stored. The old mapping to local
        // enums folded the distinct file values -1 and 0 into one, and 39
        // retail submodels carry a 0.
        poffile.OBJ2_Get_MoveType(i, obj->movement_type);
        poffile.OBJ2_Get_MoveAxis(i, obj->movement_axis);

        // fast method
        int bspsz;
        char *bspdata = NULL;
        poffile.OBJ2_Get_BSPDataPtr(i, bspsz, bspdata);

        //OBJ2_Get_BSPData

        obj->polygons.resize(100); // good starting size;

        unsigned int used_polygons = 0;
        pof::bsp::defpoints_t points;
        if (bspdata && bspsz > 0) {
            const auto bsp = std::as_bytes(
                std::span{ bspdata, static_cast< std::size_t >(bspsz) });
            try {
                pof::bsp::BSPTransPMF(bsp, 0, points, obj->polygons,
                                      used_polygons);
            }
            catch (const pof::bsp::parse_error &) {
                // A malformed BSP tree yields no geometry for this subobject
                // rather than corrupting the load.
                used_polygons = 0;
            }
        }
        obj->polygons.resize(used_polygons); // resize to exact size

        if (can_bsp_cache)
            poffile.OBJ2_Get_BSPData(i, bsp_cache[i].bsp_data);

        //if (bspdata)
        //	delete[] bspdata;
        //bspdata = NULL;
    }
    // A load used to end by calling transform() with the identity matrix. That
    // is an editor operation: after geometry moves, the stored bounds are stale
    // and the normals want canonicalising, so PCS2 recomputed both. Nothing has
    // moved here. Running it on a fresh parse threw away what the file states
    // -- HDR2's radius and bounding box, OBJ2's per-subobject radius and box --
    // and substituted numbers derived from the polygons, which is why the
    // fields holding the file's own values are named `_override`. On 15 of the
    // 176 retail models the two disagree; on debris01 by 49%.
    //
    // A reader reports the file. The `_overridden` flags went with the call:
    // they answered "does the author's value disagree with ours?", and there is
    // no longer an ours.
    return 0;
}
} // namespace pof::model
