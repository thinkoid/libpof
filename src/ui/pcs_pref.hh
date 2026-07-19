//****************************************************************************
//	wxPCSPref.h
//	Preferences Dialog for PCS2
//
//****************************************************************************

#if !defined(_wxPCSPref_h_)
#define _wxPCSPref_h_

#include <wx/wx.h>
#include <wx/setup.h>
#include <wx/dialog.h>
#include <wx/listbox.h>
#include <wx/stattext.h>
#include <wx/button.h>
#include <wx/textctrl.h>

class PCS_Preferences : public wxDialog
{
protected:
    DECLARE_EVENT_TABLE()

private:
    wxListBox *texture_paths;
    wxButton *tadd, *tdele, *tbrowse, *col_ops, *ok, *cancel;
    wxTextCtrl *tpath, *cob_scale;
    wxCheckBox *geo_filter, *vbos;

    // Collada options
    wxCheckBox *helpers, *props_as_helpers, *mirror_x, *mirror_y, *mirror_z;

    wxButton *def_col, *amb_col;

    int curEdit;

public:
    PCS_Preferences(wxWindow *parent);

    void onAdd(wxCommandEvent &event);
    void onEdit(wxCommandEvent &event);
    void onDelete(wxCommandEvent &event);
    void onSelection(wxCommandEvent &event);
    void onBrowse(wxCommandEvent &event);

    virtual void OnOK(wxCommandEvent &event);

    virtual void on_color(wxCommandEvent &event);

    virtual void on_color_op(wxCommandEvent &event);
};

#endif //_wxPCSPref_h_
