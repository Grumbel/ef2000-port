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

#define SHAPE_X         EF_U32(0x00464370u)
#define SHAPE_Y         EF_U32(0x00464374u)
#define SHAPE_Z         EF_U32(0x00464378u)
#define SHAPE_ROTATION  EF_U8(0x0046437cu)
#define LINE_COLOUR_A   EF_U8(0x0046437du)
#define LINE_COLOUR_B   EF_U8(0x0046437eu)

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

	switch (SHAPE_ROTATION) {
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
	out[0] += (int32_t)SHAPE_X;
	out[1] = EF_S16(p + POINT_Y) + (int32_t)SHAPE_Y;
	out[2] += (int32_t)SHAPE_Z;
}

/* 0xe81b0  size 0x198  Draw the shape-frame line from FROM to TO. */
void draw_shape_line_e81b0(ef_addr32 from, ef_addr32 to)
{
	int32_t a[3];
	int32_t b[3];

	place_point(from, a);
	place_point(to, b);
	setup_rotation_args_16000c(0, 0, 0, 0,
		line_word(b[2]), line_word(b[1]), line_word(b[0]),
		line_word(a[2]), line_word(a[1]), line_word(a[0]),
		LINE_COLOUR_A, LINE_COLOUR_B);
}
