/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placing the scene camera on an object, the player's flight path or a
 * unit for the tracked-camera view (0x92c28). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT_ROLE_INDEX      0x1d7u   /* int8: entry of the role table, 0x14 = none */
#define UNIT_ROLES           0x19bu   /* 3-byte entries, int8 role first */
#define ROLE_NONE            0x14     /* its entry would alias the index byte (role 0x14) */
#define UNIT_WAYPOINT        0x2au    /* byte */
#define ROLE_PLAIN_FIRST     6        /* roles 6..8: camera at the object */
#define ROLE_FLIGHT_FIRST    9        /* roles 9..15: camera on the flight path */
#define ROLE_LAST            15

#define NO_FLIGHT            0xff
#define WAYPOINTS            0x18u    /* three int16 per waypoint: z, x, height */
#define REPLAY_FLAG          EF_U16(0x00122c4cu)

#define OBJECT_POS           0x00u    /* three int32 */
#define OBJECT_UNIT          0x16u    /* int16 */
#define OBJECT_IS_PLACED     0x1au    /* word */

#define VIEW_OFFSET          0x0012dba2u  /* int16[3] */
#define FLIGHT_VIEW          EF_U16(0x0012db94u)
#define CAMERA_MATRIX        0x00214378u

static void clear_view_offset(void)
{
	EF_U16(VIEW_OFFSET + 4u) = 0;
	EF_U16(VIEW_OFFSET + 2u) = 0;
	g_view_offset[0] = 0;
}

static void place_camera_at(ef_addr32 object)
{
	g_scene_camera_position[0] = EF_S32(object + OBJECT_POS);
	g_scene_camera_position[1] = EF_S32(object + OBJECT_POS + 4u);
	g_scene_camera_position[2] = EF_S32(object + OBJECT_POS + 8u);
}

/* The camera on the waypoint the player's unit is heading for, in the
 * flight path's 2^19-unit grid around its origin (z, x words). */
static int place_camera_on_flight(ef_addr32 unit)
{
	ef_addr32 path, point;

	if (g_active_group == NO_FLIGHT)
		return 0;
	path = EF_FLIGHT_GROUP(g_active_group)->target_points;
	if (path == 0u || REPLAY_FLAG == 0u) {
		begin_mode_35();
		return 0;
	}
	point = path + WAYPOINTS + (uint32_t)EF_U8(unit + UNIT_WAYPOINT) * 6u;
	g_view_offset[0] = 0;
	FLIGHT_VIEW = 1;
	g_scene_camera_position[0] = (int32_t)((uint32_t)(int32_t)EF_S16(path + 2u) << 19) +
	                             (int32_t)((uint32_t)(int32_t)EF_S16(point + 2u) << 8) + 0x40000;
	g_scene_camera_position[1] = (int32_t)((uint32_t)-(int32_t)EF_S16(point + 4u) << 8);
	EF_U16(VIEW_OFFSET + 4u) = 0;
	EF_U16(VIEW_OFFSET + 2u) = 0;
	g_scene_camera_position[2] = (int32_t)((uint32_t)(int32_t)EF_S16(path) << 19) +
	                             (int32_t)((uint32_t)(int32_t)EF_S16(point) << 8) + 0x40000;
	return 1;
}

/* 0x92c28, 520 bytes. Pick the camera for the tracked-camera view from
 * the role of the player's unit: roles 6..8 put it at OBJECT, roles
 * 9..15 on the flight path's next waypoint (a missing path enters mode
 * 0x35). Otherwise a missing OBJECT enters mode 0x35, an unplaced one
 * loads its unit's camera, and a placed one puts the camera at it
 * (with the subject's rotated offset when it is the scene subject).
 * The camera matrix is then reset and the chase camera updated. With no
 * player unit the original switches on the caller's leftover CX; this
 * takes the last branch. */
void load_object_view_92c28(ef_addr32 object)
{
	ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
	int16_t role = 0;

	if (unit != 0u) {
		int32_t index = (int32_t)(int8_t)EF_U8(unit + UNIT_ROLE_INDEX);

		if (index != ROLE_NONE)
			role = (int16_t)(int8_t)EF_U8(unit + UNIT_ROLES + (uint32_t)(index * 3));
	}

	if (role >= ROLE_PLAIN_FIRST && role < ROLE_FLIGHT_FIRST) {
		clear_view_offset();
		place_camera_at(object);
	} else if (role >= ROLE_FLIGHT_FIRST && role <= ROLE_LAST) {
		if (!place_camera_on_flight(unit))
			return;
	} else if (object == 0u) {
		begin_mode_35();
		return;
	} else if (EF_U16(object + OBJECT_IS_PLACED) == 0u) {
		load_camera_92e30((uint32_t)(int32_t)EF_S16(object + OBJECT_UNIT));
		return;
	} else {
		clear_view_offset();
		place_camera_at(object);
		if (object == g_scene_subject)
			apply_rotated_offset_95bf4();
	}
	init_bounds_d0b68(CAMERA_MATRIX);
	update_chase_camera_9357c();
}

/* 0x8b530, 38 bytes. Copy 0x8e dwords from the filtered object selected by
 * the signed high word of 0x1f71c8 to 0x2117b0. */
void copy_selected_object(void)
{
    ef_addr32 object = lookup_filtered_indexed_object((int16_t)g_watched_unit);
    if (object != 0) {
        uint32_t i;
        for (i = 0; i < 0x8e; ++i)
            EF_U32(0x002117b0u + i * 4u) = EF_U32(object + i * 4u);
    }
}

/* 0x8ba78, 11 bytes. Forget the list of effects. */
void clear_effect_list(void)
{
    g_effect_list = 0;
}
