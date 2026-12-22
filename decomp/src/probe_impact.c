/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fly a gun round probe out to the target distance to place the gun sight. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_OBJECT EF_U32(0x001f71c4u)

/* Muzzle position (floats) and view angles. */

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
#define PROBE_ACTIVE EF_U16(0x0020f194u)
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

	g_probe_flight_time = 0;
	shooter = lookup_filtered_indexed_object(g_watched_unit);
	if (shooter == 0u)
		return 0;

	position[0] = (int32_t)truncate_9d72c(g_player_eye_y * 256.0);
	position[1] = (int32_t)truncate_9d72c(g_player_eye_z * 256.0);
	position[2] = (int32_t)truncate_9d72c(256.0 * g_player_eye_x);
	PROBE_ACTIVE = 1u;
	rotate_add_words_e9b38(page_row_85c90((int16_t)(EF_S32(shooter + OBJECT_PAGE) >> 24)),
	                       (uint32_t)(int32_t)g_view_roll, (uint32_t)(int32_t)g_view_heading,
	                       (uint32_t)(int32_t)g_view_pitch, ef_guest_address(position));
	init_unit_record_87a20(PROBE, (uint32_t)position[0], (uint32_t)position[1], (uint32_t)position[2],
	                       (uint32_t)(int32_t)g_view_pitch, (uint32_t)(int32_t)g_view_heading,
	                       (uint32_t)(int32_t)g_view_roll, (uint32_t)g_player_speed, PROBE_KIND_ROUND, 0u, PROBE_OWNER);

	saved_step = g_simulation_tick_step;
	g_simulation_tick_step = 1u;
	adjust_record_scalar(PROBE);
	for (;;) {
		recalculate_object_temporarily(PROBE);
		g_probe_flight_time = (uint16_t)(g_probe_flight_time + g_simulation_tick_step);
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

	g_probe_trail_index++;
	if (g_probe_trail_index >= TRAIL_COUNT)
		g_probe_trail_index = 0;
	EF_U32(TRAIL + (uint32_t)(g_probe_trail_index * 12)) = (uint32_t)PROBE_X;
	EF_U32(TRAIL + (uint32_t)(g_probe_trail_index * 12) + 4u) = (uint32_t)PROBE_Y;
	EF_U32(TRAIL + (uint32_t)(g_probe_trail_index * 12) + 8u) = (uint32_t)PROBE_Z;
	guest_fn_15c0ea_x((uint32_t)PROBE_Z << 8, (uint32_t)PROBE_Y << 8, (uint32_t)PROBE_X << 8, out);
	g_simulation_tick_step = saved_step;

	/* Average the flight time over the last five shots. */
	g_probe_flight_time = (uint16_t)(g_probe_flight_time / saved_step);
	if (g_probe_flight_time == 0u)
		g_probe_flight_time = 1u;
	g_probe_sample_index++;
	if (g_probe_sample_index >= SAMPLE_COUNT)
		g_probe_sample_index = 0;
	EF_U16(FLIGHT_SAMPLES + (uint32_t)(g_probe_sample_index * 2)) = g_probe_flight_time;
	sum = 0;
	for (i = 0; i < SAMPLE_COUNT; i++)
		sum = (uint16_t)(sum + EF_U16(FLIGHT_SAMPLES + (uint32_t)(i * 2)));
	g_probe_flight_time = (uint16_t)((int16_t)sum / SAMPLE_COUNT);
	if (g_probe_flight_time == 0u)
		g_probe_flight_time = 1u;
	if ((int16_t)g_probe_flight_time > (int16_t)FLIGHT_TIME_LIMIT)
		g_probe_flight_time = FLIGHT_TIME_LIMIT;
	if (g_probe_sample_count < SAMPLES_LIMIT)
		g_probe_sample_count++;
	if ((int16_t)g_probe_flight_time >= g_probe_sample_count)
		g_probe_flight_time = (uint16_t)g_probe_sample_count;
	PROBE_ACTIVE = 0;
	return (uint8_t)SAMPLE_COUNT;
}
