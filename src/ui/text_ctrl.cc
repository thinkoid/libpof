// -*- mode: c++; -*-
#include "app/pcs2_cids.hh"
#include "ui/text_ctrl.hh"

BEGIN_EVENT_TABLE(text_ctrl, wxTextCtrl)
EVT_KILL_FOCUS(text_ctrl::do_focus)
END_EVENT_TABLE()

extern const wxEventType EDIT_DONE;
void
text_ctrl::do_focus(wxFocusEvent &ev)
{
    wxCommandEvent event(EDIT_DONE, GetId());
    GetEventHandler()->ProcessEvent(event);
}
