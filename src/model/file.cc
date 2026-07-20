// -*- mode: c++; -*-
//	POF Constructor Suite 2 File Format

#include <model/file.hh>
#include <bsp/funcs.hh>
#include <util/ascii_case.hh>

#include <algorithm>
#include <cfloat>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>

namespace pof::model {

unsigned int model_t::BSP_MAX_DEPTH = 0;
unsigned int model_t::BSP_CUR_DEPTH = 0;
unsigned int model_t::BSP_NODE_POLYS = 1;
bool model_t::BSP_COMPILE_ERROR = false;
long model_t::BSP_TREE_TIME = 0;

//splits the poly at position I into two seperate polyogns, along the ith and jth vert
bool
model_t::split_poly(std::vector< polygon_t > &polys, int I, int i, int j)
{
    if (i > j) {
        //for simplicities sake i will be less than j
        int temp = i;
        i = j;
        j = temp;
    }

    if (polys[I].verts.size() < 4 ||
        //can't split a triangle
        i == j ||
        //can't split along one vert
        j - i < 2 || (i == 0 && (unsigned)j == polys[I].verts.size() - 1)) {
        //one of them would have fewer than 3 verts: degenerate
        return false;
    }

    polys.push_back(polys[I]);
    //make a copy of the poly
    polygon_t &split1 = polys[I];
    polygon_t &split2 = polys[polys.size() - 1];

    //then remove the uneeded verts from the first and second
    int h;
    //remove the first i verts and everything after j
    for (h = 0; h < i; h++)
        split1.verts.erase(split1.verts.begin());
    split1.verts.resize(j - i + 1);

    //remove everything between i and j (non inclusive) from the second
    for (h = i + 1; h < j; h++)
        split2.verts.erase(split2.verts.begin() + (i + 1));

    //fix normal
    geom::vec3_t< float > norm{ 0, 0, 0 };

    for (h = 0; h < (int)split1.verts.size(); h++)
        norm =
            norm +
            geom::cross(
                split1.verts[(h + split1.verts.size() - 1) % split1.verts.size()]
                        .point -
                    split1.verts[h].point,
                split1.verts[(h + 1) % split1.verts.size()].point -
                    split1.verts[h].point);
    split1.norm = geom::unit_from(norm); // / float(split1.verts.size());

    norm = geom::vec3_t< float >{ 0, 0, 0 };

    for (h = 0; h < (int)split2.verts.size(); h++)
        norm =
            norm +
            geom::cross(
                split2.verts[(h + split2.verts.size() - 1) % split2.verts.size()]
                        .point -
                    split2.verts[h].point,
                split2.verts[(h + 1) % split2.verts.size()].point -
                    split2.verts[h].point);
    split2.norm = geom::unit_from(norm); // / float(split2.verts.size());

    return true;
}

//return true if closest point is outside either line segments
bool
closest_line_pt(geom::vec3_t< float > l1p1, geom::vec3_t< float > l1p2,
                geom::vec3_t< float > l2p1, geom::vec3_t< float > l2p2,
                geom::vec3_t< float > *closest1 = NULL,
                geom::vec3_t< float > *closest2 = NULL)
{
    geom::vec3_t< float > ln1 = geom::unit_from(l1p2 - l1p1);
    geom::vec3_t< float > ln2 = geom::unit_from(l2p2 - l2p1);

    geom::vec3_t< float > In = geom::cross(ln1, ln2);

    geom::vec3_t< float > pnA = geom::unit_from(geom::cross(ln1, In));
    geom::vec3_t< float > pnB = geom::unit_from(geom::cross(ln2, In));

    float d;

    d = geom::dot(pnB, ln1);
    if (d == 0.0f)
        return true;
    float tA = -geom::dot(pnB, l1p1 - l2p1) / d;

    d = geom::dot(pnA, ln2);
    if (d == 0.0f)
        return true;
    float tB = -geom::dot(pnA, l2p1 - l1p1) / d;

    if (closest1) {
        (*closest1) = l1p1 + ln1 * tA;
    }
    if (closest2) {
        (*closest2) = l2p1 + ln2 * tB;
    }
    if (tA < 0.0f || tB < 0.0f || geom::dist(l1p1, l1p2) < tA ||
        geom::dist(l2p1, l2p2) < tB)
        return true;
    else
        return false;
}

float
full_angle(geom::vec3_t< float > A, geom::vec3_t< float > B,
           geom::vec3_t< float > C, geom::vec3_t< float > pln)
{
    A = geom::unit_from(A - C);
    B = geom::unit_from(B - C);

    float ang = acos(geom::dot(A, B));

    if (geom::dot(geom::cross(B, A), pln) > 0)
        ang = M_PI * 2.0f - ang;

    return ang;
}

void
interconect_poly_on_verts(std::vector< polygon_t > &polys, int i,
                          std::vector< unsigned int > &concaves,
                          geom::vec3_t< float > &pnorm)
{
    polygon_t &poly = polys[i];
    const unsigned int psize = polys[i].verts.size();

    if (concaves.size() == 1) {
        //in this case there is no other concave point
        //so let's split it in half and try that
        //I'm thinking in most cases spliting in half will be the best result

        //but it would be better if I tried every posable split untill I found one
        //that had at least one good polygon with the largest number of verts in it
        //less than half the total

        //but this should be good enough

        //probly

        if (model_t::split_poly(polys, i, concaves[0],
                                  (concaves[0] + poly.verts.size() / 2) %
                                      poly.verts.size())) {
            model_t::filter_polygon(polys, i);
            //the first split poly will be in the same place as the one we passed
        }
    }
    else if (concaves.size() > 1) {
        //we have more than one concave point, try splitting between them to see if
        //we can find a split that will not cause problems
        unsigned int s;
        unsigned int t;
        for (s = 0; s < concaves.size(); s++) {
            geom::vec3_t< float > &sth = poly.verts[concaves[s]].point;
            geom::vec3_t< float > &sthm1 =
                poly.verts[(concaves[s] - 1 + poly.verts.size()) %
                           poly.verts.size()]
                    .point;
            geom::vec3_t< float > &sthp1 =
                poly.verts[(concaves[s] + 1) % poly.verts.size()].point;
            for (t = s + 1; t < concaves.size(); t++) {
                if ((concaves[s] + 1) % poly.verts.size() == concaves[t] ||
                    (concaves[t] + 1) % poly.verts.size() == concaves[s])
                    continue;

                geom::vec3_t< float > &tth = poly.verts[concaves[t]].point;

                //make sure we don't go into the bad place
                float ang = full_angle(sthm1, sthp1, sth, pnorm);
                float tang = full_angle(sthm1, tth, sth, pnorm);
                if (tang <= ang)
                    continue;
                //if the angle between s and t is between the angle for s and s+1,
                //then we can dismis this pair right now

                //for every concave pair
                //test to see if the split made by it will cause problems
                //by seeing if there is an intersection with any other line
                unsigned int j;
                for (j = 0; j < poly.verts.size(); j++) {
                    geom::vec3_t< float > test1{}, test2{};
                    if (concaves[s] == j || concaves[s] == (j + 1) % psize ||
                        concaves[t] == j || concaves[t] == (j + 1) % psize)
                        continue;
                    if (!closest_line_pt(
                            poly.verts[j].point,
                            poly.verts[(j + 1) % poly.verts.size()].point, sth,
                            tth, &test1, &test2))
                        break;
                }
                if (j == poly.verts.size())
                    break;
            }
            if (t < concaves.size())
                break;
        }

        //if we found a good pair make the split,
        if (s < concaves.size()) {
            if (model_t::split_poly(polys, i, concaves[s], concaves[t])) {
                model_t::filter_polygon(polys, i);
                //the first split poly will be in the same place as the one we passed
            }
        }
        else {
            //otherwise do an exaustive search for any split that will make a good poly
            //that starts with a concave point
            for (s = 0; s < concaves.size(); s++) {
                geom::vec3_t< float > &sth = poly.verts[concaves[s]].point;
                geom::vec3_t< float > &sthm1 =
                    poly.verts[(concaves[s] - 1 + poly.verts.size()) %
                               poly.verts.size()]
                        .point;
                geom::vec3_t< float > &sthp1 =
                    poly.verts[(concaves[s] + 1) % poly.verts.size()].point;
                unsigned int T;
                for (T = 0; T < poly.verts.size() - 1; T++) {
                    t = (T + concaves[s] + 2) % poly.verts.size();

                    if ((concaves[s] + 1) % poly.verts.size() == t ||
                        (t + 1) % poly.verts.size() == concaves[s])
                        continue;

                    geom::vec3_t< float > &tth = poly.verts[t].point;

                    //make sure we don't go into the bad place
                    float ang = full_angle(sthm1, sthp1, sth, pnorm);
                    float tang = full_angle(sthm1, tth, sth, pnorm);
                    if (tang <= ang)
                        continue;
                    //if the angle between s and t is between the angle for s and s+1,
                    //then we can dismis this pair right now

                    //for every pair
                    //test to see if the split made by it will cause problems
                    //by seeing if there is an intersection with any other line
                    unsigned int j;
                    for (j = 0; j < poly.verts.size(); j++) {
                        if (concaves[s] == j || concaves[s] == (j + 1) % psize ||
                            t == j || t == (j + 1) % psize)
                            continue;
                        geom::vec3_t< float > &jth = poly.verts[j].point;
                        //geom::vec3_t<float>&jthm1 = poly.verts[(j-1+poly.verts.size())%poly.verts.size()].point;
                        geom::vec3_t< float > &jthp1 =
                            poly.verts[(j + 1) % poly.verts.size()].point;
                        if (!closest_line_pt(jth, jthp1, sth, tth))
                            break;
                    }
                    //if it made it to the end then s and t are good
                    if (j == poly.verts.size())
                        break;
                }
                //if t didn't make it to the end of the list, then we found a good pair in the t loop
                if (T < poly.verts.size() - 1)
                    break;
            }
            if (s < concaves.size()) {
                //we found a good split so make it
                if (model_t::split_poly(polys, i, concaves[s], t)) {
                    model_t::filter_polygon(polys, i);
                    //the first split poly will be in the same place as the one we passed
                }
            }
            else {
                //now we are fairly screwed, as there is no way to fix this
                std::cerr << "model: uncorrectable geometry encountered while "
                             "filtering polygons\n";
            }
        }
    }
}

//fixes concave polygons
void
model_t::filter_polygon(std::vector< polygon_t > &polys, int i)
{
    if (polys[i].verts.size() < 4)
        return;
    //no need

    polygon_t &poly = polys[i];

    unsigned int psize = polys[i].verts.size();

    geom::vec3_t< float > avg{ 0, 0, 0 };
    for (unsigned int j = 0; j < psize; j++) {
        avg += poly.verts[j].point;
    }
    avg = avg / psize;

    std::vector< geom::vec3_t< float > > norms(psize);
    geom::vec3_t< float > pnorm{};
    for (unsigned int j = 0; j < psize; j++) {
        norms[j] = geom::cross(
            poly.verts[(j + 1) % poly.verts.size()].point - poly.verts[j].point,
            poly.verts[(j - 1 + poly.verts.size()) % poly.verts.size()].point -
                poly.verts[j].point);
        if (geom::is_nan(norms[j])) {
            norms[j] = geom::vec3_t< float >{ 0, 0, 0 };
        }
        pnorm += norms[j];
        norms[j] = geom::unit_from(norms[j]);
    }
    pnorm = geom::unit_from(pnorm);

    //go through and try to find 2 or more concave points

    std::vector< unsigned int > concaves;

    //make up a list of concave points
    for (unsigned int j = 0; j < psize; j++) {
        if (geom::dot(norms[j], pnorm) <= 0.0f) {
            //this vert is concave
            concaves.push_back(j);
        }
    }

    interconect_poly_on_verts(polys, i, concaves, pnorm);

    //poly should be convex at this point, more or less
    //now lets go for coplanar

    psize = polys[i].verts.size();

    norms.resize(psize);
    //these need to be rebuilt, because if the above function did anything they are totaly invalid
    for (unsigned int j = 0; j < psize; j++) {
        norms[j] = geom::cross(
            polys[i].verts[(j + 1) % polys[i].verts.size()].point -
                polys[i].verts[j].point,
            polys[i].verts[(j - 1 + polys[i].verts.size()) % polys[i].verts.size()]
                    .point -
                polys[i].verts[j].point);
        if (geom::is_nan(norms[j])) {
            norms[j] = geom::vec3_t< float >{ 0, 0, 0 };
        }
        pnorm += norms[j];
        norms[j] = geom::unit_from(norms[j]);
    }

    pnorm = geom::unit_from(pnorm);
    std::vector< unsigned int > &nonplanar = concaves; //lets reuse this
    nonplanar.clear();

    //make up a list of nonplanar points
    for (unsigned int j = 0; j < psize; j++) {
        if (geom::dot(norms[j], pnorm) <= 0.999f) {
            //this vert is concave
            nonplanar.push_back(j);
        }
    }

    interconect_poly_on_verts(polys, i, nonplanar, pnorm);

    if (polys[i].verts.size() > 20) {
        //fix polys with too many verts
        if (split_poly(polys, i, 0, poly.verts.size() / 2)) {
            filter_polygon(polys, i);
            //the first split poly will be in the same place as the one we passed
        }
        return;
    }
}

void
model_t::filter_geometry(std::vector< polygon_t > &polys)
{
    for (unsigned int i = 0; i < polys.size(); i++) {
        filter_polygon(polys, i);
    }
}

// PP shortcuts
#define PCS_ADD_TO_VEC(vec, var)                                                 \
    unsigned int idx = vec.size();                                               \
    vec.resize(idx + 1);                                                         \
    if (var)                                                                     \
        vec[idx] = *var;

// PCS Model File (PMF) Loader

/*
File Version History
100: Initial
101: Added "facet_angle" to polygon
103: Save correct BSP cache
*/
int
model_t::LoadFromPMF(std::string filename, AsyncProgress *progress)
//PMF = PCS Model File
{
    this->Reset();
    progress->setTarget(17);
    std::ifstream in(filename.c_str(), std::ios::in | std::ios::binary);
    if (!in)
        return 1;

    progress->incrementWithMessage("Checking Filesig");
    // header
    char sig[] = { 'P', 'M', 'F', '1' }, fs[4];
    int ver;

    in.read(fs, 4);
    if (strncmp(fs, sig, 4))
        return 2; // filesig failed
    BFRead(ver, int)

        if (ver < PMF_MIN_VERSION ||
            ver > PMF_MAX_VERSION) return 3; // version failed
    // data

    progress->incrementWithMessage("Reading Header");

    BFRead(header.max_radius, float)
        BFRead(header.min_bounding, geom::vec3_t< float >)
            BFRead(header.max_bounding, geom::vec3_t< float >)
                header.max_radius_override = header.max_radius;
    header.min_bounding_override = header.min_bounding;
    header.max_bounding_override = header.max_bounding;
    BFReadVector(header.detail_levels) BFReadVector(header.debris_pieces)
        BFRead(header.mass, float)
            BFRead(header.mass_center, geom::vec3_t< float >)
                in.read((char *)header.MOI, sizeof(float) * 9);
    BFReadVector(header.cross_sections)
        BFRead(autocentering, geom::vec3_t< float >)

            progress->incrementWithMessage("Reading Textures");

    unsigned int i;
    BFRead(i, int) textures.resize(i);
    for (i = 0; i < textures.size(); i++)
        BFReadString(textures[i])

            progress->incrementWithMessage("Reading Subobjects");
    BFReadAdvVector(subobjects)

        progress->incrementWithMessage("Reading Info Strings");
    BFRead(i, int) model_info.resize(i);
    for (i = 0; i < model_info.size(); i++)
        BFReadString(model_info[i])

            progress->incrementWithMessage("Reading Eyes");
    BFReadVector(eyes)

        progress->incrementWithMessage("Reading Specials");
    BFReadAdvVector(special)

        progress->incrementWithMessage("Reading Weapons");
    BFReadAdvVector(weapons)

        progress->incrementWithMessage("Reading Turrets");
    BFReadAdvVector(turrets)

        progress->incrementWithMessage("Reading Docking");
    BFReadAdvVector(docking)

        progress->incrementWithMessage("Reading Thrusters");
    BFReadAdvVector(thrusters)

        progress->incrementWithMessage("Reading Shields");
    BFReadVector(shield_mesh)

        progress->incrementWithMessage("Reading Insignia");
    BFReadAdvVector(insignia)

        progress->incrementWithMessage("Reading Paths");
    BFReadAdvVector(ai_paths)

        progress->incrementWithMessage("Reading Glows");
    BFReadAdvVector(light_arrays)

        progress->incrementWithMessage("Reading BSP Cache");
    if (ver >= 102) {
        BFReadAdvVector(bsp_cache) BFRead(can_bsp_cache, bool) if (ver == 102)
        {
            // XXX: bsp_data will always be junk so never use cached data.
            can_bsp_cache = false;
        }

        // new in ver 102.. but not associated with above
        BFRead(has_fullsmoothing_data, bool)
    }
    Transform(geom::identity_mat3< float >(), geom::vec3_t< float >{});
    header.max_radius_overridden = header.max_radius_override !=
                                   header.max_radius;
    header.min_bounding_overridden = header.min_bounding_override !=
                                     header.min_bounding;
    header.max_bounding_overridden = header.max_bounding_override !=
                                     header.max_bounding;
    for (auto &sobj : subobjects) {
        sobj.radius_overridden = std::fabs(sobj.radius - sobj.radius_override) >
                                 0.0001f;
        sobj.bounding_box_min_point_overridden =
            sobj.bounding_box_min_point != sobj.bounding_box_min_point_override;
        sobj.bounding_box_max_point_overridden =
            sobj.bounding_box_max_point != sobj.bounding_box_max_point_override;
    }

    progress->incrementProgress();

    return 0;
}

// PCS Model File (PMF) Saver

int
model_t::SaveToPMF(std::string filename, AsyncProgress *progress)
// PMF = PCS Model File
{
    progress->setTarget(17);

    std::ofstream out(filename.c_str(), std::ios::out | std::ios::binary);
    if (!out)
        return 1;

    progress->incrementWithMessage("Writing Filesig");
    // header
    char sig[] = { 'P', 'M', 'F', '1' };
    int ver = PMF_VERSION;

    out.write(sig, 4);
    BFWrite(ver, int)

        progress->incrementWithMessage("Writing Header");
    // data

    BFWrite(header.max_radius_overridden ? header.max_radius_override
                                         : header.max_radius,
            float);
    BFWrite(header.min_bounding_overridden ? header.min_bounding_override
                                           : header.min_bounding,
            geom::vec3_t< float >);
    BFWrite(header.max_bounding_overridden ? header.max_bounding_override
                                           : header.max_bounding,
            geom::vec3_t< float >);
    BFWriteVector(header.detail_levels) BFWriteVector(header.debris_pieces)
        BFWrite(header.mass, float)
            BFWrite(header.mass_center, geom::vec3_t< float >)
                out.write((char *)header.MOI, sizeof(float) * 9);
    BFWriteVector(header.cross_sections)
        BFWrite(autocentering, geom::vec3_t< float >)

            progress->incrementWithMessage("Writing Textures");
    unsigned int i = textures.size();
    BFWrite(i, int) for (i = 0; i < textures.size(); i++)
        BFWriteString(textures[i])

            progress->incrementWithMessage("Writing Subobjects");
    BFWriteAdvVector(subobjects)

        progress->incrementWithMessage("Writing Info Strings");
    i = model_info.size();
    BFWrite(i, int) for (i = 0; i < model_info.size(); i++)
        BFWriteString(model_info[i])

            progress->incrementWithMessage("Writing Eyes");
    BFWriteVector(eyes)

        progress->incrementWithMessage("Writing Special");
    BFWriteAdvVector(special)

        progress->incrementWithMessage("Writing Weapons");
    BFWriteAdvVector(weapons)

        progress->incrementWithMessage("Writing Turrets");
    BFWriteAdvVector(turrets)

        progress->incrementWithMessage("Writing Docking");
    BFWriteAdvVector(docking)

        progress->incrementWithMessage("Writing Thrusters");
    BFWriteAdvVector(thrusters)

        progress->incrementWithMessage("Writing Shields");
    BFWriteVector(shield_mesh)

        progress->incrementWithMessage("Writing Insignia");
    BFWriteAdvVector(insignia)

        progress->incrementWithMessage("Writing Paths");
    BFWriteAdvVector(ai_paths)

        progress->incrementWithMessage("Writing Glows");
    BFWriteAdvVector(light_arrays)

        progress->incrementWithMessage("Writing BSP Cache");
    BFWriteAdvVector(bsp_cache) BFWrite(can_bsp_cache, bool)

        BFWrite(has_fullsmoothing_data, bool)

            progress->incrementProgress();
    return 0;
}

// Resetter

void
model_t::Reset()
{
    //leaveing this here in case other code uses it, it needs to be something
    active_submodel = 0;
    active_texture = -1;
    highlight_active_model = false;
    //Wireframe = false;
    //Textureless = false;
    can_bsp_cache = false;
    has_fullsmoothing_data = false;

    header.max_radius = 0;

    autocentering = header.mass_center = header.min_bounding =
        header.max_bounding = geom::vec3_t< float >{ 0, 0, 0 };

    header.detail_levels.clear();
    header.debris_pieces.clear();
    header.mass = 0.0;

    for (auto &row : header.MOI)
        std::ranges::fill(row, 0.0f);

    header.cross_sections.clear();
    textures.clear();
    subobjects.clear();
    model_info.clear();
    eyes.clear();
    special.clear();
    weapons.clear();
    turrets.clear();
    docking.clear();
    thrusters.clear();
    shield_mesh.clear();
    insignia.clear();
    ai_paths.clear();
    light_arrays.clear();

    bsp_cache.clear();
}

// Accessors

float
model_t::GetMaxRadius()
{
    return header.max_radius;
}


float
model_t::GetMass()
{
    return header.mass;
}


void
model_t::GetMOI(std::vector< float > &tensor)
// float[3][3]
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            tensor[(3 * i) + j] = header.MOI[i][j];
}


