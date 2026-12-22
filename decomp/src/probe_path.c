/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fly a probe unit from the view along the view direction to find where it
 * meets the ground. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define CURRENT_INDEX EF_S16(0x001f71cau) /* high word of 0x1f71c8 */
#define PROBE_ACTIVE EF_U16(0x0020f194u)
#define FRAME_STEP EF_U16(0x00127d92u)

/* View position (dwords, 1/256 of the probe's fixed point) and angles. */
#define VIEW_X EF_U32(0x001a5becu)
#define VIEW_Y EF_U32(0x001a5bf0u)
#define VIEW_Z EF_U32(0x001a5be8u)
#define VIEW_SPEED EF_U32(0x001a5be4u)
#define VIEW_ANGLE_0 EF_S16(0x00127d3cu)
#define VIEW_ANGLE_1 EF_S16(0x00127d3eu)
#define VIEW_ANGLE_2 EF_S16(0x00127d40u)

/* The probe's unit record and its fields. */
#define PROBE 0x0020f1a0u
#define PROBE_X EF_S32(0x0020f1a0u)
#define PROBE_Y EF_S32(0x0020f1a4u)
#define PROBE_Z EF_S32(0x0020f1a8u)
#define PROBE_UPDATE EF_U32(0x0020f1dcu)
#define PROBE_UPDATE_FLAG EF_U8(0x0020f22fu)

/* The terrain line query in progress. */
#define QUERY_FROM_X 0x00420910u
#define QUERY_FROM_Y 0x00420904u
#define QUERY_FROM_Z 0x00420918u
#define QUERY_TO_X 0x00420914u
#define QUERY_TO_Y 0x00420908u
#define QUERY_TO_Z 0x0042091cu
#define QUERY_WORDS 0x00420930u /* from x, y, z, to x, y, z as words */

/* Where the ground hit of the marker line lies. */
#define HIT_X EF_U32(0x001f8eb0u)
#define HIT_Y EF_U32(0x001f8eacu)
#define HIT_Z EF_U32(0x001f8ea8u)

#define OBJECT_PAGE 0x1d4u /* page index in the top byte */

#define NO_POINT 0xff9cu /* -100 */

static void project_probe(ef_addr32 out)
{
	if (!project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(PROBE_Z >> 8),
	                                        (uint32_t)(int32_t)(int16_t)(PROBE_Y >> 8),
	                                        (uint32_t)(int32_t)(int16_t)(PROBE_X >> 8), out)) {
		EF_U16(out) = NO_POINT;
		EF_U16(out + 2u) = NO_POINT;
	}
}

static int32_t probe_distance(int32_t x, int32_t y, int32_t z)
{
	int32_t position[3];

	position[0] = x;
	position[1] = y;
	position[2] = z;
	return position_delta_metric(ef_guest_address(position));
}

/* 0x86f7c, 843 bytes. Launch a probe unit of KIND (AX) from the view
 * position along the view angles and run its update for STEPS (BX) * 5
 * frames of 10 ticks. The first frame in which the probe's segment crosses
 * the ground (or the marker line reports a hit, which moves the probe there)
 * fixes the hit: OUT (EDX) receives its screen position (-100, -100 when it
 * does not project) and the result is its distance from the view as a
 * percentage of the probe's final distance. Without a hit OUT is the final
 * position and the result 100 (or the final distance when that is 0).
 * Returns -1 when the current object is missing. */
int32_t query_projected_object_position(int16_t kind, ef_addr32 out, int16_t steps)
{
	ef_addr32 object;
	int32_t position[3];
	int32_t result;
	int32_t distance;
	int32_t x, y, z;
	uint16_t saved_step;
	uint16_t count;
	uint8_t hit;

	result = -1;
	EF_U16(out) = NO_POINT;
	EF_U16(out + 2u) = NO_POINT;
	PROBE_ACTIVE = 1u;
	object = lookup_filtered_indexed_object(CURRENT_INDEX);
	if (object == 0u)
		return result;

	position[0] = (int32_t)(VIEW_X << 8);
	position[1] = (int32_t)(VIEW_Y << 8);
	position[2] = (int32_t)(VIEW_Z << 8);
	rotate_add_words_e9b38(page_row_85c90((int16_t)(EF_S32(object + OBJECT_PAGE) >> 24)),
	                       (uint32_t)(int32_t)VIEW_ANGLE_2, (uint32_t)(int32_t)VIEW_ANGLE_1,
	                       (uint32_t)(int32_t)VIEW_ANGLE_0, ef_guest_address(position));
	init_unit_record_87a20(PROBE, (uint32_t)position[0], (uint32_t)position[1], (uint32_t)position[2],
	                       (uint32_t)(int32_t)VIEW_ANGLE_0, (uint32_t)(int32_t)VIEW_ANGLE_1,
	                       (uint32_t)(int32_t)VIEW_ANGLE_2, VIEW_SPEED, (uint32_t)(int32_t)kind, 0u, object);

	saved_step = FRAME_STEP;
	FRAME_STEP = 10u;
	hit = 0;
	count = (uint16_t)((int32_t)steps * 5);
	for (;;) {
		x = PROBE_X >> 8;
		y = PROBE_Y >> 8;
		z = PROBE_Z >> 8;
		if (count == 0u)
			break;
		if (PROBE_UPDATE != 0u) {
			PROBE_UPDATE_FLAG = 0;
			if (ui_record_current_is_active(PROBE) != 0u)
				guest_callptr_eax_x(PROBE_UPDATE, PROBE);
		}
		if (!hit) {
			EF_U32(QUERY_FROM_X) = (uint32_t)x;
			EF_U32(QUERY_FROM_Y) = (uint32_t)y;
			EF_U32(QUERY_FROM_Z) = (uint32_t)z;
			EF_U16(QUERY_WORDS) = (uint16_t)x;
			EF_U16(QUERY_WORDS + 2u) = (uint16_t)y;
			EF_U32(QUERY_TO_X) = (uint32_t)(PROBE_X >> 8);
			EF_U16(QUERY_WORDS + 4u) = (uint16_t)z;
			EF_U32(QUERY_TO_Y) = (uint32_t)(PROBE_Y >> 8);
			EF_U32(QUERY_TO_Z) = (uint32_t)(PROBE_Z >> 8);
			EF_U16(QUERY_WORDS + 6u) = (uint16_t)EF_U32(QUERY_TO_X);
			EF_U16(QUERY_WORDS + 8u) = (uint16_t)EF_U32(QUERY_TO_Y);
			EF_U16(QUERY_WORDS + 10u) = (uint16_t)EF_U32(QUERY_TO_Z);
			if (lookup_plane_cell_7ae88(0u, EF_S32(QUERY_TO_X), 0u, EF_S32(QUERY_TO_Z)) != 0u)
				hit = 1;
			if (lookup_plane_cell_7af60(0u, PROBE_X >> 8, 0u, PROBE_Z >> 8) != 0u) {
				if (draw_marker_line_7b7d8() != 0u) {
					g_preview_record.x = HIT_X << 8;
					g_preview_record.altitude = HIT_Y << 8;
					g_preview_record.y = HIT_Z << 8;
				}
				hit = 1;
			}
			if (hit) {
				project_probe(out);
				result = probe_distance(PROBE_X >> 8, PROBE_Y >> 8, PROBE_Z >> 8);
			}
		}
		count--;
	}

	distance = probe_distance(x, y, z);
	if (result < 0) {
		project_probe(out);
		result = distance;
	}
	if (distance != 0)
		result = (int32_t)((uint32_t)result * 100u) / distance;
	FRAME_STEP = saved_step;
	return result;
}
