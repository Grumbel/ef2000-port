/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Native bindings of guest_fn_* call sites to recovered C bodies whose
 * prototypes match one to one. Hand-written adapters stay in
 * decomp_startup.c. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_gui_cursor_097.h"
#include "ef_gui_script_095.h"
#include "ef_guest_memory.h"
#include "ef_native_menu.h"

/* Parser adapters named by their call contract. */
uint8_t guest_parser_next_character(void) { return read_buffered_char(); }
int32_t guest_convert_parser_integer(ef_addr32 text) { return parse_int(text); }
void guest_parser_line_overflow(ef_addr32 message) { guest_callptr1_x(g_gui_error_hook, message); }

/* 0xa7318: find the widget NAME of ROOT and enable it (EAX ROOT, EDX NAME). */
ef_addr32 show_named_widget_a7318(ef_addr32 root, ef_addr32 name)
{
    ef_addr32 widget = find_widget_checked_a78bc(root, name);
    enable_widget_a72d8(widget);
    return widget;
}

/* 0xa739c with its EAX result; every caller discards it. */
uint32_t set_widget_bit6_r(ef_addr32 widget, uint8_t value)
{
    set_widget_bit6(widget, value);
    return widget;
}

/* X-32 page unlock (INT 21h 0x252b through 0x9c224, AX 0x601). Host
 * memory is never paged out, so the unlock always succeeds. */
uint32_t EF_CDECL guest_fn_9c23d(uint32_t a, uint32_t b, uint32_t c)
{
    (void)a; (void)b; (void)c;
    return 0u;
}

/* 0x9ca57 strcat. */
void guest_string_append(ef_addr32 dest, ef_addr32 src) { (void)strcat_9ca57(dest, src); }

/* 0xa8718 reads no register input. */
void guest_fn_a8718_w(ef_addr32 a) { (void)a; draw_scrolling_text_a8718(); }

/* 0xa94e4 overwrites EDX before reading it. */
void guest_fn_a94e4_x(uint32_t rec, uint32_t edx_in) { (void)edx_in; advance_playlist_a94e4(rec); }

void guest_fn_f3b78(void) { process_command_dispatch_loop(); }

/* 0xa45b3 random generator, AX result. */
uint16_t guest_read_selector_word(void) { return (uint16_t)step_generator_a45b3(); }

/* 0x7a290 ignores its EAX input. */
uint32_t guest_tail_7a290(uint32_t a) { (void)a; return low_byte_7a290(); }

void guest_fn_cde00_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    draw_table_sprite_cde00(0u, 0u, 0u, 0u, a, b, c, d);
}

void guest_fn_c8ccc_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4)
{
    renderer_viewport_five_c8ccc((uint16_t)s0, (uint16_t)s1, (uint16_t)s2,
                                 (uint16_t)s3, (uint16_t)s4);
}

/* OPTIONS display loop (0xf3f84) pointer and cursor calls: 0xcdfe8
 * (EAX x, EDX y, EBX buttons) and 0xf3d54 (EAX x, EDX y, EBX button).
 * The outputs are guest stack locals. */
void gui_display_pointer_097(uint32_t *buttons, uint32_t *x, uint32_t *y)
{
    query_pointer_cdfe8(ef_guest_address(x), ef_guest_address(y), ef_guest_address(buttons));
}

void gui_display_cursor_097(uint32_t *x, uint32_t *y, uint32_t *button)
{
    gui_cursor_step_f3d54(ef_guest_address(x), ef_guest_address(y), ef_guest_address(button));
}

/* Indirect clock call through [0x15b620]; the native build only knows the
 * installed tick reader 0xe28e0. */
uint32_t guest_read_runtime_tick(void)
{
    if (EF_U32(0x0015b620u) != 0x000e28e0u)
        native_menu_boundary(EF_U32(0x0015b620u));
    return read_ticks_e28e0();
}

/* 0xc8ccc takes five stack arguments in source order. */
void draw_tactical_line(int32_t y1, int32_t x1, int32_t y2, int32_t x2, uint32_t marker)
{
    renderer_viewport_five_c8ccc((uint16_t)y1, (uint16_t)x1, (uint16_t)y2,
                                 (uint16_t)x2, (uint16_t)marker);
}