geom::vec3_t< float >
model_t::GetMinBounding()
{
    return header.min_bounding;
}


geom::vec3_t< float >
model_t::GetMaxBounding()
{
    return header.max_bounding;
}


geom::vec3_t< float >
model_t::GetCenterOfMass()
{
    return header.mass_center;
}


geom::vec3_t< float >
model_t::GetAutoCenter()
{
    return autocentering;
}


std::string &
model_t::ModelInfo(unsigned int idx)
{
    return model_info[idx];
}


int
model_t::GetLODCount()
{
    return header.detail_levels.size();
}


int
model_t::GetDebrisCount()
{
    return header.debris_pieces.size();
}


int
model_t::GetCrossSectCount()
{
    return header.cross_sections.size();
}


int
model_t::GetTexturesCount()
{
    return textures.size();
}


int
model_t::GetSOBJCount()
{
    return subobjects.size();
}


int
model_t::GetEyeCount()
{
    return eyes.size();
}


int
model_t::GetSpecialCount()
{
    return special.size();
}


int
model_t::GetWeaponCount()
{
    return weapons.size();
}


int
model_t::GetTurretCount()
{
    return turrets.size();
}


int
model_t::GetDockingCount()
{
    return docking.size();
}


int
model_t::GetThrusterCount()
{
    return thrusters.size();
}


