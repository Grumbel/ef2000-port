/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Choosing the player's selected and lockable object for the current
 * panel mode (0x66548). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT_TYPE_SIZE       0xca
#define UNIT_TYPE            0x28u   /* int16 */
#define TYPE_SIDE            0x15u   /* byte (word in the mode 1 test) */
#define UNIT_SLOT            0x16u   /* word */
#define UNIT_FLAGS           0x24u   /* byte */
#define UNIT_HIDDEN          0x08u
#define UNIT_TARGET_SLOT     0x146u  /* word */
#define UNIT_NO_LOS_CHECK    0x18du  /* byte */
#define UNIT_TARGET_A        0x150u  /* dword */
#define UNIT_TARGET_B        0x154u  /* dword */
#define OBJECT_RECORD        0x38u   /* int16: index into the 0x45-byte records */
#define RECORDS              EF_U32(0x001a14f8u)
#define RECORD_SIZE          0x45
#define RECORD_SIDE          0x1du   /* word */

#define LAST_PANEL_MODE      EF_U8(0x001a8245u)
#define REFRESH_LOUD         EF_U8(0x001a8246u)
#define LOCKABLE             EF_U32(0x001a8210u)
#define SHOWN_ID             EF_U16(0x001a8236u)
#define NODE_ID              EF_S16(0x001a8240u)
#define MIN_LOCK_ALTITUDE    0x2800
#define LOCK_AUDIBLE         EF_U8(0x00122886u)
#define LOCK_DISABLED        EF_U8(0x001a81e1u)
#define GROUND_LOCKABLE      EF_U32(0x001a8224u)
#define ENTRY_BLOCK          EF_U32(0x000831a0u)
#define NO_ID                (-1)

enum {
	MODE_RADAR_A = 0, MODE_RADAR_B = 1, MODE_NODES = 2, MODE_NONE = 3, MODE_AIR = 4,
	MODE_ENTRY = 5, MODE_RADAR_C = 6, MODE_GROUND = 7, MODE_WAYPOINT = 8, MODE_CLEAR = 9
};

static ef_addr32 type_record(ef_addr32 unit)
{
	return g_group_table + (uint32_t)((int32_t)EF_S16(unit + UNIT_TYPE) * UNIT_TYPE_SIZE);
}

/* Refresh the display for the panel mode without the audible cue. */
static void refresh_quietly(void)
{
	REFRESH_LOUD = 0;
	refresh_for_mode_65a50();
	REFRESH_LOUD = 1;
}

/* Objects of the player's own side cannot be locked. */
static void drop_friendly_lock(uint8_t side)
{
	ef_addr32 record;

	if (LOCKABLE == 0u)
		return;
	record = RECORDS + (uint32_t)((int32_t)EF_S16(LOCKABLE + OBJECT_RECORD) * RECORD_SIZE);
	if (EF_U16(record + RECORD_SIDE) == side)
		LOCKABLE = 0;
}

static void select_radar_contact(ef_addr32 player)
{
	ef_addr32 object = 0, selected;

	LOCKABLE = 0;
	if (g_target_unit != NO_ID) {
		object = lookup_filtered_indexed_object(g_target_unit);
		if (object != 0u) {
			g_tactical_selected_object = object;
			if (within_unit_radius_66b74(object) &&
			    (g_tactical_panel_mode != MODE_RADAR_B || g_watched_side != EF_U16(type_record(object) + TYPE_SIDE)))
				LOCKABLE = g_tactical_selected_object;
		}
	}
	selected = g_tactical_selected_object;
	if (selected != 0u) {
		SHOWN_ID = (uint16_t)g_target_unit;
		if (EF_U8(selected + UNIT_FLAGS) & UNIT_HIDDEN)
			refresh_quietly();
		if (request_los_66bf4(object) && EF_U8(player + UNIT_NO_LOS_CHECK) == 0u)
			refresh_quietly();
	}
	if (g_target_unit != NO_ID && lookup_filtered_indexed_object(g_target_unit) != 0u &&
	    g_info_range > MIN_LOCK_ALTITUDE) {
		if (LOCK_AUDIBLE == 0u) {
			refresh_quietly();
			LOCKABLE = 0;
		}
		if (LOCK_DISABLED != 0u)
			LOCKABLE = 0;
	}
}

