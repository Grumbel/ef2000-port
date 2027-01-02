/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "settings.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct {
    const char *key;
    int initial, low, high;
} setting_table[EF_SET_COUNT] = {
    [EF_SET_FULLSCREEN]      = { "fullscreen",          0,  0,   1 },
    [EF_SET_RENDERER]        = { "renderer",            1,  0,   1 },
    [EF_SET_ASPECT]          = { "aspect-ratio",        0,  0,   2 },
    [EF_SET_SMOOTH_SCALING]  = { "smooth-scaling",      0,  0,   1 },
    [EF_SET_VSYNC]           = { "vsync",               0,  0,   1 },
    [EF_SET_SHOW_FPS]        = { "show-fps",            0,  0,   1 },
    [EF_SET_VOLUME]          = { "master-volume",     100,  0, 100 },
    [EF_SET_MUTE]            = { "mute",                0,  0,   1 },
    [EF_SET_PAD_PROFILE]     = { "gamepad-profile",     1,  0,   1 },
    [EF_SET_PAD_SENSITIVITY] = { "gamepad-sensitivity", 100, 20, 100 },
    [EF_SET_PAD_HELP]        = { "gamepad-help",        1,  0,   1 },
    [EF_SET_PAD_MOUSE_SPEED] = { "gamepad-mouse-speed", 100, 40, 200 },
};

static int clamp_setting(enum ef_setting key, int value)
{
    if (value < setting_table[key].low)
        return setting_table[key].low;
    if (value > setting_table[key].high)
        return setting_table[key].high;
    return value;
}

void ef_settings_load(ef_settings *s, const char *path)
{
    char line[512], key[64];
    int value;
    bool damaged = false;

    memset(s, 0, sizeof(*s));
    for (int i = 0; i < EF_SET_COUNT; ++i)
        s->kept[i] = setting_table[i].initial;

    if (path && path[0]) {
        size_t len = strlen(path) + 1u;
        s->path = (char *)malloc(len);
        if (s->path)
            memcpy(s->path, path, len);
        FILE *in = fopen(path, "r");
        while (in && !damaged && fgets(line, sizeof(line), in)) {
            size_t n = strlen(line);
            damaged = !n || (line[n - 1] != '\n' && !feof(in));
            if (sscanf(line, " %63[a-z0-9-] = %d", key, &value) != 2)
                continue;
            for (int i = 0; i < EF_SET_COUNT; ++i) {
                if (strcmp(key, setting_table[i].key) == 0 &&
                    value >= setting_table[i].low && value <= setting_table[i].high) {
                    s->kept[i] = value;
                }
            }
        }
        if (in) {
            damaged |= ferror(in) != 0;
            fclose(in);
        }
        if (damaged) {
            char bad[4096];
            snprintf(bad, sizeof(bad), "%s.bad", path);
            fprintf(stderr, "ef2000-modern: %s is damaged; using defaults (saved as %s)\n",
                    path, bad);
            rename(path, bad);
            for (int i = 0; i < EF_SET_COUNT; ++i)
                s->kept[i] = setting_table[i].initial;
        }
    }
    memcpy(s->now, s->kept, sizeof(s->now));
}

void ef_settings_free(ef_settings *s)
{
    free(s->path);
    s->path = NULL;
}

void ef_settings_override(ef_settings *s, enum ef_setting key, int value)
{
    if (key < 0 || key >= EF_SET_COUNT)
        return;
    s->now[key] = clamp_setting(key, value);
}

void ef_settings_set(ef_settings *s, enum ef_setting key, int value)
{
    if (key < 0 || key >= EF_SET_COUNT)
        return;
    value = clamp_setting(key, value);
    s->now[key] = value;
    if (s->kept[key] != value) {
        s->kept[key] = value;
        s->changed = true;
    }
}

bool ef_settings_save(ef_settings *s)
{
    char part[4096];
    FILE *out;
    bool ok;

    if (!s->path || !s->changed)
        return true;
    if (snprintf(part, sizeof(part), "%s.tmp", s->path) >= (int)sizeof(part))
        return false;
    out = fopen(part, "w");
    ok = out != NULL;
    for (int i = 0; ok && i < EF_SET_COUNT; ++i)
        ok = fprintf(out, "%s = %d\n", setting_table[i].key, s->kept[i]) > 0;
    if (out && fclose(out) != 0)
        ok = false;
    if (!ok || rename(part, s->path) != 0) {
        fprintf(stderr, "ef2000-modern: cannot write %s: %s\n", s->path, strerror(errno));
        return false;
    }
    s->changed = false;
    return true;
}
