/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fly a gun round probe out to the target distance to place the gun sight. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_OBJECT EF_U32(0x001f71c4u)
#define CURRENT_INDEX EF_S16(0x001f71cau) /* high word of 0x1f71c8 */
#define FRAME_STEP EF_U16(0x00127d92u)

/* Muzzle position (floats) and view angles. */
#define MUZZLE_X EF_F32(0x001a5c00u)
#define MUZZLE_Y EF_F32(0x001a5bb8u)
#define MUZZLE_Z EF_F32(0x001a5bbcu)
#define VIEW_SPEED EF_U32(0x001a5be4u)
#define VIEW_ANGLE_0 EF_S16(0x00127d3cu)
#define VIEW_ANGLE_1 EF_S16(0x00127d3eu)
#define VIEW_ANGLE_2 EF_S16(0x00127d40u)

/* The probe's unit record. */
#define PROBE 0x0020f1a0u
#define PROBE_X EF_S32(0x0020f1a0u)
#define PROBE_Y EF_S32(0x0020f1a4u)
#define PROBE_Z EF_S32(0x0020f1a8u)
#define PROBE_UPDATE EF_U32(0x0020f1dcu)
#define PROBE_KIND_ROUND 1u
#define PROBE_OWNER 0x002117b0u

/* Time-of-flight statistics. */
#define FLIGHT_SAMPLES 0x0020f182u /* five words */
#define SAMPLE_INDEX EF_S16(0x0020f18eu)
#define SAMPLES_TAKEN EF_S16(0x0020f190u)
#define PROBE_ACTIVE EF_U16(0x0020f194u)
#define TRAIL_INDEX EF_S16(0x0020f19au)
#define FLIGHT_TIME EF_U16(0x0020f19cu)
#define TRAIL 0x001fd098u /* 200 points of three dwords */

#define SAMPLE_COUNT 5
#define TRAIL_COUNT 200
#define FLIGHT_TIME_LIMIT 200u
#define SAMPLES_LIMIT 200
#define FAR_DISTANCE 0x123210

#define OBJECT_PAGE 0x1d4u    /* page index in the top byte */
#define OBJECT_WEAPONS 0x198u /* three bytes per page, weapon type in the third */

#define WEAPON_CLASS(type) EF_U8(0x0012bc94u + (uint32_t)(type) * 0x91u)
#define CLASS_AIR 1u

/* Class of the weapon on the current object's selected page. */
static uint8_t selected_weapon_class(void)
{
	ef_addr32 object = CURRENT_OBJECT;
	int32_t page = EF_S32(object + OBJECT_PAGE) >> 24;

	return WEAPON_CLASS(EF_S32(object + (uint32_t)(page * 3) + OBJECT_WEAPONS) >> 24);
}

static int32_t probe_distance_squared(ef_addr32 shooter)
{
	uint32_t dz = (uint32_t)((int32_t)(EF_U32(shooter + 8u) - (uint32_t)PROBE_Z) >> 8);
	uint32_t dx = (uint32_t)((int32_t)(EF_U32(shooter) - (uint32_t)PROBE_X) >> 8);
	uint32_t dy = (uint32_t)((int32_t)(EF_U32(shooter + 4u) - (uint32_t)PROBE_Y) >> 8);

	return (int32_t)(dz * dz + dx * dx + dy * dy);
}

/* 0x86968, 886 bytes. Fire a gun round probe from the muzzle along the view
 * angles and step it frame by frame while it has a flight hook: an air
 * weapon steps until the round is RANGE_SQUARED (EAX) away from the shooter,
 * any other weapon until the round reaches height 0.
 * The impact point is added to the trail ring at 0x1fd098 and projected to
 * the screen into OUT (EDX); the flight time in frames is averaged over the
 * last five shots into 0x20f19c (at least 1, at most 200 and the shots
 * taken so far).
 * Returns 0 when the current object is missing, else 5. */
