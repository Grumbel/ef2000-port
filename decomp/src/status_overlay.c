/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Status lines and panels over the view. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3b58, 284 bytes. Draw the three status lines of the tactical header: the caption 0x1320d7 (colour 12, x = 0x112, y = 1), the target/mode line (built from the unit named by the pointer at 0x197061 and the mode tables, upper-cased and right-aligned at x = 0x13b - width, y = 10, colour 7) and the key hint line (y = 0x12, same alignment). */
void draw_tactical_header_3b58(void)
{
    char buf[0x3c];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    uint32_t w;
    uint8_t live;
    draw_aid_filter_banner_3ea8();
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(12u, 0x112, 1, EF_LOCALIZED(0x001320d7u));
    live = unit_is_a_players((int32_t)EF_UNIT(g_aid_player)->id) != 0u ? 1u : 0u;
    buf[0] = 0;
    if (g_aid_rule == 0xffu)
        guest_fn_a4342_va(b, EF_LOCALIZED(0x00131fe6u));
    if (!live)
        guest_fn_a4342_va(b, 0x0017f620u, EF_LOCALIZED(0x0013208fu), EF_U32(0x00121110u + (uint32_t)g_aid_situation * 4u));
    uppercase_string(b);
    w = formatted_width_48d5c(b);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(7u, (int16_t)(0x13bu - w), 10, b);
    guest_fn_a4342_va(b, 0x0017f628u, EF_LOCALIZED(0x00132088u), 0x00196ffbu, 0x0019702du);
    uppercase_string(b);
    w = formatted_width_48d5c(b);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(7u, (int16_t)(0x13bu - w), 0x12, b);
}

/* 0x1e6f0, 207 bytes. Draw an icon (sprite pair) for COLOR (EAX) with SHADOW flag (EDX) at the position (X, Y) (stack arguments, ret 8) displaced by the word pair 0x123688[IDX] (ECX): the sprite index comes from the word table 0x1235e0[KIND] (EBX; 0 = nothing, otherwise minus one); the sprite from the pointer table 0x123640 is drawn centred (position minus half its byte width/height) with 0xcf7c4 in colour 3 when SHADOW is set, else COLOR; with SHADOW set the sprite from table 0x123664 is drawn on top in COLOR. */
void draw_icon_1e6f0(uint32_t color, uint32_t shadow, uint32_t kind, uint32_t idx, uint32_t x, uint32_t y)
{
    int16_t k = (int16_t)kind;
    int16_t i = (int16_t)idx;
    int16_t px = (int16_t)(x + EF_U16(0x00123688u + (uint32_t)(int32_t)i * 4u));
    int16_t py = (int16_t)(y + EF_U16(0x0012368au + (uint32_t)(int32_t)i * 4u));
    int16_t s = (int16_t)EF_U16(0x001235e0u + (uint32_t)(int32_t)k * 2u);
    uint32_t off, spr;
    if (s == 0)
        return;
    s--;
    off = (uint32_t)(int32_t)s * 4u;
    spr = EF_U32(0x00123640u + off);
    draw_mono_glyph_cf7c4(spr, (uint32_t)((int32_t)py - ((int32_t)EF_U8(spr + 1u) >> 1)),
                     (uint32_t)((int32_t)px - ((int32_t)EF_U8(spr) >> 1)),
                     (shadow & 0xffffu) == 0u ? (uint32_t)(int32_t)(int16_t)color : 3u);
    if ((shadow & 0xffffu) == 0u)
        return;
    spr = EF_U32(0x00123664u + off);
    draw_mono_glyph_cf7c4(spr, (uint32_t)((int32_t)py - ((int32_t)EF_U8(spr + 1u) >> 1)),
                     (uint32_t)((int32_t)px - ((int32_t)EF_U8(spr) >> 1)),
                     (uint32_t)(int32_t)(int16_t)color);
}

/* 0x275a4, 60 bytes. Draw the fixed centered text list: the 120-byte entry table at 0x274c0 is copied to the stack (read-only use, so the guest table is passed directly), 0x19b430/0x19b434 are set to 0xdd650/0xdd6a0, and the list is drawn with y = step = 10. */
void draw_fixed_text_list_275a4(void)
{
    set_list_text_functions(0xdd6a0u, 0xdd650u);
    draw_centered_entries_27544(0x274c0u, 10, 10);
}

