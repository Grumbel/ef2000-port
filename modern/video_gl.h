/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_VIDEO_GL_H
#define EF_VIDEO_GL_H

typedef struct ef_video_gl_options {
    int gles;     /* ask for OpenGL ES 2.0 instead of 3.3 */
    int samples;  /* multisampling, 0 = off */
    int software; /* start with the game's own rasterizer */
} ef_video_gl_options;

extern ef_video_gl_options ef_video_gl;

#endif
