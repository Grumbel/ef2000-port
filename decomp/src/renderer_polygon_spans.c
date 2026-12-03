/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"

typedef struct polygon_span_job {
    uint32_t reserved;
    uint32_t interpolate_depth;
    uint32_t first_vertex;
    uint8_t reserved1[0xc];
    int32_t first_y;
    int32_t last_y;
    uint32_t reserved2;
    ef_addr32 draw_span;
    ef_addr32 draw_depth_span;
    uint8_t reserved3[0x20];
    ef_addr32 vertex_ring;
} polygon_span_job;

typedef struct polygon_span_vertex {
    uint8_t projected_fields[0x24];
    uint32_t u;
    uint32_t v;
} polygon_span_vertex;

EF_STATIC_ASSERT(polygon_job_first_y, offsetof(polygon_span_job, first_y) == 0x18);
EF_STATIC_ASSERT(polygon_job_draw_depth, offsetof(polygon_span_job, draw_depth_span) == 0x28);
EF_STATIC_ASSERT(polygon_job_vertices, offsetof(polygon_span_job, vertex_ring) == 0x4c);
EF_STATIC_ASSERT(polygon_vertex_u, offsetof(polygon_span_vertex, u) == 0x24);

typedef int32_t polygon_edge_setup(ef_addr32 position, ef_addr32 step,
                                   ef_addr32 start, ef_addr32 end);
#ifdef __WATCOMC__
#pragma aux polygon_edge_setup parm [eax] [edx] [ebx] [ecx] value [eax] modify exact [eax ecx edx]
#endif

extern uint32_t g_view_clip_top, g_view_clip_bottom;
extern uint32_t g_texture_left_u, g_texture_left_v, g_texture_right_u, g_texture_right_v;
extern int32_t g_polygon_left_y, g_polygon_right_y;
extern uint32_t g_polygon_left_x, g_polygon_right_x;
extern uint8_t g_polygon_left_step[], g_polygon_right_step[];
extern ef_addr32 g_polygon_setup_edge, g_polygon_advance_edges, g_polygon_draw_span;

/* The edge and step routines retain their guest addresses in the callbacks. */
extern const uint8_t g_affine_edge_setup[], g_affine_edge_advance[];
extern const uint8_t g_depth_edge_setup[], g_depth_edge_advance[];
extern const uint8_t g_flat_depth_edge_setup[], g_flat_depth_edge_advance[];

static int32_t setup_polygon_edge(ef_addr32 position, ef_addr32 step,
                                 ef_addr32 start, ef_addr32 end)
{
    return ((polygon_edge_setup *)(uintptr_t)g_polygon_setup_edge)(position, step, start, end);
}

/* 0x1016e0. Traverse both edges and render the spans shared by each pair. */
void draw_polygon_spans_1016e0(ef_addr32 job_address)
{
    const polygon_span_job *job = ef_guest_memory_ptr(job_address);
    uint32_t left;
    uint32_t right;
    ef_addr32 ring;
    int32_t last_y;
    int32_t left_rows = 0;
    int32_t right_rows = 0;

    if ((job->first_y >> 16) < (int32_t)g_view_clip_top ||
        (job->last_y >> 16) > (int32_t)g_view_clip_bottom)
        return;

    g_polygon_setup_edge = (ef_addr32)(uintptr_t)g_affine_edge_setup;
    g_polygon_advance_edges = (ef_addr32)(uintptr_t)g_affine_edge_advance;
    g_polygon_draw_span = job->draw_span;
    if (job->interpolate_depth != 0) {
        g_polygon_setup_edge = (ef_addr32)(uintptr_t)g_depth_edge_setup;
        g_polygon_draw_span = job->draw_depth_span;
        g_polygon_advance_edges = (ef_addr32)(uintptr_t)g_depth_edge_advance;
        if (vertex_depth_range_flat_10162c(job_address) != 0) {
            g_polygon_advance_edges = (ef_addr32)(uintptr_t)g_flat_depth_edge_advance;
            g_polygon_setup_edge = (ef_addr32)(uintptr_t)g_flat_depth_edge_setup;
        }
    }

    ring = job->vertex_ring;
    last_y = (int32_t)((uint32_t)job->last_y & 0xffff0000u);
    right = job->first_vertex;
    left = right + EF_U32(ring);

    do {
        int32_t rows;
        while (left_rows == 0) {
            left_rows = setup_polygon_edge((ef_addr32)(uintptr_t)&g_polygon_left_x,
                                          (ef_addr32)(uintptr_t)g_polygon_left_step,
                                          EF_U32(ring + (left + 1u) * 4u),
                                          EF_U32(ring + left * 4u));
            --left;
        }
        while (right_rows == 0) {
            right_rows = setup_polygon_edge((ef_addr32)(uintptr_t)&g_polygon_right_x,
                                           (ef_addr32)(uintptr_t)g_polygon_right_step,
                                           EF_U32(ring + (right + 1u) * 4u),
                                           EF_U32(ring + (right + 2u) * 4u));
            ++right;
        }

        rows = left_rows < right_rows ? left_rows : right_rows;
        if (rows < 0)
            return;
        left_rows -= rows;
        right_rows -= rows;
        pulse_delay_101688(rows);
    } while (g_polygon_left_y < last_y && g_polygon_right_y < last_y);

    if (left_rows == 0 && right_rows == 0) {
        const polygon_span_vertex *vertex = ef_guest_memory_ptr(EF_U32(ring + (left + 1u) * 4u));
        g_texture_left_v = vertex->v;
        g_texture_left_u = vertex->u;
        vertex = ef_guest_memory_ptr(EF_U32(ring + (right + 1u) * 4u));
        g_texture_right_u = vertex->u;
        g_texture_right_v = vertex->v;
        guest_callptr0_x(g_polygon_draw_span);
    }
}