/* 0x38be8, 251 bytes. Draw the framed text panel for slot ID (AX, signed), vertical position Y (EDX) and X (EBX): fetch the panel image of the slot in the top byte of dword 0x125acc (0xcd7f0, nothing is drawn when absent), enter scroll mode with it, clip to 0x100 x 0xc0 (0xcdf48, 0xce328), draw the title record 0x125a24 sized from the rectangle words 0x125ac4..0x125ac8 (0xcf7c4), fetch the image of slot ID and, when present, enter scroll mode with it and blit the three border pieces sized from word 0x125aca (0xcd82c); finally leave scroll mode (0xc39ac). */
void draw_framed_panel_38be8(uint32_t id, uint32_t y, uint32_t x)
{
    uint32_t img = get_texture_slot((int32_t)EF_U32(0x00125accu) >> 24);
    int32_t hi_c4;
    int32_t hi_c8;
    int32_t hi_c6;
    uint32_t t;
    uint32_t b;
    uint32_t e1;
    uint32_t e2;
    uint32_t e3;
    if (img == 0u)
        return;
    enter_scroll_mode_c39f0(img, 0x100u, 0xc0u);
    store_four_dwords_17cf9c(0u, 0xffu, 0u, 0xbfu);
    latch_values_ce328(0u, 0xffu, 0u, 0xbfu);
    hi_c4 = g_dial_x;
    hi_c8 = g_dial_radius;
    hi_c6 = g_dial_y;
    draw_mono_glyph_cf7c4(0x00125a24u, (uint32_t)(hi_c6 - hi_c8), (uint32_t)(hi_c4 - hi_c8), 0u);
    t = get_texture_slot((int16_t)id);
    if (t != 0u) {
        enter_scroll_mode_c39f0(t, 0x100u, 0xc0u);
        b = (uint16_t)g_dial_radius;
        e1 = ((uint16_t)g_dial_x - b) & 0xffffu;
        e2 = ((uint16_t)g_dial_y - b) & 0xffffu;
        e3 = (b + b) & 0xffffu;
        blit_masked_cd82c((x - b) & 0xffffu, (y - b) & 0xffffu, e3, e3, e2, e1, img);
    }
    leave_scroll_mode_c39ac();
}

/* 0x3bcc0, 101 bytes. Optionally (when the last stack argument is 1) draw through 0xc8ccc with the first and second words of PTR added to B and A (doubled in video mode 3), then draw a box of colour C at (A, B) (ret 4). */
void draw_marked_box_3bcc0(int32_t a, int32_t b, ef_addr32 ptr, int32_t c, uint32_t mode)
{
    if ((mode & 0xffu) == 1u) {
        if (g_tactical_contact_style == 3u)
            draw_tactical_line((uint32_t)((int32_t)(int16_t)EF_U16(ptr + 2u) * 2 + b), (uint32_t)((int32_t)(int16_t)EF_U16(ptr) * 2 + a), (uint32_t)b, (uint32_t)a, (uint32_t)c);
        else
            draw_tactical_line((uint32_t)((int32_t)(int16_t)EF_U16(ptr + 2u) + b), (uint32_t)((int32_t)(int16_t)EF_U16(ptr) + a), (uint32_t)b, (uint32_t)a, (uint32_t)c);
    }
    draw_box_3bc90((int16_t)c, a, b);
}

/* 0x40624, 125 bytes. Latch the full screen rectangle twice, optionally format "ratio" text (50 / 0x127d92) and print it at row 12, column 10, y 30. */
void draw_ratio_text_40624(void)
{
    uint8_t buf[0x64];
    uint16_t d;
    int32_t w = (int32_t)g_video_width - 1;
    int32_t h = (int32_t)g_video_height - 1;
    guest_fn_ce328_w(0, w, 0, h);
    w = (int32_t)g_video_width - 1;
    h = (int32_t)g_video_height - 1;
    store_four_dwords_17cf9c(0u, (uint32_t)w, 0u, (uint32_t)h);
    d = g_simulation_tick_step;
    if (d != 0u)
        guest_sprintf_a4342((uint32_t)(uintptr_t)buf, 0x001842d4u, (uint32_t)d, (uint32_t)(50 / (int32_t)d));
    /* ORIGINAL BUG: prints the uninitialised buffer when 0x127d92 is zero. */
    draw_shadowed_text_48c90(12u, 10u, 0x1eu, (uint32_t)(uintptr_t)buf);
}

