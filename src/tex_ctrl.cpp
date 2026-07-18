//****************************************************************************
//	tex_ctrl.cpp
//****************************************************************************

#include "tex_ctrl.h"
#include "FileList.h"
#include "VPReader.h"
#include <IL/il.h>
#include <IL/ilu.h>
#include <fstream>
#include "pcs2.h"
#include "main_panel.h"
#include "insignia.png.h"

using namespace std;

bool
load(ILenum type, const void *buf, int zero)
{
#ifdef WIN32
    __try {
#else
    try {
#endif
        return ilLoadL(type, buf, zero) == IL_TRUE;
#ifdef WIN32
    }
    __except (true) {
        return false;
    }
#else
    }
    catch (int) {
        return false;
    }
#endif
}
//same as above exept for files
bool
load_image(const char *name)
{
#ifdef WIN32
    __try {
#else
    try {
#endif
        return ilLoadImage((const ILstring)name) == IL_TRUE;
#ifdef WIN32
    }
    __except (true) {
        return false;
    }
#else
    }
    catch (int) {
        return false;
    }
#endif
}

static GLuint
bind_current_image()
{
    if (ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE) == IL_FALSE)
        return 0;

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ilGetInteger(IL_IMAGE_WIDTH),
                 ilGetInteger(IL_IMAGE_HEIGHT), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 ilGetData());

    return texture;
}
// ****************************************************************************************************************
// Texture Control code members
// ****************************************************************************************************************

void
TextureControl::Reset()
{
    for (unsigned int i = 0; i < textures.size(); i++) {
        if (textures[i].texture != 0xFFFFFFFF)
            glDeleteTextures(1, &textures[i].texture);

        if (textures[i].shine != 0xFFFFFFFF)
            glDeleteTextures(1, &textures[i].shine);

        if (textures[i].glow != 0xFFFFFFFF)
            glDeleteTextures(1, &textures[i].glow);
    }

    textures.resize(0);
    texturenames.resize(0);
}

