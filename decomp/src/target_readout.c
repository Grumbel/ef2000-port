/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Range and bearing of the current target. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x66fc, 213 bytes. Heading from the view origin (0x1a5bec, 0x1a5be8) to the current object: the object (word 0x1f71ca) is looked up, its position is taken from the active coordinates (mode 2), the entry at [0x1a821c] (mode 6, scaled by 1/256) or computed by 0x84e3c; the offsets are shifted down until both fit in 16 bits and the angle is returned (0 when the object does not exist). ORIGINAL BUG: in mode 6 with no entry the position buffer is used uninitialised (zero here). */
uint32_t heading_to_current_object_66fc(void)
{
    int32_t pos[2] = { 0, 0 };
    uint32_t p;
    int32_t bx;
    int32_t dx;
    uint8_t mode;
    if (lookup_filtered_indexed_object(g_watched_unit) == 0u)
        return 0u;
    mode = g_cockpit_mode;
    if (mode == 2u) {
        sample_active_coordinates((uint32_t)(uintptr_t)pos);
    } else if (mode == 6u) {
        p = g_tactical_selected_object;
        if (p != 0u) {
            pos[0] = (int32_t)EF_U32(p) >> 8;
            pos[1] = (int32_t)EF_U32(p + 8u) >> 8;
        }
    } else {
        waypoint_position_84e3c((uint32_t)(uintptr_t)pos, g_watched_unit, EF_FLIGHT_GROUP(g_active_group)->waypoint);
    }
    bx = pos[0] - g_player_x;
    dx = pos[1] - g_player_y;
    while ((int32_t)abs_a28f2(bx) > 0x7fff || (int32_t)abs_a28f2(dx) > 0x7fff) {
        bx >>= 2;
        dx >>= 2;
    }
    return (uint32_t)angle_of_b3b1c(bx, dx);
}

/* 0x67d4, 315 bytes. Measure the selected unit's range and bearing to the view point. Clears the result dword 0x19721c to -1, looks up the unit named by the high half of 0x1f71c8 and returns when it does not exist. The target point (two dwords) comes from 0x5f1ec in mode 2, from the record at [0x1a821c] (>> 8) in mode 6 and from the entry pair 0x84e3c otherwise. The range is the approximate length 0xb3988 to the point at 0x1a5be8/0x1a5bec, scaled by 3/2048, and the bearing is word 0x19724a minus word 0x127d3e. The truncated range goes to 0x19722c, the sine-table row (word table at 0x142e08, index bearing >> 3) times [0x1a3048]/32768 to float 0x1a357c and the range to float 0x1a356c; when that row value exceeds 10.0 the dword 0x19721c is set to range * 1854 / row. */
void measure_view_range_67d4(void)
{
    uint32_t pt[2];
    uint32_t unit, rec, mode, flag;
    int32_t dx, dy, idx;
    uint16_t ang;
    double range, row, k;
    float f;
    int32_t hi = g_watched_unit;

    g_waypoint_time = 0xffffffffu;
    unit = lookup_filtered_indexed_object(hi);
    if (unit == 0u)
        return;
    pt[0] = 0u;
    pt[1] = 0u;   /* ORIGINAL BUG: mode 6 with a null record leaves the point uninitialised */
    mode = g_cockpit_mode;
    if (mode == 2u) {
        sample_active_coordinates(ef_guest_address(pt));
    } else if (mode == 6u) {
        rec = g_tactical_selected_object;
        if (rec != 0u) {
            pt[0] = (uint32_t)((int32_t)EF_U32(rec) >> 8);
            pt[1] = (uint32_t)((int32_t)EF_U32(rec + 8u) >> 8);
        }
    } else {
        idx = g_active_group;
        flag = EF_FLIGHT_GROUP(idx)->waypoint;
        waypoint_position_84e3c(ef_guest_address(pt), (uint32_t)g_watched_unit, flag);
    }
    dy = (int32_t)pt[1] - g_player_y;
    dx = (int32_t)pt[0] - g_player_x;
    range = (double)approx_length_b3988((uint32_t)dx, (uint32_t)dy) * 3.0 * 0.00048828125;
    ang = (uint16_t)((uint16_t)g_info_heading - (uint16_t)g_view_heading);
    g_waypoint_distance = (uint32_t)(int32_t)truncate_9d72c(range);
    row = (double)(int16_t)EF_U16(0x00142e08u + (uint32_t)(ang >> 3) * 2u);
    k = g_player_horizontal_speed;
    row = row * k * 3.0517578125e-05;
    f = (float)row;
    memcpy(ef_guest_memory_ptr(0x001a357cu), &f, sizeof f);
    f = (float)range;
    memcpy(ef_guest_memory_ptr(0x001a356cu), &f, sizeof f);
    if (row > 10.0)
        g_waypoint_time = (int32_t)truncate_9d72c(range * 1854.0 / row);
}

