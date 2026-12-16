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

#ifdef EF_DECOMP_NATIVE
/* The native build reaches these globals and routines by guest address. */
#define g_view_clip_top EF_U32(0x0015bdc8u)
#define g_view_clip_bottom EF_U32(0x0015bdccu)
#define g_texture_left_u EF_U32(0x00485ff0u)
#define g_texture_left_v EF_U32(0x00485ff4u)
#define g_texture_right_u EF_U32(0x00485fd8u)
#define g_texture_right_v EF_U32(0x00485fdcu)
#define g_polygon_left_y EF_S32(0x00485fecu)
#define g_polygon_right_y EF_S32(0x00485fd4u)
#define g_polygon_setup_edge EF_U32(0x00486da8u)
#define g_polygon_advance_edges EF_U32(0x00486da0u)
#define g_polygon_draw_span EF_U32(0x00486da4u)
#define POLYGON_LEFT_EDGE 0x00485fe8u
#define POLYGON_RIGHT_EDGE 0x00485fd0u
#define POLYGON_LEFT_STEP 0x00486d70u
#define POLYGON_RIGHT_STEP 0x00486d40u
#define AFFINE_EDGE_SETUP 0x0010157cu
#define AFFINE_EDGE_ADVANCE 0x00101040u
#define DEPTH_EDGE_SETUP 0x00101370u
#define DEPTH_EDGE_ADVANCE 0x001011f8u
#define FLAT_DEPTH_EDGE_SETUP 0x001014a4u
#define FLAT_DEPTH_EDGE_ADVANCE 0x001010f4u
#else
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_view_clip_top;
extern uint32_t g_view_clip_bottom;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_texture_left_u;
extern uint32_t g_texture_left_v;
extern uint32_t g_texture_right_u;
extern uint32_t g_texture_right_v;
#endif
extern int32_t g_polygon_right_y;
#ifndef EF_DECOMP_NATIVE
extern int32_t g_polygon_left_y;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_polygon_left_x;
extern uint32_t g_polygon_right_x;
#endif
extern uint8_t g_polygon_left_step[], g_polygon_right_step[];
extern ef_addr32 g_polygon_setup_edge, g_polygon_advance_edges, g_polygon_draw_span;

/* The edge and step routines retain their guest addresses in the callbacks. */
extern const uint8_t g_affine_edge_setup[], g_affine_edge_advance[];
extern const uint8_t g_depth_edge_setup[], g_depth_edge_advance[];
extern const uint8_t g_flat_depth_edge_setup[], g_flat_depth_edge_advance[];
#define POLYGON_LEFT_EDGE (ef_guest_address(&g_polygon_left_x))
#define POLYGON_RIGHT_EDGE (ef_guest_address(&g_polygon_right_x))
#define POLYGON_LEFT_STEP (ef_guest_address(g_polygon_left_step))
#define POLYGON_RIGHT_STEP (ef_guest_address(g_polygon_right_step))
#define AFFINE_EDGE_SETUP (ef_guest_address(g_affine_edge_setup))
#define AFFINE_EDGE_ADVANCE (ef_guest_address(g_affine_edge_advance))
#define DEPTH_EDGE_SETUP (ef_guest_address(g_depth_edge_setup))
#define DEPTH_EDGE_ADVANCE (ef_guest_address(g_depth_edge_advance))
#define FLAT_DEPTH_EDGE_SETUP (ef_guest_address(g_flat_depth_edge_setup))
#define FLAT_DEPTH_EDGE_ADVANCE (ef_guest_address(g_flat_depth_edge_advance))
#endif

static int32_t setup_polygon_edge(ef_addr32 position, ef_addr32 step,
                                 ef_addr32 start, ef_addr32 end)
{
#ifdef EF_DECOMP_NATIVE
    return (int32_t)guest_callptr4_ret_x(g_polygon_setup_edge, position, step, start, end);
#else
    return ((polygon_edge_setup *)(uintptr_t)g_polygon_setup_edge)(position, step, start, end);
#endif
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

    g_polygon_setup_edge = AFFINE_EDGE_SETUP;
    g_polygon_advance_edges = AFFINE_EDGE_ADVANCE;
    g_polygon_draw_span = job->draw_span;
    if (job->interpolate_depth != 0) {
        g_polygon_setup_edge = DEPTH_EDGE_SETUP;
        g_polygon_draw_span = job->draw_depth_span;
        g_polygon_advance_edges = DEPTH_EDGE_ADVANCE;
        if (vertex_depth_range_flat_10162c(job_address) != 0) {
            g_polygon_advance_edges = FLAT_DEPTH_EDGE_ADVANCE;
            g_polygon_setup_edge = FLAT_DEPTH_EDGE_SETUP;
        }
    }

    ring = job->vertex_ring;
    last_y = (int32_t)((uint32_t)job->last_y & 0xffff0000u);
    right = job->first_vertex;
    left = right + EF_U32(ring);

    do {
        int32_t rows;
        while (left_rows == 0) {
            left_rows = setup_polygon_edge(POLYGON_LEFT_EDGE,
                                          POLYGON_LEFT_STEP,
                                          EF_U32(ring + (left + 1u) * 4u),
                                          EF_U32(ring + left * 4u));
            --left;
        }
        while (right_rows == 0) {
            right_rows = setup_polygon_edge(POLYGON_RIGHT_EDGE,
                                           POLYGON_RIGHT_STEP,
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

/* 0x1018a0, 64 bytes. Render object handler: flag the job (+4) when any
 * vertex of its list (+0x4c: count, then vertex pointers) has a depth (+8)
 * of at most 0x2000000, then draw its spans. */
void draw_polygon_spans_near_1018a0(ef_addr32 job_address)
{
	ef_addr32 list = EF_U32(job_address + 0x4cu);
	int32_t count = EF_S32(list);
	int32_t i;

	for (i = 0; i < count; ++i)
		if (EF_S32(EF_U32(list + 4u + 4u * (uint32_t)i) + 8u) <= 0x2000000)
			break;
	EF_U32(job_address + 4u) = i != count;
	draw_polygon_spans_1016e0(job_address);
}
