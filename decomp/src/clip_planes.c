/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* View clip planes, polygon and segment clipping. */

#include "ef_abi.h"
#include "ef_checked_sqrt.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xce0e8, 383 bytes. (EAX = dst, ret 0x24: nine floats, three points x1,y1,z1 .. x3,y3,z3) Build the plane through the three points: the normal is the cross product of (p2-p1) and (p3-p2), normalised with 1/sqrt (0xa4472, code 3). dst[0..2] = normal components * scale (float at 0x18f664) truncated, dst[3] = -(p1 . normal) * scale truncated, dst[4] = -(dst[3] < 0), dst[5] = handler address (0xce498, or 0xce51c / 0xce538 / 0xce550 when dst[3] is zero together with dst[0] / dst[1] or when dst[0] and dst[1] are both zero; the later tests win). */
void plane_from_points_ce0e8(uint32_t dst, float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3)
{
	float ax = x2 - x1, bx = x3 - x2;
	float ay = y2 - y1, by = y3 - y2;
	float az = z2 - z1, bz = z3 - z2;
	/* Products and differences in wider precision, rounded once to float as the x87 original does. */
	float nx = (float)((double)ay * bz - (double)by * az);
	float ny = (float)((double)az * bx - (double)bz * ax);
	float nz = (float)((double)ax * by - (double)bx * ay);
	uint32_t flag = 0u;
	double inv = 1.0 / sqrt_checked_value((double)ny * ny + (double)nx * nx + (double)nz * nz, 3u, &flag);
	double k = (double)65536.0f;
	long double d;
	nx = (float)(nx * inv);
	ny = (float)(ny * inv);
	nz = (float)(inv * nz);
	/* The original keeps the dot product and its scaling in 80-bit registers. A plane through the
	   eye has d near zero, and the extra precision decides whether d * k truncates to 0 or -1,
	   which selects the plane's handler below. */
	d = -((long double)y1 * ny + (long double)x1 * nx + (long double)z1 * nz);
	EF_S32(dst) = (int32_t)truncate_9d72c(nx * k);
	EF_S32(dst + 4u) = (int32_t)truncate_9d72c(ny * k);
	EF_S32(dst + 8u) = (int32_t)truncate_9d72c(nz * k);
	EF_S32(dst + 0xcu) = (int32_t)truncate_9d72c((double)(d * k));
	EF_U32(dst + 0x14u) = 0xce498u;
	EF_S32(dst + 0x10u) = -(int32_t)(EF_S32(dst + 0xcu) < 0);
	if (EF_S32(dst) == 0 && EF_S32(dst + 0xcu) == 0)
		EF_U32(dst + 0x14u) = 0xce51cu;
	if (EF_S32(dst + 4u) == 0 && EF_S32(dst + 0xcu) == 0)
		EF_U32(dst + 0x14u) = 0xce538u;
	if (EF_S32(dst) == 0 && EF_S32(dst + 4u) == 0)
		EF_U32(dst + 0x14u) = 0xce550u;
}

/* 0xce268, 190 bytes. (EAX = dst, ret 0x10: four floats p1..p4) Scale the view-space values with 0xce0b0 / 0xce0cc at factors 256 and 1024 and build a plane with 0xce0e8 through the points (x(p1),y(p2),256), (x(p1)@1024,y(p2)@1024,1024), (x(p3),y(p4),256). */
void view_plane_ce268(uint32_t dst, float p1, float p2, float p3, float p4)
{
	float f1 = (float)scale_view_x_ce0b0(p1, 256.0f);
	float f2 = (float)scale_view_y_ce0cc(p2, 256.0f);
	float f3 = (float)scale_view_x_ce0b0(p1, 1024.0f);
	float f4 = (float)scale_view_y_ce0cc(p2, 1024.0f);
	float f5 = (float)scale_view_x_ce0b0(p3, 256.0f);
	float f6 = (float)scale_view_y_ce0cc(p4, 256.0f);
	plane_from_points_ce0e8(dst, f1, f2, 256.0f, f3, f4, 1024.0f, f5, f6, 256.0f);
}

