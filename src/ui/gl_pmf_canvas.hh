// -*- mode: c++; -*-
#pragma once

#include "ui/omnipoints.hh"
#include "app/pcs2.hh"
#include "geometry/matrix.hh"
#include "ui/debug_window.hh"
#include <wx/glcanvas.h>
#include <wx/clipbrd.h>

enum movement_plane { XZ_PLANE, XY_PLANE, YZ_PLANE };
enum AXIS { X_AXIS = 0, Y_AXIS = 1, Z_AXIS = 2 };
enum projection_mode { PROJ_ORTHO, PROJ_PERSP };

class main_panel;

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

class wxGL_PMFCanvas : public wxGLCanvas
{
    wxString vendor;
    wxString renderer;
    wxString version;

protected:
    DECLARE_EVENT_TABLE()

private:
    float ambient_light[4];
    float diffuse_light[4];

    //omnipoint stuff
    omnipoints omni;
    int omni_selected_list;
    int omni_selected_item;
    CHUNK active_chunk;
    void refresh_omni_points(); //when ever omnipoint data

    //gets changed this gets called to update what is displayed
    bool UseVBOs;
    ogl_vertex_buffer omni_point_buffer; //vertex buffer with geosphere in it

    // editor data
    pof::model::model_t &model;

    //wxSize glsz;
    wxWindow *previus_focus;

    // mouse data
    wxPoint mouse_start;
    bool kShiftdown;

    // Texture manager
    TextureControl tex_ctrl;
    bool FreezeRender, IsRendering;

    main_panel *mainpanel;

    debug_window *gr_debug;

    void draw_omnipoints();

    movement_plane UI_plane;
    bool free_axis[3];
    projection_mode proj_mode;
    bool draw_the_grid;

    wxGLContext *m_context;
    bool m_opengl_init;

    void opengl_init();

    geom::vec3_t< float > get_movement_plane_norm()
    {
        switch (UI_plane) {
        case XZ_PLANE:
            return geom::vec3_t< float >{ 0, 1, 0 };
        case XY_PLANE:
            return geom::vec3_t< float >{ 0, 0, 1 };
        case YZ_PLANE:
            return geom::vec3_t< float >{ 1, 0, 0 };
        default:
            return geom::vec3_t< float >{ 0, 1, 0 };
        }
    }
    geom::vec3_t< float > filter_movement_delta(geom::vec3_t< float > in)
    {
        return geom::vec3_t< float >{ free_axis[X_AXIS] ? in[0] : 0.0f,
                                      free_axis[Y_AXIS] ? in[1] : 0.0f,
                                      free_axis[Z_AXIS] ? in[2] : 0.0f };
    }

    void draw_grid(geom::vec3_t< float > min, geom::vec3_t< float > max,
                   geom::vec3_t< float > point);

public:
    //omnipoint stuff
    void set_omnipoints(const omnipoints &Omni)
    {
        omni = Omni;
        refresh_omni_points();
    };
    const omnipoints &get_omnipoints() { return omni; };
    void set_selected_omni_points(int row, int item)
    {
        omni_selected_list = row;
        omni_selected_item = item;
        refresh_omni_points();
    };
    void get_selected_omni_points(int &row, int &item)
    {
        row = omni_selected_list;
        item = omni_selected_item;
    };

    void set_active_chunk(CHUNK type) { active_chunk = type; }
    CHUNK get_active_chunk() { return active_chunk; }

    //pickes an omnipoint from the provided ray
    void ray_pick(geom::vec3_t< float > point, geom::vec3_t< float > norm);

    //makes a ray from the on screen coords
    void ray_cast(int mx, int my, geom::vec3_t< float > &start,
                  geom::vec3_t< float > &dir);

    wxGL_PMFCanvas(wxWindow *parent, main_panel *main, int id, wxPoint pos,
                   wxSize sz, pof::model::model_t &ship, int *attriblist);

    void Render();
    virtual void OnMouseEvt(wxMouseEvent &event);
    void on_click(wxMouseEvent &event);
    void Init();
    void Reinit(bool should_reset_view);
    void reset_view();

    void reload_textures();
    std::string get_texture_filename(int idx, Texture_Type type = TC_TEXTURE)
    {
        return tex_ctrl.get_texture_filename(idx, type);
    }

    void OnPaint(wxPaintEvent &event)
    {
        event.Skip();
        Render();
    }