int
model_t::GetShldTriCount()
{
    return shield_mesh.size();
}


int
model_t::GetInsigniaCount()
{
    return insignia.size();
}


int
model_t::GetPathCount()
{
    return ai_paths.size();
}


int
model_t::GetLightCount()
{
    return light_arrays.size();
}

// Referencers (both Acc/Mod)

int &
model_t::LOD(unsigned int idx)
{
    return header.detail_levels[idx];
}


int &
model_t::Debris(unsigned int idx)
{
    return header.debris_pieces[idx];
}


crs_sect_t &
model_t::CrossSect(unsigned int idx)
{
    return header.cross_sections[idx];
}


std::string &
model_t::Texture(unsigned int idx)
{
    return textures[idx];
}


sobj_t &
model_t::SOBJ(unsigned int idx)
{
    return subobjects[idx];
}


eye_pos_t &
model_t::Eye(unsigned int idx)
{
    return eyes[idx];
}


special_t &
model_t::Special(unsigned int idx)
{
    return special[idx];
}


slot_t &
model_t::Weapon(unsigned int idx)
{
    return weapons[idx];
}


turret_t &
model_t::Turret(unsigned int idx)
{
    return turrets[idx];
}


dock_point_t &
model_t::Dock(unsigned int idx)
{
    return docking[idx];
}


