/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PICK_RADIUS 0x184c78u        /* float 6.0 */
#define MAP_ZOOM 0x1a53dfu           /* float */
#define MAP_HEIGHT 0x190u            /* 400 rows */

/* True when COORD is within RADIUS of the cursor, with the original's
   comparison order (a NaN radius fails the first test only). */
static int near_cursor(float coord, float radius, float cursor)
{
	if (!((double)coord + (double)radius > (double)cursor))
		return 0;
	return !((double)coord - (double)radius >= (double)cursor);
}

/* 0x4c900, 397 bytes. Pick the first marker under the GUI cursor. GROUPS
   (EAX) is the group list for 0xcc1ac/0xcc1ec, LIST_HEAD (EDX) points at
   the first node; nodes link through +4. A node qualifies when its type
   byte +0xa equals the target type word, one of the two group-flag tests
   on its group byte +0xb holds, and its record (+0x13) map position, x
   word +8 and y = 400 - word +0xc, lies within 6.0 / zoom of the cursor
   on both axes. The picked node, position and range (the high word of the
   dword +0x55 of the record's object +0x20, times 100) are stored and the
   tactical display is refreshed. */
void pick_marker_4c900(ef_addr32 groups, ef_addr32 list_head)
{
	ef_addr32 node;

	for (node = EF_U32(list_head); node != 0; node = EF_MISSION(node)->next) {
		const ef_mission_flight *flight;
		uint16_t x, y;
		float radius;

		if ((uint16_t)EF_MISSION(node)->type != (uint16_t)g_target_type)
			continue;
		if ((uint16_t)group_flag_negative_cc1ac(0, EF_MISSION(node)->side, groups) == 0
		    && (uint16_t)group_flag_zero_cc1ec(0, EF_MISSION(node)->side, groups) == 0)
			continue;
		radius = (float)((double)EF_F32(PICK_RADIUS) / (double)EF_F32(MAP_ZOOM));
		flight = EF_MISSION_FLIGHT(node, 0);
		x = (uint16_t)flight->start.x;
		y = (uint16_t)(MAP_HEIGHT - (uint16_t)flight->start.y);
		if (!near_cursor((float)x, radius, (float)(uint16_t)g_gui_cursor_x))
			continue;
		if (!near_cursor((float)y, radius, (float)(uint16_t)g_gui_cursor_y))
			continue;

		g_picked_x = x;
		g_planner_map_changed = 1;
		g_assignment_target_record = node;
		g_picked_y = y;
		g_picked_range = (uint32_t)(EF_MISSION_WAYPOINT(flight, 3)->height * 100);
		g_assignment_selected_record = 0;
		g_planner_target_kind = g_target_ship_class;
		advance_first_tactical_status();
		reset_tactical_slots();
		fill_dialog_labels_4cff4();
		clear_pending_4ca90();
		return;
	}
}

/* 0x50a1c, 0x36 bytes. Search index is AL and wraps at 256. The original
 * would run forever with a limit over 255 and no match: keep that behavior. */
uint8_t tactical_lookup_contains(uint8_t code)
{
    uint8_t index = 0;
    while ((int16_t)index < g_tactical_lookup_count) {
        if (g_tactical_lookup_codes[index] == code) { return 1; }
        ++index;
    }
    return 0;
}