/* BEGIN GENERATED */
void guest_fn_e810(void) { (void)read_parser_line(); }
void guest_fn_e89c(void) { (void)read_parser_token(); }
uint32_t guest_fn_e95c(void) { return read_parser_integer(); }
uint32_t guest_fn_b1a10(uint32_t a0) { release_pointer_b1a10(a0); return 0; }
uint32_t guest_fn_a7b70_x(void) { return default_path_a7b70(); }
uint32_t guest_fn_a7be8_w(uint32_t a0) { return handle_key_a7be8(a0); }
void guest_fn_a7df4(void) { save_table_418e38(); }
void guest_fn_a7e20(void) { restore_table_418e38(); }
void guest_fn_a82f0_w(ef_addr32 a0) { prepare_scrolling_text_a82f0(a0); }
void guest_fn_cd554_x(void) { restore_page_cd554(); }
void guest_fn_dc250(void) { toggle_page_dc250(); }
void guest_fn_de4b0(void) { mouse_request_de4b0(); }
void guest_fn_de580(ef_addr32 a0) { fade_palette_in_de580(a0); }
void guest_fn_f2660_w(uint32_t a0) { load_page_palette_f2660(a0); }
void guest_fn_f41c4(void) { apply_request_f41c4(); }
void guest_fn_6b8_w(uint32_t a0) { finish_request_6b8(a0); }
void guest_fn_7b4_w(uint32_t a0) { release_hook_slot_7b4(a0); }
void guest_fn_cd414_w(uint32_t a0) { set_keyboard_leds_cd414(a0); }
void guest_fn_f2960(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) { draw_glyph_6x6_f2960(a0, a1, a2, a3); }
void guest_fn_3f8_x(uint32_t a0, uint32_t a1, uint32_t a2) { dosx_int21_2502_3f8(a0, a1, a2); }
uint32_t guest_fn_b3f50(void) { return get_global_b3f50(); }
void guest_fn_f2b7c(void) { reset_remote_cursor_f2b7c(); }
uint32_t guest_fn_9d4cd(ef_addr32 a0) { return parse_int(a0); }
uint32_t guest_fn_c34cc_ret(uint32_t a0) { return start_driver_c34cc(a0); }
void guest_fn_c3974(void) { select_buffer_146e40(); }
uint32_t guest_fn_cc76d(ef_addr32 a0) { return parse_int_cc76d(a0); }
void guest_fn_f2cd0(void) { read_script_token_f2cd0(); }
void guest_fn_f2dcc(ef_addr32 a0) { strip_extension(a0); }
void guest_fn_f3a1c(ef_addr32 a0) { skip_to_section_f3a1c(a0); }
void guest_fn_c386c(void) { call_e9a24_c386c(); }
void guest_fn_c39ac(void) { leave_scroll_mode_c39ac(); }
void guest_fn_dd870_s(void) { restore_saved_block_dd870(); }
void guest_fn_dd870_x(void) { restore_saved_block_dd870(); }
void guest_fn_dd8c0_x(void) { redraw_if_unsaved_dd8c0(); }
void guest_fn_dd8dc(void) { save_and_draw_block_dd8dc(); }
void guest_fn_ddae0(void) { poll_mouse_ddae0(); }
void guest_fn_ddae0_s(void) { poll_mouse_ddae0(); }
void guest_fn_eab44(void) { (void)pump_records_eab44(); }
uint32_t guest_fn_eac48_x(uint32_t a0, ef_addr32 a1) { return initialize_data_playback_eac48(a0, a1); }
void guest_fn_f3904_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3) { draw_shadow_box_f3904(a0, a1, a2, a3); }
void guest_fn_c3990(void) { select_buffer_15b758(); }
uint32_t guest_fn_7a194_r(void) { return run_choice_prompt_7a194(); }
uint32_t guest_fn_ed133_f(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2, uint32_t a3) { return format_output_ed133(a0, a1, a2, a3); }
void guest_fn_cbcc5(uint32_t a0, ef_addr32 a1, uint32_t a2) { (void)utoa_cbcc5(a0, a1, a2); }
ef_addr32 guest_fn_ed4e7_x(ef_addr32 a0, ef_addr32 a1) { parse_format_flags(a0, a1); return 0; }
/* END GENERATED */
