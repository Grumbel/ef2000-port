/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

typedef struct EF_PACKED ef_terrain_index_quad {
    uint16_t index;
    uint16_t reserved;
    uint16_t vertex_words[8];
} ef_terrain_index_quad;

typedef struct EF_PACKED ef_terrain_colour_quad {
    uint16_t count;
    uint8_t shades[4];
    uint16_t vertex_words[8];
} ef_terrain_colour_quad;

EF_STATIC_ASSERT(ef_terrain_index_quad_words, offsetof(ef_terrain_index_quad, vertex_words) == 4);
EF_STATIC_ASSERT(ef_terrain_colour_quad_shades, offsetof(ef_terrain_colour_quad, shades) == 2);
EF_STATIC_ASSERT(ef_terrain_colour_quad_words, offsetof(ef_terrain_colour_quad, vertex_words) == 6);
EF_STATIC_ASSERT(ef_terrain_colour_quad_size, sizeof(ef_terrain_colour_quad) == 22);

extern uint8_t g_terrain_use_quad_shades;
extern uint8_t g_terrain_reverse_quad_shades;
extern uint16_t g_terrain_previous_quad_index;
extern uint16_t g_terrain_current_quad_index;
extern ef_terrain_colour_quad g_terrain_colour_quad;

/* 0xd8170, 329 bytes including its two out-of-line branches. */
void render_terrain_quad(ef_addr32 stream)
{
    const ef_terrain_index_quad *quad = ef_guest_memory_ptr(stream);
    uint8_t shade;
    unsigned i;

    if (g_terrain_use_quad_shades == 0u) {
        render_index_stream_c4d43(stream);
        return;
    }

    if (g_terrain_reverse_quad_shades != 0u) {
        shade = (uint8_t)g_terrain_previous_quad_index;
        g_terrain_colour_quad.shades[0] = shade;
        g_terrain_colour_quad.shades[1] = shade;
        shade = (uint8_t)quad->index;
        g_terrain_colour_quad.shades[2] = shade;
        g_terrain_colour_quad.shades[3] = shade;
    } else {
        shade = (uint8_t)quad->index;
        g_terrain_colour_quad.shades[0] = shade;
        g_terrain_colour_quad.shades[1] = shade;
        shade = (uint8_t)g_terrain_previous_quad_index;
        g_terrain_colour_quad.shades[2] = shade;
        g_terrain_colour_quad.shades[3] = shade;
    }

    for (i = 0; i < 8u; ++i)
        g_terrain_colour_quad.vertex_words[i] = quad->vertex_words[i];
    render_colour_stream_c49c4((ef_addr32)(uintptr_t)&g_terrain_colour_quad);
    g_terrain_previous_quad_index = g_terrain_current_quad_index;
}
