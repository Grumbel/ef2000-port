/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Symbols of the head-up display. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x5ae70, 221 bytes. Build the three 24-entry offset rings (radii 25, 20 and 15 at 0x1a69e0, 0x1a6aa0 and 0x1a6a40; two words per entry: cos and -sin scaled by the radius / 0x8000, from the sine/cosine tables at 0x141e08/0x142e08) and set the flag byte 0x1281a0. */
void build_offset_rings_5ae70(void)
{
    int32_t i;
    EF_U8(0x001281a0u) = 1u;
    for (i = 0; i < 0x18; i++) {
        uint32_t idx = ((uint32_t)((i * 0xffff) / 0x18) & 0xffffu) >> 3;
        int32_t c = (int16_t)EF_U16(0x00141e08u + idx * 2u);
        int32_t s = (int16_t)EF_U16(0x00142e08u + idx * 2u);
        uint32_t o = (uint32_t)i * 4u;
        EF_U16(0x001a69e0u + o) = (uint16_t)((c * 0x19) / 0x8000);
        EF_U16(0x001a69e2u + o) = (uint16_t)((-(s * 0x19)) / 0x8000);
        EF_U16(0x001a6aa0u + o) = (uint16_t)((c * 0x14) / 0x8000);
        EF_U16(0x001a6aa2u + o) = (uint16_t)((-(s * 0x14)) / 0x8000);
        EF_U16(0x001a6a40u + o) = (uint16_t)((c * 0xf) / 0x8000);
        EF_U16(0x001a6a42u + o) = (uint16_t)((-(s * 0xf)) / 0x8000);
    }
}

/* 0x5af50, 302 bytes. Draw the closed outline number N (AL, looked up in the pointer table 0x1281a4; nothing is drawn for N = 0) as 24 line segments between its 4-byte points (two words each): after building the rings once (0x5ae70, while byte 0x1281a0 is clear) every segment is written to the line record at 0x4208e4 (colour byte 0x128148, end points shifted left by byte 0x12b369 and offset by the words 0x1a6cfc and 0x1a6cfa) and drawn with 0xcf78c; the last segment joins the final point back to the first. */
void draw_outline_5af50(uint32_t n)
{
    uint8_t nn = (uint8_t)n;
    uint16_t sx = g_tactical_coordinate_offset_y;
    ef_addr32 tab = EF_U32(0x001281a4u + (uint32_t)nn * 4u);
    uint16_t sy = g_tactical_coordinate_offset_x;
    uint32_t sh;
    ef_addr32 p;
    int16_t i;
    if (EF_U8(0x001281a0u) == 0u)
        build_offset_rings_5ae70();
    if (nn < 1u)
        return;
    for (i = 0; i < 0x18; i++) {
        if (i != 0) {
            p = tab + (uint32_t)((int32_t)i * 4);
            sh = g_tactical_display_mode;
            g_line_request.color = g_hud_colour;
            g_line_request.x0 = (uint16_t)(((uint32_t)EF_U16(p - 4u) << sh) + sy);
            g_line_request.y0 = (uint16_t)(((uint32_t)EF_U16(p - 2u) << sh) + sx);
            g_line_request.x1 = (uint16_t)(((uint32_t)EF_U16(p) << sh) + sy);
            g_line_request.y1 = (uint16_t)(((uint32_t)EF_U16(p + 2u) << sh) + sx);
            draw_current_line();
        }
    }
    p = tab + 0x18u * 4u;
    sh = g_tactical_display_mode;
    g_line_request.color = g_hud_colour;
    g_line_request.x0 = (uint16_t)(((uint32_t)EF_U16(p - 4u) << sh) + sy);
    g_line_request.y0 = (uint16_t)(((uint32_t)EF_U16(p - 2u) << sh) + sx);
    g_line_request.x1 = (uint16_t)(((uint32_t)EF_U16(tab) << sh) + sy);
    g_line_request.y1 = (uint16_t)(((uint32_t)EF_U16(tab + 2u) << sh) + sx);
    draw_current_line();
}

