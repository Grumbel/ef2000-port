/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The route points of an orbit, a fixed shape turned to a heading. */

#include "ef_abi.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FLIGHT_CLASS 0x00u /* byte, aircraft type */
#define FLIGHT_ROUTE 0x20u /* pointer to 25-byte route points */

#define TYPE_CRUISE(type) F64(0x00128591u + (uint32_t)(type) * 0xe5u)

#define POINT_SIZE 0x19u
#define POINT_X 0x00u      /* dword, map cell */
#define POINT_Y 0x04u      /* dword */
#define POINT_FINE_X 0x08u /* word, position in the cell in 1/2048 */
#define POINT_FINE_Y 0x0au /* word */
#define POINT_SPEED 0x0cu  /* word */
#define POINT_WORD_10 0x10u
#define POINT_WORD_12 0x12u
#define POINT_WORD_14 0x14u
#define POINT_CRUISE 0x16u /* word, knots */
#define POINT_KIND 0x18u   /* byte */

#define KIND_TURN 6u
#define KIND_LAST 7u

#define CELL_MIN 12
#define CELL_MAX 0x184
#define FINE_UNITS 2048.0
#define FINE_MAX 0x800
#define MS_TO_KNOTS 1.942

static int32_t cell(double v)
{
	int32_t c = (int32_t)truncate_9d72c(v);

	if (c > CELL_MAX)
		c = CELL_MAX;
	if (c < CELL_MIN)
		c = CELL_MIN;
	return c;
}

static int16_t fine(double v)
{
	int16_t f = (int16_t)(int32_t)truncate_9d72c((v - floor_e86f7(v)) * FINE_UNITS);

	if (f > FINE_MAX)
		f = FINE_MAX;
	if (f < 0)
		f = 0;
	return f;
}

/* 0xb59a8, 995 bytes. Fill route points FIRST up to END (exclusive) of
 * FLIGHT (EAX) from the orbit shape: point I takes the offsets SHAPE_X[I-1]
 * and SHAPE_Y[I-1] turned by HEADING (scaled sine and cosine) around the
 * centre (X + CENTRE_X, Y + CENTRE_Y), split into a clamped map cell and
 * the position in it, with SPEED, the type's cruise speed in knots and a
 * turn kind that marks point LAST. */
void plan_orbit_route_b59a8(ef_addr32 flight, int16_t x, int16_t y, int16_t centre_x, int32_t centre_y,
                            int32_t speed, double heading, ef_addr32 shape_x, ef_addr32 shape_y, int32_t last,
                            int32_t first, int32_t end)
{
	ef_addr32 point;
	double px;
	double py;
	double turned;
	int16_t i;

	for (i = (int16_t)first; i < (int16_t)end; i++) {
		turned = cos_scaled_f8298(heading) * F64(shape_x + (uint32_t)((int32_t)i * 8) - 8u);
		px = sin_scaled_f8278(heading) * F64(shape_y + (uint32_t)((int32_t)i * 8) - 8u) + turned +
		     (double)(x + centre_x);
		turned = -F64(shape_x + (uint32_t)((int32_t)i * 8) - 8u) * sin_scaled_f8278(heading);
		py = cos_scaled_f8298(heading) * F64(shape_y + (uint32_t)((int32_t)i * 8) - 8u) + turned +
		     (double)(y + (int16_t)centre_y);

		point = EF_U32(flight + FLIGHT_ROUTE) + (uint32_t)((int32_t)i * (int32_t)POINT_SIZE);
		EF_U32(point + POINT_X) = (uint32_t)cell(px);
		EF_U32(point + POINT_Y) = (uint32_t)cell(py);
		EF_U16(point + POINT_FINE_X) = (uint16_t)fine(px);
		EF_U16(point + POINT_FINE_Y) = (uint16_t)fine(py);
		EF_U16(point + POINT_WORD_10) = 0;
		EF_U16(point + POINT_WORD_12) = 0;
		EF_U16(point + POINT_WORD_14) = 0;
		EF_U16(point + POINT_SPEED) = (uint16_t)speed;
		EF_U16(point + POINT_CRUISE) =
			(uint16_t)(int32_t)truncate_9d72c(TYPE_CRUISE(EF_U8(flight + FLIGHT_CLASS)) * MS_TO_KNOTS);
		EF_U8(point + POINT_KIND) = i == (int16_t)last ? KIND_LAST : KIND_TURN;
	}
}
