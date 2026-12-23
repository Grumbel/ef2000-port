/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* Accessed prefix only, not the complete render-object allocation. */
typedef struct {
    uint8_t header[0x10];
    int32_t min_x, max_x, min_y, max_y;
    uint8_t dispatch[0x0c];
    uint16_t flags;
    uint8_t reserved[2];
    int32_t min_3x, min_3y, min_3z, max_3x, max_3y, max_3z;
} ef_render_bounds_prefix;

EF_STATIC_ASSERT(render_bounds_min_x, offsetof(ef_render_bounds_prefix, min_x) == 0x10);
EF_STATIC_ASSERT(render_bounds_max_x, offsetof(ef_render_bounds_prefix, max_x) == 0x14);
EF_STATIC_ASSERT(render_bounds_min_y, offsetof(ef_render_bounds_prefix, min_y) == 0x18);
EF_STATIC_ASSERT(render_bounds_max_y, offsetof(ef_render_bounds_prefix, max_y) == 0x1c);
EF_STATIC_ASSERT(render_bounds_flags, offsetof(ef_render_bounds_prefix, flags) == 0x2c);
EF_STATIC_ASSERT(render_bounds_min_3x, offsetof(ef_render_bounds_prefix, min_3x) == 0x30);
EF_STATIC_ASSERT(render_bounds_min_3y, offsetof(ef_render_bounds_prefix, min_3y) == 0x34);
EF_STATIC_ASSERT(render_bounds_min_3z, offsetof(ef_render_bounds_prefix, min_3z) == 0x38);
EF_STATIC_ASSERT(render_bounds_max_3x, offsetof(ef_render_bounds_prefix, max_3x) == 0x3c);
EF_STATIC_ASSERT(render_bounds_max_3y, offsetof(ef_render_bounds_prefix, max_3y) == 0x40);
EF_STATIC_ASSERT(render_bounds_max_3z, offsetof(ef_render_bounds_prefix, max_3z) == 0x44);

static uint8_t bounds_plane_test(ef_addr32 callback_slot, ef_addr32 plane,
                               uint32_t x, uint32_t y, uint32_t z)
{
    /* Original callback registers: EAX=plane, EDX=x, EBX=y, ECX=z; AL result. */
    return (uint8_t)guest_callptr4_ret_x(EF_U32(callback_slot), plane, x, y, z);
}

/* 0xd2130, 416 bytes. EAX=object; preserve every other GPR. Accumulate
 * classification flags without clearing old bits, as in the original. */
void classify_render_bounds_d2130(ef_addr32 object)
{
    if ((EF_U8(object + 0x2cu) & 1u) != 0u) {
        int32_t clip_min_x;

        compute_vertex_bounds_d1fc0(object);
        clip_min_x = g_render_clip_min_x;
        if (clip_min_x > EF_S32(object + 0x14u) ||
            g_render_clip_max_x < EF_S32(object + 0x10u) ||
            g_render_clip_min_y > EF_S32(object + 0x1cu) ||
            g_render_clip_max_y < EF_S32(object + 0x18u)) {
            EF_U8(object + 0x2cu) |= 8u;
            return;
        }
        if (clip_min_x > EF_S32(object + 0x10u))
            EF_U8(object + 0x2cu) |= 0x10u;
        if (g_render_clip_max_x < EF_S32(object + 0x14u))
            EF_U8(object + 0x2cu) |= 0x20u;
        if (g_render_clip_min_y > EF_S32(object + 0x18u))
            EF_U8(object + 0x2cu) |= 0x40u;
        if (g_render_clip_max_y < EF_S32(object + 0x1cu))
            EF_U8(object + 0x2cu) |= 0x80u;
        return;
    }

    compute_point_bounds_d2040(object);
    /* Preserve plane order and short-circuit rejection. Each call reads
     * current object bounds; callbacks are not assumed to be pure. */
    if (bounds_plane_test(0x0042087cu, 0x00420868u, 0u, 0u, EF_U32(object + 0x44u)) ||
        bounds_plane_test(0x0042083cu, 0x00420828u, EF_U32(object + 0x3cu), 0u, EF_U32(object + 0x44u)) ||
        bounds_plane_test(0x0042089cu, 0x00420888u, EF_U32(object + 0x30u), 0u, EF_U32(object + 0x44u)) ||
        bounds_plane_test(0x0042085cu, 0x00420848u, 0u, EF_U32(object + 0x34u), EF_U32(object + 0x44u)) ||
        bounds_plane_test(0x0042081cu, 0x00420808u, 0u, EF_U32(object + 0x40u), EF_U32(object + 0x44u))) {
        EF_U8(object + 0x2cu) |= 8u;
        return;
    }
    if (bounds_plane_test(0x0042087cu, 0x00420868u, 0u, 0u, EF_U32(object + 0x38u)))
        EF_U8(object + 0x2du) |= 1u;
    if (bounds_plane_test(0x0042083cu, 0x00420828u, EF_U32(object + 0x30u), 0u, EF_U32(object + 0x38u)))
        EF_U8(object + 0x2cu) |= 0x10u;
    if (bounds_plane_test(0x0042089cu, 0x00420888u, EF_U32(object + 0x3cu), 0u, EF_U32(object + 0x38u)))
        EF_U8(object + 0x2cu) |= 0x20u;
    if (bounds_plane_test(0x0042081cu, 0x00420808u, 0u, EF_U32(object + 0x34u), EF_U32(object + 0x38u)))
        EF_U8(object + 0x2cu) |= 0x40u;
    if (bounds_plane_test(0x0042085cu, 0x00420848u, 0u, EF_U32(object + 0x40u), EF_U32(object + 0x38u)))
        EF_U8(object + 0x2cu) |= 0x80u;
}