/* 0x5c2d8, 123 bytes. Show the angle of attack in degrees: format it into a 16 byte buffer with 0x185f8c when it is negative or 0x185f94 otherwise, and display the text through 0x5e21c using the word at 0x128170 + 15 * the byte 0x1a6d1b. */
void show_scaled_value_5c2d8(void)
{
    char buf[16];
    double a, b, c, z;
    float f;
    uint16_t id;
    uint32_t idx = g_tactical_layout_index;
    a = g_player_angle_of_attack;
    b = 180.0;
    c = 0.3183098861827565;
    f = (float)(a * b * c);
    id = EF_U16(0x00128170u + idx * 15u);
    z = 0.0;
    if (z > (double)f)
        guest_sprintf_a4342(ef_guest_address(buf), 0x00185f8cu, (double)f);
    else
        guest_sprintf_a4342(ef_guest_address(buf), 0x00185f94u, (double)f);
    odometer_text_5e21c((uint32_t)(int32_t)(int16_t)id, 0u, (uint32_t)(uintptr_t)buf);
}

/* 0x5ca88, 146 bytes. Convert a fixed-point position (words at +0,+4,+8, 8 fractional bits) to be camera relative (origin at 0x21444c/214448/214450); if any component is 0x4000 or more away, scale all three down by 16; add the origin back and hand the truncated 16-bit triple plus esi to 0x15c0c4, returning its EAX (callers test AL as "projected"). */
uint32_t project_position_5ca88(uint32_t pos, uint32_t arg)
{
    int32_t x = (EF_S32(pos) >> 8) - (int32_t)g_camera_ground_position[0];
    int32_t y = (EF_S32(pos + 4u) >> 8) - g_camera_height;
    int32_t z = (EF_S32(pos + 8u) >> 8) - (int32_t)g_camera_ground_position[1];
    if (abs_a28f2(x) >= 0x4000 || abs_a28f2(y) >= 0x4000 || abs_a28f2(z) >= 0x4000) {
        x >>= 4;
        y >>= 4;
        z >>= 4;
    }
    x += (int32_t)g_camera_ground_position[0];
    y += g_camera_height;
    z += (int32_t)g_camera_ground_position[1];
    return project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)z, (uint32_t)(int32_t)(int16_t)y, (uint32_t)(int32_t)(int16_t)x, arg);
}

/* 0x5cb1c, 126 bytes. Variant of 0x5ca88 taking the position in EDX/EBX/ECX (fixed point already shifted) and the extra argument in EAX: make it camera relative, scale down by 16 until all components are below 0x4000, add the origin back and return the result of 0x15c0c4. */
uint32_t project_position_5cb1c(uint32_t arg, int32_t x, int32_t y, int32_t z)
{
    x -= (int32_t)g_camera_ground_position[0];
    y -= g_camera_height;
    z -= (int32_t)g_camera_ground_position[1];
    while (abs_a28f2(x) >= 0x4000 || abs_a28f2(y) >= 0x4000 || abs_a28f2(z) >= 0x4000) {
        x >>= 4;
        y >>= 4;
        z >>= 4;
    }
    x += (int32_t)g_camera_ground_position[0];
    y += g_camera_height;
    z += (int32_t)g_camera_ground_position[1];
    return project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)z, (uint32_t)(int32_t)(int16_t)y, (uint32_t)(int32_t)(int16_t)x, arg);
}

