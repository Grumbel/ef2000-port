/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Testing the current line segment against an object's boxes (0xd0470). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define SEGMENT_START        0x00420930u  /* three words: x, y, z */
#define SEGMENT_END          0x00420936u  /* three words: x, y, z */
#define RECT_MIN_A           EF_S32(0x0017cfb0u)
#define RECT_MAX_A           EF_S32(0x0017cfb4u)
#define RECT_MAX_B           EF_S32(0x0017cfb8u)
#define RECT_MIN_B           EF_S32(0x0017cfbcu)
#define ROTATE_ALL_AXES      3u

/* Object header (0xa1824): quarter-turn code, then three angle words. */
#define HEADER_TURNS         0u
#define HEADER_ANGLE_A       2u
#define HEADER_ANGLE_B       4u
#define HEADER_ANGLE_C       6u

/* Box record: minimum x, y, z, then maximum x, y, z (words). */
#define BOX_MIN_X            0u
#define BOX_MIN_Y            2u
#define BOX_MIN_Z            4u
#define BOX_MAX_X            6u
#define BOX_MAX_Y            8u
#define BOX_MAX_Z            0xau

typedef struct { int16_t x, y, z; } point16;

static int16_t box_word(ef_addr32 box, uint32_t offset)
{
	return EF_S16(box + offset);
}

/* Does the projected segment (A0, A1)-(B0, B1) meet the rectangle? */
static int32_t projection_hits(ef_addr32 box, uint32_t min_a, uint32_t max_a, uint32_t min_b, uint32_t max_b,
                               int16_t a0, int16_t a1, int16_t b0, int16_t b1)
{
	RECT_MIN_A = box_word(box, min_a);
	RECT_MAX_A = box_word(box, max_a);
	RECT_MAX_B = box_word(box, max_b);
	RECT_MIN_B = box_word(box, min_b);
	return (uint8_t)segment_may_hit_rect_fe730(b1, b0, a1, a0);
}

static void rotate_point(ef_addr32 out, point16 *p, int16_t x, int16_t y, int16_t z)
{
	transform_vector_e99b8(out, x, y, z);
	p->x = (int16_t)(EF_S32(out) >> 16);
	p->y = (int16_t)(EF_S32(out + 4u) >> 16);
	p->z = (int16_t)(EF_S32(out + 8u) >> 16);
}

/* Quarter turns about the vertical axis. */
static void turn_point(point16 *p, uint16_t turns, int16_t x, int16_t y, int16_t z)
{
	p->y = y;
	switch (turns) {
	case 1:
		p->x = (int16_t)-z;
		p->z = x;
		break;
	case 2:
		p->x = (int16_t)-x;
		p->z = (int16_t)-z;
		break;
	case 3:
		p->x = z;
		p->z = (int16_t)-x;
		break;
	default:
		p->x = x;
		p->z = z;
		break;
	}
}

/* 0xd0470, 780 bytes. Open object ID's box list (0xcd150; none: 0) and
 * move the segment at 0x420930 into the object's frame at (X, Y, Z): rotated
 * by the header angles when it has no quarter-turn code, otherwise turned.
 * Returns 1 when the segment meets one of the boxes in the XZ, XY and ZY
 * projections, else 0. All coordinates are 16-bit. */
int32_t segment_hits_object_d0470(int16_t id, int32_t x, int32_t y, int32_t z)
{
	uint32_t out[3];
	uint16_t header[4];
	int16_t sx, sy, sz, ex, ey, ez;
	point16 p, q;
	ef_addr32 box;

	if (!open_entry_cd150(id))
		return 0;
	sx = (int16_t)((uint16_t)g_projectile_segment[0] - x);
	sy = (int16_t)(EF_U16(SEGMENT_START + 2u) - y);
	sz = (int16_t)(EF_U16(SEGMENT_START + 4u) - z);
	ex = (int16_t)((uint16_t)g_projectile_segment[3] - x);
	ey = (int16_t)(EF_U16(SEGMENT_END + 2u) - y);
	ez = (int16_t)(EF_U16(SEGMENT_END + 4u) - z);
	copy_record_header_a1824(ef_guest_address(header), id);
	if (header[HEADER_TURNS / 2] == 0 &&
	    (header[HEADER_ANGLE_A / 2] | header[HEADER_ANGLE_B / 2] | header[HEADER_ANGLE_C / 2]) != 0) {
		build_rotation_e994c(ROTATE_ALL_AXES, (uint32_t)(int32_t)(int16_t)header[HEADER_ANGLE_A / 2],
		                     (uint32_t)(int32_t)(int16_t)header[HEADER_ANGLE_B / 2],
		                     (uint32_t)(int32_t)(int16_t)header[HEADER_ANGLE_C / 2]);
		rotate_point(ef_guest_address(out), &p, sx, sy, sz);
		rotate_point(ef_guest_address(out), &q, ex, ey, ez);
	} else {
		turn_point(&p, header[HEADER_TURNS / 2], sx, sy, sz);
		turn_point(&q, header[HEADER_TURNS / 2], ex, ey, ez);
	}

	do {
		box = (ef_addr32)cursor_table_address();
		if (projection_hits(box, BOX_MIN_X, BOX_MAX_X, BOX_MIN_Z, BOX_MAX_Z, p.x, p.z, q.x, q.z) &&
		    projection_hits(box, BOX_MIN_X, BOX_MAX_X, BOX_MIN_Y, BOX_MAX_Y, p.x, p.y, q.x, q.y) &&
		    projection_hits(box, BOX_MIN_Z, BOX_MAX_Z, BOX_MIN_Y, BOX_MAX_Y, p.z, p.y, q.z, q.y))
			return 1;
	} while (advance_cursor() != 0u);
	return 0;
}
