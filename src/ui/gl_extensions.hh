// -*- mode: c++; -*-
#pragma once

#include <epoxy/gl.h>

inline bool
gl_supports_vertex_buffer_objects()
{
    return epoxy_gl_version() >= 15 ||
           epoxy_has_gl_extension("GL_ARB_vertex_buffer_object");
}

inline bool
gl_supports_multitexture()
{
    return epoxy_gl_version() >= 13 ||
           epoxy_has_gl_extension("GL_ARB_multitexture");
}
