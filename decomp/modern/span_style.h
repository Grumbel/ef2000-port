/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_SPAN_STYLE_H
#define EF_SPAN_STYLE_H

#include <stdint.h>

#include "ef_abi.h"
#include "scene_capture.h"

/* How the game's rasterizer fills the polygon it is about to draw. */
typedef struct ef_span_style {
    enum ef_scene_kind kind;
    uint8_t colour;              /* EF_SCENE_SOLID and EF_SCENE_STIPPLE */
    uint8_t lookup[256];         /* if has_lookup */
    int has_lookup;
    ef_addr32 page;              /* 256x256 texels, or 0 */
    const uint8_t *blend_table;  /* 256x256, EF_SCENE_BLEND_TEXTURED */
    unsigned tile_u, tile_v;     /* texels after which the page repeats */
} ef_span_style;

/* 0 for a span routine that is not known. */
int ef_read_span_style(ef_span_style *style, uint32_t span);

#endif
