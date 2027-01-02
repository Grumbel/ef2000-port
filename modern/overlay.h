/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Gamepad-, keyboard-, and mouse-driven port menu, LB/RB held gamepad help HUD,
 * and FPS HUD for ef2000-modern (MENU-1..MENU-8). */

#ifndef EF_MODERN_OVERLAY_H
#define EF_MODERN_OVERLAY_H

#include <SDL3/SDL.h>
#include <stdint.h>

#include "settings.h"

#define EF_OVERLAY_WIDTH  1600
#define EF_OVERLAY_HEIGHT 1000

enum ef_menu_key {
    EF_MENU_UP,
    EF_MENU_DOWN,
    EF_MENU_LEFT,
    EF_MENU_RIGHT,
    EF_MENU_SELECT,
    EF_MENU_BACK
};

typedef struct ef_overlay_options {
    ef_settings *settings;        /* persistent menu settings (may be NULL) */
    int show_fps;                 /* show the top-left FPS HUD (--show-fps) */
    int fullscreen;               /* start in fullscreen mode */
    int has_openxr;               /* 1 when built with OpenXR support */
    int frame_border;             /* 9-slice border pixels (1..32, default 12) */
    const char *frame_bmp;        /* optional 9-slice window frame BMP */
    const char *font_bmp;         /* optional menu-font.bmp (+ .widths.txt) */
    const char *symbols_bmp;      /* optional menu-symbols.bmp */
    const char *skin_dir;         /* optional directory with skin/font/symbol BMPs */
    void (*on_setting)(enum ef_setting key, int value);
    void (*on_recenter)(void);
    void (*on_quit)(void);
} ef_overlay_options;

typedef struct ef_overlay_stats {
    unsigned video_width;
    unsigned video_height;
    int software;                 /* 1 = game rasterizer, 0 = OpenGL */
    int view_mode;                /* 0 = flat, 1 = stereo, 2 = OpenXR */
    int in_flight;                /* 1 = inside 3D flight mission */
    int frame_changed;            /* 1 if this presented frame changed content */
    int gamepad_active;           /* 1 if gamepad flight profile is active */
    int throttle_percent;         /* 0..100 latched throttle */
    int afterburner;              /* 1 if afterburner engaged */
    const char *gamepad_name;     /* connected gamepad name or "" */
    int gamepad_style;            /* enum ef_pad_style */
    int help_lb;                  /* 1 if LB help HUD should be shown */
    int help_rb;                  /* 1 if RB help HUD should be shown */
} ef_overlay_stats;

/* Load optional skin BMPs and initialize menu/overlay state. */
void ef_overlay_init(SDL_Window *window, const ef_overlay_options *options);

/* Release loaded skin surfaces. */
void ef_overlay_close(void);

/* Returns 1 when the port menu is open (modal over the game). */
int ef_overlay_visible(void);

/* Toggle port menu visibility (used by F12 and gamepad Start/Guide). */
void ef_overlay_toggle(void);

/* Feed a logical menu navigation key (from gamepad or tests). */
void ef_overlay_menu_key(enum ef_menu_key key);

/* Update FPS visibility dynamically from Graphics menu. */
void ef_overlay_set_show_fps(int enabled);

/* Returns 0 when an event was consumed by the menu or host shortcut
 * (F12 menu toggle, F11 / Alt+Enter fullscreen). F10 is never consumed. */
int ef_overlay_filter_event(SDL_Window *window, const SDL_Event *event);

/* Record a presented frame and rasterize the menu, help HUD, or FPS HUD when
 * needed. Returns 1 if pixels changed (and should be re-uploaded to GL).
 * *active is set to 1 if anything should be drawn on screen. */
int ef_overlay_update(const ef_overlay_stats *stats, int *active);

/* The 640x480 RGBA8888 (little-endian 0xAABBGGRR) overlay framebuffer. */
const uint32_t *ef_overlay_pixels(void);

#endif