/* 0x5d080, 321 bytes. Draw a marker for the map point PTR (EAX; signed words x at +0, y at +2): the bearing from the map centre (words 0x1a6cfc / 0x1a6cfa) to the point is converted with 0xb3b1c, the sine/cosine tables (word tables 0x141e08 / 0x142e08, index angle/8) rotate the scaled radius (word 0x1a6cf4 << shift byte 0x12b369) around the centre, and six lines (0xc8ccc, colour byte 0x128148) form a diamond-like cross of half size 5 << shift around the resulting point (X, Y). */
void draw_bearing_marker_5d080(ef_addr32 ptr)
{
	uint32_t sh = g_tactical_display_mode;
	int32_t r = (int32_t)(int16_t)(5u << sh);
	int32_t da = (int32_t)(int16_t)EF_U16(ptr) - (int32_t)(int16_t)g_tactical_coordinate_offset_x;
	int32_t db = (int32_t)(int16_t)EF_U16(ptr + 2u) - (int32_t)(int16_t)g_tactical_coordinate_offset_y;
	uint32_t idx = angle_of_b3b1c((uint32_t)da, (uint32_t)db) & 0xffffu;
	int32_t sn, cs, a2, X, Y, XP, YP, XM, YM;
	uint32_t col;

	idx >>= 3;
	sn = (int32_t)(int16_t)EF_U16(0x00141e08u + idx * 2u);
	cs = (int32_t)(int16_t)EF_U16(0x00142e08u + idx * 2u);
	a2 = (int32_t)((uint32_t)(int32_t)(int16_t)EF_U16(0x001a6cf4u) << sh);
	X = (int32_t)(int16_t)(((sn * a2) >> 16) + (int32_t)(int16_t)g_tactical_coordinate_offset_x);
	Y = (int32_t)(int16_t)(((a2 * cs) >> 16) + (int32_t)(int16_t)g_tactical_coordinate_offset_y);
	XP = X + r;
	YP = Y + r;
	XM = X - r;
	YM = Y - r;
	col = g_hud_colour;
	draw_tactical_line((uint32_t)YM, (uint32_t)XM, (uint32_t)YP, (uint32_t)XP, col);
	draw_tactical_line((uint32_t)YP, (uint32_t)XM, (uint32_t)YM, (uint32_t)XP, col);
	draw_tactical_line((uint32_t)Y, (uint32_t)XP, (uint32_t)YM, (uint32_t)X, col);
	draw_tactical_line((uint32_t)YP, (uint32_t)X, (uint32_t)Y, (uint32_t)XP, col);
	draw_tactical_line((uint32_t)Y, (uint32_t)XM, (uint32_t)YP, (uint32_t)X, col);
	draw_tactical_line((uint32_t)YM, (uint32_t)X, (uint32_t)Y, (uint32_t)XM, col);
}

/* 0x5de14, 243 bytes. Draw a small direction marker: with SIZE (EBX, signed word) the two points (0, 2 * SIZE) and (0, SIZE * 4 / 3) are rotated by the heading of the object ECX (word +0xe, plus 0x8000; sine/cosine via 0xdc7bc / 0xdc7e4), offset by the screen position (X = EAX, Y = EDX) and joined with a line in the colour byte 0x128148 (0xc8ccc, stack arguments y1, x1, y0, x0, colour). The scratch words 0x1281fa..0x128200 receive 0, 2 * SIZE, 0, SIZE * 4 / 3. */
void draw_heading_marker_5de14(uint32_t x, uint32_t y, uint32_t size, uint32_t obj)
{
    int16_t p0[2], p1[2];
    int32_t s = (int16_t)size;
    g_tactical_bearing_vertices[0][0] = 0u;
    g_tactical_bearing_vertices[0][1] = (uint16_t)((s * 6) / 3);
    g_tactical_bearing_vertices[1][0] = 0u;
    g_tactical_bearing_vertices[1][1] = (uint16_t)((s * 4) / 3);
    load_sincos_dc7bc((uint32_t)(uint16_t)(EF_U16(obj + 0xeu) + 0x8000u));
    rotate_point_dc7e4((uint32_t)(uintptr_t)p0, (int16_t)(uint16_t)g_tactical_bearing_vertices[0][0], (int16_t)(uint16_t)g_tactical_bearing_vertices[0][1]);
    rotate_point_dc7e4((uint32_t)(uintptr_t)p1, (int16_t)(uint16_t)g_tactical_bearing_vertices[1][0], (int16_t)(uint16_t)g_tactical_bearing_vertices[1][1]);
    draw_tactical_line(
                     (uint32_t)(int32_t)(int16_t)(p1[1] + (int16_t)y), (uint32_t)(int32_t)(int16_t)(p1[0] + (int16_t)x),
                     (uint32_t)(int32_t)(int16_t)(p0[1] + (int16_t)y), (uint32_t)(int32_t)(int16_t)(p0[0] + (int16_t)x),
                     g_hud_colour);
}

