/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Dialogs and lists of the mission planner. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x41314, 155 bytes. Show the picture NAME (EAX) in the preview widget: when the name differs from the current one at 0x1a49d8 (0xa4380) or no preview buffer exists yet (dword 0x12656c, allocated here as pool block 0x3e800), draw it into the buffer (0xc36b4 with 0x190 x 0x200), then remember the name, look the widget up (name 0x1843f0, or 0x1843f4 when byte 0x1a53dc is set) and attach the buffer to it (0xa5b1c, 0x190 x 0x190, stack 0x200). */
void show_preview_picture_41314(uint32_t name)
{
    uint32_t w;
    if (guest_strcmp(0x001a49d8u, name) != 0u || g_sim_scenario_texture == 0u) {
        if (g_sim_scenario_texture == 0u)
            g_sim_scenario_texture = lookup_id_b3f58((int16_t)take_pool_block_b3db0(0x3e800u));
        draw_iff_to_buffer_c36b4(name, 0u, 0u, 0x200u, 0x190u, g_sim_scenario_texture);
    }
    copy_string_9d749(0x001a49d8u, name);
    w = find_named_or_abort_a46cc(g_planner_mode == 0u ? 0x001843f0u : 0x001843f4u);
    set_widget_params_a5b1c(w, g_sim_scenario_texture, 0x190u, 0x190u, 0x200u);
}

/* 0x4c78c, 371 bytes. Sibling of 0x4ce4c: hit-test the list at HEAD (EDX; link +4) for the group value A (EAX) and the kind in word 0x1a54f4 (byte +0xb) with a true negative or zero group flag (0xcc1ac, 0xcc1ec; index byte +9). When the cursor (words 0x41eef4, 0x41eef2) lies within the box centre (word +0x16, 400 - word +0x1a) +- (float 0x184c74 / float 0x1a53df) the entry is selected: byte 0x1a54f3 = 1, dword 0x1a54f6 = entry, byte 0x1a559c = 1 when the negative flag holds, else 2, words 0x1a54fe and 0x1a5500 = centre, dword 0x1a54fa = 0, dword 0x1a5502 = 500, byte 0x1a559a = byte 0x1a559b, and 0x4dc98, 0x4d8f4, 0x4cff4 run. */
void select_list_entry_by_kind_4c78c(uint32_t a, ef_addr32 head)
{
	uint32_t node = EF_U32(head);
	uint16_t xw, yw;
	float r, num, den, xf, yf, cx, cy;

	while (node != 0u) {
		if ((uint16_t)EF_AREA(node)->type == (uint16_t)g_target_type &&
		    ((uint16_t)group_flag_negative_cc1ac(0u, EF_AREA(node)->side, a) != 0u ||
		     (uint16_t)group_flag_zero_cc1ec(0u, EF_AREA(node)->side, a) != 0u)) {
			num = 6.0f;
			memcpy(&den, ef_guest_memory_ptr(0x001a53dfu), 4);
			r = (float)((double)num / (double)den);
			xw = (uint16_t)EF_AREA(node)->position.x;
			yw = (uint16_t)(0x190u - (uint16_t)EF_AREA(node)->position.y);
			cx = (float)(int16_t)xw;
			cy = (float)(int16_t)yw;
			xf = (float)g_gui_cursor_x;
			yf = (float)g_gui_cursor_y;
			if ((double)cx + (double)r > (double)xf && (double)cx - (double)r < (double)xf &&
			    (double)cy + (double)r > (double)yf && (double)cy - (double)r < (double)yf) {
				g_planner_map_changed = 1u;
				g_assignment_selected_record = node;
				g_route_side = (uint8_t)(((uint16_t)group_flag_negative_cc1ac(0u, EF_AREA(node)->side, a) == 0u) + 1u);
				g_picked_x = xw;
				g_assignment_target_record = 0u;
				g_picked_y = yw;
				g_planner_target_kind = g_target_ship_class;
				g_picked_range = 0x1f4u;
				advance_first_tactical_status();
				reset_tactical_slots();
				fill_dialog_labels_4cff4();
				return;
			}
		}
		node = EF_AREA(node)->next;
	}
}