uint8_t project_gun_impact_86968(int32_t range_squared, ef_addr32 out)
{
	ef_addr32 shooter;
	int32_t position[3];
	int32_t distance;
	uint16_t saved_step;
	int16_t i;
	uint16_t sum;

	FLIGHT_TIME = 0;
	shooter = lookup_filtered_indexed_object(CURRENT_INDEX);
	if (shooter == 0u)
		return 0;

	position[0] = (int32_t)truncate_9d72c(MUZZLE_X * 256.0);
	position[1] = (int32_t)truncate_9d72c(MUZZLE_Y * 256.0);
	position[2] = (int32_t)truncate_9d72c(256.0 * MUZZLE_Z);
	PROBE_ACTIVE = 1u;
	rotate_add_words_e9b38(0u, 0u, 0u, 0u, page_row_85c90((int16_t)(EF_S32(shooter + OBJECT_PAGE) >> 24)),
	                       (uint32_t)(int32_t)VIEW_ANGLE_2, (uint32_t)(int32_t)VIEW_ANGLE_1,
	                       (uint32_t)(int32_t)VIEW_ANGLE_0, (ef_addr32)(uintptr_t)position);
	init_unit_record_87a20(PROBE, (uint32_t)position[0], (uint32_t)position[1], (uint32_t)position[2],
	                       (uint32_t)(int32_t)VIEW_ANGLE_0, (uint32_t)(int32_t)VIEW_ANGLE_1,
	                       (uint32_t)(int32_t)VIEW_ANGLE_2, VIEW_SPEED, PROBE_KIND_ROUND, 0u, PROBE_OWNER);

	saved_step = FRAME_STEP;
	FRAME_STEP = 1u;
	adjust_record_scalar(PROBE);
	for (;;) {
		recalculate_object_temporarily(PROBE);
		FLIGHT_TIME = (uint16_t)(FLIGHT_TIME + FRAME_STEP);
		distance = probe_distance_squared(shooter);
		if (distance < 0)
			distance = FAR_DISTANCE;
		if (distance < range_squared && selected_weapon_class() == CLASS_AIR && PROBE_UPDATE != 0u)
			continue;
		if (PROBE_UPDATE == 0u)
			break;
		if (PROBE_Y >= 0)
			break;
		if (selected_weapon_class() == CLASS_AIR)
			break;
	}

	TRAIL_INDEX++;
	if (TRAIL_INDEX >= TRAIL_COUNT)
		TRAIL_INDEX = 0;
	EF_U32(TRAIL + (uint32_t)(TRAIL_INDEX * 12)) = (uint32_t)PROBE_X;
	EF_U32(TRAIL + (uint32_t)(TRAIL_INDEX * 12) + 4u) = (uint32_t)PROBE_Y;
	EF_U32(TRAIL + (uint32_t)(TRAIL_INDEX * 12) + 8u) = (uint32_t)PROBE_Z;
	guest_fn_15c0ea_x((uint32_t)PROBE_Z << 8, (uint32_t)PROBE_Y << 8, (uint32_t)PROBE_X << 8, out);
	FRAME_STEP = saved_step;

	/* Average the flight time over the last five shots. */
	FLIGHT_TIME = (uint16_t)(FLIGHT_TIME / saved_step);
	if (FLIGHT_TIME == 0u)
		FLIGHT_TIME = 1u;
	SAMPLE_INDEX++;
	if (SAMPLE_INDEX >= SAMPLE_COUNT)
		SAMPLE_INDEX = 0;
	EF_U16(FLIGHT_SAMPLES + (uint32_t)(SAMPLE_INDEX * 2)) = FLIGHT_TIME;
	sum = 0;
	for (i = 0; i < SAMPLE_COUNT; i++)
		sum = (uint16_t)(sum + EF_U16(FLIGHT_SAMPLES + (uint32_t)(i * 2)));
	FLIGHT_TIME = (uint16_t)((int16_t)sum / SAMPLE_COUNT);
	if (FLIGHT_TIME == 0u)
		FLIGHT_TIME = 1u;
	if ((int16_t)FLIGHT_TIME > (int16_t)FLIGHT_TIME_LIMIT)
		FLIGHT_TIME = FLIGHT_TIME_LIMIT;
	if (SAMPLES_TAKEN < SAMPLES_LIMIT)
		SAMPLES_TAKEN++;
	if ((int16_t)FLIGHT_TIME >= SAMPLES_TAKEN)
		FLIGHT_TIME = (uint16_t)SAMPLES_TAKEN;
	PROBE_ACTIVE = 0;
	return (uint8_t)SAMPLE_COUNT;
}
