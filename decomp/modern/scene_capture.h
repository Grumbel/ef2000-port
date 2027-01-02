/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_SCENE_CAPTURE_H
#define EF_SCENE_CAPTURE_H

#include <stdint.h>

/* One displayed flight frame, taken from the recovered renderer:
 *
 *   background  what the game drew before the first world polygon
 *   vertices    the world, as camera-space triangles in painter's order
 *   overlay     what it drew afterwards (HUD, messages);
 *               EF_SCENE_KEY marks the pixels nobody touched. It has
 *               overlay_scale times the pixels of the game each way.
 *
 * All colours are palette indices. */

#define EF_SCENE_KEY          0xffu
#define EF_SCENE_MAX_WIDTH    640u
#define EF_SCENE_MAX_HEIGHT   480u
#define EF_SCENE_MAX_VERTICES 98304u
#define EF_SCENE_MAX_PAGES    64u     /* 256x256 texels each */
#define EF_SCENE_MAX_LOOKUPS  256u    /* 256 palette indices each */
#define EF_SCENE_PAGE_BYTES   0x10000u
#define EF_SCENE_MAX_OVERLAY  (1920u * 1440u)

/* The pages of the cockpit's displays, 256x192 texels, also come with more
 * pixels. */
#define EF_SCENE_FINE_PAGES   8u
#define EF_SCENE_FINE_SCALE   4u
#define EF_SCENE_FINE_WIDTH   (256u * EF_SCENE_FINE_SCALE)
#define EF_SCENE_FINE_HEIGHT  (192u * EF_SCENE_FINE_SCALE)

enum ef_scene_kind {
    EF_SCENE_SOLID,          /* value = colour */
    EF_SCENE_SHADED,         /* lookup[value], value interpolated */
    EF_SCENE_TEXTURED,       /* lookup[texel]; value = fine page + 1, or 0 */
    EF_SCENE_MASKED,         /* the same, texel 0 is transparent */
    EF_SCENE_REMAP,          /* screen = lookup[screen] */
    EF_SCENE_BLEND_TEXTURED, /* screen = blend_table[texel][screen] */
    EF_SCENE_STIPPLE,        /* value = colour of every other pixel */
    EF_SCENE_SOFT_POINT      /* radial anti-aliased disc/puff; u,v in -1..1 */
};

typedef struct ef_scene_vertex {
    float x, y, z;       /* right, down, forward; world units */
    float w;             /* 1, or 0 for a direction (the sky) */
    float u, v;          /* texels */
    float page, lookup;  /* index into pages / lookups */
    float kind, value;
    float tile_u, tile_v; /* u and v wrap at this many texels */
} ef_scene_vertex;

typedef struct ef_scene_frame {
    unsigned width, height;
    /* screen x = x / z * focal_x + centre_x, likewise y */
    float focal_x, focal_y, centre_x, centre_y;
    /* Rows; turns the game's camera axes into those of the vertices, which
     * follow the head (ef_scene_set_view). */
    float head[9];
    /* Rows; turns seat-space directions (right, down, forward) into world-space
     * directions (right, down, forward) for the procedural sky shader. */
    float world_from_seat[9];
    int has_sky;
    unsigned vertex_count, page_count, lookup_count;
    unsigned dropped;    /* polygons without room or with an unknown span */
    uint32_t page_address[EF_SCENE_MAX_PAGES];
    uint8_t page_fine[EF_SCENE_MAX_PAGES]; /* index into fine_pages + 1, or 0 */
    /* Changes whenever the texels do; 0 while there are none. */
    uint32_t fine_version[EF_SCENE_FINE_PAGES];
    unsigned overlay_scale;
    ef_scene_vertex vertices[EF_SCENE_MAX_VERTICES];
    uint8_t pages[EF_SCENE_MAX_PAGES][EF_SCENE_PAGE_BYTES];
    uint8_t lookups[EF_SCENE_MAX_LOOKUPS][256];
    uint8_t blend_table[256][256];
    uint8_t background[EF_SCENE_MAX_WIDTH * EF_SCENE_MAX_HEIGHT];
    uint8_t overlay[EF_SCENE_MAX_OVERLAY];
    uint8_t fine_pages[EF_SCENE_FINE_PAGES][EF_SCENE_FINE_WIDTH * EF_SCENE_FINE_HEIGHT];
} ef_scene_frame;

/* The frame on screen, or NULL while the game shows something else
 * (menus, maps). SERIAL changes with every new frame. */
const ef_scene_frame *ef_scene_current(uint64_t *serial);

/* What the next frames have to show beyond the game's own view: everything
 * within the tangents TAN_X and TAN_Y of the forward axis, with the camera
 * turned by HEAD (rows; from the game's camera axes to the viewer's). The
 * overlay always belongs to the unturned camera. */
typedef struct ef_scene_view {
    int wide;     /* 0: exactly the game's view; the rest is ignored */
    float head[9];
    float tan_x, tan_y;
} ef_scene_view;

void ef_scene_set_view(const ef_scene_view *view);

/* Off: the game's own rasterizer draws everything, as in ef2000-decomp. */
void ef_scene_enable(int enabled);

/* Non-zero while the game is inside a flight mission loop (even in software mode). */
int ef_scene_in_flight(void);

#endif