/* 0x4ce4c, 422 bytes. Hit-test the list at HEAD (EDX; link +4) for the group value A (EAX): the first entry of kind 0x31 (byte +0xb) with a non-zero word +0x36 and a true positive group flag (0xcc22c with index byte +9) whose box centre (word +0x16, 400 - word +0x1a; half size = float 0x184cf2 / float 0x1a53df) contains the cursor (words 0x41eef4 and 0x41eef2) is selected: the tactical slot state is set (bytes 0x1a54f3 = 1, 0x1a5672 = 1, 0x1a568b = 2, 0x1a559f = 1, the box words 0x1a55a2/0x1a55d4 and 0x1a55d6/0x1a5608, the entry in dword 0x1a5506), the record from 0xbfcfc(0x137958, entry) is stored in 0x1a550a with its byte (dword +0x33) in 0x1a5530 and the difference to the byte at dword +0x37 (capped at 16) in 0x1a5531, word 0x1a550e = lookup (0x9ddfc) of the entry's dword +0x10, and the slots are reset and the dialog refreshed (0x4d8f4, 0x4f8a8). */
void select_list_entry_at_cursor_4ce4c(uint32_t a, ef_addr32 head)
{
	uint32_t node = EF_U32(head);
	uint32_t rec, p1, p2;
	uint16_t xw, yw;
	float r, num, den, xf, yf, cx, cy;
	uint32_t d;

	while (node != 0u) {
		if (EF_AREA(node)->type == EF_TARGET_AIRFIELD && EF_AREA(node)->active != 0u &&
		    (uint16_t)group_flag_positive_cc22c(0u, EF_AREA(node)->side, a) != 0u) {
			num = 6.0f;
			memcpy(&den, ef_guest_memory_ptr(0x001a53dfu), 4);
			r = (float)((double)num / (double)den);
			xw = (uint16_t)EF_AREA(node)->position.x;
			yw = (uint16_t)(0x190u - (uint16_t)EF_AREA(node)->position.y);
			cx = (float)(int16_t)xw;
			cy = (float)(int16_t)yw;
			xf = (float)g_gui_cursor_x;
			yf = (float)g_gui_cursor_y;
			if ((double)cx + (double)r > (double)xf && (double)cx - (double)r < (double)xf &&
			    (double)cy + (double)r > (double)yf && (double)cy - (double)r < (double)yf) {
				g_planner_map_changed = 1u;
				g_waypoint_types[0] = 1u;
				g_route_slot_x[0] = xw;
				g_waypoint_types[25] = 2u;
				g_route_slot_y[0] = yw;
				g_route_selected_slot = 1u;
				g_route_slot_x[25] = xw;
				g_route_slot_y[25] = yw;
				g_planner_airbase_node = node;
				rec = find_node_by_record_b(0x00137958u, node);
				p1 = EF_BASE(rec)->units;
				EF_U8(0x001a5530u) = EF_U8(p1);
				p2 = EF_BASE(rec)->units_used;
				g_planner_airbase = rec;
				d = (uint32_t)(uint8_t)(EF_U8(p1) - EF_U8(p2));
				g_assignment_entry_count = (uint8_t)d;
				if (d > 0x10u)
					g_assignment_entry_count = 0x10u;
				g_planner_airbase_page = (int16_t)guest_lookup_value(EF_AREA(g_planner_airbase_node)->shape_name);
				reset_tactical_slots();
				refresh_button_dialog_4f8a8();
				return;
			}
		}
		node = EF_AREA(node)->next;
	}
}