/* 0xce354, 323 bytes. Rebuild the four view clip planes from the 16.16 view bounds at 0x15bdc0..0x15bdcc (each shifted left 16, +/-0x4000, scaled by the double at 0x18f668 and stored in 0x4208bc / 0x4208b8 / 0x4208c0 / 0x4208b4), writing them to 0x420808, 0x420888, 0x420848 and 0x420828 with 0xce268, then the plane through the nine floats at 0x15b774..0x15b794 to 0x420868. */
void rebuild_clip_planes_ce354(void)
{
	double k = (1.0 / 65536.0);
	float v0, v1, v2, v3;
	g_render_clip_min_x = (int32_t)((g_view_clip_left << 16) + 0x4000u);
	v0 = (float)((double)g_render_clip_min_x * k);
	g_render_clip_max_x = (int32_t)((g_view_clip_right << 16) - 0x4000u);
	v1 = (float)((double)g_render_clip_max_x * k);
	g_render_clip_min_y = (int32_t)((g_view_clip_top << 16) + 0x4000u);
	v2 = (float)((double)g_render_clip_min_y * k);
	g_render_clip_max_y = (int32_t)((g_view_clip_bottom << 16) - 0x4000u);
	v3 = (float)((double)g_render_clip_max_y * k);
	view_plane_ce268(0x420808u, -1000.0f, v2, 1000.0f, v2);
	view_plane_ce268(0x420888u, v1, -1000.0f, v1, 1000.0f);
	view_plane_ce268(0x420848u, 1000.0f, v3, -1000.0f, v3);
	view_plane_ce268(0x420828u, v0, 1000.0f, v0, -1000.0f);
	{
		float *g = (float *)ef_guest_memory_ptr(0x15b774u);
		plane_from_points_ce0e8(0x420868u, g[0], g[1], g[2], g[3], g[4], g[5], g[6], g[7], g[8]);
	}
}

/* 0xce830, 275 bytes. Clip the polygon at obj+0x4c against the test callback at ctx+0x14: build the clipped vertex list in the scratch pool at 0x4208b0 and clear bit 0 of obj+0x2c when any edge was cut. */
void clip_polygon_ce830(ef_addr32 obj, ef_addr32 ctx)
{
	ef_addr32 out = EF_U32(0x004208b0u);
	ef_addr32 in, prev, cur, slot;
	int32_t n, i;
	uint32_t state, newstate, changed = 0u;

	EF_U32(out) = 0u;
	EF_U32(0x004208b0u) = out + 0x84u;
	in = EF_U32(obj + 0x4cu);
	n = EF_S32(in);
	prev = EF_U32(in + 4u);
	EF_U32(in + (uint32_t)n * 4u + 4u) = prev;
	state = guest_callptr4_ret_x(EF_U32(ctx + 0x14u), ctx, EF_U32(prev), EF_U32(prev + 4u), EF_U32(prev + 8u)) & 0xffu;
	slot = in;
	for (i = 0; i < n; i++) {
		cur = EF_U32(slot + 8u);
		newstate = guest_callptr4_ret_x(EF_U32(ctx + 0x14u), ctx, EF_U32(cur), EF_U32(cur + 4u), EF_U32(cur + 8u)) & 0xffu;
		if ((state ^ newstate) != 0u) {
			if (newstate != 0u)
				counted_array_append(out, prev);
			counted_array_append(out, intersect_clip_edge_ce5f8(ctx, prev, cur));
			changed = 1u;
		} else if (state == 0u) {
			counted_array_append(out, prev);
		}
		state = newstate;
		prev = cur;
		slot += 4u;
	}
	EF_U32(obj + 0x4cu) = out;
	if (changed != 0u)
		EF_U8(obj + 0x2cu) = (uint8_t)(EF_U8(obj + 0x2cu) & 0xfeu);
}

/* 0xce9a4, 203 bytes. Clip the segment stored in the record R (EAX; segment record at +0x4c with its two end points at +4 and +8) against the up to five planes whose mask bits at 0x15b798 + 8*i match the dword at R+0x2c (plane object at 0x15b79c + 8*i, its outside test is the hook at +0x14). If both end points are outside one plane return 0; otherwise replace an outside end point by the intersection (0xce5f8) and, after all planes, store the clipped end points back and return 1. Sets 0x4208ac to 0x420508 first. */
uint32_t clip_segment_ce9a4(ef_addr32 r)
{
    ef_addr32 seg = EF_U32(r + 0x4cu);
    ef_addr32 p0 = EF_U32(seg + 4u);
    ef_addr32 p1 = EF_U32(seg + 8u);
    uint32_t i;
    g_clip_vertex_cursor = ef_guest_address(g_clip_vertices);
    for (i = 0u; i < 0x28u; i += 8u) {
        if ((EF_U32(i + 0x0015b798u) & EF_U32(r + 0x2cu)) != 0u) {
            ef_addr32 plane = EF_U32(i + 0x0015b79cu);
            uint32_t out0 = guest_callptr4_ret_x(EF_U32(plane + 0x14u), plane, EF_U32(p0), EF_U32(p0 + 4u), EF_U32(p0 + 8u)) & 0xffu;
            uint32_t out1 = guest_callptr4_ret_x(EF_U32(plane + 0x14u), plane, EF_U32(p1), EF_U32(p1 + 4u), EF_U32(p1 + 8u)) & 0xffu;
            if (out0 != 0u && out1 != 0u)
                return 0u;
            if (out0 != 0u)
                p0 = intersect_clip_edge_ce5f8(plane, p0, p1);
            if (out1 != 0u)
                p1 = intersect_clip_edge_ce5f8(plane, p0, p1);
        }
    }
    EF_U32(EF_U32(r + 0x4cu) + 4u) = p0;
    EF_U32(EF_U32(r + 0x4cu) + 8u) = p1;
    return 1u;
}