void
TextureControl::LoadTextures(PCS_Model &pf, std::vector< std::string > &paths,
                             AsyncProgress *prog_msgngr)
{
    if (textures.size() != 0)
        Reset();
    textures.resize(pf.GetTexturesCount());
    texturenames.resize(pf.GetTexturesCount());

    //int RetVal;

    // done

    // Load our insignia image.
    ILuint ImageName;
    ilGenImages(1, &ImageName);
    ilBindImage(ImageName);

    if (load(IL_PNG, insignia_png, sizeof(insignia_png))) {
        ILinfo imginfo;
        iluGetImageInfo(&imginfo);
        iluFlipImage();
        float sz = (imginfo.Width > imginfo.Height) ? imginfo.Width
                                                    : imginfo.Height;
        iluScale(sz, sz, imginfo.Depth);
        bind_current_image();
    }
    ilDeleteImages(1, &ImageName);

    unsigned int i;
    std::string fname;

    // get file lists;
    //FileList bleh(paths[i], "*");
    std::vector< FileList > vplists;
    std::vector< FileList > normal_lists;

    vplists.resize(paths.size());
    normal_lists.resize(paths.size() * 2);
    std::string root;

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
    ofstream texture_log("pcs2_txtsrch_log.txt");
#endif
    // setup file paths/get lists
    for (i = 0; i < paths.size(); i++) {
        if (paths[i].length()) {
#if defined(WIN32)
            if (paths[i][0] == '<') {
                if (paths[i].substr(0, 8) == "<appdir>") {
                    paths[i] = std::string(wxGetCwd().mb_str()) +
                               paths[i].substr(8);
                }
            }
#endif
            normal_lists[i * 2].GetList(paths[i], "*");

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
            texture_log << paths[i] << " Files" << endl;
#endif

            if (PlatformNormalize(fname, "data\\maps\\", paths[i])) {
                //vplists[i+1].GetList(fname, "*.vp");
                normal_lists[(i * 2) + 1].GetList(fname, "*");

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                texture_log << fname << " Files" << endl;
#endif
            }

            vplists[i].GetList(paths[i], "*.vp");

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
            texture_log << paths[i] << " VPs" << endl;
#endif
        }
    }

    prog_msgngr->setTarget((unsigned int)textures.size() * 3);
    std::string strtemp;

    for (i = 0; i < textures.size(); i++) {
        texturenames[i] = pf.Texture(i);
        strtemp = "Loading Texture \"";
        strtemp += pf.Texture(i);
        strtemp += "\"";

        prog_msgngr->setMessage(strtemp);
        prog_msgngr->Notify();

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
        textures[i].texture = LoadTexture(texturenames[i], textures[i].texname,
                                          paths, vplists, normal_lists,
                                          texture_log);

        prog_msgngr->incrementWithMessage(strtemp + "-shine");
        textures[i].shine = LoadTexture(texturenames[i] + "-shine",
                                        textures[i].shine_name, paths, vplists,
                                        normal_lists, texture_log);

        prog_msgngr->incrementWithMessage(strtemp + "-glow");
        textures[i].glow = LoadTexture(texturenames[i] + "-glow",
                                       textures[i].glow_name, paths, vplists,
                                       normal_lists, texture_log);
#else
        textures[i].texture = LoadTexture(texturenames[i], textures[i].texname,
                                          paths, vplists, normal_lists);

        prog_msgngr->incrementWithMessage(strtemp + "-shine");
        textures[i].shine = LoadTexture(texturenames[i] + "-shine",
                                        textures[i].shine_name, paths, vplists,
                                        normal_lists);

        prog_msgngr->incrementWithMessage(strtemp + "-glow");
        textures[i].glow = LoadTexture(texturenames[i] + "-glow",
                                       textures[i].glow_name, paths, vplists,
                                       normal_lists);
#endif
        prog_msgngr->incrementProgress();
    }
    //delete texture;

    // list ALL files inside filelists
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
    for (i = 0; i < paths.size(); i++) {
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
        texture_log << "############## Path #" << i << "##############" << endl;
#endif
        if (paths[i].length()) {
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
            texture_log << "+++Dir: " << normal_lists[i * 2].getDir() << endl;
#endif
            for (int j = 0; j < normal_lists[i * 2].Size(); j++) {
                texture_log
                    << normal_lists[i * 2].getDir() + normal_lists[i * 2][j]
                    << endl;
            }

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
            texture_log << "+++Dir: " << normal_lists[(i * 2) + 1].getDir()
                        << endl;
#endif
            for (int j = 0; j < normal_lists[(i * 2) + 1].Size(); j++) {
                texture_log << normal_lists[(i * 2) + 1].getDir() +
                                   normal_lists[(i * 2) + 1][j]
                            << endl;
            }

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
            texture_log << "+++VPs: " << vplists[i].getDir() << endl;
#endif
            for (int j = 0; j < vplists[i].Size(); j++) {
                texture_log << vplists[i].getDir() + vplists[i][j] << endl;
            }
        }
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
        texture_log << endl;
#endif
    }
#endif

    delete prog_msgngr;
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-
//enum Texture_Type { TC_TEXTURE, TC_SHINEMAP, TC_GLOW }
GLuint
TextureControl::TextureTranslate(int texnum, Texture_Type type)
{
    if (texnum == -1 || (unsigned)texnum >= texturenames.size())
        return 0xFFFFFFFF;

    switch (type) {
    case TC_SHINEMAP:
        return textures[texnum].shine;

    case TC_GLOW:
        return textures[texnum].glow;

    default:
        return textures[texnum].texture;
    }

    return 0xFFFFFFFF;
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
GLuint
TextureControl::LoadTexture(std::string texname,
                            std::string &rfname, //real file name
                            const std::vector< std::string > &paths,
                            const std::vector< FileList > &vplists,
                            const std::vector< FileList > &normal_lists,
                            std::ostream &texture_log)
#else
GLuint
TextureControl::LoadTexture(std::string texname,
                            std::string &rfname, //real file name
                            const std::vector< std::string > &paths,
                            const std::vector< FileList > &vplists,
                            std::vector< FileList > &normal_lists)
#endif
{
    int texId = -1;

    int num_exts = 7;
    const char *extensions[] = { ".pcx", ".dds", ".jpg", ".png",
                                 ".tga", ".gif", ".bmp" };
    ILenum type_codes[] = {
        IL_PCX, IL_DDS, IL_JPG, IL_PNG, IL_TGA, IL_GIF, IL_BMP
    };

    float sz;
    bool found;
    std::string tempstr;
    ILinfo imginfo;
    std::string fname, lcase;
    ILenum img_type;
    int filenum;
    size_t curvp;

    size_t size;
    boost::scoped_array< char > buffer;

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
    texture_log << "-------- Searching for texture: " << texname << " --------"
                << endl;
#endif
    found = false;
    for (unsigned int j = 0; j < paths.size() && !found; j++) {
        img_type = IL_TYPE_UNKNOWN;

        // search root then /data/maps

        for (int l = 0; l <= 1 && img_type == IL_TYPE_UNKNOWN; l++) {
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
            texture_log << "Searching Dir: " << normal_lists[(j * 2) + l].getDir()
                        << endl;
            ;
#endif
            filenum = FileList::new_search;
            do {
                filenum = normal_lists[(j * 2) + l].wild_search(texname + ".*",
                                                                filenum);

                if (filenum != -1) {
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                    texture_log << "File matched: "
                                << (normal_lists[(j * 2) + l].getDir() +
                                    normal_lists[(j * 2) + l][filenum]);
#endif

                    lcase = strLower(normal_lists[(j * 2) + l][filenum]);
                    for (int k = 0; k < num_exts; k++) {
                        if (strstr(lcase.c_str(), extensions[k])) {
                            fname = normal_lists[(j * 2) + l].getDir() +
                                    normal_lists[(j * 2) + l][filenum];
                            texId = LoadFile(fname);
                            if (texId != -1 && texId != 0) {
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                                texture_log << " (Accepted)";
#endif
                                rfname = fname;
                                wxString temp(rfname.c_str(), wxConvUTF8);
                                temp.Replace(_(".\\"), wxGetCwd() + _("\\"));
                                rfname = temp.mb_str();
                                img_type = type_codes[k];
                                found = true;
                            }
                        } //if (strstr(lcase.c_str(), extensions[k]))
                    } // for (int k = 0; k < num_exts; k++)
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                    texture_log << endl;
#endif

                } //if (filenum != -1)
            } while (img_type == IL_TYPE_UNKNOWN && filenum != -1);
        } //for (int l = 0; l <= 1 && img_type == IL_TYPE_UNKNOWN; l++)

        // search VPs in root

        if (img_type == IL_TYPE_UNKNOWN && !found) {
            filenum = FileList::new_search;
            img_type = IL_TYPE_UNKNOWN;
            buffer.reset(NULL);
            fname = texname;
            curvp = 0; // curvp is used for resuming search

            do {
                filenum = SearchVPs(vplists[j], paths[j], fname, size, buffer,
                                    rfname, curvp, filenum);

                if (filenum != -1) {
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                    texture_log << "VP matched: " << fname;
#endif
                    lcase = strLower(fname);
                    for (int k = 0; k < num_exts; k++) {
                        if (strstr(lcase.c_str(), extensions[k])) {
                            img_type = type_codes[k];
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                            texture_log << " (Accepted)";
#endif
                            break;
                        }
                    }
#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
                    texture_log << endl;
#endif
                }

                if (img_type == IL_TYPE_UNKNOWN && buffer.get()) {
                    rfname = "";
                    buffer.reset(NULL);
                    fname = texname;
                }

            } while (img_type == IL_TYPE_UNKNOWN && filenum != -1);
        }

        if (img_type != IL_TYPE_UNKNOWN && !found) {
            ILuint ImageName; // The image name to return.
            ilGenImages(1, &ImageName);
            ilBindImage(ImageName);

            if (load(img_type, buffer.get(), (int)size)) {
                iluGetImageInfo(&imginfo);
                iluFlipImage();
                sz = (imginfo.Width > imginfo.Height) ? imginfo.Width
                                                      : imginfo.Height;
                iluScale(sz, sz, imginfo.Depth);
                texId = bind_current_image();

                //write file to disk for debug purposes
                //ofstream out(fname.c_str());
                //out.write(buffer, size);
                //out.close();

                if (texId != -1 && texId != 0)
                    found = true;
            }
            ilDeleteImages(1, &ImageName);

            buffer.reset(NULL);
        }
    }

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
    texture_log << endl;
#endif
    return texId;
}
// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

size_t
TextureControl::SearchVPs(const FileList &vp_list, std::string directory,
                          std::string &filename, size_t &size,
                          boost::scoped_array< char > &buffer,
                          std::string &rfname, size_t &curvp, size_t searchpos)
{
    //FileList vp_list(directory, "*.vp");
    std::string File;

#if defined(_WIN32)
    if (directory[directory.length() - 1] != '\\')
        directory += "\\";
#else
    if (directory[directory.length() - 1] != '/')
        directory += "/";
#endif
    int filenum;

    for (size_t i = curvp; i < vp_list.Size(); i++) {
        File = directory + vp_list[i];
        filenum = SearchAVP(File, filename, size, buffer, rfname, searchpos);
        if (filenum != -1) {
            curvp = i;
            return filenum;
        }
        else
            searchpos = 0; // reset search offset
    }

    return -1;
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

int
TextureControl::SearchAVP(std::string &vp, std::string &filename, size_t &size,
                          boost::scoped_array< char > &buffer,
                          std::string &rfname, size_t searchpos)
{
    VolitionPackfileReader VPR(vp);
    int fileno = VPR.FindFileWild(filename + ".*", (int)searchpos);
    if (fileno != -1) {
        rfname = vp + ":" + VPR.GetInfo((int)fileno).filename;
        filename = VPR.FileName((int)fileno);
        size = VPR.LoadFile((int)fileno, buffer);
        return fileno;
    }
    return -1;
}

// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-

GLuint
LoadFile(std::string Filename)
{
    //OpenGL_TextureID = ilutGLLoadImage((char *const)Filename.c_str());
    //Status = (OpenGL_TextureID != 0);
    GLuint OpenGL_TextureID = 0xFFFFFFFF;
    ILuint ImgId; // The Image Name
    ILinfo imginfo;
    float sz;

    ilGenImages(1, &ImgId); // Generate Image Name
    ilBindImage(ImgId); // Bind Image Name to Be Current
    if (load_image((char *const)Filename
                       .c_str())) { // Load the Bitmap and Check for Errors
        iluGetImageInfo(&imginfo);
        iluFlipImage();
        sz = (imginfo.Width > imginfo.Height) ? imginfo.Width : imginfo.Height;
        iluScale(sz, sz, imginfo.Depth);

        OpenGL_TextureID = bind_current_image(); // Send the Image to OpenGL
    }
    //else
    //f	TexNum = ilGetError();				// just some test shiat
    ilDeleteImages(1, &ImgId); // Delete the Image Name, As GL Has a Copy
    return OpenGL_TextureID;
}