thruster_t &
model_t::Thruster(unsigned int idx)
{
    return thrusters[idx];
}


shield_triangle_t &
model_t::ShldTri(unsigned int idx)
{
    return shield_mesh[idx];
}


insig_t &
model_t::Insignia(unsigned int idx)
{
    return insignia[idx];
}


path_t &
model_t::Path(unsigned int idx)
{
    return ai_paths[idx];
}


glow_array_t &
model_t::Light(unsigned int idx)
{
    return light_arrays[idx];
}

// Modifiers

void
model_t::SetMaxRadius(float rad)
{
    header.max_radius = rad;
}


void
model_t::SetMass(float mass)
{
    this->header.mass = mass;
}


void
model_t::SetMOI(float tensor[3][3])
// float[3][3]
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            header.MOI[i][j] = tensor[i][j];
}


void
model_t::SetMinBounding(const geom::vec3_t< float > &bnd)
{
    header.min_bounding = bnd;
}


void
model_t::SetMaxBounding(const geom::vec3_t< float > &bnd)
{
    header.max_bounding = bnd;
}


void
model_t::SetCenterOfMass(const geom::vec3_t< float > &cnt)
{
    header.mass_center = cnt;
}


void
model_t::SetAutoCenter(const geom::vec3_t< float > &cnt)
{
    autocentering = cnt;
}