/* 0x5acf0, 384 bytes. Draw the three-line target readout of the tactical display. Skipped when the signed words 0x1a823e and 0x1a8238 are both -1, or when 0x1a823e is -1 and byte 0x1a81e1 is set. Latches the view words 0x1a6cf2, 0x1a6cf8, 0x1a6cf0, 0x1a6cf6 with 0xce328 and 0xcdf48, then draws three formatted texts (0xa4342) with 0x59420 at the entry's anchor X (word +2 of the 15-byte entry 0x128170 + 15 * byte 0x1a6d1b, minus the text metric) and Y = (3 * word +6) / 6, moved up by 6 for each following line: dword 0x19723c with 0x185ee8; table name dword 0x12818c[byte 0x197258] and dword 0x1971b0 with 0x185ef0; dword 0x197220 / 0x2aa with 0x185ef8. */
void draw_target_readout_5acf0(void)
{
	uint8_t buf[0x0c];
	ef_addr32 bufp = ef_guest_address(buf);
	uint32_t row = (uint32_t)g_tactical_layout_index * 15u;
	int32_t off = (int32_t)EF_U32(0x00128174u + row) >> 16;
	uint16_t di = EF_U16(0x00128172u + row);
	int32_t esi = (off * 3) / 6;
	int32_t a = g_target_unit;
	int32_t b = g_target_unit_mirror;

	if (a == -1 && b == -1)
		return;
	if (a == -1 && g_radar_jammed != 0u)
		return;
	guest_fn_ce328_w(g_tactical_min_x, g_tactical_max_x,
	    g_tactical_min_y, g_tactical_max_y);
	store_four_dwords_17cf9c((uint32_t)g_tactical_min_x, (uint32_t)g_tactical_max_x,
	    (uint32_t)g_tactical_min_y, (uint32_t)g_tactical_max_y);
	guest_fn_a4342_va(bufp, 0x00185ee8u, g_info_height);
	draw_tactical_coordinates((int16_t)(di - (uint16_t)draw_tactical_item_metric(bufp)), (int16_t)esi, bufp);
	guest_fn_a4342_va(bufp, 0x00185ef0u, EF_U32(0x0012818cu + (uint32_t)g_info_category * 4u), g_info_speed);
	esi -= 6;
	draw_tactical_coordinates((int16_t)(di - (uint16_t)draw_tactical_item_metric(bufp)), (int16_t)esi, bufp);
	guest_fn_a4342_va(bufp, 0x00185ef8u, (uint32_t)(g_info_range / 0x2aa));
	esi -= 6;
	draw_tactical_coordinates((int16_t)(di - (uint16_t)draw_tactical_item_metric(bufp)), (int16_t)esi, bufp);
}

/* 0x66c4, 56 bytes. Integer result of a table lookup for the current object, or 0. */
int32_t current_object_metric_66c4(void)
{
    int32_t result = 0;
    ef_addr32 object = g_tactical_selected_object;

    if (object != 0)
        result = (int32_t)axis_offset_6a760(g_watched_unit, EF_S32(object + 0x14u) >> 16);
    return result;
}