/* 0xcf960, 194 bytes. Test whether the point (PX, PY) lies inside (or on the edge of) the triangle whose three 16-bit (x, y) vertices are stored at TRI: returns 1 when all three edge cross products are not positive, else 0. */
uint32_t point_in_triangle_cf960(ef_addr32 tri, int32_t px, int32_t py)
{
    int32_t x0 = (int16_t)EF_U16(tri);
    int32_t y0 = (int16_t)EF_U16(tri + 2u);
    int32_t x1 = (int16_t)EF_U16(tri + 4u);
    int32_t y1 = (int16_t)EF_U16(tri + 6u);
    int32_t x2 = (int16_t)EF_U16(tri + 8u);
    int32_t y2 = (int16_t)EF_U16(tri + 0xau);
    if ((x1 - x0) * (py - y1) - (px - x1) * (y1 - y0) > 0)
        return 0u;
    if ((x2 - x1) * (py - y2) - (y2 - y1) * (px - x2) > 0)
        return 0u;
    if ((x0 - x2) * (py - y0) - (px - x0) * (y0 - y2) > 0)
        return 0u;
    return 1u;
}

/* 0xd299c, 223 bytes. Clip the segment between two points of the table at [0x17bf70] (byte offsets A = AX and B = EDX, 16 bit) against the view planes and return the result: build the clip record 0x420970 (flags 0x42099c = 1 & the dwords at +0x20 of both points after clearing bits 1 and 2 there, point count 2, points at 0x4209d4/0x4209d8), classify it with 0xd2130 and return 0 when bit 3 of the flag byte is set or the clip 0xce9a4 rejects it; otherwise run 0xd2110 and copy the words +0x1a and +0x1e of the two clipped points into the four words at *OUT (EBX) and return 1. */
uint8_t clip_segment_points_d299c(uint32_t a, uint32_t b, ef_addr32 out)
{
    ef_addr32 base = g_renderer_vertex_base;
    ef_addr32 p1 = base + (a & 0xffffu);
    ef_addr32 p2 = base + (b & 0xffffu);
    uint32_t flags;
    ef_addr32 pts;
    g_current_render_object_clip_mask = 1u;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = 0x004209d0u;
    g_current_render_vertex_count = 2u;
    EF_U32(0x004209d4u) = p1;
    EF_U32(0x004209d8u) = p2;
    EF_U8(p1 + 0x20u) = (uint8_t)(EF_U8(p1 + 0x20u) & 0xf9u);
    EF_U8(p2 + 0x20u) = (uint8_t)(EF_U8(p2 + 0x20u) & 0xf9u);
    flags = g_current_render_object_clip_mask & EF_U32(p1 + 0x20u);
    g_current_render_object_clip_mask = flags;
    flags &= EF_U32(p2 + 0x20u);
    g_current_render_object_clip_mask = flags;
    classify_render_bounds_d2130(0x00420970u);
    if ((EF_U8(0x0042099cu) & 8u) != 0u)
        return 0u;
    if ((uint8_t)clip_segment_ce9a4(0x00420970u) == 0u)
        return 0u;
    project_object_vertices(0x00420970u);
    pts = g_current_render_object_vertex_list;
    EF_U16(out) = EF_U16(EF_U32(pts + 4u) + 0x1au);
    EF_U16(out + 2u) = EF_U16(EF_U32(pts + 4u) + 0x1eu);
    EF_U16(out + 4u) = EF_U16(EF_U32(pts + 8u) + 0x1au);
    EF_U16(out + 6u) = EF_U16(EF_U32(pts + 8u) + 0x1eu);
    return 1u;
}

