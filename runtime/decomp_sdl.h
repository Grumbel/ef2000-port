/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_DECOMP_SDL_H
#define EF_DECOMP_SDL_H

/* Open the game window (320x200 times SCALE) and attach it to virtual time.
 * Returns 0 and prints why when no display is available. ON_QUIT runs
 * before the process exits when the window is closed. */
int ef_decomp_sdl_open(unsigned scale, void (*on_quit)(void *), void *quit_data);
/* Index -1 selects the first controller with at least two axes. */
int ef_decomp_sdl_joystick(int index);
int ef_decomp_sdl_audio(void);
void ef_decomp_sdl_close(void);

#endif
