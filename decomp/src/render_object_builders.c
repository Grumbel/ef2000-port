/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Polygon builders that the shape substreams 0x7a, 0x7b/0x93 and 0x7c
 * install in the hook slots 0x159178..0x159188. Each fills the current
 * render object at 0x420970 from COUNT vertex words at LIST (ESI, ECX in
 * the original), hands it to 0xd23d8 and returns the advanced ESI. */

#include <stdint.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define RENDER_OBJECT      0x00420970u
#define RENDER_VERTICES    0x004209d0u
#define TEXTURE_U          0x0015997cu
#define TEXTURE_V          0x0015997eu

static void begin_render_object(uint32_t count)
{
    g_current_render_object_clip_mask = 1u;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = RENDER_VERTICES;
    g_current_render_vertex_count = count;
}

/* Texture coordinates from the polygon UVs at 0x15997c, shifted into the
 * span format and less BIAS, then the vertex is marked textured (bit 1)
 * and not shaded (bit 2). */
static void add_textured_vertices(ef_addr32 list, uint32_t count, unsigned shift, uint32_t bias)
{
    uint32_t i;

    for (i = 0; i < count; i++) {
        ef_addr32 v = g_renderer_vertex_base + EF_U16(list + i * 2u);

        EF_U32(v + 0x24u) = ((uint32_t)EF_U16(TEXTURE_U + i * 4u) << shift) - bias;
        EF_U32(v + 0x28u) = ((uint32_t)EF_U16(TEXTURE_V + i * 4u) << shift) - bias;
        EF_U8(v + 0x20u) = (uint8_t)((EF_U8(v + 0x20u) | 2u) & 0xfbu);
        g_current_render_object_clip_mask &= EF_U32(v + 0x20u);
        EF_U32(RENDER_VERTICES + 4u + i * 4u) = v;
    }
}

/* The shade page is the identity part of the remap table: colour 0 is 0,
 * 0x80 is 0x80 and 0xff is 0xff. Only then may 0x15b960 select the masked
 * spans. */
static uint32_t masked_texture_allowed(void)
{
    ef_addr32 page = g_texture_shade_page;
    uint32_t masked = g_texture_atlas_bias;

    if (page != g_texture_remap_base)
        masked = 0u;
    if (EF_U8(page) != 0u || EF_U8(page + 0x80u) != 0x80u || EF_U8(page + 0xffu) != 0xffu)
        masked = 0u;
    return masked;
}

/* 0xd27c4: textured polygon, edge setup 0x1018a0. */
ef_addr32 build_textured_polygon_d27c4(ef_addr32 list, uint32_t count)
{
    unsigned shift = 16u;

    begin_render_object(count);
    g_current_render_object_span = 0x000ff3bcu;
    g_render_span_argument = EF_U32(0x0015b880u);
    if (g_renderer_fixed_texture_mode != 0u) {
        shift = 9u;
        g_current_render_object_span = 0x000d3cb0u;
        g_render_span_argument = EF_U32(0x0015b87cu);
    }
    g_current_render_object_prepare = 0x001018a0u;
    add_textured_vertices(list, count, shift, 0u);
    process_render_object_d23d8(RENDER_OBJECT);
    return list + count * 2u;
}

/* 0xd28e0: shaded and textured polygon with per-vertex shades from
 * 0x15977c and texture coordinates from 0x15b89c / 0x15b8c4. */
ef_addr32 build_shaded_textured_polygon_d28e0(ef_addr32 list, uint32_t count)
{
    uint32_t i;

    begin_render_object(count);
    g_current_render_object_prepare = 0x001016e0u;
    g_current_render_object_span = 0x000ff28cu;
    for (i = 0; i < count; i++) {
        ef_addr32 v = g_renderer_vertex_base + EF_U16(list + i * 2u);

        EF_U32(v + 0x2cu) = EF_U32(0x0015977cu + i * 4u) << 8;
        EF_U32(v + 0x24u) = EF_U32(0x0015b89cu + i * 4u) << 17;
        EF_U32(v + 0x28u) = EF_U32(0x0015b8c4u + i * 4u) << 20;
        EF_U8(v + 0x20u) |= 6u;
        g_current_render_object_clip_mask &= EF_U32(v + 0x20u);
        EF_U32(RENDER_VERTICES + 4u + i * 4u) = v;
    }
    process_render_object_d23d8(RENDER_OBJECT);
    return list + count * 2u;
}

/* 0xd2e88: transparent textured polygon. */
ef_addr32 build_transparent_textured_polygon_d2e88(ef_addr32 list, uint32_t count)
{
    int fixed = g_renderer_fixed_texture_mode != 0u;

    begin_render_object(count);
    g_current_render_object_prepare = 0x001018a0u;
    g_current_render_object_span = fixed ? 0x000d42b0u : 0x000d4370u;
    g_render_span_argument = EF_U32(fixed ? 0x0015b884u : 0x0015b888u);
    add_textured_vertices(list, count, fixed ? 9u : 16u, 0u);
    process_render_object_d23d8(RENDER_OBJECT);
    return list + count * 2u;
}

/* 0xd2fb0: textured polygon that may use the masked spans, which take
 * coordinates biased by half a texel row. */
ef_addr32 build_masked_textured_polygon_d2fb0(ef_addr32 list, uint32_t count)
{
    uint32_t masked;
    unsigned shift;

    begin_render_object(count);
    masked = masked_texture_allowed();
    if (g_renderer_fixed_texture_mode != 0u) {
        shift = 9u;
        if (masked == 0u) {
            g_current_render_object_span = 0x000d3cb0u;
            g_render_span_argument = EF_U32(0x0015b87cu);
        } else {
            g_current_render_object_span = 0x000d45e0u;
            g_render_span_argument = 0x000d45e0u;
        }
    } else {
        shift = 16u;
        if (masked == 0u) {
            g_current_render_object_span = 0x000ff3bcu;
            g_render_span_argument = EF_U32(0x0015b880u);
        } else {
            g_current_render_object_span = 0x000ff498u;
            g_render_span_argument = 0x000ff498u;
        }
    }
    g_current_render_object_prepare = 0x001018a0u;
    add_textured_vertices(list, count, shift, masked << 15);
    process_render_object_d23d8(RENDER_OBJECT);
    return list + count * 2u;
}

/* 0xd321c: transparent form of 0xd2fb0. Its masked flag starts at zero and
 * the shade-page checks only ever clear it, so the unmasked spans are
 * always used. */
ef_addr32 build_transparent_masked_polygon_d321c(ef_addr32 list, uint32_t count)
{
    int fixed = g_renderer_fixed_texture_mode != 0u;

    begin_render_object(count);
    g_current_render_object_span = fixed ? 0x000d4250u : 0x000ff81cu;
    g_current_render_object_prepare = 0x001018a0u;
    g_render_span_argument = g_current_render_object_span;
    add_textured_vertices(list, count, fixed ? 9u : 16u, 0u);
    process_render_object_d23d8(RENDER_OBJECT);
    return list + count * 2u;
}