    virtual void OnSize(wxSizeEvent &event);
    virtual bool Destroy();

    // render data
    geom::vec3_t< float > position{}, rotation{};

    friend class main_panel; //again? o_0 I thought friends were the enemy

    void projection_matrix(float fovy, float aspect, float zNear, float zFar);

    void set_ambient_light(unsigned char r, unsigned char g, unsigned char b)
    {
        ambient_light[0] = float(r) / 255.0f;
        ambient_light[1] = float(g) / 255.0f;
        ambient_light[2] = float(b) / 255.0f;
    }
    void set_diffuse_light(unsigned char r, unsigned char g, unsigned char b)
    {
        diffuse_light[0] = float(r) / 255.0f;
        diffuse_light[1] = float(g) / 255.0f;
        diffuse_light[2] = float(b) / 255.0f;
    }

    void set_movement_plane(movement_plane pl)
    {
        UI_plane = pl;
        Render();
    };
    void set_axis_lock(AXIS a, bool free)
    {
        free_axis[a] = free;
        Render();
    };

    void set_projection_mode(projection_mode p)
    {
        proj_mode = p;
        Render();
    };
    void set_draw_grid(bool g)
    {
        draw_the_grid = g;
        Render();
    };
    void set_eye_angles(const geom::vec3_t< float > &angs)
    {
        rotation = angs;
        Render();
    }
    void set_eye_position(const geom::vec3_t< float > &pos)
    {
        position = pos;
        Render();
    }

    void display_OGL_info()
    {
        wxString info = wxString::Format(
            _("OpenGL Version is \"%s\"\nVendor is \"%s\"\nRenderer is \"%s\""),
            version.c_str(), vendor.c_str(), renderer.c_str());
        wxMessageBox(
            info +
                _("\n\nThis information has been copied to the clipboard for your convenience"),
            _("OpenGL Info"));
        if (wxTheClipboard->Open()) {
            wxTextDataObject *obj = new wxTextDataObject(info);
            // takes ownership
            wxTheClipboard->SetData(obj);
            wxTheClipboard->Close();
        }
    }

    geom::vec3_t< float > get_eye_pos()
    {
        geom::matrix4x4_t M;
        glGetFloatv(GL_MODELVIEW_MATRIX, M[0]);
        M.invert();
        return M * geom::vec3_t< float >{ 0, 0, 0 };
    }

    geom::vec3_t< float > get_eye_rvec()
    {
        geom::matrix4x4_t M;
        glGetFloatv(GL_MODELVIEW_MATRIX, M[0]);
        M.invert();
        geom::vec3_t< float > v = M.multiply_rot(
            geom::vec3_t< float >{ 1, 0, 0 });
        return v;
    }

    geom::vec3_t< float > get_eye_uvec()
    {
        geom::matrix4x4_t M;
        glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat *)(M[0]));
        M.invert();
        geom::vec3_t< float > v = M.multiply_rot(
            geom::vec3_t< float >{ 0, 1, 0 });
        return v;
    }

    geom::vec3_t< float > get_eye_fvec()
    {
        geom::matrix4x4_t M;
        glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat *)(M[0]));
        M.invert();
        geom::vec3_t< float > v = M.multiply_rot(
            geom::vec3_t< float >{ 0, 0, 1 });
        return v;
    }

    geom::matrix4x4_t get_eye_matrix()
    {
        geom::matrix4x4_t M, R;
        glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat *)(M[0]));
        M.invert();
        R.set_right(M.multiply_rot(geom::vec3_t< float >{ 1, 0, 0 }));
        R.set_up(M.multiply_rot(geom::vec3_t< float >{ 0, 1, 0 }));
        R.set_forward(M.multiply_rot(geom::vec3_t< float >{ 0, 0, 1 }));
        R.set_position(M * geom::vec3_t< float >{ 0, 0, 0 });
        R(3, 3) = 1;
        return R;
    }

    geom::matrix4x4_t get_eye_rotation_matrix()
    {
        geom::matrix4x4_t M, R;
        glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat *)(M[0]));
        //	M.invert();
        R.set_right(M.multiply_rot(geom::vec3_t< float >{ 1, 0, 0 }));
        R.set_up(M.multiply_rot(geom::vec3_t< float >{ 0, 1, 0 }));
        R.set_forward(M.multiply_rot(geom::vec3_t< float >{ 0, 0, 1 }));
        R(3, 3) = 1;
        return R;
    }
};
