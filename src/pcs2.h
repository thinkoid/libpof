//****************************************************************************
//	pcs2.h
//	POF Constructor Suite 2 main header
//
//****************************************************************************

#if !defined(_pcs2_h_)
#define _pcs2_h_

#include "GLee.h"

#include <wx/wx.h>
#include <wx/setup.h>
#include <wx/listctrl.h>
#include <wx/thread.h>

#include <wx/glcanvas.h>
#include <wx/config.h>
#include <wx/confbase.h>
#include <wx/fileconf.h>
#include <wx/progdlg.h>
#include <wx/filename.h>
#include <wx/docview.h>

#include "fmt/format.h"

#include "wxPCSPref.h"
#include "pcs_file.h"
#include "tex_ctrl.h"
#include "main_panel.h"
#include "wxGL_PMFCanvas.h"

#ifdef UNIX
#define CONFIG_FILE _("/.pcs2")
#else
#define CONFIG_FILE _("\\pcs2.ini")
#endif

// only uncomment the following for actual releases
//#define PUBLIC_RELEASE

extern wxString PCS2_VERSION;
extern wxString PCS2_COMP_VERSION;
extern wxString _BUILD_TIME_;
extern wxString PCS2_SUPPORTED_FORMATS;
// some shortcuts
#define ADD_TOOL(id, bmp, tooltip, help)                                         \
    toolBar->AddTool(id, tooltip, bmp, wxNullBitmap, wxITEM_NORMAL, tooltip,     \
                     help, NULL)

#define ADD_TOGGLE_TOOL(id, bmp, tooltip, help)                                  \
    toolBar->AddCheckTool(id, tooltip, bmp, wxNullBitmap, tooltip, help, NULL)

#define ADD_RADIO_TOOL(id, label, bmp, tooltip, help)                            \
    toolBar->AddRadioTool(id, label, bmp, wxNullBitmap, tooltip, help, NULL)

#define MIN(a, b) ((a < b) ? a : b)

#define MAX(a, b) ((a > b) ? a : b)

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

struct file_context
// this is how we handle having multiple files open - multiple contexts
{
    std::string filename;
    std::string path;
    PCS_Model mdata;
};

// globals are lazy, but just about the only tenable manner
extern std::vector< file_context > model_files;
extern int current_model_file;
extern wxConfig *config;
//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

class PCS2_MainWindow;

class PCS2_App : public wxApp
{
    PCS2_MainWindow *myframe;
    //makeing it the derived class allows us to use any public functions
    //of the derived class, and has no drawback that I can see.

public:
    // -------------- Initialization Function --------------
    virtual bool OnInit();
    virtual int OnExit();

    PCS2_MainWindow *get_main_window() { return myframe; };
};

DECLARE_APP(PCS2_App)

//a little useful utility function
inline PCS2_MainWindow *
get_main_window()
{
    return wxGetApp().get_main_window();
}

//+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

class main_panel;

class PCS2_MainWindow : public wxFrame
{
protected:
    DECLARE_EVENT_TABLE()

private:
    wxStatusBar *mystatus;
    wxToolBar *toolBar;
    wxMenuBar *mymenu;
    wxMenu *m_pFileMenu;
    wxMenu *m_pFileHistoryMenu;
    wxFileHistory file_history;

    main_panel *mypanel;
    std::string loaded_file;
    //		wxPanel*central; //temporary

    wxProgressDialog *threaded_prog_bar;
    int threaded_prog_bar_readers;
    bool should_delete_threaded_prog_bar;
    bool UseThreadedProgBar;

    void InitMenu();

    void update_color_options();

public:
    PCS2_MainWindow();
    void load_file(wxString filename, bool skipProgdlg = false);

    // progress bar events
    void save_progbar_start(wxAsyncProgressStartEvt &event);
    void save_progbar_update(wxAsyncProgressUpdateEvt &event);
    void save_progbar_end(wxAsyncProgressEndEvt &event);

    // events
    void File_Menu_New(wxCommandEvent &event);
    void File_Menu_Quit(wxCommandEvent &event) { Close(true); }
    void File_Menu_Open(wxCommandEvent &event);
    void File_Menu_Save(wxCommandEvent &event);
    void File_Menu_History_Open(wxCommandEvent &event);
    void on_global_import(wxCommandEvent &event);

    void Options_Menu_Preferences(wxCommandEvent &event);
    void Options_Menu_GL_info(wxCommandEvent &event);

    void Toolbar_Move_Left(wxCommandEvent &event);
    void Toolbar_Move_Right(wxCommandEvent &event);
    void Toolbar_Move_Up(wxCommandEvent &event);
    void Toolbar_Move_Down(wxCommandEvent &event);
    void Toolbar_Move_Zin(wxCommandEvent &event);
    void Toolbar_Move_Zout(wxCommandEvent &event);

    void Toolbar_Rotate_XCC(wxCommandEvent &event);
    void Toolbar_Rotate_XC(wxCommandEvent &event);
    void Toolbar_Rotate_YCC(wxCommandEvent &event);
    void Toolbar_Rotate_YC(wxCommandEvent &event);
    void Toolbar_Rotate_ZCC(wxCommandEvent &event);
    void Toolbar_Rotate_Zc(wxCommandEvent &event);

    void menu_set_view(wxCommandEvent &event);

    void on_undo(wxCommandEvent &event);
    void on_redo(wxCommandEvent &event);
    void on_undo_enable(bool enable = true);
    void on_redo_enable(bool enable = true);
    void on_import(wxCommandEvent &event);

    void Toolbar_plane_changed(wxCommandEvent &event);
    void Toolbar_axis_changed(wxCommandEvent &event);

    void Toolbar_projection_changed(wxCommandEvent &event);

    void Toolbar_grid_changed(wxCommandEvent &event);

    void Toolbar_OnTextured(wxCommandEvent &event);
    void Toolbar_OnWireframe(wxCommandEvent &event);
    void Toolbar_OnSolid(wxCommandEvent &event);
    virtual void OnClose(wxCloseEvent &event);

    void menu_data_new_list(wxCommandEvent &event);
    void menu_data_new_item(wxCommandEvent &event);
    void menu_data_copy_list(wxCommandEvent &event);
    void menu_data_copy_item(wxCommandEvent &event);
    void menu_data_delete_list(wxCommandEvent &event);
    void menu_data_delete_item(wxCommandEvent &event);
    void menu_data_increment_list(wxCommandEvent &event);
    void menu_data_decrement_list(wxCommandEvent &event);
    void menu_data_increment_item(wxCommandEvent &event);
    void menu_data_decrement_item(wxCommandEvent &event);
    void menu_data_purgebspcache(wxCommandEvent &event);
    void menu_data_smoothingcaclc(wxCommandEvent &event);

    //returns a list of all subobject names in order
    PCS_Model &get_model();

    //returns a list of all subobject names in order
    void get_model_list(std::vector< std::string > &);

    //returns a list of all path names in order
    void get_path_list(std::vector< std::string > &);

    //returns a list of all subsystem names in order
    void get_subsystem_list(std::vector< std::string > &);

    // puts a title "" will result in "PCS2_VERSION (__DATE__ __TIME__)" a filename will result in "Filename - PCS2_VERSION (__DATE__ __TIME__)"
    void putTitle(wxString filename);

    void startRender();
};

#endif //_pcs2_h_
