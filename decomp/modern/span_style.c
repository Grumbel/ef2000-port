/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "span_style.h"

#include <string.h>

#include "ef_globals.h"
#include "ef_mem.h"

#define TEXTURE_BASE    EF_U32(0x00485fa0u)
#define TEXTURE_OFFSET  EF_U32(0x00485fa4u)
#define SHADOW_REMAP    0x00164670u
#define SEE_THROUGH     0x00164770u
#define BLEND_TABLES    0x00433f34u
#define BLEND_TABLE     EF_U32(0x00160000u)

static void use_lookup(ef_span_style *style, ef_addr32 table)
{
    memcpy(style->lookup, ef_guest_memory_ptr(table), sizeof(style->lookup));
    style->has_lookup = 1;
}

/* Shapes can select a part of a page (stream opcode 0x83), which then
 * repeats. Only these span routines apply its masks. */
static void read_tile(ef_span_style *style, uint32_t span)
{
    uint32_t mask = 0xffffu;

    if (span == 0x000ff3bcu || span == 0x000ff498u)
        mask = g_affine_texture_index_mask;
    else if (span == 0x000d4370u || span == 0x000ff81cu)
        mask = g_texture_coordinate_mask;
    style->tile_u = (mask & 0xffu) + 1u;
    style->tile_v = ((mask >> 8) & 0xffu) + 1u;
}

int ef_read_span_style(ef_span_style *style, uint32_t span)
{
    unsigned i;

    memset(style, 0, sizeof(*style));
    read_tile(style, span);
    switch (span) {
    case 0x000d4510u: /* solid */
        style->kind = EF_SCENE_SOLID;
        style->colour = g_renderer_colour;
        break;
    case 0x000d4430u: /* shaded, dithered */
    case 0x000d44b0u: /* shaded */
    case 0x000ff214u:
        style->kind = EF_SCENE_SHADED;
        use_lookup(style, g_texture_shade_page);
        break;
    case 0x000d3cb0u:
    case 0x000d3900u:
    case 0x000ff3bcu:
    case 0x000ff498u:
        style->kind = EF_SCENE_TEXTURED;
        use_lookup(style, g_texture_shade_page);
        style->page = TEXTURE_BASE + TEXTURE_OFFSET;
        break;
    case 0x000d4250u:
    case 0x000d42b0u:
    case 0x000d4370u:
    case 0x000d3e50u:
    case 0x000ff81cu:
        style->kind = EF_SCENE_MASKED;
        use_lookup(style, g_texture_shade_page);
        style->page = TEXTURE_BASE + TEXTURE_OFFSET;
        break;
    case 0x000d5a90u: /* blended with the screen, by texel */
    case 0x000d53ffu:
        style->kind = EF_SCENE_BLEND_TEXTURED;
        style->blend_table = ef_guest_memory_ptr(BLEND_TABLES + BLEND_TABLE * 0x4004u);
        style->page = TEXTURE_BASE + TEXTURE_OFFSET;
        break;
    case 0x000ff184u:
        style->kind = EF_SCENE_REMAP;
        use_lookup(style, SHADOW_REMAP);
        break;
    case 0x000ff1ccu:
        style->kind = EF_SCENE_REMAP;
        use_lookup(style, SEE_THROUGH);
        break;
    /* The logical spans combine palette indices, which is a remap too. */
    case 0x000ff0f4u:
    case 0x000ff13cu:
    case 0x000ff0acu:
        style->kind = EF_SCENE_REMAP;
        style->has_lookup = 1;
        for (i = 0; i < 256u; ++i)
            style->lookup[i] = (uint8_t)(span == 0x000ff0f4u ? i & g_renderer_colour :
                                         span == 0x000ff13cu ? i | g_renderer_colour :
                                         i ^ g_renderer_colour);
        break;
    case 0x000ff054u:
        style->kind = EF_SCENE_STIPPLE;
        style->colour = EF_U8(g_texture_shade_page + g_renderer_colour);
        break;
    default:
        return 0;
    }
    return 1;
}
