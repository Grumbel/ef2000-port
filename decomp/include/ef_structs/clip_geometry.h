/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CLIP_GEOMETRY_H
#define EF_STRUCTS_CLIP_GEOMETRY_H

#include "ef_types.h"

enum {
    EF_CLIP_VERTEX_TEXTURE = 2,
    EF_CLIP_VERTEX_SHADE = 4
};

typedef struct EF_PACKED ef_clip_plane {
    int32_t normal[3];
    uint32_t offset_low;
    uint32_t offset_high;
    ef_addr32 outside_test;
} ef_clip_plane;

typedef struct EF_PACKED ef_clip_vertex {
    int32_t xyz[3];
    uint8_t reserved_0c[0x14];
    uint32_t flags;
    int32_t u;
    int32_t v;
    int32_t shade;
} ef_clip_vertex;

EF_STATIC_ASSERT(clip_plane_offset_low_off, offsetof(ef_clip_plane, offset_low) == 0xc);
EF_STATIC_ASSERT(clip_plane_offset_high_off, offsetof(ef_clip_plane, offset_high) == 0x10);
EF_STATIC_ASSERT(clip_plane_test_off, offsetof(ef_clip_plane, outside_test) == 0x14);
EF_STATIC_ASSERT(clip_vertex_flags_off, offsetof(ef_clip_vertex, flags) == 0x20);
EF_STATIC_ASSERT(clip_vertex_u_off, offsetof(ef_clip_vertex, u) == 0x24);
EF_STATIC_ASSERT(clip_vertex_v_off, offsetof(ef_clip_vertex, v) == 0x28);
EF_STATIC_ASSERT(clip_vertex_shade_off, offsetof(ef_clip_vertex, shade) == 0x2c);
EF_STATIC_ASSERT(clip_vertex_size, sizeof(ef_clip_vertex) == 0x30);

#endif
