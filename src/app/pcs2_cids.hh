//****************************************************************************
//	pcs2_CIDs.h
//	POF Constructor Suite 2 main header
//	Control IDs
//****************************************************************************

#if !defined(_pcs2_cids_h_)
#define _pcs2_cids_h_
#include <wx/wx.h>
#include <wx/setup.h>
enum {
    // ---------------------------- MainPanel/MainWindow/Renderer ----------------------------
    // menu/toolbar
    // Stock items:
    // File menu.
    PCS2_MFILE_NEW = wxID_NEW,
    PCS2_MFILE_OPEN = wxID_OPEN,
    PCS2_MFILE_SAVE = wxID_SAVE,
    PCS2_MFILE_SAVEAS = wxID_SAVEAS,
    PCS2_MFILE_CLOSE = wxID_CLOSE,
    PCS2_MFILE_QUIT = wxID_EXIT,

    // Edit menu tabs
    PCS2_EDIT_UNDO = wxID_UNDO,
    PCS2_EDIT_REDO = wxID_REDO,

    // Options menu tabs
    PCS2_MOPT_PREF = wxID_PREFERENCES,

    // Without stock items:
    PCS2_MFILE_IMPORT = wxID_HIGHEST,

    // open file tabs
    PCS2_MFLIST_ONE,
    PCS2_MFLIST_TWO,
    PCS2_MFLIST_THREE,
    PCS2_MFLIST_FOUR,
    PCS2_MFLIST_FIVE,
    PCS2_MFLIST_SIX,
    PCS2_MFLIST_SEVEN,
    PCS2_MFLIST_EIGHT,
    PCS2_MFLIST_NINE,
    PCS2_MFLIST_TEN,

    //view menu
    PCS2_MVIEW_TOP,
    PCS2_MVIEW_BOTTOM,
    PCS2_MVIEW_LEFT,
    PCS2_MVIEW_RIGHT,
    PCS2_MVIEW_FRONT,
    PCS2_MVIEW_BACK,
    PCS2_MVIEW_RESET,

    // Edit menu tabs
    PCS2_EDIT_GEOIMPORT,

    // Options menu tabs
    PCS2_MOPT_GL_VERS,

    //Data menu
    PCS2_MDATA_ADD_LIST,
    PCS2_MDATA_ADD_ITEM,
    PCS2_MDATA_COPY_LIST,
    PCS2_MDATA_COPY_ITEM,
    PCS2_MDATA_DELETE_LIST,
    PCS2_MDATA_DELETE_ITEM,
    PCS2_MDATA_UP_LIST,
    PCS2_MDATA_DOWN_LIST,
    PCS2_MDATA_UP_ITEM,
    PCS2_MDATA_DOWN_ITEM,
    PCS2_MDATA_PURGEBSPCACHE,
    PCS2_MDATA_SMOOTHINGCALC,

    // editor tabs
    PCS2_TBCTRL_MLEFT,
    PCS2_TBCTRL_MRIGHT,
    PCS2_TBCTRL_MUP,
    PCS2_TBCTRL_MDOWN,
    PCS2_TBCTRL_ZIN,
    PCS2_TBCTRL_ZOUT,

    PCS2_TBCTRL_RLeft,
    PCS2_TBCTRL_RRight,
    PCS2_TBCTRL_Rup,
    PCS2_TBCTRL_Rdown,
    PCS2_TBCTRL_RCLeft,
    PCS2_TBCTRL_RCRight,

    PCS2_TBCTRL_XZ_PLANE,
    PCS2_TBCTRL_XY_PLANE,
    PCS2_TBCTRL_YZ_PLANE,

    PCS2_TBCTRL_PROJ_ORTHO,
    PCS2_TBCTRL_PROJ_PERSP,

    PCS2_TBCTRL_LOCK_X,
    PCS2_TBCTRL_LOCK_Y,
    PCS2_TBCTRL_LOCK_Z,

    PCS2_TBCTRL_GRID,

    PCS2_TBCTRL_WIREFRAME,
    PCS2_TBCTRL_SOLID,
    PCS2_TBCTRL_TEXTURED,

    // controls
    PCS2_CTRL_TREE,
    PCS2_CTRL_STATUS,
    PCS2_CTRL_GLCAN,

    /*	PCS2_CTRL_TXTRL,

	// editor windows
	PCS2_EDITOR_GEO,
*/

    // timers
    PCS2_TIMER_GLDRAW,

    //graphics debug window
    GR_DEBUG_WINDOW,

    // -------------------------------- Array ctrl --------------------------------

    ARRAY_SELECT,
    ARRAY_BUTTON_NEW,
    ARRAY_BUTTON_COPY,
    ARRAY_BUTTON_DELETE,
    ARRAY_LIST, //this is the window ID of high level array controls,
    //that is, an array control which represents and array of arrays
    ARRAY_ITEM, //this identifies a low level array control,
    //that is, an array of data

    // -------------------------------- MainPanel --------------------------------

    MAIN_PANEL_LOAD_CHUNK_BTN,
    MAIN_PANEL_SAVE_CHUNK_BTN,
    MAIN_PANEL_TRANSFORM_CHUNK_BTN,

