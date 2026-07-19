//****************************************************************************
//	wxGL_PMFCanvas.cpp
//	POF Constructor Suite 2 Renderer
//
//****************************************************************************

#include "ui/gl_pmf_canvas.hh"
#include "app/pcs2_cids.hh"
#include <wx/image.h>
#include <GL/glu.h>
#include <fstream>
#include <wx/wfstream.h>
#include <wx/filename.h>
#include <cfloat>
#include "ui/insg_editor.hh"

#include "geometry/geo_sphere.hh"

DEFINE_EVENT_TYPE(OMNIPOINT_RAY_PICKED)

//*******************************************************************************
// wxGL_PMFCanvas Implementation
//*******************************************************************************

wxGL_PMFCanvas::wxGL_PMFCanvas(wxWindow *parent, main_panel *main, int id,
                               wxPoint pos, wxSize sz, PCS_Model &ship,
                               int *attriblist)
    : wxGLCanvas(parent, id, attriblist, pos, sz, 0, _("GLCanvas"))
    , omni_selected_list(-1)
    , omni_selected_item(-1)
    , omni_point_buffer{}
    , model(ship)
    , previus_focus(NULL)
    , kShiftdown(false)
    , FreezeRender(true)
    , IsRendering(false)
    , mainpanel(main)
    , gr_debug(NULL)
    , UI_plane(XZ_PLANE)
    , proj_mode(PROJ_PERSP)
    , draw_the_grid(false)
    , m_context(nullptr)
    , m_opengl_init(false)
    , position{ 0, 0, 0 }
    , rotation{ 0, 0, 0 }
{
    free_axis[0] = true;
    free_axis[1] = true;
    free_axis[2] = true;

    ambient_light[0] = 0.1f;
    ambient_light[1] = 0.1f;
    ambient_light[2] = 0.1f;
    ambient_light[3] = 1.0f;
    diffuse_light[0] = 0.9f;
    diffuse_light[1] = 0.9f;
    diffuse_light[2] = 0.9f;
    diffuse_light[3] = 1.0f;
}

void
wxGL_PMFCanvas::Init()
{
    FreezeRender = false;
    m_context = new wxGLContext(this);

    Reinit(true);
    //	gr_debug = new debug_window(wxGetTopLevelParent(parent), GR_DEBUG_WINDOW, "Graphics Debug Output", wxPoint(1024-200,768-150), wxSize(200,150));
}

