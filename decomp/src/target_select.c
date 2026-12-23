/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Choosing the player's selected and lockable object for the current
 * panel mode (0x66548). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT_TYPE            0x28u   /* int16 */
#define UNIT_SLOT            0x16u   /* word */
#define UNIT_FLAGS           0x24u   /* byte */
#define UNIT_HIDDEN          0x08u
#define UNIT_TARGET_SLOT     0x146u  /* word */
#define UNIT_NO_LOS_CHECK    0x18du  /* byte */
#define UNIT_TARGET_A        0x150u  /* dword */
#define UNIT_TARGET_B        0x154u  /* dword */
#define OBJECT_RECORD        0x38u   /* int16: index into the 0x45-byte records */
#define RECORD_SIZE          0x45
#define RECORD_SIDE          0x1du   /* word */

#define MIN_LOCK_ALTITUDE    0x2800
#define ENTRY_BLOCK          EF_U32(0x000831a0u)
#define NO_ID                (-1)

enum {
	MODE_RADAR_A = 0, MODE_RADAR_B = 1, MODE_NODES = 2, MODE_NONE = 3, MODE_AIR = 4,
	MODE_ENTRY = 5, MODE_RADAR_C = 6, MODE_GROUND = 7, MODE_WAYPOINT = 8, MODE_CLEAR = 9
};

/* Refresh the display for the panel mode without the audible cue. */
static void refresh_quietly(void)
{
	g_target_changed_by_key = 0;
	refresh_for_mode_65a50();
	g_target_changed_by_key = 1;
}

/* Objects of the player's own side cannot be locked. */
static void drop_friendly_lock(uint8_t side)
{
	ef_addr32 record;

	if (g_tactical_cursor_lock == 0u)
		return;
	record = g_ground_sites + (uint32_t)((int32_t)EF_S16(g_tactical_cursor_lock + OBJECT_RECORD) * RECORD_SIZE);
	if (EF_U16(record + RECORD_SIDE) == side)
		g_tactical_cursor_lock = 0;
}

static void select_radar_contact(ef_addr32 player)
{
	ef_addr32 object = 0, selected;

	g_tactical_cursor_lock = 0;
	if (g_target_unit != NO_ID) {
		object = lookup_filtered_indexed_object(g_target_unit);
		if (object != 0u) {
			g_tactical_selected_object = object;
			if (within_unit_radius_66b74(object) &&
			    (g_tactical_panel_mode != MODE_RADAR_B || g_watched_side != (uint16_t)EF_FLIGHT_GROUP(EF_S16(object + UNIT_TYPE))->side))
				g_tactical_cursor_lock = g_tactical_selected_object;
		}
	}
	selected = g_tactical_selected_object;
	if (selected != 0u) {
		g_shown_target_unit = (uint16_t)g_target_unit;
		if (EF_U8(selected + UNIT_FLAGS) & UNIT_HIDDEN)
			refresh_quietly();
		if (request_los_66bf4(object) && EF_U8(player + UNIT_NO_LOS_CHECK) == 0u)
			refresh_quietly();
	}
	if (g_target_unit != NO_ID && lookup_filtered_indexed_object(g_target_unit) != 0u &&
	    g_info_range > MIN_LOCK_ALTITUDE) {
		if (g_radar_page_enabled == 0u) {
			refresh_quietly();
			g_tactical_cursor_lock = 0;
		}
		if (g_radar_jammed != 0u)
			g_tactical_cursor_lock = 0;
	}
}

static void select_scene_node(uint8_t side)
{
	ef_addr32 node;

	g_tactical_cursor_lock = 0;
	if (g_radar_zoom_target != NO_ID && !history_contains_631fc((uint16_t)g_radar_zoom_target))
		g_radar_zoom_target = 0xffffu;
	if (g_radar_zoom_target != NO_ID) {
		node = lookup_scene_node(g_radar_zoom_target);
		if (node != 0u) {
			g_tactical_selected_object = node;
			if (within_unit_radius_66b74(node))
				g_tactical_cursor_lock = node;
		} else {
			g_tactical_selected_object = 0;
			g_tactical_cursor_lock = 0;
			g_radar_zoom_target = next_round_robin_record();
		}
	}
	if (g_radar_zoom_target == NO_ID) {
		g_tactical_selected_object = 0;
		g_tactical_cursor_lock = 0;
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
	uint8_t side = (uint8_t)EF_FLIGHT_GROUP(EF_S16(player + UNIT_TYPE))->side;

	if (g_tactical_selected_object == 0u && g_target_unit_mirror == NO_ID && g_target_unit == NO_ID && g_view_mode != 0x14u &&
	    g_view_mode != 0x36u)
		refresh_quietly();
	g_tactical_selected_object = 0;
	g_shown_target_unit = 0xffu;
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
		g_tactical_cursor_lock = 0;
		g_tactical_selected_object = g_seeker_target;
		if (g_tactical_selected_object == g_seeker_lock)
			g_tactical_cursor_lock = g_seeker_lock;
		drop_friendly_lock(side);
		break;
	case MODE_ENTRY:
		g_tactical_cursor_lock = ENTRY_BLOCK;
		break;
	case MODE_GROUND:
		g_tactical_cursor_lock = 0;
		g_tactical_selected_object = 0;
		pick_ground_target_65e10();
		g_tactical_selected_object = g_tactical_target;
		if (g_tactical_selected_object == g_tactical_tracked)
			g_tactical_cursor_lock = g_tactical_tracked;
		drop_friendly_lock(side);
		break;
	case MODE_WAYPOINT:
		g_tactical_selected_object = 0;
		g_tactical_cursor_lock = 0;
		if (g_last_panel_mode != MODE_WAYPOINT)
			refresh_for_mode_65a50();
		if (g_nearest_tanker_unit != NO_ID) {
			g_tactical_selected_object = lookup_filtered_indexed_object(g_nearest_tanker_unit);
			g_shown_target_unit = (uint16_t)g_nearest_tanker_unit;
		}
		break;
	default:
		g_tactical_cursor_lock = 0;
		g_tactical_selected_object = 0;
		break;
	}

	g_last_panel_mode = g_tactical_panel_mode;
	if (g_tactical_selected_object != 0u) {
		EF_U16(player + UNIT_TARGET_SLOT) = EF_U16(g_tactical_selected_object + UNIT_SLOT);
	} else {
		EF_U32(player + UNIT_TARGET_A) = 0;
		EF_U32(player + UNIT_TARGET_B) = 0;
	}
}