/* 0x4cff4, 285 bytes. Fill in the labels of the dialog 0x184a58. Without a current entry (dword 0x1a54f6 zero) set the first label (0x184cf8) from byte 0x1a559a (1: 0x13058d, 2: 0x13059e, 3 and 4: 0x131fcc, otherwise unchanged) and the other two (0x184d00, 0x184d0c) to the empty/default texts 0x13231c and 0x132326. With an entry, set the first label from the entry's text pointer (+0xc), the second from "%d" (format 0x184c94) of its byte +0x30, and the third from 0x132335 when 0xbc7ec says so for the entry, else 0x132326. */
void fill_dialog_labels_4cff4(void)
{
    char buf[0x34];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    uint32_t root = find_named_or_abort_a46cc(0x00184a58u);
    uint32_t node = g_assignment_selected_record;
    uint32_t w;
    uint32_t text;
    if (node == 0u) {
        w = find_widget_checked_a78bc(root, 0x00184cf8u);
        switch (g_planner_target_kind) {
        case 1: text = 0x0013058du; break;
        case 2: text = 0x0013059eu; break;
        case 3: case 4: text = 0x00131fccu; break;
        default: text = 0u; break;
        }
        if (text != 0u)
            show_widget_a7588(w, text);
        w = find_widget_checked_a78bc(root, 0x00184d00u);
        show_widget_a7588(w, 0x0013231cu);
        w = find_widget_checked_a78bc(root, 0x00184d0cu);
        show_widget_a7588(w, 0x00132326u);
        return;
    }
    w = find_widget_checked_a78bc(root, 0x00184cf8u);
    show_widget_a7588(w, EF_AREA(node)->name);
    w = find_widget_checked_a78bc(root, 0x00184d00u);
    (void)guest_sprintf_a4342(b, 0x00184c94u, (uint32_t)EF_AREA(node)->mission_count);
    show_widget_a7588(w, b);
    copy_string_9d749(b, (uint16_t)guest_fn_bc7ec(node) != 0u ? 0x00132335u : 0x00132326u);
    w = find_widget_checked_a78bc(root, 0x00184d0cu);
    show_widget_a7588(w, b);
}

/* 0x4d24c, 176 bytes. Draw the stacked-count icon for the record REC at (X, Y) in game modes 1 and 2 (byte 0x1a53dc) when REC word +0x36 is set: the count COUNT is replaced by the difference of the two bytes referenced by the last list node (head dword 0x137958, link +4) whose dwords +0x11/+0x15 equal REC +0x16/+0x1a; a nonzero count is clamped to 16 and the icon from the table at 0x126570 + 0x23f00 (20 bytes per count) is drawn at (X - 10, Y + 3) with 0xca620. */
void draw_count_icon_4d24c(uint32_t x, uint32_t y, uint32_t rec, uint32_t count)
{
    uint32_t mode = g_planner_mode;
    uint32_t node = g_campaign_bases.head;
    int16_t cx;
    if (mode != 2u && mode != 1u)
        return;
    if (EF_AREA(rec)->active == 0u)
        return;
    while (node != 0u) {
        if (EF_BASE(node)->position.x == EF_AREA(rec)->position.x && EF_BASE(node)->position.y == EF_AREA(rec)->position.y)
            count = (uint32_t)EF_U8(EF_BASE(node)->units) - (uint32_t)EF_U8(EF_BASE(node)->units_used);
        node = EF_BASE(node)->next;
    }
    cx = (int16_t)count;
    if (cx == 0)
        return;
    if (cx > 0x10)
        cx = 0x10;
    guest_fn_ca620((int32_t)(g_map_sprite_sheet + 0x23f00u + (uint32_t)((int32_t)cx - 1) * 20u),
                   (int16_t)(x - 10u), (int16_t)(y + 3u), 0x14u, 0xdu, 0x280u);
}

/* 0x4db60, 309 bytes. Fill two text widgets of the dialog named at 0x184b0c (widgets 0x184cf8 and 0x184d38, or 0x184d30 for the second when byte 0x1a5532 is 0). Otherwise the first gets the 17-byte name entry selected by byte 0x1a5598 (table 0x1a53e3) and the second a description: "none" string 0x1323a3 when the selected slot byte (0x1a5544[sel]) is 0xff, the 21-byte-record type name via table 0x13315c when the object at 0x1a54f6 exists, else a string chosen by byte 0x1a559a (1 -> 0x13058d, 2 -> 0x13059e, 3 -> 0x1323c8, 4 -> 0x1323b4). */
void fill_selection_dialog_4db60(void)
{
    uint32_t root = find_named_or_abort_a46cc(0x00184b0cu);
    uint32_t w;
    uint32_t sel, slot, obj;
    if (g_tactical_reset_mode == 0u) {
        w = find_widget_checked_a78bc(root, 0x00184cf8u);
        guest_bind_dialog_widget(w, 0x00184d30u);
        w = find_widget_checked_a78bc(root, 0x00184d38u);
        guest_bind_dialog_widget(w, 0x00184d30u);
        return;
    }
    sel = g_planner_flight_cursor;
    w = find_widget_checked_a78bc(root, 0x00184cf8u);
    guest_bind_dialog_widget(w, 0x001a53e3u + sel * 17u);
    w = find_widget_checked_a78bc(root, 0x00184d38u);
    slot = EF_U8(0x001a5544u + g_planner_flight_cursor);
    if (slot == 0xffu) {
        guest_bind_dialog_widget(w, 0x001323a3u);
        return;
    }
    obj = g_assignment_selected_record;
    if (obj != 0u) {
        int32_t i = (int32_t)(int16_t)slot;
        guest_bind_dialog_widget(w, EF_U32(0x0013315cu + EF_AREA_PART(obj, i)->kind * 4u));
        return;
    }
    switch ((uint8_t)(g_planner_target_kind - 1u)) {
    case 0: guest_bind_dialog_widget(w, 0x0013058du); break;
    case 1: guest_bind_dialog_widget(w, 0x0013059eu); break;
    case 2: guest_bind_dialog_widget(w, 0x001323c8u); break;
    case 3: guest_bind_dialog_widget(w, 0x001323b4u); break;
    default: break;
    }
}

