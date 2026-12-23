/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Wireframe line of a placed shape. The two end points are three int16
 * words (x, y, z) in the shape frame; they are turned about the vertical
 * axis by the shape's quarter-turn rotation, moved to the shape position
 * and handed to the line routine 0x16000c with the two colour bytes. The
 * shape state is set by 0xe8368 (position, rotation) and 0xe85e4
 * (colours). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"


#define POINT_X         0u
#define POINT_Y         2u
#define POINT_Z         4u

/* Coordinate handed to the line routine: truncated to a word, signed. */
static uint32_t line_word(int32_t value)
{
	return (uint32_t)(int32_t)(int16_t)value;
}

/* Turn the shape-frame point P into the world point OUT (x, y, z). */
static void place_point(ef_addr32 p, int32_t out[3])
{
	int32_t x = EF_S16(p + POINT_X);
	int32_t z = EF_S16(p + POINT_Z);

	switch (g_line_shape_rotation) {
	case 1:
		out[0] = z;
		out[2] = -x;
		break;
	case 2:
		out[0] = -x;
		out[2] = -z;
		break;
	case 3:
		out[0] = -z;
		out[2] = x;
		break;
	default:
		out[0] = x;
		out[2] = z;
		break;
	}
	out[0] += (int32_t)g_line_shape_x;
	out[1] = EF_S16(p + POINT_Y) + (int32_t)g_line_shape_y;
	out[2] += (int32_t)g_line_shape_z;
}

/* 0xe81b0  size 0x198  Draw the shape-frame line from FROM to TO. */
void draw_shape_line_e81b0(ef_addr32 from, ef_addr32 to)
{
	int32_t a[3];
	int32_t b[3];

	place_point(from, a);
	place_point(to, b);
	setup_rotation_args_16000c(line_word(b[2]), line_word(b[1]), line_word(b[0]),
		line_word(a[2]), line_word(a[1]), line_word(a[0]),
		g_line_colour_a, g_line_colour_b);
}

/* 0xe83d8, 169 bytes. Draw the four edges of the rectangle spanned by two 3-word points in the plane of the first point's y. */
void draw_rect_outline_e83d8(ef_addr32 p, ef_addr32 q)
{
    int16_t a[3];
    int16_t b[3];
    ef_addr32 pa = ef_guest_address(a);
    ef_addr32 pb = ef_guest_address(b);

    a[1] = EF_S16(p + 2u);
    b[1] = EF_S16(p + 2u);
    a[0] = EF_S16(p);
    a[2] = EF_S16(p + 4u);
    b[0] = EF_S16(q);
    b[2] = EF_S16(p + 4u);
    draw_shape_line_e81b0(pa, pb);
    a[2] = EF_S16(q + 4u);
    b[2] = EF_S16(q + 4u);
    draw_shape_line_e81b0(pa, pb);
    a[0] = EF_S16(p);
    a[2] = EF_S16(p + 4u);
    b[0] = EF_S16(p);
    b[2] = EF_S16(q + 4u);
    draw_shape_line_e81b0(pa, pb);
    a[0] = EF_S16(q);
    b[0] = EF_S16(q);
    draw_shape_line_e81b0(pa, pb);
}

/* 0xe853c, 167 bytes. Draw a wireframe box: both rectangle outlines plus the four vertical edges. */
void draw_box_outline_e853c(ef_addr32 p, ef_addr32 q)
{
    int16_t a[3];
    int16_t b[3];
    ef_addr32 pa = ef_guest_address(a);
    ef_addr32 pb = ef_guest_address(b);

    draw_rect_outline_e83d8(p, q);
    draw_rect_outline_e83d8(q, p);
    a[1] = EF_S16(p + 2u);
    b[1] = EF_S16(q + 2u);
    a[2] = EF_S16(p + 4u);
    b[2] = EF_S16(p + 4u);
    a[0] = EF_S16(p);
    b[0] = EF_S16(p);
    draw_shape_line_e81b0(pa, pb);
    a[0] = EF_S16(q);
    b[0] = EF_S16(q);
    draw_shape_line_e81b0(pa, pb);
    a[2] = EF_S16(q + 4u);
    b[2] = EF_S16(q + 4u);
    a[0] = EF_S16(p);
    b[0] = EF_S16(p);
    draw_shape_line_e81b0(pa, pb);
    a[0] = EF_S16(q);
    b[0] = EF_S16(q);
    draw_shape_line_e81b0(pa, pb);
}

/* 0xe85f0, 97 bytes. Interpolate a point back along a slope defined by the line at 0x420904. */
void interpolate_line_e85f0(ef_addr32 out_x, ef_addr32 out_y)
{
    int32_t span;

    EF_U32(out_x) = (uint32_t)g_projectile_new_x;
    EF_U32(out_y) = (uint32_t)g_projectile_new_z;
    span = (int32_t)((uint32_t)g_projectile_old_y - (uint32_t)g_projectile_new_y);
    if (span == 0)
        return;
    EF_S32(out_x) = EF_S32(out_x) -
        (int32_t)(((int64_t)(int32_t)((uint32_t)g_projectile_old_x - (uint32_t)g_projectile_new_x) *
                   (int64_t)g_projectile_new_y) / span);
    EF_S32(out_y) = EF_S32(out_y) -
        (int32_t)(((int64_t)(int32_t)((uint32_t)g_projectile_old_z - (uint32_t)g_projectile_new_z) *
                   (int64_t)g_projectile_new_y) / span);
}