/* 0x663a4, 186 bytes. Find the next unit after an index that matches a team mode; return its id or -1. */
uint32_t find_next_unit_663a4(uint32_t start, uint8_t mode)
{
    uint16_t remaining = (uint16_t)g_indexed_object_count;
    int16_t index = (int16_t)start;
    ef_addr32 unit = 0;
    uint16_t step = 0;

    EF_U16(0x001a822au) = 0;
    while (remaining != 0) {
        step = 0;
        index++;
        if (index >= (int16_t)g_indexed_object_count)
            index = 0;
        unit = lookup_filtered_indexed_object((int32_t)index);
        if (unit != 0) {
            if ((EF_U8(unit + 0x24u) & 8u) != 0) {
                unit = 0;
            } else {
                ef_flight_group *owner = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));

                if (owner->active == 0) {
                    unit = 0;
                } else if (mode == 1) {
                    if (g_watched_side == (uint16_t)owner->side)
                        ; /* kept */
                    else
                        unit = 0;
                } else if (mode == 2) {
                    if (g_watched_side == (uint16_t)owner->side)
                        unit = 0;
                }
            }
        }
        EF_U16(0x001a822au) = (uint16_t)(EF_U16(0x001a822au) + 1u);
        remaining--;
        if (unit != 0)
            break;
    }
    (void)step;
    if (unit != 0)
        return EF_U16(unit + 0x16u);
    return 0xffffffffu;
}

/* 0x6a148, 100 bytes. Next unit after start that belongs to a record of kind 1, or 0xff. */
uint32_t next_unit_6a148(uint32_t start)
{
    uint32_t cursor = start;
    ef_addr32 unit;

    do {
        cursor++;
        if ((int16_t)cursor >= (int16_t)g_indexed_object_count)
            cursor = 0;
        unit = lookup_filtered_indexed_object((int16_t)cursor);
        if (unit != 0) {
            ef_flight_group *record = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));

            if (record->active != 1u)
                unit = 0;
        }
    } while (unit == 0 && (uint16_t)cursor != (uint16_t)start);
    if (unit == 0)
        cursor = 0xff;
    return cursor;
}

/* 0x6a82c, 207 bytes. True when the second unit is a valid hostile target for the first. */
uint8_t is_valid_target_6a82c(int16_t first, int16_t second)
{
    ef_addr32 attacker;
    ef_addr32 target;
    uint8_t attacker_team;
    uint8_t target_team;

    if (first == 0xff || second == 0xff)
        return 0;
    attacker = lookup_filtered_indexed_object((int32_t)first);
    if (attacker == 0)
        return 0;
    target = lookup_filtered_indexed_object((int32_t)second);
    if (target == 0)
        return 0;
    if ((EF_U8(target + 0x24u) & 4u) != 0 || (EF_U8(target + 0x24u) & 8u) != 0 || EF_U8(target + 0x18du) != 0)
        return 0;
    if ((EF_U8(target + 0x24u) & 2u) != 0 && ((uint32_t)object_uses_secondary_grid((int32_t)second) & 0xffu) == 0)
        return 0;
    attacker_team = (uint8_t)EF_FLIGHT_GROUP(EF_S16(attacker + 0x28u))->side;
    target_team = (uint8_t)EF_FLIGHT_GROUP(EF_S16(target + 0x28u))->side;
    if (grid_event_matches(target_team, attacker_team) == 0)
        return 0;
    return EF_FLIGHT_GROUP(EF_S16(target + 0x28u))->active == 1;
}

/* 0x88548, 42 bytes. Dword 0x20f14c = 0x7fffffff, 0x20f154 = 0, and 0x20f150
 * = filtered lookup of the signed high word of dword 0x1f71c8. */
void reset_target_search(void)
{
    EF_U32(0x0020f14cu) = 0x7fffffffu;
    g_followed_weapon = 0;
    EF_U32(0x0020f150u) = lookup_filtered_indexed_object((int16_t)g_watched_unit);
}
