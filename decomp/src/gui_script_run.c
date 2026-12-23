/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The script runner and status screen of the GUI. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_gui_script_095.h"
#include "ef_mem.h"

/* 0xf2a30, 142 bytes. Apply the palette at 0x425c8c, decrement the word 0x1616ee and send the parameter block built from 0x485920/0x48591c and the words at 0x48594a..0x485954 to 0xdd9e4; when 0x161e18 and 0x161e16 are clear and 0x1616ed is set, set 0x161e18 to 0xffff. */
void send_param_block_f2a30(void)
{
    apply_palette_d663c(0x00425c8cu);
    EF_U16(0x001616eeu) = (uint16_t)(EF_U16(0x001616eeu) - 1u);
    set_param_block_dd9e4(EF_U32(0x00485920u), EF_U32(0x0048591cu),
                          (uint32_t)(int32_t)EF_S16(0x0048594eu), (uint32_t)(int32_t)EF_S16(0x0048594au),
                          (uint32_t)(int32_t)EF_S16(0x00485954u), (uint32_t)(int32_t)EF_S16(0x00485952u),
                          (uint32_t)(int32_t)EF_S16(0x00485950u), (uint32_t)(int32_t)EF_S16(0x0048594cu));
    if (EF_U16(0x00161e18u) == 0u && EF_U16(0x00161e16u) == 0u && EF_U8(0x001616edu) != 0u)
        EF_U16(0x00161e18u) = 0xffffu;
}

/* 0xf2ac0, 188 bytes. Frame update of the remote view when either activity flag (0x41f7c6, 0x41f7ba) and the enable flag 0x41f7a0 are set: fetch the view state, run 0xdd870 and decode the 0x39180 result: 0 sends the parameter block (0xf2a30), 1 reports 0x1918e8, 2 reloads the palette 0x425c8c and sets 0x161e20. Unless 0x4859de is set the screen is then refreshed with 0xc386c, 0xdc250 and 0xc3990. */
void update_remote_view_f2ac0(void)
{
    uint32_t r;
    if (g_keyboard_held_keys[54] == 0u && g_keyboard_held_keys[42] == 0u)
        return;
    if (g_keyboard_held_keys[16] == 0u)
        return;
    get_view_state_dd988(0x00485920u, 0x0048591cu, 0x0048594eu, 0x0048594au,
                         0x00485954u, 0x00485952u, 0x00485950u, 0x0048594cu);
    restore_saved_block_dd870();
    r = tail_jump_39180(0u) & 0xffffu;
    if (r == 0u) {
        send_param_block_f2a30();
    } else if (r == 1u) {
        guest_callptr1_x(g_gui_error_hook, 0x001918e8u);
    } else if (r == 2u) {
        set_latches_1371fc();
        apply_palette_d663c(0x00425c8cu);
        EF_U8(0x00161e20u) = 1u;
    }
    if (EF_U8(0x004859deu) == 0u) {
        call_e9a24_c386c();
        toggle_page_dc250();
        select_buffer_15b758();
    }
}

/* 0xf2b7c, 250 bytes. Reset the remote cursor state: run 0xcdf60, copy the buffer pointer 0x485928 to 0x485924, clear the words/bytes 0x1616ea, 0x161e16..1a, 0x1616ec/ed, 0x1616e6/e8, copy the byte 0x1918fc to 0x485956 and 0x48592c, and clamp the cursor words 0x425fc8 (x) to 0..319 and 0x425fc6 (y) to 0..199. */
void reset_remote_cursor_f2b7c(void)
{
    int32_t v;
    uint8_t b;
    mouse_button_count_cdf60();
    g_remote_script_cursor = g_remote_script;
    EF_U16(0x001616eau) = 0u;
    EF_U16(0x00161e16u) = 0u;
    EF_U16(0x00161e18u) = 0u;
    EF_U16(0x00161e1au) = 0u;
    EF_U8(0x001616ecu) = 0u;
    EF_U8(0x001616edu) = 0u;
    b = EF_U8(0x001918fcu);
    EF_U16(0x001616e6u) = 0u;
    EF_U8(0x00485956u) = b;
    EF_U8(0x0048592cu) = b;
    g_overlay_polygon_count = 0u;
    v = g_menu_cursor_x;
    if (v < 0)
        v = 0;
    if (v > 0x13f)
        v = 0x13f;
    g_menu_cursor_x = (uint16_t)v;
    v = g_menu_cursor_y;
    if (v < 0)
        v = 0;
    if (v > 0xc7)
        v = 0xc7;
    g_menu_cursor_y = (uint16_t)v;
}

