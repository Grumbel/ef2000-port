/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "gl_api.h"

#include <SDL3/SDL.h>

ef_gl_api gl;

int ef_gl_load(int es)
{
    gl.es = es;
#define X(name) \
    if (!(gl.name = (__typeof__(gl.name))SDL_GL_GetProcAddress("gl" #name))) \
        return SDL_SetError("OpenGL has no gl" #name), 0;
    EF_GL_FUNCTIONS(X)
#undef X
    if (!es) {
        gl.GenVertexArrays =
            (__typeof__(gl.GenVertexArrays))SDL_GL_GetProcAddress("glGenVertexArrays");
        gl.BindVertexArray =
            (__typeof__(gl.BindVertexArray))SDL_GL_GetProcAddress("glBindVertexArray");
        if (!gl.GenVertexArrays || !gl.BindVertexArray)
            return SDL_SetError("OpenGL has no vertex arrays"), 0;
    }
    return 1;
}
