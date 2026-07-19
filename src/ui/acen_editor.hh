// -*- mode: c++; -*-
#pragma once

#include "ui/model_editor_ctrl.hh"
#include "ui/array_ctrl.hh"
#include "ui/primitive_ctrl.hh"
#include "model/pcs_file.hh"

class ACEN_ctrl : public editor_ctrl< geom::vec3_t< float > >
{
    vector_ctrl *auto_center;

public:
    static color selected_item;
    static color selected_list;
    static color unselected;

    ACEN_ctrl(wxWindow *parent)
        : editor_ctrl< geom::vec3_t< float > >(parent, _("Auto-Center"))
    {
        //add controls
        add_control(auto_center = new vector_ctrl(this, _("Point")), 0, wxEXPAND);
    }

    //do nothing, needed so the base destructor will get called
    virtual ~ACEN_ctrl() { }

    //set's the control's value
    void set_value(const geom::vec3_t< float > &t)
    {
        data = t;
        auto_center->set_value(t);
    }

    //return's the control's value
    geom::vec3_t< float > get_value() { return auto_center->get_value(); }

    //populates the control with data from the model
    void set_data(pof::model::model_t &model) { set_value(model.GetAutoCenter()); }

    //applies the data in the control to the model
    void apply_data(pof::model::model_t &model) { model.SetAutoCenter(get_value()); }

    void set_item(const std::vector< int > &coord) { }

    std::vector< int > get_item() { return std::vector< int >(); };
    omnipoints get_omnipoints()
    {
        omnipoints o;
        o.point.resize(1);
        o.point[0].resize(1);
        o.point[0][0].pos = get_value();
        o.selected_item = selected_item;
        return o;
    }
    void set_omnipoints(const omnipoints &points)
    {
        if (points.point.size() == 1 && points.point[0].size() == 1) {
            set_value(points.point[0][0].pos);
        }
    }
    void get_omnipoint_coords(int &list, int &item)
    {
        list = 0;
        item = 0;
    }
    void set_omnipoint_coords(int &list, int &item) { }

    wxSizer *get_transform_options(wxWindow *parent) { return NULL; }

    virtual void transform(const geom::transform_t &transform,
                           const geom::vec3_t< float > &translation)
    {
        set_value(transform * get_value() + translation);
    }
};