void
model_t::AddModelInfo(std::string info)
{
    /*unsigned int idx = model_info.size();
	model_info.resize(idx+1);
	model_info[idx] = info;*/
    model_info.push_back(info);
}


void
model_t::SetModelInfo(unsigned int idx, std::string info)
{
    model_info[idx] = info;
}


void
model_t::AddLOD(int sobj)
{
    /*	unsigned int idx = header.detail_levels.size();
	header.detail_levels.resize(idx+1);
	header.detail_levels[idx] = sobj;*/
    header.detail_levels.push_back(sobj);
}


void
model_t::DelLOD(unsigned int idx)
{
    header.detail_levels.erase(header.detail_levels.begin() + idx);
}


void
model_t::AddDebris(int sobj)
{
    /*	unsigned int idx = header.debris_pieces.size();
	header.debris_pieces.resize(idx+1);
	header.debris_pieces[idx] = sobj;*/
    header.debris_pieces.push_back(sobj);
}


void
model_t::DelDebris(unsigned int idx)
{
    header.debris_pieces.erase(header.debris_pieces.begin() + idx);
}


void
model_t::AddCrossSect(crs_sect_t *cs)
{
    PCS_ADD_TO_VEC(header.cross_sections, cs)
}


void
model_t::DelCrossSect(unsigned int idx)
{
    header.cross_sections.erase(header.cross_sections.begin() + idx);
}


int
model_t::maybeAddTexture(std::string txt)
{
    const auto texture = std::ranges::find(textures, txt);
    if (texture != textures.end())
        return static_cast< int >(texture - textures.begin());
    const auto index = static_cast< int >(textures.size());
    textures.push_back(txt);
    return index;
}


void
model_t::AddTextures(std::string txt)
{
    //unsigned int idx = textures.size();
    //textures.resize(idx+1);
    //textures[idx] = txt;
    textures.push_back(txt);
}


void
model_t::DelTextures(unsigned int idx)
{
    textures.erase(textures.begin() + idx);
}


void
model_t::AddSOBJ(sobj_t *obj)
{
    bsp_cache_t cache;
    cache.decache();
    bsp_cache.push_back(cache);
    if (obj)
        subobjects.push_back(*obj);
    else {
        sobj_t empty;
        subobjects.push_back(empty);
    }
}