/* 0x48df8, 132 bytes. Clamp the counter 0x127b1c at zero; while it is non-zero draw the two status strings (0x1a524c) at (17, 17) with modes 0 and 6 selected by the toggle 0x12b369, then subtract the step 0x127d92. */
void draw_status_counter_48df8(void)
{
    uint8_t mode;
    if ((int16_t)EF_U16(0x00127b1cu) < 0)
        EF_U16(0x00127b1cu) = 0u;
    if (EF_U16(0x00127b1cu) == 0u)
        return;
    mode = (uint8_t)(1u - g_tactical_display_mode);
    draw_formatted_text_mode_48bb0(0u, mode, 0x11, 0x11, EF_U32(0x001a524cu));
    mode = (uint8_t)(1u - g_tactical_display_mode);
    draw_formatted_text_mode_48bb0(6u, mode, 0x11, 0x11, EF_U32(0x001a524cu));
    EF_U16(0x00127b1cu) = (uint16_t)(EF_U16(0x00127b1cu) - g_simulation_tick_step);
}

/* 0x59334, 234 bytes. Status overlay: unless word 0x126516 is set, latch the full screen (0xcdf48 with 0..width-1, 0..height-1), print the dword 0x197238 with format 0x185e48 (0x185e54 when byte 0x197255 is set) at (0, 0xaa), then, with byte 0x127b1a set, either the scaled double (0x1a3078 * 0x185e78, format 0x185e60) when the double 0x1a30a8 is below 1.0, or 0x1a30a8 itself (format 0x185e6c), together with the string 0x12f43e at (0, 0xb4). */
void draw_status_overlay_59334(void)
{
    char buf[64];
    double lim, a, b, v;
    if (g_player_lost != 0u)
        return;
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    if (g_info_radar_altitude == 0u)
        guest_sprintf_a4342(ef_guest_address(buf), 0x00185e48u, (uint32_t)g_info_altitude);
    else
        guest_sprintf_a4342(ef_guest_address(buf), 0x00185e54u, (uint32_t)g_info_altitude);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0, 0xaa, ef_guest_address(buf));
    lim = g_tactical_mach;
    if (1.0 > lim) {
        a = g_player_ground_speed;
        b = 1.941747572815534;
        v = a * b;
        guest_sprintf_a4342(ef_guest_address(buf), 0x00185e60u, EF_LOCALIZED(0x0012f43eu), v);
    } else {
        guest_sprintf_a4342(ef_guest_address(buf), 0x00185e6cu, EF_LOCALIZED(0x0012f43eu), lim);
    }
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0, 0xb4, ef_guest_address(buf));
}

/* 0x598e8, 175 bytes. Per-mode refresh of the current object (selected by the signed word at 0x1f71ca; nothing happens when it does not exist): mode byte 0x1282c5 - 2 selects the sequence of update steps 0x5a2d0, 0x59fa4, 0x5e658, 0x5a220, 0x5a468, 0x5e87c, 0x5ca60 or 0x5c518, and 0x59998 always runs last (except for a missing object). */
void refresh_current_object_598e8(void)
{
    uint32_t v;
    if (lookup_filtered_indexed_object(g_watched_unit) == 0u)
        return;
    switch ((uint8_t)(g_tactical_panel_mode - 2u)) {
    case 0:
        draw_map_cursor_5a2d0();
        reset_unit_counter();
        refresh_map_cursor_5a220();
        break;
    case 1:
        draw_target_box_5a468();
        v = (uint32_t)g_waypoint_time;
        if ((int32_t)v <= 0x41 && (int32_t)v >= 0)
            draw_corner_table_5e87c((int16_t)EF_U16(0x0019721cu));
        break;
    case 2:
    case 3:
        draw_map_cursor_5a2d0();
        break;
    case 4:
        draw_map_cursor_5a2d0();
        draw_tactical_marker_5c518();
        break;
    case 5:
        draw_map_cursor_5a2d0();
        update_tactical_cursor_59fa4();
        break;
    case 7:
        draw_map_cursor_5a2d0();
        apply_stream_value_5ca60();
        break;
    default:
        break;
    }
    draw_selected_unit_label_59998();
}

