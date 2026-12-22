/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_SCENE_CAPTURE_H
#define EF_SCENE_CAPTURE_H

#include <stdint.h>

/* One displayed flight frame, taken from the recovered renderer:
 *
 *   background  what the game drew before the first world polygon
 *   vertices    the world, as camera-space triangles in painter's order
 *   overlay     what it drew afterwards (cockpit, HUD, messages);
 *               EF_SCENE_KEY marks the pixels nobody touched
 *
 * All colours are palette indices. */

#define EF_SCENE_KEY          0xffu
#define EF_SCENE_MAX_WIDTH    640u
#define EF_SCENE_MAX_HEIGHT   480u
#define EF_SCENE_MAX_VERTICES 98304u
#define EF_SCENE_MAX_PAGES    64u     /* 256x256 texels each */
#define EF_SCENE_MAX_LOOKUPS  256u    /* 256 palette indices each */
#define EF_SCENE_PAGE_BYTES   0x10000u

enum ef_scene_kind {
    EF_SCENE_SOLID,          /* value = colour */
    EF_SCENE_SHADED,         /* lookup[value], value interpolated */
    EF_SCENE_TEXTURED,       /* lookup[texel] */
    EF_SCENE_MASKED,         /* the same, texel 0 is transparent */
    EF_SCENE_REMAP,          /* screen = lookup[screen] */
    EF_SCENE_BLEND_TEXTURED, /* screen = blend_table[texel][screen] */
    EF_SCENE_STIPPLE         /* value = colour of every other pixel */
};

typedef struct ef_scene_vertex {
    float x, y, z;       /* right, down, forward; world units */
    float u, v;          /* texels */
    float page, lookup;  /* index into pages / lookups */
    float kind, value;
} ef_scene_vertex;

typedef struct ef_scene_frame {
    unsigned width, height;
    /* screen x = x / z * focal_x + centre_x, likewise y */
    float focal_x, focal_y, centre_x, centre_y;
    unsigned vertex_count, page_count, lookup_count;
    unsigned dropped;    /* polygons without room or with an unknown span */
    uint32_t page_address[EF_SCENE_MAX_PAGES];
    ef_scene_vertex vertices[EF_SCENE_MAX_VERTICES];
    uint8_t pages[EF_SCENE_MAX_PAGES][EF_SCENE_PAGE_BYTES];
    uint8_t lookups[EF_SCENE_MAX_LOOKUPS][256];
    uint8_t blend_table[256][256];
    uint8_t background[EF_SCENE_MAX_WIDTH * EF_SCENE_MAX_HEIGHT];
    uint8_t overlay[EF_SCENE_MAX_WIDTH * EF_SCENE_MAX_HEIGHT];
} ef_scene_frame;

/* The frame on screen, or NULL while the game shows something else
 * (menus, maps). SERIAL changes with every new frame. */
const ef_scene_frame *ef_scene_current(uint64_t *serial);

/* Off: the game's own rasterizer draws everything, as in ef2000-decomp. */
void ef_scene_enable(int enabled);

#endif
