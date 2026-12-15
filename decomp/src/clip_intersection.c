/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

typedef void (EF_CDECL *clip_diagnostic)(ef_addr32 format, ...);

static int32_t fixed_plane_product(const ef_clip_plane *plane, const int32_t xyz[3],
                                   uint64_t offset)
{
    uint64_t total = offset;

    total += (uint64_t)((int64_t)plane->normal[0] * xyz[0]);
    total += (uint64_t)((int64_t)plane->normal[1] * xyz[1]);
    total += (uint64_t)((int64_t)plane->normal[2] * xyz[2]);
    return (int32_t)(uint32_t)(total >> 16);
}

/* 0xce5f8, 553 bytes. Allocate a scratch vertex where an edge meets a plane. */
ef_addr32 intersect_clip_edge_ce5f8(ef_addr32 plane_address, ef_addr32 first, ef_addr32 second)
{
    const ef_clip_plane *plane = ef_guest_memory_ptr(plane_address);
    const ef_clip_vertex *from = ef_guest_memory_ptr(first);
    const ef_clip_vertex *to = ef_guest_memory_ptr(second);
    ef_addr32 result;
    ef_clip_vertex *out;
    int32_t origin[3];
    int32_t delta[3];
    int32_t from_distance;
    int32_t to_distance;
    int32_t numerator;
    int32_t denominator;
    int32_t du;
    int32_t dv;
    uint64_t offset;
    unsigned axis;

    from_distance = approx_distance3_ce578(from->xyz[0], from->xyz[1], from->xyz[2]);
    to_distance = approx_distance3_ce578(to->xyz[0], to->xyz[1], to->xyz[2]);
    if (to_distance > from_distance) {
        const ef_clip_vertex *swap = from;
        from = to;
        to = swap;
    }

    result = g_clip_vertex_cursor;
    out = ef_guest_memory_ptr(result);
    out->flags = 0;
    g_clip_vertex_cursor = result + sizeof(*out);
    for (axis = 0; axis < 3; ++axis) {
        origin[axis] = from->xyz[axis];
        delta[axis] = (int32_t)((uint32_t)to->xyz[axis] - (uint32_t)origin[axis]);
    }

    denominator = fixed_plane_product(plane, delta, 0);
    if (denominator == 0)
#ifdef EF_DECOMP_NATIVE
        /* The fatal hook does not return; its extra format values are lost. */
        guest_callptr1_x(g_gui_error_hook, (ef_addr32)(uintptr_t)g_clip_parallel_message);
#else
        ((clip_diagnostic)(uintptr_t)g_gui_error_hook)((ef_addr32)(uintptr_t)g_clip_parallel_message,
            plane->normal[0], plane->normal[1], plane->normal[2], delta[0], delta[1], delta[2]);
#endif

    offset = ((uint64_t)plane->offset_high << 32) | plane->offset_low;
    numerator = (int32_t)(0u - (uint32_t)fixed_plane_product(plane, origin, offset));
    for (axis = 0; axis < 3; ++axis)
        out->xyz[axis] = (int32_t)((uint32_t)origin[axis] +
                                  (uint32_t)muldiv_fddb0(delta[axis], numerator, denominator));

    if (from->flags & EF_CLIP_VERTEX_TEXTURE) {
        du = (int32_t)((uint32_t)to->u - (uint32_t)from->u);
        dv = (int32_t)((uint32_t)to->v - (uint32_t)from->v);
        out->u = (int32_t)((uint32_t)from->u + (uint32_t)muldiv_fddb0(du, numerator, denominator));
        out->v = (int32_t)((uint32_t)from->v + (uint32_t)muldiv_fddb0(dv, numerator, denominator));
        out->flags |= EF_CLIP_VERTEX_TEXTURE;
    }
    if (from->flags & EF_CLIP_VERTEX_SHADE) {
        int32_t diff = (int32_t)((uint32_t)to->shade - (uint32_t)from->shade);
        int32_t step = muldiv_fddb0(diff, numerator, denominator);
        out->flags |= EF_CLIP_VERTEX_SHADE;
        out->shade = (int32_t)((uint32_t)from->shade + (uint32_t)step);
    }
    return result;
}
