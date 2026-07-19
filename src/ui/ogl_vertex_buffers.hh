// -*- mode: c++; -*-
#pragma once
#include <epoxy/gl.h>

struct ogl_vertex_buffer
{
    unsigned int n_verts;
    unsigned int vertex_size;
    GLenum format;
    GLuint buffer;
};