/* 0x5fc80, 168 bytes. Label the box ENTRY (AX) of the table at 0x127a98 (10 byte entries: x, y, w, h words, 5th word unused): draw the double 0x1a3078 * 0x186072 with format 0x18604c at (x - w/2 + 5, y - h/2 + 2) and the dword 0x197238 with format 0x186064 at (x + w/2 - 0x1e, same y), both in colour 0xf mode 1, then run 0x5b288 with value 0xf, word x, zero. */
void label_box_5fc80(uint32_t entry)
{
    ef_addr32 e = 0x00127a98u + (uint32_t)((int32_t)(int16_t)entry * 10);
    int32_t sx = (int16_t)EF_U16(e);
    int32_t sy = (int16_t)EF_U16(e + 2u);
    int32_t hw = (int32_t)(int16_t)EF_U16(e + 4u) >> 1;
    int32_t hh = (int32_t)(int16_t)EF_U16(e + 6u) >> 1;
    int32_t y = (int16_t)(uint16_t)(sy - hh + 2);
    double a, b;
    a = g_player_ground_speed;
    b = 1.941747572815534;
    draw_formatted_text_mode_48bb0(0xfu, 1u, (int16_t)(uint16_t)(sx - hw + 5), y, 0x0018604cu, a * b);
    draw_formatted_text_mode_48bb0(0xfu, 1u, (int16_t)(uint16_t)(hw + sx - 0x1e), y, 0x00186064u, (uint32_t)g_info_altitude);
    draw_heading_tape_at(0xfu, (uint16_t)sx, (uint16_t)y, 0u);
}

/* 0x79128, 169 bytes. Draw the messages over the flight view: the radio
 * menu, the hint or the radio message, the clock and the message lines. */
void draw_hud_messages(void)
{
    latch_values_ce328(0, g_video_width - 1u, 0, g_video_height - 1u);
    store_four_dwords_17cf9c(0, g_video_width - 1u, 0, g_video_height - 1u);
    if (g_radio_menu_open)
        draw_entry_list_78848();
    if (g_hint_message_ticks > 0)
        redraw_message_line_77c34();
    else if (g_message_visible != 0)
        update_radio_message();
    if (g_skip_screen != 0)
        draw_clock_text_78934();
    draw_message_lines();
    if (g_navigation_record.marker != 0)
        redraw_pending_message_78ac0();
    if (g_pilot_aids_enabled != 0) {
        if (g_player_lost == 0)
            draw_cockpit_messages_78b4c();
        draw_unit_info_78f3c();
    }
}

/* 0x9bba4, 253 bytes. Draw the key of the war report's graphs: a coloured
 * box for each of the three sides, inside a border. */
void draw_summary_key_9bba4(void)
{
    guest_fn_c99ac_x(3, 0x1e, 0x1e, 0x3c, 0x32);
    guest_fn_c9a98_x(8, 0x1e, 0x1e, 0x3c, 0x32);
    guest_fn_c99ac_x(4, 0x1e, 0x3c, 0x3c, 0x50);
    guest_fn_c9a98_x(8, 0x1e, 0x3c, 0x3c, 0x50);
    guest_fn_c99ac_x(1, 0x1e, 0x5a, 0x3c, 0x6e);
    guest_fn_c9a98_x(8, 0x1e, 0x5a, 0x3c, 0x6e);
    guest_fn_c95ac_x(8, 0x19, 0x19, 0x19, 0x73);
    guest_fn_c95ac_x(8, 0x19, 0x19, 0xaa, 0x19);
    guest_fn_c95ac_x(8, 0xaa, 0x19, 0xaa, 0x73);
    guest_fn_c95ac_x(8, 0xaa, 0x73, 0x19, 0x73);
}

