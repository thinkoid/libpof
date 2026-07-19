// -*- mode: c++; -*-
#pragma once

#include "ui/model_editor_ctrl.hh"
#include "ui/array_ctrl.hh"
#include "ui/primitive_ctrl.hh"
#include "model/pcs_file.hh"

//control for a single slot
class hard_point_ctrl : public editor< pof::model::hardpoint_t >
{
protected:
    vector_ctrl *point;
    normal_ctrl *norm;

public:
    hard_point_ctrl(wxWindow *parent, wxString Title, int orient = wxVERTICAL)
        : editor< pof::model::hardpoint_t >(parent, orient, Title)
    {
        //add controls
        add_control(point = new vector_ctrl(this, _("Point")), 0, wxEXPAND);
        add_control(norm = new normal_ctrl(this, _("Normal")), 0, wxEXPAND);
    };

    virtual ~hard_point_ctrl(void) { };

    void set_value(const pof::model::hardpoint_t &t)
    {
        point->set_value(t.point);
        norm->set_value(t.norm);
    }

    //return's the control's value
    pof::model::hardpoint_t get_value()
    {
        pof::model::hardpoint_t t;
        t.point = point->get_value();
        t.norm = norm->get_value();
        return t;
    }
};

//control for an array of hardpoints
class hard_point_array_ctrl
    : public type_array_ctrl< pof::model::hardpoint_t, hard_point_ctrl >
{
public:
    hard_point_array_ctrl(wxWindow *parent, wxString Title,
                          int orient = wxHORIZONTAL)
        : type_array_ctrl< pof::model::hardpoint_t, hard_point_ctrl >(
              parent, Title, _(""), wxVERTICAL, wxEXPAND, ARRAY_ITEM)
    { }

    virtual ~hard_point_array_ctrl() { }

    wxSizer *get_transform_options(wxWindow *parent) { return NULL; }

    virtual void transform(const geom::transform_t &transform,
                           const geom::vec3_t< float > &translation)
    { }
};