/* 0x4dee0, 209 bytes. Hit test the 24 map icons (index 1..24) against the point (X, Y) (16-bit signed): icon I has its centre at the words 0x1a55a2[I] / 0x1a55d6[I] and half-size 8.0 / (float 0x1a53df); the first icon whose box contains the point and whose type byte 0x1a5672[I] is not 0x11 is returned, else -1. */
int32_t find_icon_at_4dee0(uint32_t x, uint32_t y)
{
    int16_t i;
    float half = 8.0f / *(float *)ef_guest_memory_ptr(0x001a53dfu);
    float px = (float)(int16_t)x;
    float py = (float)(int16_t)y;
    for (i = 1; i < 0x19; i++) {
        float cx = (float)EF_U16(0x001a55a2u + (uint32_t)i * 2u);
        float cy = (float)EF_U16(0x001a55d6u + (uint32_t)i * 2u);
        if ((double)cx - (double)half >= (double)px)
            continue;
        if ((double)cx + (double)half <= (double)px)
            continue;
        if ((double)cy - (double)half >= (double)py)
            continue;
        if ((double)cy + (double)half <= (double)py)
            continue;
        if (EF_U8(0x001a5672u + (uint32_t)i) == 0x11u)
            continue;
        return i;
    }
    return -1;
}

/* 0x4dfb4, 281 bytes. Find the first slot 1..0x17 whose box contains the point (X = low word of EAX, Y = low word of EDX; signed): the slot centre is the midpoint of its word pairs (x0 = 0x1a55a0, x1 = 0x1a55a2; y0 = 0x1a55d4, y1 = 0x1a55d6, indexed by slot * 2; halves truncated towards zero) and the half size is the float at 0x184d43 divided by the float at 0x1a53df. Slots whose type byte (0x1a5672 + slot) is 0x11 are skipped. Returns the slot number or -1. */
int32_t find_slot_at_point_4dfb4(uint32_t x, uint32_t y)
{
	int32_t slot;
	int16_t wa, wb;
	int32_t x0, y0, hx, hy;
	float num, den, r, cxf, cyf, xf, yf;
	double v;

	num = 4.0f;
	for (slot = 1; (int16_t)slot < 0x18; slot++) {
		x0 = (int16_t)EF_U16(0x001a55a0u + (uint32_t)slot * 2u);
		wa = (int16_t)EF_U16(0x001a55a2u + (uint32_t)slot * 2u);
		hx = ((int32_t)wa - x0) / 2;
		memcpy(&den, ef_guest_memory_ptr(0x001a53dfu), 4);
		r = (float)((double)num / (double)den);
		y0 = (int16_t)EF_U16(0x001a55d4u + (uint32_t)slot * 2u);
		wb = (int16_t)EF_U16(0x001a55d6u + (uint32_t)slot * 2u);
		hy = ((int32_t)wb - y0) / 2;
		wa = (int16_t)(x0 + hx);
		cxf = (float)wa;
		xf = (float)(int16_t)x;
		v = (double)wa - (double)r;
		if (v >= (double)xf)
			continue;
		if ((double)cxf + (double)r <= (double)xf)
			continue;
		wb = (int16_t)(y0 + hy);
		cyf = (float)wb;
		yf = (float)(int16_t)y;
		v = (double)wb - (double)r;
		if (v >= (double)yf)
			continue;
		if ((double)cyf + (double)r <= (double)yf)
			continue;
		if (EF_U8(0x001a5672u + (uint32_t)slot) == 0x11u)
			continue;
		return slot;
	}
	return -1;
}