/* 0xf314c, 200 bytes. Read a list of number pairs from the script into the table entry [0x1616e8]: each pair (two parsed integers, stored as words at 0x484be2/0x484be4 + 0x2a * entry + 4 * n) is followed by a token; the list ends when the token equals the string at 0x19198c. Stores the pair count at 0x484be0 + 0x2a * entry and advances the entry counter. Errors (through 0x132a74) when the entry counter reaches 0x28 or the list has 10 pairs. */
void read_pair_list_f314c(void)
{
    int16_t n = 0;
    int32_t entry = (int16_t)g_overlay_polygon_count;
    uint32_t base;
    if (entry >= 0x28)
        guest_callptr1_x(g_gui_error_hook, 0x0019191cu);
    read_script_token_f2cd0();
    do {
        if (n == 10)
            guest_callptr1_x(g_gui_error_hook, 0x00191954u);
        base = (uint32_t)((int32_t)(int16_t)g_overlay_polygon_count * 0x2a);
        EF_U16(0x00484be2u + base + (uint32_t)(int32_t)n * 4u) = (uint16_t)parse_int(0x0048592cu);
        read_script_token_f2cd0();
        base = (uint32_t)((int32_t)(int16_t)g_overlay_polygon_count * 0x2a);
        EF_U16(0x00484be4u + base + (uint32_t)(int32_t)n * 4u) = (uint16_t)parse_int(0x0048592cu);
        read_script_token_f2cd0();
        n++;
    } while (guest_strcmp(0x0048592cu, 0x0019198cu) != 0u);
    base = (uint32_t)((int32_t)(int16_t)g_overlay_polygon_count * 0x2a);
    EF_U16(0x00484be0u + base) = (uint16_t)n;
    g_overlay_polygon_count = (uint16_t)(g_overlay_polygon_count + 1u);
}

/* 0xf3378, 263 bytes. Draw the outlined polygons of the overlay list: when word 0x1616e8 and byte 0x4859dc are both set run 0xf3214 first; then, between 0xc3974 and 0xc39ac, for each of the word 0x1616e6 entries (0x16 bytes each at 0x4853fe) draw four edges between the corner words at +0 (A), +2 (B), +4 (C) and +6 (D), each >> 16, with 0xc8ccc in the colour from the high half of 0x161e1a */
void draw_overlay_polys_f3378(void)
{
    int16_t i;
    int16_t n;
    if (g_overlay_polygon_count != 0u && EF_U8(0x004859dcu) != 0u)
        draw_overlay_pages_f3214();
    select_buffer_146e40();
    n = (int16_t)EF_U16(0x001616e6u);
    for (i = 0; n > 0 && i < (int16_t)EF_U16(0x001616e6u); i++) {
        ef_addr32 p = 0x004853feu + (uint32_t)((int32_t)i * 0x16);
        uint32_t col = (uint32_t)g_overlay_colour;
        uint32_t a = (uint32_t)((int32_t)EF_U32(p) >> 16);
        uint32_t b = (uint32_t)((int32_t)EF_U32(p + 2u) >> 16);
        uint32_t c = (uint32_t)((int32_t)EF_U32(p + 4u) >> 16);
        uint32_t d = (uint32_t)((int32_t)EF_U32(p + 6u) >> 16);
        draw_tactical_line(b, c, b, a, col);
        col = (uint32_t)g_overlay_colour;
        draw_tactical_line(d, c, b, c, col);
        col = (uint32_t)g_overlay_colour;
        draw_tactical_line(d, a, d, c, col);
        col = (uint32_t)g_overlay_colour;
        draw_tactical_line(b, a, d, a, col);
    }
    leave_scroll_mode_c39ac();
}