/* Load the 64-bit accumulator of a plane record (+0x18) from its constant term at +0xc. */
static int64_t plane_load(ef_addr32 plane)
{
    EF_U32(plane + 0x18u) = EF_U32(plane + 0xcu);
    EF_U32(plane + 0x1cu) = EF_U32(plane + 0x10u);
    return (int64_t)(((uint64_t)EF_U32(plane + 0x10u) << 32) | EF_U32(plane + 0xcu));
}

static void plane_store(ef_addr32 plane, int64_t acc)
{
    EF_U32(plane + 0x18u) = (uint32_t)acc;
    EF_U32(plane + 0x1cu) = (uint32_t)((uint64_t)acc >> 32);
}

/* 0xce498, 68 bytes. Same evaluation as ce4dc; returns 1 when the result is negative. */
uint8_t plane_eval_sign_ce498(ef_addr32 plane, int32_t x, int32_t y, int32_t z)
{
    int64_t acc = plane_load(plane);

    acc += (int64_t)EF_S32(plane) * x;
    acc += (int64_t)EF_S32(plane + 4u) * y;
    acc += (int64_t)EF_S32(plane + 8u) * z;
    plane_store(plane, acc);
    return (uint8_t)(EF_S32(plane + 0x1cu) < 0);
}

/* 0xce4dc, 64 bytes. Evaluate a*x + b*y + c*z + constant into the plane's 64-bit result; returns the high dword. */
uint32_t plane_eval_hi_ce4dc(ef_addr32 plane, int32_t x, int32_t y, int32_t z)
{
    int64_t acc = plane_load(plane);

    acc += (int64_t)EF_S32(plane) * x;
    acc += (int64_t)EF_S32(plane + 4u) * y;
    acc += (int64_t)EF_S32(plane + 8u) * z;
    plane_store(plane, acc);
    return EF_U32(plane + 0x1cu);
}

/* 0xce550, 39 bytes. Accumulate constant + z-coefficient * c into the plane's 64-bit result; returns 1 when the result is negative. */
uint8_t plane_eval_z_ce550(ef_addr32 plane, uint32_t u1, uint32_t u2, int32_t c)
{
    int64_t acc = plane_load(plane);

    (void)u1; (void)u2;
    acc += (int64_t)EF_S32(plane + 8u) * c;
    plane_store(plane, acc);
    return (uint8_t)(EF_S32(plane + 0x1cu) < 0);
}

/* 0xce328, 44-byte entry prefix falling through to 0xce354.
 * Shared-tail recipe: retain the tail as a direct named C call, including
 * its side effects and clobbers. The original entry has no RET of its own.
 * Bounds are inclusive; preserve the original order of the six stores. */
void latch_values_ce328(uint32_t left, uint32_t right,
                        uint32_t top, uint32_t bottom)
{
    g_view_clip_left = left;
    g_view_clip_right = right;
    g_view_clip_top = top;
    g_view_latched_width = g_video_width;
    g_view_clip_bottom = bottom;
    g_view_latched_height = g_video_height;
    rebuild_clip_planes_ce354();
}

/* 0xce824, 11 bytes. Append EDX to the counted array at EAX (count dword at +0). */
void counted_array_append(ef_addr32 array, uint32_t value)
{
    uint32_t count = EF_U32(array);
    EF_U32(array + count * 4u + 4u) = value;
    EF_U32(array) = EF_U32(array) + 1u;
}

/* 0xce944, 93 bytes. Apply pending event bits of an object through the 5-entry table at 0x15b798. */
ef_addr32 apply_pending_events_ce944(ef_addr32 object)
{
    uint32_t i;

    EF_U32(0x004208b0u) = 0x004201f0u;
    g_clip_vertex_cursor = ef_guest_address(g_clip_vertices);
    for (i = 0; i < 0x28u; i += 8u) {
        uint32_t mask = EF_U32(0x0015b798u + i);

        if ((mask & EF_U32(object + 0x2cu)) != 0) {
            clip_polygon_ce830(object, EF_U32(0x0015b79cu + i));
            EF_U32(object + 0x2cu) = EF_U32(object + 0x2cu) & ~EF_U32(0x0015b798u + i);
            if (EF_S32(EF_U32(object + 0x4cu)) < 3)
                break;
        }
    }
    return object;
}