/* 0x4e0d0, 306 bytes. Pointer click X (EAX), Y (EDX; both signed words) on the current panel slot (byte 0x1a559f): slot state 5 ignores the click; state 8 clears the pending flag 0x1a5708. The slot state 0x1a5672[slot] becomes 0x12 and, unless the flag is already 1, the click must hit the cursor box (centre words 0x1a54fe / 0x1a5500, half size = float 0x184d47 / float 0x1a53df); a hit stores the centre words and the dword 0x1a5502 for the slot (0x1a55a2, 0x1a55d6, 0x1a560a), sets the state to 8 and the flag to 1. */
void click_panel_slot_4e0d0(uint32_t x, uint32_t y)
{
    uint32_t slot = g_route_selected_slot;
    uint32_t state = EF_U8(0x001a5672u + slot);
    float hw, den;
    double cx, cy, px, py;
    if (state == 5u)
        return;
    if (state == 8u)
        g_tactical_status_changed = 0u;
    EF_U8(0x001a5672u + g_route_selected_slot) = 0x12u;
    if (g_tactical_status_changed == 1u)
        return;
    hw = 6.0f;
    memcpy(&den, ef_guest_memory_ptr(0x001a53dfu), sizeof den);
    hw = hw / den;
    cx = (double)g_picked_x;
    px = (double)(float)(int16_t)x;
    if (cx - (double)hw > px)
        return;
    if (cx + (double)hw < px)
        return;
    cy = (double)g_picked_y;
    py = (double)(float)(int16_t)y;
    if (cy - (double)hw > py)
        return;
    if (cy + (double)hw < py)
        return;
    slot = g_route_selected_slot;
    EF_U16(0x001a55a2u + slot * 2u) = (uint16_t)g_picked_x;
    slot = g_route_selected_slot;
    EF_U16(0x001a55d6u + slot * 2u) = (uint16_t)g_picked_y;
    slot = g_route_selected_slot;
    EF_U32(0x001a560au + slot * 4u) = g_picked_range;
    slot = g_route_selected_slot;
    EF_U8(0x001a5672u + slot) = 8u;
    g_tactical_status_changed = 1u;
}

/* 0x4e5bc, 256 bytes. Insert an interpolated entry into the 24-slot waypoint arrays when byte 0x1a568a is 0x11 and the entry kind at 0x1a5673[byte 0x1a559f] is not: shift slots (word arrays 0x1a55a2 and 0x1a55d6, byte array 0x1a5672, dword array 0x1a560a) up by one from the end down to the current index, advance the index (byte 0x1a559f, 8-bit wrap) and store at the new index the midpoints (rounded toward zero) of the neighbouring word pairs 0x1a55a0/0x1a55a4 and 0x1a55d4/0x1a55d8, with kind 0x12. */
void insert_midpoint_4e5bc(void)
{
    int16_t k;
    uint8_t idx;
    uint32_t n;
    int32_t a, c, d, e, f;
    if (g_waypoint_types[24] != 0x11u)
        return;
    if (EF_U8(0x001a5673u + g_route_selected_slot) == 0x11u)
        return;
    for (k = 0x17; k > (int16_t)g_route_selected_slot; k--) {
        uint32_t i = (uint32_t)(int32_t)k;
        EF_U16(0x001a55a4u + i * 2u) = EF_U16(0x001a55a2u + i * 2u);
        EF_U16(0x001a55d8u + i * 2u) = EF_U16(0x001a55d6u + i * 2u);
        EF_U8(0x001a5673u + i) = EF_U8(0x001a5672u + i);
        EF_U32(0x001a560eu + i * 4u) = EF_U32(0x001a560au + i * 4u);
    }
    idx = (uint8_t)(g_route_selected_slot + 1u);
    g_route_selected_slot = idx;
    n = idx;
    a = (int16_t)EF_U16(0x001a55a0u + n * 2u);
    c = (int16_t)EF_U16(0x001a55a4u + n * 2u);
    d = a - c;
    EF_U16(0x001a55a2u + n * 2u) = (uint16_t)(d / 2 + c);
    e = (int16_t)EF_U16(0x001a55d4u + n * 2u);
    f = (int16_t)EF_U16(0x001a55d8u + n * 2u);
    EF_U16(0x001a55d6u + (uint32_t)g_route_selected_slot * 2u) = (uint16_t)((e - f) / 2 + f);
    EF_U8(0x001a5672u + g_route_selected_slot) = 0x12u;
}

