// -*- mode: c++; -*-
//	POF Constructor Suite 2
//

#pragma once

#include <wx/thread.h>
#include "model/pcs_file.hh"
#include <wx/glcanvas.h>
#include "app/async_progress.hh"

class wxPCS2SaveThread : public wxThread
{
private:
    pof::model::model_t *model;
    AsyncProgress *progress;
    std::string target_file;

public:
    wxPCS2SaveThread(pof::model::model_t *ship, std::string filename,
                     AsyncProgress *_progress);

    virtual void *Entry();

    virtual void OnExit() { delete progress; }
};

class wxPCS2OpenThread : public wxThread
{
private:
    pof::model::model_t *model;
    AsyncProgress *progress;
    std::string target_file;
    bool owns_progress;

public:
    wxPCS2OpenThread(pof::model::model_t *ship, std::string filename,
                     AsyncProgress *_progress, bool _owns_progress = true);

    virtual void *Entry();

    virtual void OnExit()
    {
        if (owns_progress) {
            delete progress;
        }
    }
};

