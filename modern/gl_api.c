/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "gl_api.h"

#include <SDL3/SDL.h>
#include <string.h>

ef_gl_api gl;

int ef_gl_load(int es)
{
    int complete = 1;

    memset(&gl, 0, sizeof(gl));
    gl.es = es;
#define X(name) \
    gl.name = (__typeof__(gl.name))SDL_GL_GetProcAddress("gl" #name); \
    complete &= gl.name != NULL;
    EF_GL_FUNCTIONS(X)
    if (!es) {
        EF_GL3_FUNCTIONS(X)
    }
#undef X
    return complete || SDL_SetError("OpenGL functions are missing");
}
