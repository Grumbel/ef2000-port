/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_DECOMP_SDL_H
#define EF_DECOMP_SDL_H

#include <stdint.h>

/* Open the game window (320x200 times SCALE) and attach it to virtual time.
 * Returns 0 and prints why when no display is available. ON_QUIT runs
 * before the process exits when the window is closed. */
int ef_decomp_sdl_open(unsigned scale, void (*on_quit)(void *), void *quit_data);
/* Index -1 selects the first controller with at least two axes. */
int ef_decomp_sdl_joystick(int index);
/* Optional override for joystick/gamepad polling (used by ef2000-modern).
 * Return the number of active axes (0..4) when handled, or < 0 to fall back. */
void ef_decomp_sdl_set_joystick_hook(int (*hook)(int16_t axes[4], uint8_t *buttons));
/* Optional hook called on ef_decomp_sdl_joystick(index); returns axis count >= 0
 * if the frontend manages the controller itself. */
void ef_decomp_sdl_set_joystick_init_hook(int (*hook)(int index));
/* Optional pause predicate (used by ef2000-modern while its menu is open).
 * While it returns non-zero, virtual time stops and events/frames keep pumping. */
void ef_decomp_sdl_set_pause_hook(int (*hook)(void));
/* Set SDL audio output gain (0.0 = muted, 1.0 = full volume). */
void ef_decomp_sdl_set_audio_gain(float gain);
/* Query or update the shared virtual mouse state (for gamepad mouse emulation). */
void ef_decomp_sdl_get_mouse(float *x, float *y, uint32_t *buttons);
void ef_decomp_sdl_set_mouse(float x, float y, uint32_t buttons);
int ef_decomp_sdl_audio(void);
void ef_decomp_sdl_close(void);

#endif
