//****************************************************************************
//	pcs2_filethread.cpp
//	POF Constructor Suite 2
//
//****************************************************************************

#include "GLee.h"
#include "pcs2_filethread.h"
#include "pcs2.h"
//#include <GL/gl.h>
#include <GL/glu.h>

wxPCS2SaveThread::wxPCS2SaveThread(PCS_Model *ship, std::string filename,
                                   AsyncProgress *_progress)
    : model(ship)
    , progress(_progress)
{
    target_file = filename;
}

void *
wxPCS2SaveThread::Entry()
{
    wxSleep(1);
    std::string selfile = target_file;
    std::string comp = strLower(selfile);
    //(mypanel)->SignalModelChange(fdlg->GetPath().c_str());
    wxMessageDialog *pop = NULL;
    int err;
    if (strstr(comp.c_str(), ".pmf") != NULL) {
        err = model->SaveToPMF(selfile, progress);

        if (err != 0) {
            progress->setError(err);
            progress->EarlyTerminate();
            switch (err) {
            case 1:
                progress->setMessage("Could not open file for writing");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    else if (strstr(comp.c_str(), ".pof") != NULL) {
        err = model->SaveToPOF(selfile, progress);

        if (err != 0) {
            progress->setError(err);
            progress->EarlyTerminate();
            switch (err) {
            case 1:
                progress->setMessage("POF Save Failed");
                break;

            case 2:
                progress->setMessage("BSP Compilation Error Occured");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    else if (strstr(comp.c_str(), ".cob") != NULL) {
        double scale;
        wxConfigBase *pConfig = wxConfigBase::Get();
        pConfig->SetPath(_T("/convoptions/"));
        pConfig->Read(_("cobscale"), &scale, 1.00);

        err = model->SaveToCOB(selfile, progress, float(scale));

        if (err != 0) {
            progress->setError(err);
            progress->EarlyTerminate();
            switch (err) {
            case 1:
                progress->setMessage("COB Save Failed");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    /* format found to be unreliable
	else if (strstr(comp.c_str(), ".ase") != NULL)
	{
		double scale;
		wxConfigBase *pConfig = wxConfigBase::Get();
		pConfig->SetPath(_T("/convoptions/"));
		pConfig->Read("cobscale", &scale, 1.00);

		err = model->SaveToASE(selfile, *comp_target, *comp_current, comp_msg_str, float(scale));
		comp_current=comp_target;

		
		if (err != 0)
		{
			progress->setError(err);
			progress->EarlyTerminate();
			switch (err)
			{
				case 1:
					progress->setMessage("ASE Save Failed");
					break;

				default:
					progress->setMessage("No error message exists for this error, bitch at kazan!");
					break;
			}
		}
	}*/
    else if (strstr(comp.c_str(), ".dae") != NULL) {
        // get helper settings from config
        int helpers, props_as_helpers;
        wxConfigBase *pConfig = wxConfigBase::Get();
        pConfig->SetPath(_T("/collada_options/"));
        pConfig->Read(_("export_helpers"), &helpers, 1);
        pConfig->Read(_("export_properties_as_helpers"), &props_as_helpers, 0);

        err = model->SaveToDAE(selfile, progress, helpers, props_as_helpers);

        if (err != 0) {
            switch (err) {
            case 1:
                progress->setMessage("Collada Save Failed");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    else {
        pop = new wxMessageDialog(
            NULL, _("You have selected a non-supported file format"), _("Error"),
            wxOK);
        pop->ShowModal();
    }

    if (pop)
        delete pop;

    progress->Finish();
    return NULL;
}

//********************************************************************

wxPCS2OpenThread::wxPCS2OpenThread(PCS_Model *ship, std::string filename,
                                   AsyncProgress *_progress, bool _owns_progress)
    : model(ship)
    , progress(_progress)
    , owns_progress(_owns_progress)
{
    target_file = filename;
}

void *
wxPCS2OpenThread::Entry()
{
    wxSleep(1);

    std::string selfile = target_file;
    std::string comp = strLower(selfile);

    wxMessageDialog *pop = NULL;
    int err;

    if (strstr(comp.c_str(), ".pmf") != NULL) {
        //model->Reset(); makes an openGL call - no longer thread safe
        err = model->LoadFromPMF(selfile, progress);

        if (err != 0) {
            progress->setError(err);
            progress->EarlyTerminate();
            switch (err) {
            case 1:
                progress->setMessage("Could not open file");
                break;

            case 2:
                progress->setMessage("File Signature is not PMF");
                break;

            case 3:
                progress->setMessage("Unsupported PMF Version");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    else if (strstr(comp.c_str(), ".pof") != NULL) {
        //model->Reset(); makes an openGL call - no longer thread safe
        err = model->LoadFromPOF(selfile, progress);

        if (err != 0) {
            progress->setError(err);
            progress->EarlyTerminate();
            switch (err) {
            case 1:
                progress->setMessage("Could not open file");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    else if (strstr(comp.c_str(), ".cob") != NULL ||
             strstr(comp.c_str(), ".scn") != NULL) {
        // get scale setting from config
        double scale;
        int itemp;
        wxConfigBase *pConfig = wxConfigBase::Get();
        pConfig->SetPath(_T("/convoptions/"));
        pConfig->Read(_("cobscale"), &scale, 1.00);
        pConfig->Read(_("use_geometry_filter"), &itemp, 1); // default to on

        err = model->LoadFromCOB(selfile, progress, scale, itemp == 1);

        // write an error msg into comp_msg_str
        if (err != 0) {
            progress->setError(err);
            progress->EarlyTerminate();
            switch (err) {
            case -1:
                progress->setMessage("No groups defined");
                break;

            case -2:
                progress->setMessage("Shield mesh is not triangluated");
                break;

            case -3:
                progress->setMessage("Insig mesh is not triangulated");
                break;

            case -4:
                progress->setMessage("Polygon > 20 points");
                break;

            case -5:
                progress->setMessage("Geometry group contained no polymodels");
                break;

            case -6:
                progress->setMessage(
                    "No Detail Geometry Present (Detail Geometry name cannot match \"insig*\", \"shield*\" or \"debris*\").");

            case -7:
                progress->setMessage("File too large (> 4GB, _probably_)");

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }

    /* format found to be unreliable
	else if (strstr(comp.c_str(), ".ase") != NULL)
	{
		// get scale setting from config
		double scale;
		wxConfigBase *pConfig = wxConfigBase::Get();
		pConfig->SetPath(_T("/convoptions/"));
		pConfig->Read("cobscale", &scale, 1.00);

		// do eeet
		model->Reset();
		err = model->LoadFromASE(selfile, *comp_target, *comp_current, comp_msg_str, float(scale));

		// write an error msg into comp_msg_str
		if (err != 0)
		{
			switch (err)
			{
				case 1:
					comp = comp_msg_str;
					sprintf(comp_msg_str, "ASE Loader threw an exception: %s", comp.c_str());
					break;

				default:
					progress->setMessage("No error message exists for this error, bitch at kazan!");
					break;
			}
		}
	}
	*/
    else if (strstr(comp.c_str(), ".dae") != NULL) {
        int temp;
        bool x = false, y = false, z = false;
        wxConfigBase *pConfig = wxConfigBase::Get();
        pConfig->SetPath(_T("/collada_options/"));
        pConfig->Read(_("mirror_x"), &temp, 0);
        if (temp)
            x = true;
        pConfig->Read(_("mirror_y"), &temp, 0);
        if (temp)
            y = true;
        pConfig->Read(_("mirror_z"), &temp, 0);
        if (temp)
            z = true;

        //model->Reset(); makes an openGL call - no longer thread safe
        err = model->LoadFromDAE(selfile, progress, x, y, z);

        if (err != 0) {
            switch (err) {
            case 1:
                progress->setMessage("Could not open file");
                break;

            case 2:
                progress->setMessage("No detail0 found");
                break;

            default:
                progress->setMessage(
                    "No error message exists for this error, bitch at kazan!");
                break;
            }
        }
    }
    else {
        pop = new wxMessageDialog(
            NULL, _("You have selected a non-supported file format"), _("Error"),
            wxOK);
        pop->ShowModal();
    }

    if (pop)
        delete pop;

    progress->Finish();
    return NULL;
}
