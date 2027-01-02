/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL3 gamepad flight profile and raw joystick remapping for ef2000-modern,
 * ported from ef2000-native (runtime/gamepad_profile.hpp and unicorn_cpp.cpp). */

#ifndef EF_MODERN_GAMEPAD_H
#define EF_MODERN_GAMEPAD_H

#include <SDL3/SDL.h>
#include <stdint.h>

typedef struct ef_axis_binding {
    unsigned index;
    int direction; /* +1 or -1 */
} ef_axis_binding;

typedef struct ef_gamepad_options {
    int flight_profile;         /* 1 = latched throttle + LB/RB layers, 0 = raw */
    int trace;                  /* print axis/button changes every 250ms */
    int axis_count;             /* 2 or 4 (used when raw or non-gamepad joystick) */
    ef_axis_binding axes[4];
} ef_gamepad_options;

/* Register joystick/gamepad hooks with decomp_sdl.c for WINDOW. */
void ef_gamepad_attach(SDL_Window *window, const ef_gamepad_options *options);

/* Release any open gamepad/joystick device. */
void ef_gamepad_close(void);

/* 1 if a gamepad using the flight profile is currently active. */
int ef_gamepad_flight_active(void);

/* Current latched throttle (0..100). */
int ef_gamepad_throttle_percent(void);

#endif