void
model_t::DelSOBJ(int idx)
{
    //we have to push down every reference to every subobject after this one
    //and mark each reference to this one as -1 (none, or root) or just erase it, or reparent it

    //start with subobject parents
    unsigned int i;
    for (i = 0; i < subobjects.size(); i++) {
        if (subobjects[i].parent_sobj == idx)
            subobjects[i].parent_sobj =
                subobjects[idx].parent_sobj; //reparent to my parent
        if (subobjects[i].parent_sobj > (int)idx)
            subobjects[i]
                .parent_sobj--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }

    //LODs, if we deleted
    for (i = 0; i < header.detail_levels.size(); i++) {
        if (header.detail_levels[i] == idx)
            header.detail_levels.erase(header.detail_levels.begin() +
                                       i); //does not exsist anymore
        if (i >= header.detail_levels.size())
            break; //we just deleted the last level
        if (header.detail_levels[i] > (int)idx)
            header.detail_levels
                [i]--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }
    //debris, if we deleted
    for (i = 0; i < header.debris_pieces.size(); i++) {
        if (header.debris_pieces[i] == idx)
            header.debris_pieces.erase(header.debris_pieces.begin() +
                                       i); //does not exsist anymore
        if (i >= header.debris_pieces.size())
            break; //we just deleted the last level
        if (header.debris_pieces[i] > (int)idx)
            header.debris_pieces
                [i]--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }
    for (i = 0; i < turrets.size(); i++) {
        if (turrets[i].sobj_par_phys == idx)
            turrets[i].sobj_par_phys = turrets[i].sobj_parent;
        if (turrets[i].sobj_par_phys > (int)idx)
            turrets[i].sobj_par_phys--;

        if (turrets[i].sobj_parent == idx)
            turrets.erase(turrets.begin() + i); //does not exsist anymore
        if (i >= turrets.size())
            break; //we just deleted the end
        if (turrets[i].sobj_parent > (int)idx)
            turrets[i]
                .sobj_parent--; //it's actualy been moved one back, or it will be at the end of this function anyway
    }
    for (i = 0; i < eyes.size(); i++) {
        if (eyes[i].sobj_number == idx)
            eyes[i].sobj_number = subobjects[idx].parent_sobj;
        if (i >= eyes.size())
            break; //we just deleted the end
        if (eyes[i].sobj_number > (int)idx)
            eyes[i].sobj_number--;
    }
    for (i = 0; i < light_arrays.size(); i++) {
        if (light_arrays[i].obj_parent == idx)
            light_arrays[i].obj_parent = subobjects[idx].parent_sobj;
        if (i >= light_arrays.size())
            break; //we just deleted the end
        if (light_arrays[i].obj_parent > (int)idx)
            light_arrays[i].obj_parent--;
    }

    //finaly...
    if (active_submodel == idx)
        active_submodel = subobjects[idx].parent_sobj;
    if (active_submodel > (int)idx)
        active_submodel--;
    if (active_submodel < 0 && header.detail_levels.size() > 0)
        active_submodel = header.detail_levels[0];

    if (bsp_cache.size() > (unsigned)idx) {
        bsp_cache.erase(bsp_cache.begin() + idx);
    }
    subobjects.erase(subobjects.begin() + idx);
}


void
model_t::SetObjectChanged(unsigned int idx)
{
    if (idx >= subobjects.size())
        return;

    if (can_bsp_cache)
        bsp_cache[idx].changed = true;
}


void
model_t::AddEye(eye_pos_t *eye)
{
    PCS_ADD_TO_VEC(eyes, eye)
}


void
model_t::DelEye(unsigned int idx)
{
    eyes.erase(eyes.begin() + idx);
}


void
model_t::AddSpecial(special_t *spcl)
{
    PCS_ADD_TO_VEC(special, spcl)
}


void
model_t::DelSpecial(unsigned int idx)
{
    special.erase(special.begin() + idx);
}


void
model_t::AddWeapon(slot_t *weap)
{
    PCS_ADD_TO_VEC(weapons, weap)
}


void
model_t::DelWeapon(unsigned int idx)
{
    weapons.erase(weapons.begin() + idx);
}


void
model_t::AddTurret(turret_t *trrt)
{
    turrets.push_back(*trrt);
    //	PCS_ADD_TO_VEC(turrets, trrt)
    //was getting an invalid allocation size with this for some reason
}


void
model_t::DelTurret(unsigned int idx)
{
    turrets.erase(turrets.begin() + idx);
}


void
model_t::AddDocking(dock_point_t *dock)
{
    PCS_ADD_TO_VEC(docking, dock)
}


void
model_t::DelDocking(unsigned int idx)
{
    docking.erase(docking.begin() + idx);
}


void
model_t::AddThruster(thruster_t *thrust)
{
    PCS_ADD_TO_VEC(thrusters, thrust)
}


void
model_t::DelThruster(unsigned int idx)
{
    thrusters.erase(thrusters.begin() + idx);
}


void
model_t::AddShldTri(shield_triangle_t *stri)
{
    PCS_ADD_TO_VEC(shield_mesh, stri)
}


void
model_t::DelShldTri(unsigned int idx)
{
    shield_mesh.erase(shield_mesh.begin() + idx);
}


void
model_t::AddInsignia(insig_t *insig)
{
    PCS_ADD_TO_VEC(insignia, insig)
}


void
model_t::DelInsignia(unsigned int idx)
{
    insignia.erase(insignia.begin() + idx);
}


void
model_t::AddPath(path_t *path)
{
    PCS_ADD_TO_VEC(ai_paths, path)
}


void
model_t::DelPath(unsigned int idx)
{
    ai_paths.erase(ai_paths.begin() + idx);
}


void
model_t::AddLight(glow_array_t *lights)
{
    PCS_ADD_TO_VEC(light_arrays, lights)
}


void
model_t::DelLight(unsigned int idx)
{
    light_arrays.erase(light_arrays.begin() + idx);
}