/* 0x59998, 321 bytes. Draw the label of the selected tactical unit (unit id: signed word 0x1f71ca, via 0x7489c; nothing when missing). The anchor comes from the 15-byte entry 0x128170 + 15 * byte 0x1a6d1b: X = word +0, base Y = word +2, offset word +6 (times 3, divided by 6). When byte 0x1a81e5 is set a text (format 0x185e88) is drawn first at (word +2 minus the metric of that text, 0x594a4; offset - 0x18). Then the unit's weapon slot (signed byte at unit +0x1d7, 0x14 = none) selects a name pointer at 0x12bc6c + 145 * (signed byte at unit + 3 * slot + 0x19b); with a name, the count (word at unit + 3 * slot + 0x19c for slot 0x13, else 0x5aa10) is formatted with "%s %d"-style format 0x185e8c and drawn at (X, offset) (without a count the name pointer itself is the aux argument), and finally 0x59adc runs. */
void draw_selected_unit_label_59998(void)
{
	uint8_t buf[0x14];
	ef_addr32 bufp = ef_guest_address(buf);
	uint32_t row = (uint32_t)g_tactical_layout_index * 15u;
	int32_t off = (int32_t)EF_U32(0x00128174u + row) >> 16;
	int16_t x = (int16_t)EF_U16(0x00128170u + row);
	int32_t esi = (off * 3) / 6;
	uint32_t unit = lookup_filtered_indexed_object(g_watched_unit);
	int32_t k, slot;
	uint32_t name, count;

	if (unit == 0u)
		return;
	if (g_ecm_enabled != 0u) {
		guest_fn_a4342_plain(bufp, 0x00185e88u);
		draw_tactical_coordinates((int16_t)(EF_U16(0x00128172u + row) - (uint16_t)draw_tactical_item_metric(bufp)),
		    (int16_t)(esi - 0x18), bufp);
	}
	k = EF_UNIT(unit)->selected_store;
	if (k != 0x14) {
		slot = (int32_t)EF_U32(unit + (uint32_t)(k * 3) + 0x198u) >> 24;
		name = EF_U32(0x0012bc6cu + (uint32_t)(slot * 145));
	} else {
		name = 0u;
	}
	if (name == 0u)
		return;
	k = EF_UNIT(unit)->selected_store;
	if (k == 0x13)
		count = EF_U16(unit + (uint32_t)(k * 3) + 0x19cu);
	else
		count = count_matching_activity_slots(unit) & 0xffffu;
	if ((uint16_t)count != 0u) {
		guest_fn_a4342_va(bufp, 0x00185e8cu, name, (uint32_t)(int32_t)(int16_t)count);
		draw_tactical_coordinates(x, (int16_t)esi, bufp);
	} else {
		draw_tactical_coordinates(x, (int16_t)esi, name);
	}
	guest_fn_59adc_w();
}

/* 0x5e1b0, 106 bytes. Draw the format string FMT at cell (A, B) (scaled by the shift at 0x12b369, offset by 0x1a6cfc/0x1a6cfa) and continue with 0x5e21c at the column after the text. */
void draw_cell_text_5e1b0(int32_t a, int32_t b, ef_addr32 fmt, int32_t c)
{
    uint8_t s = g_tactical_display_mode;
    uint32_t w;
    int32_t px = (int16_t)(((uint32_t)a << s) + g_tactical_coordinate_offset_x);
    int32_t py = (int16_t)(((uint32_t)b << s) + g_tactical_coordinate_offset_y);
    draw_formatted_text_mode_48bb0(g_hud_colour, (uint8_t)(1u - g_tactical_display_mode), px, py, fmt);
    w = formatted_width_48d5c(fmt);
    a += (int32_t)w + 1;
    odometer_text_5e21c((int16_t)a, (int16_t)b, (uint32_t)c);
}

