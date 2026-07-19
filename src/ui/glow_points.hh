// -*- mode: c++; -*-
#pragma once

#include "ui/model_editor_ctrl.hh"
#include "ui/array_ctrl.hh"
#include "ui/primitive_ctrl.hh"
#include "model/pcs_file.hh"

//control for glow point
class glow_point_ctrl : public editor< pof::model::thrust_glow_t >
{
protected:
    float_ctrl *rad;
    vector_ctrl *pos;
    normal_ctrl *norm;

public:
    glow_point_ctrl(wxWindow *parent, wxString Title, int orient = wxVERTICAL)
        : editor< pof::model::thrust_glow_t >(parent, orient, Title)
    {
        //add controls
        add_control(rad = new float_ctrl(this, _("Radius")), 0, wxEXPAND);
        add_control(pos = new vector_ctrl(this, _("position")), 0, wxEXPAND);
        add_control(norm = new normal_ctrl(this, _("Normal")), 0, wxEXPAND);
    };

    virtual ~glow_point_ctrl(void) { };

    void set_value(const pof::model::thrust_glow_t &t)
    {
        pos->set_value(t.pos);
        norm->set_value(t.norm);
        rad->set_value(t.radius);
    }

    //return's the control's value
    pof::model::thrust_glow_t get_value()
    {
        pof::model::thrust_glow_t t;
        t.pos = pos->get_value();
        t.norm = norm->get_value();
        t.radius = rad->get_value();
        return t;
    }
};

//control for an array of glowpoints
class glow_point_array_ctrl
    : public type_array_ctrl< pof::model::thrust_glow_t, glow_point_ctrl >
{
public:
    glow_point_array_ctrl(wxWindow *parent, wxString Title,
                          int orient = wxHORIZONTAL)
        : type_array_ctrl< pof::model::thrust_glow_t, glow_point_ctrl >(
              parent, Title, _(""), wxVERTICAL, wxEXPAND, ARRAY_ITEM)
    { }

    virtual ~glow_point_array_ctrl() { }
};
