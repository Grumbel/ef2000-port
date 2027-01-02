/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* What the game runs on, on stderr, from gamepkgstd (LOG-1 to LOG-7). */

#ifndef STARTUP_REPORT_H
#define STARTUP_REPORT_H

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Program, system and SDL. Before SDL_Init; the paths come next, for example
   with user_dirs_show(stderr). */
void report_program(const char *game, const char *version);

/* Video driver, display and window, and OpenGL if a context is current. */
void report_video(SDL_Window *window);

/* A gamepad when it is found. */
void report_gamepad(SDL_Gamepad *gamepad);

#ifdef __cplusplus
}
#endif

#endif