/* 0x82b6c, 80 bytes. sprintf(buf, format 0x188bd8, seven state bytes and the byte at 0x15b7e6). */
void format_state_bytes_82b6c(uint32_t buf)
{
    guest_sprintf_a4342(buf, 0x00188bd8u,
                        (uint32_t)g_ground_effects_enabled, (uint32_t)g_realism_option_2,
                        (uint32_t)g_realism_option_3, (uint32_t)g_gear_damage_enabled,
                        (uint32_t)g_realism_option_5, (uint32_t)g_realism_option_6,
                        (uint32_t)g_auto_level_enabled);
}

/* 0x87fe4, 227 bytes. Draw the nearby entries of the linked list whose head is dword 0x20f160 (sentinel 0x20f164, next link at +0x34): with the metric origin (0x1a5be8/0x1a5bec/0x1a5bf0) temporarily set from 0x214450/0x21444c/0x214448, call 0x866d4 on each entry, measure its position (dwords +0, +4, +8, each >> 8) with 0x23760 and, when closer than 10000, call 0xa0ea8 (signed words +0x2e, +0xa.. high halves) and 0x9e0c4 (position << 8). The origin is restored afterwards. */
void draw_nearby_entries_87fe4(void)
{
    uint32_t save_a = (uint32_t)g_player_x;
    uint32_t save_b = (uint32_t)g_player_height;
    uint32_t save_c = (uint32_t)g_player_y;
    uint32_t e = g_object_list_head;
    uint32_t vec[3];
    g_player_x = g_camera_ground_position[0];
    g_player_height = g_camera_height;
    g_player_y = g_camera_ground_position[1];
    for (;;) {
        const ef_projectile *round;

        e = EF_PROJECTILE(e)->next;
        if (e == g_object_list_end)
            break;
        round = EF_PROJECTILE(e);
        nop_866d4();
        vec[0] = (uint32_t)(round->x >> 8);
        vec[1] = (uint32_t)(round->y >> 8);
        vec[2] = (uint32_t)(round->z >> 8);
        if (position_delta_metric((uint32_t)(uintptr_t)vec) >= 10000)
            continue;
        set_record_words(round->page, (uint32_t)round->pitch,
                       round->heading, (uint32_t)round->roll);
        render_page_9e0c4(round->page, (uint32_t)round->x << 8,
                           (uint32_t)round->y << 8, (uint32_t)round->z << 8);
    }
    g_player_x = save_a;
    g_player_height = save_b;
    g_player_y = save_c;
}

/* 0xe8484, 159 bytes. Draw the outline boxes of the scene entry KEY at offset (X, Y, Z): the offset is stored in 0x464370/74/78, the entry kind byte in 0x46437c, and for every record in the entry's list (stride in words at +0, vertex index word at +4) a box is outlined with 0xe853c from the vertex table. */
void draw_entry_boxes_e8484(int32_t key, uint32_t x, uint32_t y, uint32_t z)
{
    int16_t k = (int16_t)key;
    uint32_t group = (uint32_t)lookup_name_value_a1a40(0x00190c7cu);
    uint32_t entry;
    uint32_t verts;
    uint32_t base;
    uint32_t node;
    if (group == 0u)
        return;
    entry = find_scene_named_entry(k, group);
    if (entry == 0u)
        return;
    g_line_shape_x = x;
    g_line_shape_y = y;
    g_line_shape_z = z;
    g_line_shape_rotation = record_flag_bits56(k);
    verts = select_page_slot_a0de0(k, 0);
    base = record_entry_address(k);
    node = entry;
    if (EF_U16(entry) == 0u)
        return;
    do {
        int32_t idx = (int16_t)EF_U16(node + 4u);
        int32_t v = (int32_t)(int16_t)EF_U16(verts + (uint32_t)idx * 2u + 2u) * 2;
        draw_box_outline_e853c(base + (uint32_t)v, base + (uint32_t)v + 6u);
        node += (uint32_t)((int32_t)(int16_t)EF_U16(node) * 2);
    } while (EF_U16(node) != 0u);
}