/* 0xf34cc, 266 bytes. Present one frame of the status screen: redraw the overlay when the frame is live, otherwise rebuild the caption, call the save routine and finish the palette fade. */
void present_status_frame_f34cc(void)
{
	uint32_t i;

	if (EF_U8(0x004859dcu) == 0u)
		set_black_palette_d65e8();
	if (EF_U8(0x004859deu) == 0u) {
		toggle_page_dc250();
		if (EF_U8(0x004859ddu) != 0u)
			draw_overlay_polys_f3378();
		call_e9a24_c386c();
		toggle_page_dc250();
		if (EF_U8(0x004859dcu) == 0u)
			fade_palette_in_de580(0x00425c8cu);
		else
			apply_palette_d663c(0x00425c8cu);
		select_buffer_15b758();
		save_and_draw_block_dd8dc();
		redraw_if_unsaved_dd8c0();
		return;
	}
	select_buffer_146e40();
	copy_string_9d749(0x00485908u, g_menu_picture_path_buffer);
	guest_sprintf_a4342(g_menu_animation_interval_buffer, 0x00191990u, (uint32_t)EF_U8(0x004859dfu));
	for (i = 0; i < 10u; i++)
		EF_U8(g_menu_animation_effect_buffer + i) = EF_U8(0x00191994u + i);
	if ((uint16_t)guest_fn_eac48_x(7u, 0x00417250u) != 0u) {
		tail_jump_c3f80(g_remote_script);
		guest_callptr2_x(g_gui_error_hook, 0x001919a0u, 0x00485908u);
	}
	refresh_f3480();
	if (EF_U8(0x004859dcu) == 0u)
		fade_palette_in_de580(0x00425c8cu);
	else
		apply_palette_d663c(0x00425c8cu);
}

/* 0xf3904, 277 bytes. Draw a box outline from the signed 16-bit coordinates A0 (EAX), A1 (EDX), A2 (EBX) and A3 (ECX): after saving the screen block (0xdd870, plus 0xc386c while byte 0x4859de is set) four lines of colour 0 are drawn one pixel inside at A1+1/A3+1 by A0+1/A2+1, then four lines in the colour held in the high half of dword 0x161e1a on the outer rectangle, using the line routine 0xc8ccc; finally the block is redrawn (0xdd8dc, plus 0xdc250 while the flag is set). */
void draw_shadow_box_f3904(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    int32_t v0 = (int16_t)a0;
    int32_t u0 = (int16_t)a1;
    int32_t v1 = (int16_t)a2;
    int32_t u1 = (int16_t)a3;
    uint32_t c;
    restore_saved_block_dd870();
    if (EF_U8(0x004859deu) != 0u)
        call_e9a24_c386c();
    draw_tactical_line((uint32_t)(u0 + 1), (uint32_t)(v1 + 1), (uint32_t)(u0 + 1), (uint32_t)(v0 + 1), 0u);
    draw_tactical_line((uint32_t)(u1 + 1), (uint32_t)(v1 + 1), (uint32_t)(u0 + 1), (uint32_t)(v1 + 1), 0u);
    draw_tactical_line((uint32_t)(u1 + 1), (uint32_t)(v0 + 1), (uint32_t)(u1 + 1), (uint32_t)(v1 + 1), 0u);
    draw_tactical_line((uint32_t)(u0 + 1), (uint32_t)(v0 + 1), (uint32_t)(u1 + 1), (uint32_t)(v0 + 1), 0u);
    c = (uint32_t)g_overlay_colour;
    draw_tactical_line((uint32_t)u0, (uint32_t)v1, (uint32_t)u0, (uint32_t)v0, c);
    c = (uint32_t)g_overlay_colour;
    draw_tactical_line((uint32_t)u1, (uint32_t)v1, (uint32_t)u0, (uint32_t)v1, c);
    c = (uint32_t)g_overlay_colour;
    draw_tactical_line((uint32_t)u1, (uint32_t)v0, (uint32_t)u1, (uint32_t)v1, c);
    c = (uint32_t)g_overlay_colour;
    draw_tactical_line((uint32_t)u0, (uint32_t)v0, (uint32_t)u1, (uint32_t)v0, c);
    save_and_draw_block_dd8dc();
    if (EF_U8(0x004859deu) != 0u)
        toggle_page_dc250();
}

/* 0xf3a1c, 139 bytes. Skip script lines until the token buffer 0x48592c matches NAME (0xa4380 == 0) or the end marker string 0x1919c8; if the end marker was reached, format the "section not found" message (format 0x1919cc, NAME) into a 100-byte stack buffer and pass it to the error callback at 0x132a74. Remembers the previous script position (0x485928 -> 0x485924) and clears byte 0x1616ec first. */
void skip_to_section_f3a1c(uint32_t name)
{
    uint8_t buf[0x64];
    g_remote_script_cursor = g_remote_script;
    EF_U8(0x001616ecu) = 0u;
    read_script_line_f2c78();
    read_script_token_f2cd0();
    while (guest_strcmp(name, 0x0048592cu) != 0u) {
        if (guest_strcmp(0x0048592cu, 0x001919c8u) == 0u)
            break;
        read_script_line_f2c78();
        read_script_token_f2cd0();
    }
    if (guest_strcmp(0x0048592cu, 0x001919c8u) == 0u) {
        guest_sprintf_a4342((uint32_t)(uintptr_t)buf, 0x001919ccu, name);
        guest_callptr1_x(g_gui_error_hook, (uint32_t)(uintptr_t)buf);
    }
}