/* 0x4e7b8, 83 bytes. Show the height of the selected waypoint in the widget
 * "wp_height" of the dialog "mp_height_opts", or dashes when SHOW is 0. */
void show_waypoint_height(uint32_t show)
{
    uint8_t buf[0x14];
    uint32_t w = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00184b3cu), 0x00184d4cu);
    if ((show & 0xffu) != 0u) {
        signed_to_digits_cbd0f((int32_t)EF_U32(0x001a560au + g_route_selected_slot * 4u), (uint32_t)(uintptr_t)buf, 10u);
        guest_bind_dialog_widget(w, (uint32_t)(uintptr_t)buf);
    } else {
        guest_bind_dialog_widget(w, 0x00184d58u);
    }
}

/* 0x4f718, 183 bytes. Update a row of four button widgets of the group IDX under the root named at 0x184a8c: clear the dirty flag of widgets "fmt(1..4, IDX)" (format 0x184e3c) and then enable the widget for MODE (1..4 remapped 1->3, 2->4, 3->1, 4->2; 0 leaves them all cleared). */
void select_button_state_4f718(uint32_t idx, uint32_t mode)
{
    uint8_t buf[0x14];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    ef_addr32 root = find_named_or_abort_a46cc(0x00184a8cu);
    uint32_t n;
    for (n = 1u; n < 5u; n++) {
        guest_sprintf_a4342(b, 0x00184e3cu, n, idx & 0xffu);
        clear_widget_dirty(find_widget_checked_a78bc(root, b));
    }
    mode &= 0xffu;
    if (mode == 0u)
        return;
    switch (mode) {
    case 1: mode = 3u; break;
    case 2: mode = 4u; break;
    case 3: mode = 1u; break;
    case 4: mode = 2u; break;
    default: break;
    }
    guest_sprintf_a4342(b, 0x00184e3cu, mode, idx & 0xffu);
    enable_widget_a72d8(find_widget_checked_a78bc(root, b));
}

/* 0x4f7d0, 215 bytes. Fill the 16 button widgets "<n>" (format 0x184a9c) of the dialog 0x184a8c: the first byte 0x1a5531 buttons get the label 0x1a53e3 + n * 0x11 and the state byte 0x1a5510[n] (via 0x4f718); a state of 3 or 4 sets byte 0x1a5532. The remaining buttons up to 16 get the empty label 0x184e44 and state 0. */
void fill_button_widgets_4f7d0(void)
{
    char name[0x20];
    uint32_t nm = (uint32_t)(uintptr_t)name;
    uint32_t root = find_named_or_abort_a46cc(0x00184a8cu);
    int16_t n;
    g_tactical_reset_mode = 0u;
    for (n = 0; n < (int16_t)g_assignment_entry_count; n++) {
        (void)guest_sprintf_a4342(nm, 0x00184a9cu, (int32_t)n);
        show_widget_a7588(find_widget_checked_a78bc(root, nm), 0x001a53e3u + (uint32_t)n * 0x11u);
        select_button_state_4f718((uint32_t)n, EF_U8(0x001a5510u + (uint32_t)n));
        if (EF_U8(0x001a5510u + (uint32_t)n) == 3u || EF_U8(0x001a5510u + (uint32_t)n) == 4u)
            g_tactical_reset_mode = 1u;
    }
    n = (int16_t)g_assignment_entry_count;
    while (n < 0x10) {
        (void)guest_sprintf_a4342(nm, 0x00184a9cu, (int32_t)n);
        show_widget_a7588(find_widget_checked_a78bc(root, nm), 0x00184e44u);
        select_button_state_4f718((uint32_t)n, 0u);
        n++;
    }
}