void
model_t::Calculate_Smoothing_Data(int &sobjs_comp)
{
    std::vector< std::vector< int > >
        covertals; // other polygons that share a vertex with us
    unsigned int i, j, k, l, m, cvc;
    bool tBool; //, afKill;
    geom::vec3_t< float > tvect{}; //, *vects;
    sobj_t *sobj;
    //polygon_t *polA, *polB;
    if (has_fullsmoothing_data)
        return;

    sobjs_comp = 0;
    for (i = 0; i < this->subobjects.size(); i++) // subobjects
    {
        sobj = &this->subobjects[i];
        for (j = 0; j < sobj->polygons.size(); j++) // outer polygon
        {
            // first.. let's see if we're faceted.. if that's the case we don't have to compile the covertals lists
            tBool = true;
            for (k = 0; k < sobj->polygons[j].verts.size() && tBool == true;
                 k++) {
                tBool = tBool && (sobj->polygons[j].norm ==
                                  sobj->polygons[j].verts[k].norm);
            }
            if (tBool) {
                // we're faceted
                for (k = 0; k < sobj->polygons[j].verts.size(); k++)
                    sobj->polygons[j].verts[k].facet_angle = 0;
                continue;
            }

            // find all polygons that share our verts
            covertals.resize(sobj->polygons[j].verts.size());
            for (k = 0; k < sobj->polygons[j].verts.size(); k++) // outer vertex
            {
                cvc = 0;
                covertals[k].resize(10); // reasonable start

                for (l = 0; l < sobj->polygons.size(); l++) // inner polygon
                {
                    if (l == j)
                        continue;
                    for (m = 0; m < sobj->polygons[l].verts.size();
                         m++) // inner vertex
                    {
                        if (sobj->polygons[j].verts[k].point ==
                            sobj->polygons[l].verts[m].point) {
                            covertals[k][cvc] = l;
                            cvc++;

                            if (cvc >= covertals[k].size())
                                covertals[k].resize(cvc * 2);
                        }
                    } // inner vertex
                } // inner polygon

                covertals[k].resize(cvc);
            } // outer vertex

            // ok.. we have all our vertex lists covertals... now let's try to figure out what we are

            // -- trying full smooth --
            tBool = true;
            for (k = 0; k < sobj->polygons[j].verts.size() && tBool == true;
                 k++) {
                tvect = sobj->polygons[j].norm;

                for (l = 0; l < covertals[k].size(); l++) {
                    tvect += sobj->polygons[covertals[k][l]].norm;
                }
                tvect = tvect / (1 + covertals[k].size());
                tBool = tBool && (tvect == sobj->polygons[j].verts[k].norm);
            }
            if (tBool) {
                // we're full smooth
                for (k = 0; k < sobj->polygons[j].verts.size(); k++)
                    sobj->polygons[j].verts[k].facet_angle = -1;
                continue;
            }

            // give up.. set autofacet to 32 degrees

            for (k = 0; k < sobj->polygons[j].verts.size(); k++)
                sobj->polygons[j].verts[k].facet_angle = 32;

            // oh... crap... we're autofacet.... this is going to be UGLY
            // infact.. we're NOT going to try this.. it would be ungodly bad and probably never find the right angle to match
            /*afKill = false;
			for (k = 0; k < 360 && !afKill; k) // progressively increase the angle until we find it
			{
				tBool = true;
				for (l = 0; l < sobj->polygons[j].verts.size(); l++)
				{
					vects = new geom::vec3_t< float >[1 + covertals[l].size()]{};
					vects[0] = sobj->polygons[j].norm;

					for (m = 0; m < covertals[l].size(); m++)
					{
						vects[m+1] = sobj->polygons[covertals[k][l]].norm
					}

					delete[] vects;
				}
			} //angle loop
			*/

        } // outer polygon

        sobjs_comp++;
    } // subobjects

    has_fullsmoothing_data = true;
}

geom::vec3_t< float >
model_t::OffsetFromParent(int ObjNum)
{
    geom::vec3_t< float > RetVal{};
    int parnum;

    parnum = subobjects[ObjNum].parent_sobj;
    if (parnum == -1)
        return RetVal;
    else {
        RetVal = subobjects[ObjNum].offset;
        return RetVal + OffsetFromParent(parnum);
    }
}


int
model_t::FindTexture(std::string name)
{
    for (unsigned int i = 0; i < textures.size(); i++)
        if (textures[i] == name)
            return i;
    return -1;
}

geom::mat3_t< float >
model_t::moi_recalculate(int Xres, int Zres)
{
    float xw = (header.max_bounding[0] - header.min_bounding[0]) / (Xres);
    float zw = (header.max_bounding[2] - header.min_bounding[2]) / (Zres);

    geom::mat3_t< float > ret{};

    for (int x = 0; x < Xres; x++) {
        for (int z = 0; z < Zres; z++) {
            ret = ret + (moi_recalculate(
                            header.min_bounding[0] + x * xw + xw / 2.0f,
                            header.min_bounding[2] + z * zw + zw / 2.0f, xw, zw));
        }
    }

    /*
	ret = moi_recalculate((header.max_bounding[0] + header.min_bounding[0])/2
		,(header.max_bounding[2] + header.min_bounding[2])/2
		,(header.max_bounding[0] - header.min_bounding[0])
		,(header.max_bounding[2] - header.min_bounding[2])
		,header.min_bounding[1],header.max_bounding[1]-header.min_bounding[1]);
	*/
    ret = ret * header.mass;
    //	return ret;
    return boost::qvm::inverse(ret);
}

geom::mat3_t< float >
model_t::moi_recalculate(float X, float Z, float xw, float zw)
{
    std::vector< geom::vec3_t< float > > cpoints;
    if (!moi_colide(cpoints, X, Z))
        return {};
    //moi colide ensures there is an even number of colisions and orders them into pairs
    geom::mat3_t< float > ret = moi_recalculate(X, Z, xw, zw, cpoints[0][1],
                                                cpoints[1][1] - cpoints[0][1]);
    for (unsigned int i = 1; i < cpoints.size() / 2; i++) {
        ret = ret + moi_recalculate(X, Z, xw, zw, cpoints[i][1],
                                    cpoints[i + 1][1] - cpoints[i][1]);
    }
    return ret;
}