/* 0xf41dc, 236 bytes. Show the splash picture NAME (EAX): clear byte 0x161e20, set byte 0x161e22, remember the request (0xf41a8), size the file "<0x191a7c with NAME>" with the hook at 0x132ab4 (falling back to the directory named by the environment variable 0x191a88 + 0x191a8c + NAME + 0x191a94, failure reported through 0x132a74 with 0x191a9c), allocate the data (0xc3f70, dword 0x485928, failure reported with 0x191ad0), load it with the hook at 0x132ab8, latch the 0x100 x 0xc8 picture rectangle (0xce328), reset the flags (0xf4178) and free the data. */
void show_splash_picture_f41dc(uint32_t name)
{
    char path[0xc8];
    uint32_t p = (uint32_t)(uintptr_t)path;
    uint32_t size;
    EF_U8(0x00161e20u) = 0u;
    EF_U8(0x00161e22u) = 1u;
    remember_request_f41a8();
    (void)guest_sprintf_a4342(p, 0x00191a7cu, name);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, p);
    if (size == 0u) {
        copy_string_9d749(p, getenv_9c858(0x00191a88u));
        strcat_9ca57(p, 0x00191a8cu);
        strcat_9ca57(p, name);
        strcat_9ca57(p, 0x00191a94u);
        size = guest_callptr_eax_ret_x(g_resource_size_hook, p);
        if (size == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x00191a9cu, p);
    }
    g_remote_script = tail_jump_c3f70(size);
    if (g_remote_script == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x00191ad0u);
    guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, g_remote_script);
    latch_values_ce328(0u, 0x13fu, 0u, 0xc7u);
    reset_flags_f4178();
    tail_jump_c3f80(g_remote_script);
}

/* 0xf4640, 138 bytes. Read the next significant script line into the buffer at 0x4859e0: leading spaces/tabs are skipped, characters are stored up to a NUL or newline (a line longer than 0x400 reports 0x191c38 through the pointer at 0x132a74), the line counter dword 0x161ea8 is advanced, and comment lines (first byte ';') and empty lines that did not end the input are skipped. Word 0x161eac is cleared first. */
void read_script_line_f4640(void)
{
    uint32_t idx;
    uint8_t c, first;
    EF_U16(0x00161eacu) = 0u;
    for (;;) {
        idx = 0u;
        c = read_buffered_char_f45d8();
        while (c == 0x20u || c == 0x9u)
            c = read_buffered_char_f45d8();
        while (c != 0u && c != 0xau) {
            if ((int32_t)idx >= 0x400)
                guest_callptr1_x(g_gui_error_hook, 0x00191c38u);
            EF_U8(0x004859e0u + idx) = c;
            idx++;
            c = read_buffered_char_f45d8();
        }
        EF_U8(0x004859e0u + idx) = 0u;
        g_gui_script_line = g_gui_script_line + 1u;
        first = EF_U8(0x004859e0u);
        if (first == 0x3bu)
            continue;
        if (first == 0u && c != 0u)
            continue;
        break;
    }
}

