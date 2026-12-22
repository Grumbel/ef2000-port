/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_DECOMP_VIDEO_H
#define EF_DECOMP_VIDEO_H

#include <SDL3/SDL.h>

/* The window contents behind decomp_sdl.c, chosen at link time:
 * decomp_video_sdl.c shows the game's own screen, modern/video_gl.c draws
 * the captured scene with OpenGL. */

/* NULL with SDL_GetError() set when no window is available. */
SDL_Window *ef_video_open(unsigned width, unsigned height);
/* Returns the nanoseconds until the next picture is wanted. Input is polled
 * at the same rate. */
Uint64 ef_video_draw(void);
/* Window pixels to screen pixels of the game's video mode. */
void ef_video_convert_mouse(SDL_Event *event);
void ef_video_close(void);

#endif