/* 0xce51c: the sign of y*b + z*c for a plane through the origin with no x
 * term (EAX plane, EBX y, ECX z). 1 when the point is behind it. */
uint8_t plane_eval_yz_ce51c(ef_addr32 plane, int32_t x, int32_t y, int32_t z)
{
    (void)x;
    return (int64_t)EF_S32(plane + 4u) * y + (int64_t)EF_S32(plane + 8u) * z < 0;
}

/* 0xce538: the sign of x*a + z*c for a plane through the origin with no y
 * term (EAX plane, EDX x, ECX z). */
uint8_t plane_eval_xz_ce538(ef_addr32 plane, int32_t x, int32_t y, int32_t z)
{
    (void)y;
    return (int64_t)EF_S32(plane) * x + (int64_t)EF_S32(plane + 8u) * z < 0;
}

/* 0x5f588, 172 bytes. Turn direction of three points: 1, -1 (0xff) or 0, with a collinear tiebreak. */
uint8_t turn_direction_5f588(ef_addr32 a, ef_addr32 b, ef_addr32 c)
{
    int32_t dx1 = (int16_t)(EF_U16(b) - EF_U16(a));
    int32_t dy1 = (int16_t)(EF_U16(b + 2u) - EF_U16(a + 2u));
    int32_t dx2 = (int16_t)(EF_U16(c) - EF_U16(a));
    int32_t dy2 = (int16_t)(EF_U16(c + 2u) - EF_U16(a + 2u));
    int32_t left = dy2 * dx1;
    int32_t right = dy1 * dx2;

    if (left > right)
        return 1;
    if (left < right)
        return 0xff;
    if (dx1 * dx2 < 0 || dy1 * dy2 < 0)
        return 0xff;
    if (dx1 * dx1 + dy1 * dy1 < dx2 * dx2 + dy2 * dy2)
        return 1;
    return 0;
}

/* 0xceb40, 183 bytes. Test a point (z, y, x on the stack after a margin) against the five planes at 0x15b79c: returns 1 when a coordinate is outside +-0x40000000 or the point is more than margin outside a plane, otherwise 0; stores the smallest remaining distance at 0x4208a8 (cdecl, 4 stack args). */
uint32_t point_in_view_volume_ceb40(int32_t margin, int32_t z, int32_t y, int32_t x)
{
    int32_t negmargin = -margin;
    uint32_t i;
    g_view_minimum_plane_distance = 0x7d00;
    if (z > 0x40000000 || z < (int32_t)0xc0000000)
        return 1;
    if (x > 0x40000000 || x < (int32_t)0xc0000000)
        return 1;
    if (y > 0x40000000 || y < (int32_t)0xc0000000)
        return 1;
    for (i = 0; i < 0x28u; i += 8u) {
        int32_t dist = (int32_t)plane_eval_hi_ce4dc(EF_U32(0x0015b79cu + i), (int32_t)x, (int32_t)y, (int32_t)z);
        if (dist < negmargin)
            return 1;
        dist += negmargin;
        if (dist < g_view_minimum_plane_distance)
            g_view_minimum_plane_distance = dist;
    }
    return 0;
}

/* 0xd1fc0, 127 bytes. Compute (once) the 2D bounding box of an object's vertex list into fields 0x10..0x1c. */
void compute_vertex_bounds_d1fc0(ef_addr32 object)
{
    ef_addr32 list;
    ef_addr32 cur;
    ef_addr32 end;
    int32_t max_x = (int32_t)0x80000000;
    int32_t min_x = 0x7fffffff;
    int32_t max_y = (int32_t)0x80000000;
    int32_t min_y = 0x7fffffff;

    if ((EF_U8(object + 0x2cu) & 2u) != 0)
        return;
    list = EF_U32(object + 0x4cu);
    cur = list + 4u;
    end = cur + EF_U32(list) * 4u;
    do {
        ef_addr32 v = EF_U32(cur);
        int32_t x = EF_S32(v + 0x18u);
        int32_t y = EF_S32(v + 0x1cu);
        if (y < min_y) min_y = y;
        if (y > max_y) max_y = y;
        if (x < min_x) min_x = x;
        if (x > max_x) max_x = x;
        cur += 4u;
    } while (cur < end);
    EF_S32(object + 0x14u) = max_x;
    EF_S32(object + 0x10u) = min_x;
    EF_S32(object + 0x1cu) = max_y;
    EF_S32(object + 0x18u) = min_y;
    EF_U8(object + 0x2cu) = (uint8_t)(EF_U8(object + 0x2cu) | 2u);
}