/* 0xf4a88, 337 bytes. Start the script section at the top level: push a fresh node (0xf57d4), set its default view words (+0x4f/+0x51 = 0x14, +0x5b/5d/67/69 = 0 and the screen-centre pairs from dwords 0x15b744/48 halved at +0x4b..+0x65), make it current (dword 0x485de0), run the script reader until it is done, then complain through the callback at 0x132a74 about each missing part (flag bytes 0x485f77, 74, 75, 76, 78 with strings 0x191e3c, 0x191e70, 0x191ea4, 0x191ed8, 0x191f0c). */
void run_top_script_f4a88(void)
{
    uint32_t node = push_node_f57d4();
    int32_t cx, cy;
    EF_U16(node + 0x4fu) = 0x14u;
    EF_U16(node + 0x51u) = 0x14u;
    EF_U16(node + 0x5bu) = 0u;
    EF_U16(node + 0x5du) = 0u;
    EF_U16(node + 0x67u) = 0u;
    EF_U16(node + 0x69u) = 0u;
    cx = (int32_t)g_video_width >> 1;
    cy = (int32_t)g_video_height >> 1;
    EF_U16(node + 0x4bu) = (uint16_t)cx;
    EF_U16(node + 0x4du) = (uint16_t)cy;
    EF_U16(node + 0x53u) = (uint16_t)cx;
    EF_U16(node + 0x55u) = (uint16_t)cy;
    EF_U16(node + 0x57u) = (uint16_t)cx;
    EF_U16(node + 0x59u) = (uint16_t)cy;
    EF_U16(node + 0x5fu) = (uint16_t)cx;
    EF_U16(node + 0x61u) = (uint16_t)cy;
    EF_U16(node + 0x63u) = (uint16_t)cx;
    EF_U32(0x00485de0u) = node;
    EF_U16(node + 0x65u) = (uint16_t)cy;
    EF_U16(0x00485dfcu) = 0u;
    EF_U8(0x00485f77u) = 0u;
    EF_U8(0x00485f74u) = 0u;
    EF_U8(0x00485f75u) = 0u;
    EF_U8(0x00485f76u) = 0u;
    EF_U8(0x00485f78u) = 0u;
    gui_script_next_token_f46cc();
    while (EF_U8(0x00485e08u) != 0u) {
        run_matching_handler_f478c();
        gui_script_next_token_f46cc();
    }
    if (EF_U8(0x00485f77u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191e3cu, g_gui_script_line);
    if (EF_U8(0x00485f74u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191e70u, g_gui_script_line);
    if (EF_U8(0x00485f75u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191ea4u, g_gui_script_line);
    if (EF_U8(0x00485f76u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191ed8u, g_gui_script_line);
    if (EF_U8(0x00485f78u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191f0cu, g_gui_script_line);
}

/* 0xf4bdc, 131 bytes. Reset the command parser state (0x485dfc = 3, 0x485f70/71 = 0), read tokens and run handlers until 0x485e08 clears, report errors for the two missing flags and set 0x485f75. */
void run_command_loop_f4bdc(void)
{
    EF_U16(0x00485dfcu) = 3u;
    EF_U8(0x00485f70u) = 0u;
    EF_U8(0x00485f71u) = 0u;
    gui_script_next_token_f46cc();
    if (EF_U8(0x00485e08u) != 0u) {
        do {
            run_matching_handler_f478c();
            gui_script_next_token_f46cc();
        } while (EF_U8(0x00485e08u) != 0u);
    }
    if (EF_U8(0x00485f70u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191f44u, g_gui_script_line);
    if (EF_U8(0x00485f71u) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00191f74u, g_gui_script_line);
    EF_U8(0x00485f75u) = 1u;
}

/* 0xf819c, 171 bytes. Load the text file NAME from the default path: build the path in a 144-byte buffer, append NAME and the suffix at 0x19322c, load it with the flags byte at 0x41f2df, report through 0x132a74 when the load returned non-zero (the case-2 message at 0x19326c is unreachable because the result is reduced to 0/1), reset the flag byte 0x41f2e2, rebuild both tables at 0x161fb8/0x1621b4, release the buffer and re-initialise the entities. */
void reload_text_file_f819c(ef_addr32 name)
{
    uint8_t buf[0x90];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    uint32_t r;
    build_default_path_abaf0(b);
    strcat_9ca57(b, name);
    strcat_9ca57(b, 0x0019322cu);
    r = (load_text_file_e94ec(b, g_title_theme) & 0xffu) != 0u;
    if (r == 1u) {
        guest_callptr3_x(g_gui_error_hook, 0x00193234u, name, b);
    } else if (r == 2u) {
        guest_callptr2_x(g_gui_error_hook, 0x0019326cu, name);
    }
    g_gui_section = 0u;
    parse_script_text_e93dc(0x00161fb8u, 0u);
    parse_script_text_e93dc(0x001621b4u, 1u);
    release_buffer_e9574();
    init_entities_a59d8();
}

/* 0xf2800, 25 bytes. 0xf2819(), then return byte 0x161156. */
uint32_t result_f2800(void)
{
    detect_cpu_f2819();
    return g_cpu_family;
}

/* 0xf3480, 32 bytes. */
void refresh_f3480(void)
{
    toggle_page_dc250();
    call_e9a24_c386c();
    poll_mouse_ddae0();
    save_and_draw_block_dd8dc();
    toggle_page_dc250();
}

/* 0xf34a0, 42 bytes. */
void refresh_f34a0(void)
{
    select_buffer_146e40();
    guest_fn_eab44();
    leave_scroll_mode_c39ac();
    call_e9a24_c386c();
    poll_mouse_ddae0();
    save_and_draw_block_dd8dc();
    toggle_page_dc250();
}

/* 0xf35d8, 22 bytes. Word 0x161e1c = 0x9d4cd(0x48592c) after 0xf2cd0(). */
void load_path_value_f35d8(void)
{
    read_script_token_f2cd0();
    g_overlay_colour = (int16_t)parse_int(0x0048592cu);
}

/* 0xf35f0, 32 bytes. */
void refresh_f35f0(void)
{
    leave_scroll_mode_c39ac();
    call_e9a24_c386c();
    toggle_page_dc250();
    select_buffer_15b758();
    save_and_draw_block_dd8dc();
}

/* 0xf3aa8, 114 bytes. For an 22-byte record at 0x485400 + index * 22, run the 0xf3904 call (unless 0x4859db is set), then format its text at +8. */
void draw_record_text_f3aa8(uint32_t index)
{
    uint32_t rec = 0x00485400u + (uint32_t)((int32_t)(int16_t)index * 22);
    if (EF_U8(0x004859dbu) == 0u)
        guest_fn_f3904_x((int32_t)EF_S16(rec), (int32_t)EF_S16(rec + 2u), (int32_t)EF_S16(rec + 4u), (int32_t)EF_S16(rec + 6u));
    skip_to_section_f3a1c(rec + 8u);
}

/* 0xf3b1c, 33 bytes. */
void load_path_f3b1c(void)
{
    read_script_token_f2cd0();
    guest_fn_9ca57(0x0048592cu, 0x00191918u);
    skip_to_section_f3a1c(0x0048592cu);
}

/* 0xf3b40, 22 bytes. As 0xf35d8, storing word 0x161e1e. */
void load_path_value_f3b40(void)
{
    read_script_token_f2cd0();
    EF_U16(0x00161e1eu) = (uint16_t)parse_int(0x0048592cu);
}

/* 0xf3b58, 32 bytes. */
void load_path_pointer_f3b58(void)
{
    ef_addr32 slot = lookup_key_a7ec4(0x0048592cu);
    read_script_token_f2cd0();
    EF_U32(slot) = (uint32_t)parse_int_cc76d(0x0048592cu);
}

static void run_section_common(uint16_t mode, uint32_t flag_a, uint32_t flag_b, uint32_t flag_c,
                               uint32_t msg_a, uint32_t msg_b, uint32_t msg_c, uint32_t done_flag)
{
    EF_U16(0x00485dfcu) = mode;
    EF_U8(flag_a) = 0u;
    EF_U8(flag_b) = 0u;
    EF_U8(flag_c) = 0u;
    guest_fn_f46cc();
    if (EF_U8(0x00485e08u) != 0u) {
        do {
            run_matching_handler_f478c();
            guest_fn_f46cc();
        } while (EF_U8(0x00485e08u) != 0u);
    }
    if (EF_U8(flag_a) == 0u)
        guest_callptr2_x(g_gui_error_hook, msg_a, g_gui_script_line);
    if (EF_U8(flag_b) == 0u)
        guest_callptr2_x(g_gui_error_hook, msg_b, g_gui_script_line);
    if (EF_U8(flag_c) == 0u)
        guest_callptr2_x(g_gui_error_hook, msg_c, g_gui_script_line);
    EF_U8(done_flag) = 1u;
}

/* 0xf4c60, 169 bytes. Run the mode-1 script section, complaining about each missing part (flags 0x485f72, 0x485f6f, 0x485f73). */
void run_section_one_f4c60(void)
{
    run_section_common(1u, 0x00485f72u, 0x00485f6fu, 0x00485f73u, 0x00191fa4u, 0x00191fd4u, 0x00192004u, 0x00485f77u);
}

/* 0xf4d0c, 169 bytes. Run the mode-2 script section (flags 0x485f6d, 0x485f6c, 0x485f6e). */
void run_section_two_f4d0c(void)
{
    run_section_common(2u, 0x00485f6du, 0x00485f6cu, 0x00485f6eu, 0x00192034u, 0x00192064u, 0x00192094u, 0x00485f74u);
}
