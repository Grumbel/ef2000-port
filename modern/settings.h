/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Persistent port settings for ef2000-modern, kept as "key = value" lines
 * in <config>/config (OPT-5 / OPT-6 / MENU-5). */

#ifndef EF_MODERN_SETTINGS_H
#define EF_MODERN_SETTINGS_H

#include <stdbool.h>

enum ef_setting {
    EF_SET_FULLSCREEN,       /* 0 = windowed, 1 = fullscreen */
    EF_SET_RENDERER,         /* 0 = original, 1 = OpenGL */
    EF_SET_ASPECT,           /* 0 = 4:3, 1 = native, 2 = stretch */
    EF_SET_SMOOTH_SCALING,   /* 0 = nearest, 1 = linear */
    EF_SET_VSYNC,            /* 0 = off, 1 = on */
    EF_SET_SHOW_FPS,         /* 0 = off, 1 = on */
    EF_SET_VOLUME,           /* 0 .. 100 */
    EF_SET_MUTE,             /* 0 = off, 1 = on */
    EF_SET_PAD_PROFILE,      /* 0 = raw, 1 = flight profile */
    EF_SET_PAD_SENSITIVITY,  /* 20 .. 100 (percent around center) */
    EF_SET_PAD_HELP,         /* 0 = off, 1 = show LB/RB help HUD in flight */
    EF_SET_PAD_MOUSE_SPEED,  /* 40 .. 200 (percent cursor speed in menus) */
    EF_SET_COUNT
};

typedef struct ef_settings {
    int now[EF_SET_COUNT];   /* active values (including CLI overrides) */
    int kept[EF_SET_COUNT];  /* values written to disk */
    char *path;              /* config file path, or NULL to keep nothing */
    bool changed;
} ef_settings;

/* Load defaults and then PATH if readable; damaged files are moved to PATH.bad. */
void ef_settings_load(ef_settings *s, const char *path);

/* Release allocated path memory. */
void ef_settings_free(ef_settings *s);

/* Override a setting for this run only (command line options). */
void ef_settings_override(ef_settings *s, enum ef_setting key, int value);

/* Update a setting from the menu (applied immediately and persisted on save). */
void ef_settings_set(ef_settings *s, enum ef_setting key, int value);

/* Atomically write changed settings to disk. Returns false on I/O error. */
bool ef_settings_save(ef_settings *s);

#endif
