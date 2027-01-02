/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Host-only overlay windows (Flight Controls and System Monitor) and FPS HUD
 * for ef2000-modern, ported from ef2000-native (runtime/overlay_windows.hpp
 * and runtime/unicorn_cpp.cpp). */

#ifndef EF_MODERN_OVERLAY_H
#define EF_MODERN_OVERLAY_H

#include <SDL3/SDL.h>
#include <stdint.h>

#define EF_OVERLAY_WIDTH  640
#define EF_OVERLAY_HEIGHT 480

typedef struct ef_overlay_options {
    int show_fps;                 /* show the top-left FPS HUD (--show-fps) */
    int fullscreen;               /* start in fullscreen mode */
    int frame_border;             /* 9-slice border pixels (1..32, default 12) */
    const char *frame_bmp;        /* optional 9-slice window frame BMP */
    const char *font_bmp;         /* optional menu-font.bmp (+ .widths.txt) */
    const char *symbols_bmp;      /* optional menu-symbols.bmp */
    const char *skin_dir;         /* optional directory with skin/font/symbol BMPs */
} ef_overlay_options;

typedef struct ef_overlay_stats {
    unsigned video_width;
    unsigned video_height;
    int software;                 /* 1 = game rasterizer, 0 = OpenGL */
    int view_mode;                /* 0 = flat, 1 = stereo, 2 = OpenXR */
    int frame_changed;            /* 1 if this presented frame changed content */
    int gamepad_active;           /* 1 if gamepad flight profile is active */
    int throttle_percent;         /* 0..100 latched throttle */
} ef_overlay_stats;

/* Load optional skin BMPs and initialize overlay state. */
void ef_overlay_init(SDL_Window *window, const ef_overlay_options *options);

/* Release loaded skin surfaces. */
void ef_overlay_close(void);

/* Returns 1 when the overlay is open (modal over the game). */
int ef_overlay_visible(void);

/* Toggle overlay visibility (used by F12 and gamepad Back button). */
void ef_overlay_toggle(void);

/* Returns 0 when an event was consumed by the overlay or host shortcut
 * (F12 overlay toggle, F11 / Alt+Enter fullscreen). F10 is never consumed. */
int ef_overlay_filter_event(SDL_Window *window, const SDL_Event *event);

/* Record a presented frame and rasterize the overlay/FPS HUD when needed.
 * Returns 1 if pixels changed (and should be re-uploaded to GL), 0 otherwise.
 * *active is set to 1 if anything should be drawn on screen. */
int ef_overlay_update(const ef_overlay_stats *stats, int *active);

/* The 640x480 RGBA8888 (little-endian 0xAABBGGRR) overlay framebuffer. */
const uint32_t *ef_overlay_pixels(void);

#endif