/* 0x5f634, 98 bytes. Reset the HUD targets, mode and colour and lay out the
 * ring of the tactical menu. */
void reset_hud_page(void)
{
    uint32_t index;

    guest_fn_5e658_w();
    index = (uint32_t)EF_S16(0x00128140u);
    g_tactical_target = 0;
    g_hud_colour = EF_U8(index * 2u + 0x00128142u);
    g_tactical_tracked = 0;
    layout_menu_ring_5e4c4(0, 0, 0x1e, 0x41, 0u, 3);
    g_cockpit_mode = 3;
    g_info_cockpit_mode = 0;
    g_level_attitude_command = 0;
    guest_fn_5ea64_w();
    guest_fn_86920_w();
}

/* 0x5f8a8, 44 bytes. Signed high word of dword 0x1f71c8 selects a filtered
 * object; if found call 0x9e508(high word of its dword +0x1e, 0x24). Clear
 * byte 0x1a6d18 on all paths. */
void notify_selected_object(void)
{
    ef_addr32 object = lookup_filtered_indexed_object((int16_t)g_watched_unit);
    if (object != 0)
        run_page_text_9e508(EF_UNIT(object)->page, 0x24);
    EF_U8(0x001a6d18u) = 0;
}

/* 0x5c07c, 77 bytes. Move word 0x1281f6 towards 0 or 100 by word 0x127d92. */
void adjust_level_5c07c(void)
{
    int16_t level = g_tactical_gear_level;
    if (g_landing_gear_down != 0) {
        if (level != 0) {
            level = (int16_t)(level - (int16_t)g_simulation_tick_step);
            if (level < 0)
                level = 0;
        }
    } else if (level < 100) {
        level = (int16_t)(level + (int16_t)g_simulation_tick_step);
        if (level > 100)
            level = 100;
    }
    g_tactical_gear_level = (uint16_t)level;
}

/* 0x5f1ec, 0x34 bytes. Preserves both 32-bit overflow and the +0x400 bias. */
void sample_active_coordinates(ef_addr32 destination)
{
    uint32_t *out = (uint32_t *)ef_guest_memory_ptr(destination);
    if (g_active_coordinate_source == 0) {
        out[0] = 0;
        out[1] = 0;
    } else {
        const uint8_t *source = (const uint8_t *)ef_guest_memory_ptr(g_active_coordinate_source);
        uint32_t a, b;
        /* Packed guest data: avoid potentially unaligned 32-bit host reads. */
        a = (uint32_t)source[8] | ((uint32_t)source[9] << 8) |
            ((uint32_t)source[10] << 16) | ((uint32_t)source[11] << 24);
        b = (uint32_t)source[12] | ((uint32_t)source[13] << 8) |
            ((uint32_t)source[14] << 16) | ((uint32_t)source[15] << 24);
        out[0] = (a << 11) + 0x400u;
        out[1] = (b << 11) + 0x400u;
    }
}

/* 0x5f8d4, 106 bytes. Switch indicator 0x1a6d18 on (mode 1) or off. */
void show_pilot_aids(uint8_t mode)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    if (unit == 0)
        return;
    if (mode == 1) {
        if (EF_U8(0x001a6d18u) == 0)
            run_page_text_9e508(EF_UNIT(unit)->page, 0x23);
        EF_U8(0x001a6d18u) = 1;
        return;
    }
    if (EF_U8(0x001a6d18u) != 0)
        run_page_text_9e508(EF_UNIT(unit)->page, 0x24);
    EF_U8(0x001a6d18u) = 0;
}

/* 0x5cb9c, 0x2a bytes. Inclusive, signed 16-bit XY bounds. AL-only return. */
uint8_t position_within_tactical_bounds(int16_t x, int16_t y)
{
    return x >= g_tactical_min_x && x <= g_tactical_max_x &&
           y >= g_tactical_min_y && y <= g_tactical_max_y;
}