    // -------------------------------- Progress Dialogs --------------------------------
    OPEN_FILE_PROGRESS_MESSAGER,
    SAVE_FILE_PROGRESS_MESSAGER,
    LOAD_TEXTURE_PROGRESS_MESSAGER,
    OPEN_IMPORT_PROGRESS_MESSAGER,

    // -------------------------------- misc editor stuff --------------------------------

    PATH_AUTO_GEN,
    WPN_CONVERGENCE,
    INSG_PROJECT,

    //convergence calculator
    CHECK_X,
    CHECK_Y,
    CHECK_Z,
    CHECK_THIS_ONLY,
    CONVERGE_POINT,
    CONVERGE_OK,
    CONVERGE_CANCEL,

    //MOI calculator
    MOI_CALC_btn,

    //BSP rendering
    BSP_DRAW,

    // Button for generic control with a button.
    BUTTON_CTRL_BUTTON,

    //suggest button for suggest string control
    STRING_SUGGEST,

    //reload textures
    TXTR_RELOAD,
    TXTR_EXT_OPEN,

    //copy/delete selected subobject
    SOBJ_BUTTON_CPY,
    SOBJ_BUTTON_DEL,

    // -------------------------------- wxPCSPref --------------------------------

    PCS2_PREF_LBOX,
    PCS2_PREF_TADD,
    PCS2_PREF_TEDIT,
    PCS2_PREF_TDELE,
    PCS2_PREF_TSAVE, // saves changes on one you're editing
    PCS2_PREF_TBROWSE, // open a directory browser
    PCS2_PREF_TCTRL,

    PCS2_PREF_DEF_COL_BTN,
    PCS2_PREF_AMB_COL_BTN,

    PCS2_PREF_COL_OP_BTN,

    PCS2_PREF_CSFTXT,

    PCS2_PREF_TMPD_TXT,
    PCS2_PREF_TMPD_BTN,
    PCS2_PREF_CKBX_VBO,
    PCS2_PREF_CKBX_GFILT,

    // Collada options
    PCS2_PREF_CKBX_HELPERS,
    PCS2_PREF_CKBX_PROPS_AS_HELPERS,
    PCS2_PREF_CKBX_DAE_MIRROR_X,
    PCS2_PREF_CKBX_DAE_MIRROR_Y,
    PCS2_PREF_CKBX_DAE_MIRROR_Z,

    // -------------------------------- color options --------------------------------

    COLOP_DLG,

    COLOP_UNSEL,
    COLOP_SEL_L,
    COLOP_SEL_I,

    // -------------------------------- pe_header --------------------------------
    PE_HEAD_ACENX,
    PE_HEAD_ACENY,
    PE_HEAD_ACENZ,

    PE_HEAD_MAXX,
    PE_HEAD_MAXY,
    PE_HEAD_MAXZ,

    PE_HEAD_MINX,
    PE_HEAD_MINY,
    PE_HEAD_MINZ,

    PE_HEAD_MASSX,
    PE_HEAD_MASSY,
    PE_HEAD_MASSZ,

    PE_HEAD_MASS,
    PE_HEAD_RADIUS,

    PE_HEAD_DETL,
    PE_HEAD_DETA,
    PE_HEAD_DETD,

    PE_HEAD_DEBL,
    PE_HEAD_DEBA,
    PE_HEAD_DEBD,

    PE_HEAD_CROL,
    PE_HEAD_CROA,
    PE_HEAD_CROD,

    PE_HEAD_EYEL,
    PE_HEAD_EYEA,
    PE_HEAD_EYED,

    PE_HEAD_MOI00,
    PE_HEAD_MOI01,
    PE_HEAD_MOI02,
    PE_HEAD_MOI10,
    PE_HEAD_MOI11,
    PE_HEAD_MOI12,
    PE_HEAD_MOI20,
    PE_HEAD_MOI21,
    PE_HEAD_MOI22,
};

BEGIN_DECLARE_EVENT_TYPES()
DECLARE_LOCAL_EVENT_TYPE(ARRAY_NEW, -1)
DECLARE_LOCAL_EVENT_TYPE(ARRAY_CPY, -1)
DECLARE_LOCAL_EVENT_TYPE(ARRAY_DEL, -1)
DECLARE_LOCAL_EVENT_TYPE(ARRAY_INCREMENT, -1)
DECLARE_LOCAL_EVENT_TYPE(ARRAY_DECREMENT, -1)
DECLARE_LOCAL_EVENT_TYPE(COMBO_CLICKED, -1)
DECLARE_LOCAL_EVENT_TYPE(EDIT_DONE, -1)
DECLARE_LOCAL_EVENT_TYPE(DATA_SELECTION_CHANGED, -1)
DECLARE_LOCAL_EVENT_TYPE(BSP_RENDER_CHANGE, -1)
DECLARE_LOCAL_EVENT_TYPE(OMNIPOINT_RAY_PICKED, -1)
DECLARE_LOCAL_EVENT_TYPE(wxEVT_REBUILD_TREE, -1)
DECLARE_LOCAL_EVENT_TYPE(SUBOBJECT_UPDATE, -1)
DECLARE_LOCAL_EVENT_TYPE(UNDO_ENABLE, -1)
DECLARE_LOCAL_EVENT_TYPE(REDO_ENABLE, -1)
END_DECLARE_EVENT_TYPES()

#endif // _pcs2_cids_h_