static void select_scene_node(uint8_t side)
{
	ef_addr32 node;

	LOCKABLE = 0;
	if (NODE_ID != NO_ID && !history_contains_631fc((uint16_t)NODE_ID))
		EF_U16(0x001a8240u) = 0xffffu;
	if (NODE_ID != NO_ID) {
		node = lookup_scene_node(NODE_ID);
		if (node != 0u) {
			g_tactical_selected_object = node;
			if (within_unit_radius_66b74(node))
				LOCKABLE = node;
		} else {
			g_tactical_selected_object = 0;
			LOCKABLE = 0;
			EF_U16(0x001a8240u) = next_round_robin_record();
		}
	}
	if (NODE_ID == NO_ID) {
		g_tactical_selected_object = 0;
		LOCKABLE = 0;
	}
	drop_friendly_lock(side);
}

/* 0x66548, 1075 bytes. Pick the selected object (0x1a821c) and the
 * lockable one (0x1a8210) for the panel mode: the radar contact, the
 * scene node, the air or ground pick, the waypoint or the entry block.
 * The player's unit records the selected object's slot (0xff when none,
 * which also clears its two target dwords). */
void select_panel_target_66548(void)
{
	ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
	uint8_t side = EF_U8(type_record(player) + TYPE_SIDE);

	if (g_tactical_selected_object == 0u && g_target_unit_mirror == NO_ID && g_target_unit == NO_ID && g_view_mode != 0x14u &&
	    g_view_mode != 0x36u)
		refresh_quietly();
	g_tactical_selected_object = 0;
	SHOWN_ID = 0xffu;
	select_cursor_mode_6697c();
	EF_U16(player + UNIT_TARGET_SLOT) = 0xffu;

	switch (g_tactical_panel_mode) {
	case MODE_RADAR_A:
	case MODE_RADAR_B:
	case MODE_RADAR_C:
		select_radar_contact(player);
		break;
	case MODE_NODES:
		select_scene_node(side);
		break;
	case MODE_AIR:
		LOCKABLE = 0;
		g_tactical_selected_object = g_seeker_target;
		if (g_tactical_selected_object == g_seeker_lock)
			LOCKABLE = g_seeker_lock;
		drop_friendly_lock(side);
		break;
	case MODE_ENTRY:
		LOCKABLE = ENTRY_BLOCK;
		break;
	case MODE_GROUND:
		LOCKABLE = 0;
		g_tactical_selected_object = 0;
		pick_ground_target_65e10();
		g_tactical_selected_object = g_tactical_target;
		if (g_tactical_selected_object == GROUND_LOCKABLE)
			LOCKABLE = GROUND_LOCKABLE;
		drop_friendly_lock(side);
		break;
	case MODE_WAYPOINT:
		g_tactical_selected_object = 0;
		LOCKABLE = 0;
		if (LAST_PANEL_MODE != MODE_WAYPOINT)
			refresh_for_mode_65a50();
		if (g_cockpit_tracked_unit != NO_ID) {
			g_tactical_selected_object = lookup_filtered_indexed_object(g_cockpit_tracked_unit);
			SHOWN_ID = (uint16_t)g_cockpit_tracked_unit;
		}
		break;
	default:
		LOCKABLE = 0;
		g_tactical_selected_object = 0;
		break;
	}

	LAST_PANEL_MODE = g_tactical_panel_mode;
	if (g_tactical_selected_object != 0u) {
		EF_U16(player + UNIT_TARGET_SLOT) = EF_U16(g_tactical_selected_object + UNIT_SLOT);
	} else {
		EF_U32(player + UNIT_TARGET_A) = 0;
		EF_U32(player + UNIT_TARGET_B) = 0;
	}
}