geom::mat3_t< float >
model_t::moi_recalculate(float X, float Z, float xw, float zw, float Y,
                           float dy)
{
    geom::mat3_t< float > ret{};
    double m = 1.0; //dy*xw*zw/2.0;
    double ftm = 4.0 / 3.0 * m;
    double X2 = X * X;
    double Y2 = Y * Y;
    double Z2 = Z * Z;
    double xw2 = xw * xw;
    double zw2 = zw * zw;
    double dy2 = dy * dy;
    ret.a[0][0] = ftm * (3.0 * dy * Y + dy2 + zw2 + 3.0 * Y2 + 12.0 * Z2);
    ret.a[1][1] = ftm * (xw2 + zw2 + 12.0 * X2 + 12.0 * Z2);
    ret.a[2][2] = ftm * (3.0 * dy * Y + dy2 + xw2 + 12.0 * X2 + 3.0 * Y2);

    ret.a[0][1] = ret.a[1][0] = -4.0 * m * X * (dy + 2.0 * Y);
    ret.a[0][2] = ret.a[2][0] = -16.0 * m * X * Z;
    ret.a[2][1] = ret.a[1][2] = -4.0 * m * Z * (dy + 2.0 * Y);

    return ret;
}

geom::vec3_t< float >
poly_min(polygon_t &poly)
{
    geom::vec3_t< float > ret{};
    ret = poly.verts[0].point;
    for (unsigned int i = 1; i < poly.verts.size(); i++) {
        geom::vec3_t< float > &point = poly.verts[i].point;
        if (point[0] < ret[0])
            ret[0] = point[0];
        if (point[1] < ret[1])
            ret[1] = point[1];
        if (point[2] < ret[2])
            ret[2] = point[2];
    }
    return ret;
}

geom::vec3_t< float >
poly_max(polygon_t &poly)
{
    geom::vec3_t< float > ret{};
    ret = poly.verts[0].point;
    for (unsigned int i = 1; i < poly.verts.size(); i++) {
        geom::vec3_t< float > &point = poly.verts[i].point;
        if (point[0] > ret[0])
            ret[0] = point[0];
        if (point[1] > ret[1])
            ret[1] = point[1];
        if (point[2] > ret[2])
            ret[2] = point[2];
    }
    return ret;
}

bool
point_face(const geom::vec3_t< float > &point,
           const std::vector< vertex_t > &verts,
           const geom::vec3_t< float > &normal)
{
    std::vector< geom::vec3_t< float > > v(verts.size());
    for (unsigned int i = 0; i < verts.size(); i++) {
        v[i] = verts[i].point;
    }
    return geom::point_face(point, v, normal);
}

bool
model_t::moi_colide(std::vector< geom::vec3_t< float > > &cpoints, float x,
                      float z)
{
    sobj_t &model = subobjects[header.detail_levels[0]];
    for (unsigned int i = 0; i < model.polygons.size(); i++) {
        polygon_t &poly = model.polygons[i];
        geom::vec3_t< float > min = poly_min(poly);
        geom::vec3_t< float > max = poly_max(poly);
        if (x > max[0] || x < min[0])
            continue;
        if (z > max[2] || z < min[2])
            continue;

        bool sucsess;
        geom::vec3_t< float > cpoint = geom::intersect(
            poly.verts[0].point, poly.norm, geom::vec3_t< float >{ x, 0.0f, z },
            geom::vec3_t< float >{ 0.0f, 1.0f, 0.0f }, &sucsess);
        if (!sucsess)
            continue;

        if (!point_face(cpoint, poly.verts, poly.norm))
            continue;

        cpoints.push_back(cpoint);
    }

    if (cpoints.size() % 2)
        cpoints.clear();

    if (!cpoints.empty()) {
        std::ranges::sort(cpoints, {}, [](const geom::vec3_t< float > &point) {
            return point[1];
        });
        return true;
    }
    else {
        return false;
    }
}

void
model_t::Transform(const geom::transform_t &transform,
                     const geom::vec3_t< float > &translation)
{
    std::set< int > dock_paths;
    header.min_bounding = geom::vec3_t< float >{ FLT_MAX, FLT_MAX, FLT_MAX };
    header.max_bounding = geom::vec3_t< float >{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
    header.max_radius = 0.0f;
    for (std::vector< sobj_t >::iterator it = subobjects.begin();
         it < subobjects.end(); ++it) {
        if (it->parent_sobj == -1) {
            it->Transform(*this, (int)(it - subobjects.begin()), transform,
                          translation, true, true);
        }
    }
    if (header.max_radius == 0.0f) {
        header.min_bounding = geom::vec3_t< float >{ 0.0f, 0.0f, 0.0f };
        header.max_bounding = geom::vec3_t< float >{ 0.0f, 0.0f, 0.0f };
    }
    for (std::vector< special_t >::iterator it = special.begin();
         it < special.end(); ++it) {
        it->Transform(*this, transform, translation);
    }
    for (std::vector< slot_t >::iterator it = weapons.begin();
         it < weapons.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< dock_point_t >::iterator it = docking.begin();
         it < docking.end(); ++it) {
        it->Transform(*this, transform, translation);
        for (std::vector< int >::iterator jt = it->paths.begin();
             jt < it->paths.end(); ++jt) {
            dock_paths.insert(*jt);
        }
    }
    for (std::vector< thruster_t >::iterator it = thrusters.begin();
         it < thrusters.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< shield_triangle_t >::iterator it = shield_mesh.begin();
         it < shield_mesh.end(); ++it) {
        it->Transform(*this, transform, translation);
    }
    for (std::vector< insig_t >::iterator it = insignia.begin();
         it < insignia.end(); ++it) {
        it->Transform(transform, translation);
    }
    for (std::vector< path_t >::iterator it = ai_paths.begin();
         it < ai_paths.end(); ++it) {
        if (it->parent.empty() &&
            dock_paths.find((int)(it - ai_paths.begin())) != dock_paths.end()) {
            it->Transform(transform, translation);
        }
    }
    header.mass_center = transform * header.mass_center + translation;
    header.mass *= std::fabs(boost::qvm::determinant(transform));
    header.max_radius_override *= std::fabs(boost::qvm::determinant(transform));
    header.min_bounding_override = transform * header.min_bounding_override +
                                   translation;
    header.max_bounding_override = transform * header.max_bounding_override +
                                   translation;
}

} // namespace pof::model