//makes a left handed projection matrix that displays
//+x as right, +y as up and +z and forward
void
wxGL_PMFCanvas::projection_matrix(float fovy, float aspect, float zNear,
                                  float zFar)
{
    float m[4][4]{};
    float f = 1.0f / tan(fovy);
    m[0][0] = -f / aspect;
    m[1][1] = -f;
    m[2][2] = (zNear + zFar) / (zNear - zFar);
    m[2][3] = -(2.0f * zNear * zFar) / (zNear - zFar);
    m[3][2] = -1.0f;

    glMultMatrixf(m[0]);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::OnSize(wxSizeEvent &event)
{
    if (FreezeRender) // this is a no-no if we're froze
        return;

    // Tell openGL
    glViewport(0, 0, (GLsizei)event.GetSize().GetWidth(),
               (GLsizei)event.GetSize().GetHeight());

    // Select & reset the Projection Matrix

    //the render function does all of this already
    /*
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	// Calculate aspect ratio
	if(event.GetSize().GetHeight()){
		// Avoid division by zero when the canvas has no height.
		float asp = (float)event.GetSize().GetWidth()/(float)event.GetSize().GetHeight();

		if(proj_mode == PROJ_ORTHO){
			glOrtho(asp*position[2]+position[0], -asp*position[2]+position[0], 1.0f*position[2]+position[1], -1.0f*position[2]+position[1], 0.0, 50000.0);
		}else{
			gluPerspective( 75.0f, asp, 1.0f, 25000.0f );
		}
	}


	// Select & reset the Modelview Matrix
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	*/
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

bool
wxGL_PMFCanvas::Destroy()
//void wxGL_PMFCanvas::OnClose(wxCloseEvent& event)
{
    FreezeRender = true;
    while (IsRendering)
        ;
    if (m_context != nullptr) {
        SetCurrent(*m_context);
        tex_ctrl.Reset();
        if (omni_point_buffer.buffer != 0) {
            glDeleteBuffers(1, &omni_point_buffer.buffer);
            omni_point_buffer.buffer = 0;
        }
        delete m_context;
        m_context = nullptr;
    }
    return true;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::Reinit(bool should_reset_view)
{
    previus_focus = NULL;

    if (FreezeRender) // don't do this if we're already froze
        return;

    FreezeRender = true;
    while (IsRendering)
        ;
    SetCurrent(*m_context);
    int itemp;
    wxConfigBase *pConfig = wxConfigBase::Get();
    pConfig->SetPath(_T("/gr_options/"));
    pConfig->Read(_("use_vertex_buffer_objects"), &itemp, 0); // default to off
    UseVBOs = itemp == 1 && gl_supports_vertex_buffer_objects();
    model.init_vertex_buffers(UseVBOs);
    if (model.GetSOBJCount()) {
        if (should_reset_view) {
            reset_view();
        }

        reload_textures();
    }

    static geo_sphere sphere(3);
    if (gl_supports_vertex_buffer_objects()) {
        if (omni_point_buffer.buffer != 0)
            glDeleteBuffers(1, &omni_point_buffer.buffer);
        omni_point_buffer = sphere.make_vertex_buffer(3);
    }

    FreezeRender = false;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::reload_textures()
{
    // load textures
    std::vector< std::string > paths;

    wxConfigBase *pConfig = wxConfigBase::Get();
    pConfig->SetPath(_T("/tpaths/"));
    int num_paths = pConfig->Read(_("numpaths"), 0l);
    wxString strs;
    paths.resize(num_paths);

    for (int i = 0; i < num_paths; i++) {
        pConfig->Read(wxString::Format(_("path%d"), i), &strs);
        wxFileName filename(strs);
        filename.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE |
                           wxPATH_NORM_TILDE | wxPATH_NORM_ENV_VARS);
        paths[i] = std::string(filename.GetFullPath().mb_str());
    }

    mainpanel->UseThreadedProgBar =
        false; // wxProgressDialog calls Yield! recursive yield calls = FREEZE
    AsyncProgress *prog_messenger(
        new wxAsyncProgress(mainpanel, LOAD_TEXTURE_PROGRESS_MESSAGER, true));
    tex_ctrl.LoadTextures(model, paths, prog_messenger);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::reset_view()
{
    position = geom::vec3_t< float >{ 0, 0, -(model.GetMaxRadius() * 1.5f) };
    rotation = geom::vec3_t< float >{ -33, 66, 0 };
    glViewport(0, 0, (GLsizei)GetSize().GetWidth(),
               (GLsizei)GetSize().GetHeight());
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::opengl_init()
{
    // === === === Init GL === === ===
    vendor = wxString((char *)glGetString(GL_VENDOR), wxConvUTF8);
    renderer = wxString((char *)glGetString(GL_RENDERER), wxConvUTF8);
    version = wxString((char *)glGetString(GL_VERSION), wxConvUTF8);

    glClearDepth(1.0f); // Depth Buffer Setup
    glEnable(GL_DEPTH_TEST); // Enables Depth Testing
    glDepthFunc(GL_LEQUAL); // The Type Of Depth Testing To Do
    glHint(GL_PERSPECTIVE_CORRECTION_HINT,
           GL_NICEST); // Really Nice Perspective Calculations
    glShadeModel(GL_SMOOTH);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnable(GL_NORMALIZE);

    glClearColor(0, 0, 0, 1.0f); // Black Background
    glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT); // Clear Screen And Depth Buffer

    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
    glEnable(GL_COLOR_SUM);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::Render()
{
    if (FreezeRender)
        return;

    IsRendering = true;
    this->SetCurrent(*m_context);
    if (!m_opengl_init) {
        opengl_init();
    }

    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);

    glClearColor(0, 0, 0, 1.0f); // Black Background
    glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT); // Clear Screen And Depth Buffer

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (GetSize().GetHeight()) {
        // Avoid division by zero when the canvas has no height.
        float asp = (float)GetSize().GetWidth() / (float)GetSize().GetHeight();

        if (proj_mode == PROJ_ORTHO) {
            float z = (position[2] + log(std::fabs(position[2]) + 1.0f)) / 1.25f;
            glOrtho((asp + position[0] / 1000.0f) * z,
                    (-asp + position[0] / 1000.0f) * z,
                    (1.0f + position[1] / 1000.0f) * z,
                    (-1.0f + position[1] / 1000.0f) * z, -500.0, 50000.0);
        }
        else {
            gluPerspective(75.0f, asp, 1.0f, 250000.0f);
        }
    }
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float radius;

    //position = geom::vec3_t<float>{0,0,-(model.SOBJ(0).radius * 2.0)};
    //rotation = geom::vec3_t<float>{33,-66,0};
    if (model.GetSOBJCount()) {
        radius = model.GetMaxRadius();
        // --------------------------------------------------------
        glTranslatef(position[0], position[1], position[2]);
        // translate by autocentering point
        geom::vec3_t< float > acen = model.GetAutoCenter();
        //glRotatef(GlobalRotation[2], 0, 0, 1);
        glTranslatef(acen[0], acen[1], acen[2]);

        // --------------------------------------------------------
        // Setup Lighting
        glEnable(GL_LIGHTING);
        GLfloat ambientLight[4];
        ambientLight[0] = ambient_light[0];
        ambientLight[1] = ambient_light[1];
        ambientLight[2] = ambient_light[2];
        ambientLight[3] = ambient_light[3];
        GLfloat diffuseLight[4];
        diffuseLight[0] = diffuse_light[0];
        diffuseLight[1] = diffuse_light[1];
        diffuseLight[2] = diffuse_light[2];
        diffuseLight[3] = diffuse_light[3];
        GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat lightPos[] = { 0.0f, radius + 350.0f, (radius + 350.0f), 1.0f };
        //GLfloat  specref[]= { 1.0f, 1.0f, 1.0f, 1.0f};

        // Setup and enable light 0
        glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
        glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
        glEnable(GL_LIGHT0);

        // Enable color tracking
        //glEnable(GL_COLOR_MATERIAL);

        // Render Geometry
        glRotatef(rotation[0], 1, 0, 0);
        glRotatef(rotation[1], 0, 1, 0);
        glRotatef(rotation[2], 0, 0, 1);

        if (active_chunk == TXTR)
            model.set_active_texture(omni_selected_item);
        else
            model.set_active_texture(-1);
        if (omni.lod > -1 && omni.lod < model.GetLODCount()) {
            model.set_active_model(model.LOD(omni.lod));
        }

        model.Render(tex_ctrl, UseVBOs, active_chunk == SOBJ);

        glTranslatef(-acen[0], -acen[1], -acen[2]);

        if (active_chunk == SHLD)
            model.draw_shields();

        if (active_chunk == INSG)
            model.draw_insignia(omni.lod, omni, tex_ctrl.InsigniaTexture());

        glDisable(GL_TEXTURE_2D);

        draw_omnipoints();

        glDisable(GL_LIGHTING);

        if (draw_the_grid) {
            geom::vec3_t< float > grid_point = acen;
            if (omni_selected_list > -1 &&
                omni_selected_item >
                    -1) //active_chunk == GPNT || active_chunk == MPNT || active_chunk == DOCK || active_chunk == FUEL || active_chunk == GLOW || active_chunk == SPCL || active_chunk == TGUN || active_chunk == EYE || active_chunk == ACEN)
                grid_point =
                    omni.point[omni_selected_list][omni_selected_item].pos +
                    model.get_model_offset(
                        omni.point[omni_selected_list][omni_selected_item].model);
            geom::vec3_t< float > POFTranslate(geom::vec3_t< float >);
            draw_grid(POFTranslate(model.GetMinBounding()) + acen,
                      POFTranslate(model.GetMaxBounding()) + acen, grid_point);
        }
    }

    /*
	geom::vec3_t<float> V = get_eye_pos();
	geom::vec3_t<float> U = get_eye_uvec();
	geom::vec3_t<float> R = get_eye_rvec();
	geom::vec3_t<float> F = get_eye_fvec();

	wxPoint pt = ScreenToClient(wxGetMousePosition());
	geom::vec3_t<float> r = ray_cast(pt[0], pt[1]);
*/
    //	gr_debug->set_text(wxString::Format("Camera Position:%0.2f, %0.2f, %0.2f\nCamera Rvec:    %0.2f, %0.2f, %0.2f\nCamera Uvec:    %0.2f, %0.2f, %0.2f\nCamera Fvec:    %0.2f, %0.2f, %0.2f\n\n\nMouse Point Ray: %0.2f, %0.2f, %0.2f",V[0],V[1],V[2] ,R[0],R[1],R[2] ,U[0],U[1],U[2] ,F[0],F[1],F[2] ,r[0],r[1],r[2]));

    this->SwapBuffers();
    IsRendering = false;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::refresh_omni_points()
{
    //todo: add code for updateing omnipoints
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::draw_omnipoints()
{
    static geo_sphere sphere(3);

    if (omni.flags & OMNIPOINT_DONT_DRAW)
        return;

    glEnable(GL_BLEND);

    glBlendFunc(GL_ONE, GL_ONE);
    glDisable(GL_CULL_FACE);

    GLfloat ambientLight[4] = { 0.25f, 0.25f, 0.25f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);

    glDepthMask(GL_FALSE);

    unsigned int i;
    unsigned int j;

    if (gl_supports_vertex_buffer_objects()) {
        glBindBuffer(GL_ARRAY_BUFFER, omni_point_buffer.buffer);
        ERROR_CHECK;
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, omni_point_buffer.vertex_size, (void *)NULL);
        glNormalPointer(GL_FLOAT, omni_point_buffer.vertex_size,
                        (void *)((geom::vec3_t< float > *)NULL + 1));
    }

    for (i = 0; i < omni.point.size(); i++) {
        for (j = 0; j < omni.point[i].size(); j++) {
            color col = omni.unselected;
            if (i == (unsigned)omni_selected_list) {
                col = omni.selected_list;
                if (j == (unsigned)omni_selected_item)
                    col = omni.selected_item;
            }

            //invalid radius so it's ok if we set it to anyhting
            //and the rest of the code assumes a sane rad

            if (!(omni.flags & OMNIPOINT_RAD))
                omni.point[i][j].rad = model.get_avg_dimintion() / 61.80f;

            if (gl_supports_vertex_buffer_objects()) {
                glPushMatrix();

                geom::vec3_t< float > pnt = omni.point[i][j].pos +
                                            model.get_model_offset(
                                                omni.point[i][j].model);
                glTranslatef(pnt[0], pnt[1], pnt[2]);

                if (omni.flags & OMNIPOINT_ANY_PATH) {
                    //sphere.draw(omni.point[i][j].pos+model.get_model_offset(omni.point[i][j].model), model.get_avg_dimintion()/30.0f, 2, col*10);
                    float r = model.get_avg_dimintion() / 30.0f;
                    glScalef(r, r, r);
                    color col2 = col * 10;
                    glColor4ubv((GLubyte *)col2.col);
                    glDrawArrays(GL_TRIANGLES, 0, omni_point_buffer.n_verts);
                    glScalef(1.0f / r, 1.0f / r, 1.0f / r);
                }

                glColor4ubv((GLubyte *)col.col);

                glScalef(omni.point[i][j].rad, omni.point[i][j].rad,
                         omni.point[i][j].rad);
                //sphere.draw(omni.point[i][j].pos+model.get_model_offset(omni.point[i][j].model), omni.point[i][j].rad, 2, col);
                glDrawArrays(GL_TRIANGLES, 0, omni_point_buffer.n_verts);

                glPopMatrix();
            }
            else {
                sphere.draw(omni.point[i][j].pos +
                                model.get_model_offset(omni.point[i][j].model),
                            omni.point[i][j].rad, 2, col);
                if (omni.flags & OMNIPOINT_ANY_PATH)
                    sphere.draw(
                        omni.point[i][j].pos +
                            model.get_model_offset(omni.point[i][j].model),
                        model.get_avg_dimintion() / 30.0f, 2, col * 10);
            }
        }
    }

    if (gl_supports_vertex_buffer_objects()) {
        glColor4ubv((GLubyte *)color(255, 255, 255, 255).col);

        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        ERROR_CHECK;
    }

    GLfloat AmbientLight[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, AmbientLight);

    glLineWidth(2.5f);

    if (omni.flags & OMNIPOINT_ANY_PATH)
        for (i = 0; i < omni.point.size(); i++) {
            glBegin(GL_LINE_STRIP);
            for (j = 0; j < omni.point[i].size(); j++) {
                color col = omni.unselected;
                if (i == (unsigned)omni_selected_list) {
                    col = omni.selected_item;
                }
                col = col * 4.0f;
                glColor4ubv((GLubyte *)col.col);
                geom::vec3_t< float > v(
                    omni.point[i][j].pos +
                    model.get_model_offset(omni.point[i][j].model));
                glVertex3fv((GLfloat *)&(v));
            }
            if (omni.flags & OMNIPOINT_CLOSED_PATH) {
                color col = omni.unselected;
                if (i == (unsigned)omni_selected_list) {
                    col = omni.selected_item;
                }
                col = col * 4.0f;
                glColor4ubv((GLubyte *)col.col);
                geom::vec3_t< float > v(
                    omni.point[i][0].pos +
                    model.get_model_offset(omni.point[i][0].model));
                glVertex3fv((GLfloat *)&(v));
            }
            glEnd();
        }

    glDisable(GL_BLEND);
    glBegin(GL_LINES);

    if (omni.flags & OMNIPOINT_NORM)
        for (i = 0; i < omni.point.size(); i++) {
            for (j = 0; j < omni.point[i].size(); j++) {
                color col = omni.unselected;
                if (i == (unsigned)omni_selected_list) {
                    col = omni.selected_list;
                    if (j == (unsigned)omni_selected_item)
                        col = omni.selected_item;
                }
                glColor4ubv((GLubyte *)col.col);

                geom::vec3_t< float > v(
                    omni.point[i][j].pos +
                    model.get_model_offset(omni.point[i][j].model));
                glVertex3fv((GLfloat *)&(v));
                if (omni.flags & OMNIPOINT_COMMON_NORMAL) {
                    geom::vec3_t< float > vec(omni.point[i][0].norm *
                                              omni.point[i][0].rad);
                    vec = omni.point[i][j].pos +
                          model.get_model_offset(omni.point[i][j].model) +
                          vec * 2.5f;
                    glVertex3fv((GLfloat *)&(vec));
                }
                else {
                    geom::vec3_t< float > vec(omni.point[i][j].norm *
                                              omni.point[i][0].rad);
                    vec = omni.point[i][j].pos +
                          model.get_model_offset(omni.point[i][j].model) +
                          vec * 2.5f;
                    glVertex3fv((GLfloat *)&(vec));
                }
            }
        }

    glEnd();

    glColor4ubv((GLubyte *)color(255, 255, 255, 255).col);

    glDepthMask(GL_TRUE);

    glLineWidth(1.05f);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::draw_grid(geom::vec3_t< float > min, geom::vec3_t< float > max,
                          geom::vec3_t< float > point)
{
    ERROR_CHECK;
    int u, v, w;
    switch (UI_plane) {
    case XZ_PLANE:
        u = 0;
        v = 2;
        w = 1;
        break;
    case XY_PLANE:
        u = 0;
        v = 1;
        w = 2;
        break;
    case YZ_PLANE:
        u = 1;
        v = 2;
        w = 0;
        break;
    default:
        u = 0;
        v = 2;
        w = 1;
    }

    geom::vec3_t< float > pnt{};
    pnt[w] = point[w];

    glColor4ubv((GLubyte *)color(255, 255, 255, 255).col);

    //	float rad = geom::dist(get_eye_pos(), point);
    float rad = (max[0] - min[0] + max[1] - min[1] + max[2] - min[2]) / 3.0f;

    glLineWidth(1.1f);
    glBegin(GL_LINES);
    float i;

    float scale = pow(10.0f, int(log(std::fabs(rad))) / int(log(10.0f)) - 2);
    //how far the types of grid lines will be apart

    //make finest lines around the thing your editing
    float u_dir = point[u] / std::fabs(point[u]) * 0.5;
    float v_dir = point[v] / std::fabs(point[v]) * 0.5;
    float pu = int((point[u]) / scale + u_dir) * scale;
    float pv = int((point[v]) / scale + v_dir) * scale;
    for (i = -10; i < 11; i++) {
        pnt[u] = scale * i + pu;
        pnt[v] = scale * 10 + pv;
        glVertex3fv((GLfloat *)&pnt);
        pnt[u] = scale * i + pu;
        pnt[v] = scale * -10 + pv;
        glVertex3fv((GLfloat *)&pnt);

        pnt[v] = scale * i + pv;
        pnt[u] = scale * 10 + pu;
        glVertex3fv((GLfloat *)&pnt);
        pnt[v] = scale * i + pv;
        pnt[u] = scale * -10 + pu;
        glVertex3fv((GLfloat *)&pnt);
    }

    //make lines withing the bounding box

    scale *= 10.0f;

    glEnd();
    ERROR_CHECK;

    glLineWidth(2.1f);

    glBegin(GL_LINES);

    float min_u = int((min[u] - (1.0f)) / scale) * scale;
    float max_u = int((max[u] + (1.0f)) / scale) * scale;
    float min_v = int((min[v] - (1.0f)) / scale) * scale;
    float max_v = int((max[v] + (1.0f)) / scale) * scale;

    for (i = min_u; i <= max_u; i += scale) {
        pnt[u] = i;
        pnt[v] = max_v;
        glVertex3fv((GLfloat *)&pnt);
        pnt[u] = i;
        pnt[v] = min_v;
        glVertex3fv((GLfloat *)&pnt);
    }

    for (i = min_v; i <= max_v; i += scale) {
        pnt[v] = i;
        pnt[u] = max_u;
        glVertex3fv((GLfloat *)&pnt);
        pnt[v] = i;
        pnt[u] = min_u;
        glVertex3fv((GLfloat *)&pnt);
    }

    glEnd();

    ERROR_CHECK;

    glLineWidth(3.1f);

    glBegin(GL_LINES);

    scale *= 10;
    //make big lines
    for (i = -10; i < 11; i++) {
        pnt[u] = scale * i;
        pnt[v] = scale * 10;
        glVertex3fv((GLfloat *)&pnt);
        pnt[u] = scale * i;
        pnt[v] = scale * -10;
        glVertex3fv((GLfloat *)&pnt);

        pnt[v] = scale * i;
        pnt[u] = scale * 10;
        glVertex3fv((GLfloat *)&pnt);
        pnt[v] = scale * i;
        pnt[u] = scale * -10;
        glVertex3fv((GLfloat *)&pnt);
    }
    glEnd();
    ERROR_CHECK;
    glLineWidth(1.0f);
    ERROR_CHECK;
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::ray_pick(geom::vec3_t< float > point, geom::vec3_t< float > norm)
{
    int idx1 = -1;
    int idx2 = -1;
    float max_dist = FLT_MAX;
    for (unsigned int i = 0; i < omni.point.size(); i++) {
        for (unsigned int j = 0; j < omni.point[i].size(); j++) {
            float d = geom::signed_dist_to_ray(
                omni.point[i][j].pos +
                    model.get_model_offset(omni.point[i][j].model),
                point, norm);
            float rad = 0.0f;
            if (omni.flags &
                OMNIPOINT_ANY_PATH) //paths can have rediculusly huge radius's
                rad = log(omni.point[i][j].rad) + 1.0f;
            else
                rad = omni.point[i][j].rad;
            if (d < rad && d < max_dist) {
                max_dist = d;
                idx1 = i;
                idx2 = j;
            }
        }
    }
    if (idx1 > -1 && idx2 > -1) {
        set_selected_omni_points(idx1, idx2);
        wxCommandEvent commandEvent(OMNIPOINT_RAY_PICKED, GetId());
        GetEventHandler()->ProcessEvent(commandEvent);
        Render();
    }
}

void
wxGL_PMFCanvas::ray_cast(int mx, int my, geom::vec3_t< float > &start,
                         geom::vec3_t< float > &dir)
{
    wxSize size = GetClientSize();

    float x = float(mx);
    float y = float(size.y - my);

    double M[16], P[16];
    int v[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, M);
    glGetDoublev(GL_PROJECTION_MATRIX, P);
    glGetIntegerv(GL_VIEWPORT, v);

    double ret[3];
    gluUnProject(x, y, 0.0f, M, P, v, &ret[0], &ret[1], &ret[2]);
    start[0] = ret[0];
    start[1] = ret[1];
    start[2] = ret[2];
    gluUnProject(x, y, 1.0f, M, P, v, &ret[0], &ret[1], &ret[2]);
    dir[0] = ret[0];
    dir[1] = ret[1];
    dir[2] = ret[2];

    dir = geom::unit_from(dir - start);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::on_click(wxMouseEvent &event)
{
    geom::vec3_t< float > ray_start{}, ray_dir{};
    ray_cast(event.GetX(), event.GetY(), ray_start, ray_dir);
    ray_pick(ray_start, ray_dir);
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

void
wxGL_PMFCanvas::OnMouseEvt(wxMouseEvent &event)
{
    bool update_omnipoints = false;

    if (event.Leaving() || event.ButtonUp()) {
        mainpanel->control_panel->push_undo();
    }

    //if(!event.Leaving()){
    //	if(this != FindFocus()){
    //		previus_focus = FindFocus();
    //		SetFocus();
    //	}
    //}else{
    //	if(previus_focus)previus_focus->SetFocus();
    //}

    if (!model.GetSOBJCount()) {
        event.Skip();
        return;
    }

    //glsz
    if (event.GetEventType() == wxEVT_LEFT_DOWN ||
        event.GetEventType() == wxEVT_RIGHT_DOWN) {
        mouse_start = wxPoint(event.GetX(), event.GetY());
    }
    else if (event.GetEventType() == wxEVT_MOTION && event.Dragging()) {
        //########################start mouse movement code########################//
        if (event.m_controlDown) {
            //------------------------start omnipoint code------------------------//
            //if control is down we move the selected omnipoint
            if (omni.point.size() > 0 && omni_selected_list > -1 &&
                omni_selected_list < (int)omni.point.size() &&
                omni_selected_item > -1 &&
                omni_selected_item < (int)omni.point[omni_selected_list].size()) {
                //but only if we have omnipoints and our selected coords are valid

                omnipoint &point =
                    omni.point[omni_selected_list][omni_selected_item];

                double M[16], P[16];
                int v[4];
                glGetDoublev(GL_MODELVIEW_MATRIX, M);
                glGetDoublev(GL_PROJECTION_MATRIX, P);
                glGetIntegerv(GL_VIEWPORT, v);

                geom::vec3_t< float > start{};
                geom::vec3_t< float > start_dir{};
                geom::vec3_t< float > end{};
                geom::vec3_t< float > end_dir{};

                ray_cast(event.GetX(), event.GetY(), end, end_dir);
                ray_cast(mouse_start.x, mouse_start.y, start, start_dir);

                geom::vec3_t< float > global_point = point.pos +
                                                     model.get_model_offset(
                                                         point.model);

                bool s = true, s2 = true;

                geom::vec3_t< float > delta{ 0, 0, 0 };

                if (event.m_leftDown) {
                    delta = filter_movement_delta(
                        geom::intersect(global_point, get_movement_plane_norm(),
                                        end, end_dir, &s) -
                        geom::intersect(global_point, get_movement_plane_norm(),
                                        start, start_dir, &s2));
                    //if left button is down we move along x and y
                }
                else if (event.m_rightDown) {
                    //if right is down we move along y
                    delta = geom::closest_on_first_line(global_point,
                                                        get_movement_plane_norm(),
                                                        end, end_dir) -
                            geom::closest_on_first_line(global_point,
                                                        get_movement_plane_norm(),
                                                        start, start_dir);
                }
                if (s && s2 && delta != geom::vec3_t< float >{}) {
                    point.pos = point.pos + delta;
                    update_omnipoints = true;
                }
            }
            //------------------------end omnipoint code------------------------//
        }
        else if (event.m_altDown) {
            //------------------------start transform code------------------------//
            if (event.m_leftDown) {
                //if left button is down we move along x and y
                bool s = true, s2 = true;
                geom::vec3_t< float > start{};
                geom::vec3_t< float > start_dir{};
                geom::vec3_t< float > end{};
                geom::vec3_t< float > end_dir{};

                ray_cast(event.GetX(), event.GetY(), end, end_dir);
                ray_cast(mouse_start.x, mouse_start.y, start, start_dir);

                // XXX: Should this have a value?
                geom::vec3_t< float > global_point = geom::vec3_t< float >{};
                geom::vec3_t< float > delta{};

                delta = filter_movement_delta(
                    geom::intersect(global_point, get_movement_plane_norm(), end,
                                    end_dir, &s) -
                    geom::intersect(global_point, get_movement_plane_norm(),
                                    start, start_dir, &s2));
                if (s && s2 && delta != geom::vec3_t< float >{}) {
                    mainpanel->control_panel->transform(
                        geom::identity_mat3< float >(), delta);
                }
            }
            else if (event.m_rightDown) {
                //if right is down we rotate about z
                float angle = (mouse_start.y - event.GetY());
                geom::transform_t transform = geom::basis_to_x_axis(
                    get_movement_plane_norm());
                if (angle) {
                    mainpanel->control_panel->transform(
                        boost::qvm::inverse(transform) *
                            geom::rotation_about_x(angle) * transform,
                        geom::vec3_t< float >{});
                }
            }
            //------------------------end transform code------------------------//
        }
        else {
            //++++++++++++++++++++++++start view code++++++++++++++++++++++++//
            if (!event.m_shiftDown) {
                //if shift is not down we rotate
                if (event.m_leftDown) {
                    //we rotate about x and y when the left button is down
                    rotation[1] -= (mouse_start.x - event.GetX());
                    rotation[0] -= (mouse_start.y - event.GetY());
                }
                else {
                    //we rotate about z when the right is down
                    rotation[2] -= (mouse_start.y - event.GetY());
                }
            }
            else {
                //if shift is down them we move the position
                if (event.m_leftDown) {
                    //we move x and y when the left is down
                    position[0] -= model.SOBJ(0).radius *
                                   (float(mouse_start.x - event.GetX()) / 100.0);
                    position[1] += model.SOBJ(0).radius *
                                   (float(mouse_start.y - event.GetY()) / 100.0);
                }
                else {
                    //we move along z when the right is down
                    position[2] -= model.SOBJ(0).radius *
                                   (float(mouse_start.y - event.GetY()) / 100.0);
                }
            }
            //++++++++++++++++++++++++end view code++++++++++++++++++++++++//
        }
        mouse_start = wxPoint(event.GetX(), event.GetY());
        Render();
        //########################end mouse movement code########################//
    }

    if (event.GetEventType() == wxEVT_MOUSEWHEEL) {
        //************************start scroll code************************//
        if (event.m_controlDown) {
            //------------------------start omnipoint code------------------------//
            //if control is down we scale the selected omnipoint
            if (omni.flags & OMNIPOINT_RAD && omni.point.size() > 0 &&
                omni_selected_list > -1 &&
                omni_selected_list < (int)omni.point.size() &&
                omni_selected_item > -1 &&
                omni_selected_item < (int)omni.point[omni_selected_list].size()) {
                //if the omnipoint has a radius
                //and the coords are valid
                if (omni.point[omni_selected_list][omni_selected_item].rad <
                    0.000001)
                    omni.point[omni_selected_list][omni_selected_item].rad =
                        model.get_avg_dimintion() / 61.80f;
                if (event.GetWheelRotation() > 0)
                    omni.point[omni_selected_list][omni_selected_item].rad *=
                        float(event.GetWheelRotation() / event.GetWheelDelta()) *
                        1.15;
                else
                    omni.point[omni_selected_list][omni_selected_item].rad /=
                        float(-event.GetWheelRotation() / event.GetWheelDelta()) *
                        1.15;

                update_omnipoints = true;
            }
            //------------------------end omnipoint code------------------------//
        }
        else if (event.m_altDown) {
            //------------------------start transform code------------------------//
            float scale;
            if (event.GetWheelRotation() > 0) {
                scale = float(event.GetWheelRotation() / event.GetWheelDelta()) *
                        1.15;
            }
            else {
                scale = 1 / (float(-event.GetWheelRotation() /
                                   event.GetWheelDelta()) *
                             1.15);
            }
            geom::transform_t transform = geom::identity_mat3< float >();
            for (int i = 0; i < 3; i++) {
                transform.a[i][i] = scale;
            }
            if (scale != 1.0f) {
                mainpanel->control_panel->transform(transform,
                                                    geom::vec3_t< float >{});
            }
            //------------------------end transform code------------------------//
        }
        else {
            //++++++++++++++++++++++++start view code++++++++++++++++++++++++//
            position[2] -= float(event.GetWheelRotation() /
                                 event.GetWheelDelta()) *
                           position[2] / 50.0f;
            //++++++++++++++++++++++++end view code++++++++++++++++++++++++//
        }
        //************************end scroll code************************//
        Render();
    }
    else
        event.Skip();

    if (update_omnipoints) {
        mainpanel->control_panel->set_omnipoints(omni);
        set_omnipoints(mainpanel->control_panel->get_omnipoints());
    }
    //	Render();
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

BEGIN_EVENT_TABLE(wxGL_PMFCanvas, wxGLCanvas)
EVT_PAINT(wxGL_PMFCanvas::OnPaint)
EVT_SIZE(wxGL_PMFCanvas::OnSize)
//EVT_CLOSE(wxGL_PMFCanvas::OnClose)
EVT_MOUSE_EVENTS(wxGL_PMFCanvas::OnMouseEvt)
EVT_LEFT_DCLICK(wxGL_PMFCanvas::on_click)
END_EVENT_TABLE();