/* 0xd2040, 205 bytes. Compute (once) the 3D bounding box of an object's points into fields 0x30..0x44. */
void compute_point_bounds_d2040(ef_addr32 object)
{
    ef_addr32 list;
    int32_t n;
    int32_t i;
    int32_t min_x = 0x7fffffff;
    int32_t min_y = 0x7fffffff;
    int32_t min_z = 0x7fffffff;
    int32_t max_x = (int32_t)0x80000000;
    int32_t max_y = (int32_t)0x80000000;
    int32_t max_z = (int32_t)0x80000000;

    if ((EF_U8(object + 0x2cu) & 4u) != 0)
        return;
    list = EF_U32(object + 0x4cu);
    n = EF_S32(list);
    for (i = 0; i < n; i++) {
        ef_addr32 pt = EF_U32(list + 4u + (uint32_t)i * 4u);
        int32_t x = EF_S32(pt);
        int32_t y = EF_S32(pt + 4u);
        int32_t z = EF_S32(pt + 8u);
        if (x < min_x) min_x = x;
        if (y < min_y) min_y = y;
        if (z < min_z) min_z = z;
        if (x > max_x) max_x = x;
        if (y > max_y) max_y = y;
        if (z > max_z) max_z = z;
    }
    EF_S32(object + 0x30u) = min_x;
    EF_S32(object + 0x3cu) = max_x;
    EF_S32(object + 0x34u) = min_y;
    EF_S32(object + 0x38u) = min_z;
    EF_S32(object + 0x40u) = max_y;
    EF_S32(object + 0x44u) = max_z;
    EF_U8(object + 0x2cu) = (uint8_t)(EF_U8(object + 0x2cu) | 4u);
}

/* 0xd22d0, 80 bytes. Return 1 when the three records' 16.16 (x,y) points form a clockwise triangle (negative cross product). */
uint8_t triangle_is_clockwise_d22d0(ef_addr32 triangle)
{
    ef_addr32 p0 = EF_U32(triangle);
    ef_addr32 p1 = EF_U32(triangle + 4u);
    ef_addr32 p2 = EF_U32(triangle + 8u);
    int32_t x0 = EF_S32(p0 + 0x18u) >> 16;
    int32_t y0 = EF_S32(p0 + 0x1cu) >> 16;
    int32_t x1 = EF_S32(p1 + 0x18u) >> 16;
    int32_t y1 = EF_S32(p1 + 0x1cu) >> 16;
    int32_t x2 = EF_S32(p2 + 0x18u) >> 16;
    int32_t y2 = EF_S32(p2 + 0x1cu) >> 16;

    return (uint8_t)(((x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0)) < 0);
}

/* 0xd0b68, 63 bytes. verified: exact-body+replay. Reset a 9-dword bounds record (0x7fff limits). */
void init_bounds_d0b68(ef_addr32 record)
{
#if defined(__WATCOMC__)
    volatile uint32_t *bounds = (volatile uint32_t *)(uintptr_t)record;

    bounds[3] = 0;
    bounds[6] = 0;
    bounds[1] = 0;
    bounds[7] = 0;
    bounds[2] = 0;
    bounds[5] = 0;
    bounds[0] = 0x7fffu;
    bounds[4] = 0x7fffu;
    bounds[8] = 0x7fffu;
#else
    EF_U32(record + 0xcu) = 0;
    EF_U32(record + 0x18u) = 0;
    EF_U32(record + 4u) = 0;
    EF_U32(record + 0x1cu) = 0;
    EF_U32(record + 8u) = 0;
    EF_U32(record + 0x14u) = 0;
    EF_U32(record) = 0x7fff;
    EF_U32(record + 0x10u) = 0x7fff;
    EF_U32(record + 0x20u) = 0x7fff;
#endif
}

/* 0xd2110, 30 bytes. Project the vertices of a render object (0xfc8cc; its
 * mesh is dword +0x4c) and mark that as done (bit 0 of byte +0x2c). */
void project_object_vertices(ef_addr32 record)
{
    ef_addr32 p = EF_U32(record + 0x4cu);
    project_vertices_fc8cc(EF_U32(p), p + 4u);
    EF_U8(record + 0x2cu) = (uint8_t)(EF_U8(record + 0x2cu) | 1u);
}

/* 0xd37f4, 80 bytes. Count a hit when the cell under the object equals dword 0x159144 + 0xe0. */
void count_hit_d37f4(ef_addr32 object)
{
    ef_addr32 cell = EF_U32(EF_U32(object + 0x4cu) + 4u);
    uint32_t hit = (uint8_t)read_buffer_byte(EF_S32(cell + 0x18u) >> 16, EF_S32(cell + 0x1cu) >> 16) ==
                   g_span_probe_colour + 0xe0u;
    uint32_t total = g_span_pixel_count + hit;
    EF_U32(0x004209ccu) = EF_U32(0x004209ccu) + total;
    g_span_pixel_count = total;
}
