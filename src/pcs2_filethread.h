//****************************************************************************
//	pcs2_filethread.h
//	POF Constructor Suite 2
//
//****************************************************************************

#if !defined(_pcs2_filethread_h_)
#define _pcs2_filethread_h_

#include "GLee.h"

#include <wx/thread.h>
#include "pcs_file.h"
#include <wx/glcanvas.h>
#include "AsyncProgress.h"

class wxPCS2SaveThread : public wxThread
{
private:
    PCS_Model *model;
    AsyncProgress *progress;
    std::string target_file;

public:
    wxPCS2SaveThread(PCS_Model *ship, std::string filename,
                     AsyncProgress *_progress);

    virtual void *Entry();

    virtual void OnExit() { delete progress; }
};

class wxPCS2OpenThread : public wxThread
{
private:
    PCS_Model *model;
    AsyncProgress *progress;
    std::string target_file;
    bool owns_progress;

public:
    wxPCS2OpenThread(PCS_Model *ship, std::string filename,
                     AsyncProgress *_progress, bool _owns_progress = true);

    virtual void *Entry();

    virtual void OnExit()
    {
        if (owns_progress) {
            delete progress;
        }
    }
};

#endif // _pcs2_rthread_h_
