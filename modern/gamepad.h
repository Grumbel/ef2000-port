/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL3 gamepad support for ef2000-modern:
 * - 4-layer flight profile (LB/RB chords, latched throttle with afterburner
 *   detent, analog LT/RT rudder, configurable stick sensitivity)
 * - Mouse emulation in EF2000's 2D menus / briefing / planner
 * - Gamepad navigation for the port's own menu (D-pad, left stick, A/B/Start/Guide)
 * - Raw joystick fallback (--gamepad-raw / non-gamepad joysticks). */

#ifndef EF_MODERN_GAMEPAD_H
#define EF_MODERN_GAMEPAD_H

#include <SDL3/SDL.h>
#include <stdint.h>

enum ef_pad_style {
    EF_PAD_XBOX = 0,
    EF_PAD_SONY = 1,
    EF_PAD_NINTENDO = 2
};

typedef struct ef_axis_binding {
    unsigned index;
    int direction; /* +1 or -1 */
} ef_axis_binding;

typedef struct ef_gamepad_options {
    int flight_profile;         /* 1 = full flight profile, 0 = raw */
    int trace;                  /* print axis/button changes every 250ms */
    int sensitivity;            /* 20..100 stick curve around center */
    int help_hud;               /* 1 = show LB/RB held help HUD in flight */
    int mouse_speed;            /* 40..200 percent cursor speed in 2D menus */
    int axis_count;             /* 2 or 4 (used when raw or non-gamepad joystick) */
    ef_axis_binding axes[4];
} ef_gamepad_options;

/* Register joystick/gamepad hooks with decomp_sdl.c for WINDOW. */
void ef_gamepad_attach(SDL_Window *window, const ef_gamepad_options *options);

/* Update runtime-changeable gamepad options from the port menu. */
void ef_gamepad_set_flight_profile(int enabled);
void ef_gamepad_set_sensitivity(int percent);
void ef_gamepad_set_help_hud(int enabled);
void ef_gamepad_set_mouse_speed(int percent);

/* Notify gamepad of current guest video dimensions (for menu mouse bounds). */
void ef_gamepad_set_video_size(unsigned width, unsigned height);

/* Release any open gamepad/joystick device. */
void ef_gamepad_close(void);

/* 1 if a gamepad using the flight profile is currently active. */
int ef_gamepad_flight_active(void);

/* Current latched throttle (0..100) and afterburner state (0 or 1). */
int ef_gamepad_throttle_percent(void);
int ef_gamepad_afterburner_active(void);

/* Name of connected gamepad/joystick, or "" if none. */
const char *ef_gamepad_device_name(void);

/* Button glyph style of the connected gamepad. */
enum ef_pad_style ef_gamepad_style(void);

/* Non-zero when LB or RB has been held long enough in flight to show the
 * help HUD; writes held states to *lb and *rb. */
int ef_gamepad_help_layer(int *lb, int *rb);

#endif
