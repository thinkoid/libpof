//****************************************************************************
//	tex_ctrl.h
//****************************************************************************

#if !defined(_tex_ctrl_h_)
#define _tex_ctrl_h_
#include <string>
#include "pcs_file.h"
#include "FileList.h"
#include <ostream>
#include "AsyncProgress.h"

#if defined(_WIN32) // win32
#include <windows.h>
#include <wx/msw/winundef.h>
#endif

#include "GLee.h"
#include <boost/scoped_array.hpp>
//#include <GL/gl.h>

// forward dec
class PCS_Model;

enum Texture_Type { TC_TEXTURE, TC_SHINEMAP, TC_GLOW };

struct tc_multitex
{
    GLuint texture;
    GLuint shine;
    GLuint glow;
    std::string texname;
    std::string shine_name;
    std::string glow_name;

    tc_multitex()
        : texture(0xFFFFFFFF)
        , shine(0xFFFFFFFF)
        , glow(0xFFFFFFFF)
    { }
};

//#define _ENABLE_TEXTUREPATH_DEBUG_
class TextureControl
{
private:
    std::vector< tc_multitex > textures;
    std::vector< std::string > texturenames;

    size_t SearchVPs(const FileList &vp_list, std::string directory,
                     std::string &filename, size_t &size,
                     boost::scoped_array< char > &buffer, std::string &rfname,
                     size_t &curvp, size_t searchpos = 0);
    int SearchAVP(std::string &vp, std::string &filename, size_t &size,
                  boost::scoped_array< char > &buffer, std::string &rfname,
                  size_t searchpos = 0);

#if defined(_DEBUG) && defined(_ENABLE_TEXTUREPATH_DEBUG_)
    GLuint LoadTexture(std::string texname,
                       std::string &rfname, //real file name
                       const std::vector< std::string > &paths,
                       const std::vector< FileList > &vplists,
                       const std::vector< FileList > &normal_lists,
                       std::ostream &texture_log);
#else
    GLuint LoadTexture(std::string texname,
                       std::string &rfname, //real file name
                       const std::vector< std::string > &paths,
                       const std::vector< FileList > &vplists,
                       std::vector< FileList > &normal_lists);
#endif

public:
    ~TextureControl() { Reset(); }

    void Reset();

    void LoadTextures(PCS_Model &pf, std::vector< std::string > &paths,
                      AsyncProgress *prog_msgngr);

    GLuint TextureTranslate(int texnum, Texture_Type type);

    std::string get_texture_filename(int idx, Texture_Type type = TC_TEXTURE)
    {
        if (idx < 0 || idx > (int)textures.size())
            return "";

        switch (type) {
        case TC_TEXTURE:
            return textures[idx].texname;
        case TC_GLOW:
            return textures[idx].glow_name;
        case TC_SHINEMAP:
            return textures[idx].shine_name;
        default:
            return textures[idx].texname;
        }
    }

    //should this texture be drawn in the solid render?
    bool solid_render(int idx)
    {
        return idx < 0 || idx >= (int)textures.size() ||
               texturenames[idx] != "invisible"; //NO!!
    }
};

GLuint LoadFile(std::string Filename);

#endif //_tex_ctrl_h_