/* 0x4f8a8, 236 bytes. Refresh the button dialog 0x184ae4: label the widgets 0x184e4c and 0x184e54 with the numbers of bytes 0x1a5530 and 0x1a5531 (format 0x184c94), label the widget 0x184e60 with dword +0xc of the record at dword 0x1a5506, find the entry of that record's table (dword +0x2c, 0x15-byte entries, count word +0x2a, entries 0xfe / 0xff skipped) whose name (table 0x13315c) equals the text 0x184e68 into byte 0x1a5533, and refill the buttons (0x4f7d0). */
void refresh_button_dialog_4f8a8(void)
{
    char buf[0x10];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    uint32_t root = find_named_or_abort_a46cc(0x00184ae4u);
    uint32_t w, rec;
    int16_t i;
    w = find_widget_checked_a78bc(root, 0x00184e4cu);
    (void)guest_sprintf_a4342(b, 0x00184c94u, (uint32_t)EF_U8(0x001a5530u));
    show_widget_a7588(w, b);
    w = find_widget_checked_a78bc(root, 0x00184e54u);
    (void)guest_sprintf_a4342(b, 0x00184c94u, (uint32_t)g_assignment_entry_count);
    show_widget_a7588(w, b);
    w = find_widget_checked_a78bc(root, 0x00184e60u);
    show_widget_a7588(w, EF_AREA(g_planner_airbase_node)->name);
    EF_U8(0x001a5533u) = 0u;
    for (i = 0; i < EF_AREA(g_planner_airbase_node)->part_count; i++) {
        uint32_t v;
        rec = g_planner_airbase_node;
        v = EF_AREA_PART(rec, i)->kind;
        if (v == EF_TARGET_DEFENCE_SITE || v == EF_TARGET_RESERVED_SITE)
            continue;
        if (guest_strcmp(0x00184e68u, EF_U32(0x0013315cu + v * 4u)) == 0u)
            EF_U8(0x001a5533u) = (uint8_t)i;
    }
    fill_button_widgets_4f7d0();
}

/* 0x4ca90, 82 bytes. Clear the pending (==1) entries of the list at 0x1a5510 and refresh if any. */
void clear_pending_4ca90(void)
{
    uint8_t any = 0;
    uint8_t i;
    for (i = 0; i < g_assignment_entry_count; ++i) {
        if (EF_U8(0x001a5510u + i) == 1) {
            EF_U8(0x001a5510u + i) = 0;
            any = 1;
        }
    }
    if (any) {
        guest_fn_4f314(0x001322ceu, 0x001322f4u);
        guest_fn_4f7d0();
    }
}

/* 0x4dc98, 0x3d bytes. Starts at index one and changes only the first 8. */
void advance_first_tactical_status(void)
{
    unsigned i;
    for (i = 1; i < 25; ++i) {
        if (g_waypoint_types[i] == 8) {
            g_waypoint_types[i] = 0x12;
            g_tactical_status_changed = 0;
            return;
        }
    }
}

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

/* 0x4f314, 88 bytes: open, bind two named child widgets, forward the
 * active dialog byte at +0x10, then close the containing guest widget. */
void update_dialog_bindings(ef_addr32 first, ef_addr32 second)
{
    ef_addr32 dialog = find_named_or_abort_a46cc(0x00184b80);
    ef_addr32 widget_a = guest_select_dialog_widget(dialog, 0x00184e00);
    ef_addr32 widget_b = guest_select_dialog_widget(dialog, 0x00184e0c);
    guest_bind_dialog_widget(widget_a, first);
    guest_bind_dialog_widget(widget_b, second);
    guest_emit_dialog_flag(read8(dialog + 0x10u));
    guest_destroy_named_dialog(dialog);
}

static int16_t read_signed16(ef_addr32 address)
{
    return (int16_t)((uint16_t)read8(address) |
                     ((uint16_t)read8(address + 1u) << 8));
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

/* 0x4f6bc, 74 bytes. ORIGINAL BUG: the loop index is BL and wraps
 * at 255, so a signed positive count greater than 255 never terminates.
 * EAX returns the final index, which the role-button callbacks pass on. */
uint32_t flush_active_dialog_slots(void)
{
    uint8_t index = 0;
    int16_t limit = read_signed16(0x001357b0);
    while ((int16_t)index < limit) {
        uint8_t slot = read8(0x001a5510u + index);
        if (read8(0x001a553bu + slot) != 0) {
            write8(0x001a553bu + slot, 0);
            update_dialog_bindings(0x001323da, 0x001323f6);
        }
        ++index;
    }
    return index;
}
