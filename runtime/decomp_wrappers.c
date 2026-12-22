/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Native bindings of guest_fn_* call sites to recovered C bodies whose
 * prototypes match one to one. Hand-written adapters stay in
 * decomp_startup.c. */

#include <string.h>

#include "ef_mem.h"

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

/* 0xd2584 takes the word list in ESI and the count in ECX. */
void guest_fn_d2584(ef_addr32 list, uint32_t count) { build_render_object_d2584(list, count); }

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
ef_addr32 guest_fn_ed4e7_x(ef_addr32 a0, ef_addr32 a1) { return parse_format_flags(a0, a1); }
void guest_fn_39204_w(void) { redraw_screen_39204(); }
void guest_fn_56004(void) { clear_scene_word_latches(); }
void guest_fn_56208(void) { clear_counters_56208(); }
void guest_fn_68a28_w(void) { nop_68a28(); }
void guest_fn_7a9bc(void) { replay_plane_grid_7a9bc(); }
uint16_t guest_fn_9ddfc_n(uint32_t a0) { return call_9de08_9ddfc(a0); }
void guest_fn_c4167_x(void) { renderer_finish_queue_c4167(); }
void guest_fn_d86e0_x(uint32_t a0, uint32_t a1) { draw_horizon_d86e0(a0, a1); }
void guest_fn_e30e0(uint32_t a0, int32_t a1, int32_t a2, uint32_t a3) { draw_text_e30e0(a0, a1, a2, a3); }
void guest_fn_1001c(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2, ef_addr32 a3, ef_addr32 a4, ef_addr32 a5, ef_addr32 a6, ef_addr32 a7, ef_addr32 a8, uint32_t a9) {
    (void)load_campaign_variables_1001c((uint32_t *)ef_guest_memory_ptr(a0), a1,
                                        (uint32_t *)ef_guest_memory_ptr(a2), a3, a4, a5, a6,
                                        (uint8_t *)ef_guest_memory_ptr(a7), a8, a9);
}
void guest_fn_12160(void) { reinitialize_runtime_slots(); }
void guest_fn_121f0(void) { initialize_runtime_probe_latch(); }
void guest_fn_14ef4(void) { refresh_all_event_slots(); }
void guest_fn_150d4(void) { draw_label_entries_150d4(); }
void guest_fn_15a14_x(uint32_t a0, int16_t a1, int16_t a2, ef_addr32 a3) { draw_prop_text_15a14(a0, a1, a2, a3); }
void guest_fn_18a68(void) { scan_nodes_near_unit_18a68(); }
void guest_fn_1a580(void) { initialize_key_bindings_1a580(); }
uint32_t guest_fn_1e214(int32_t a0, int32_t a1, int32_t a2, int32_t a3) { return point_in_entry_boxes_1e214(a0, a1, a2, a3); }
void guest_fn_1f0c8(void) { load_resource_1f0c8(); }
void guest_fn_1f960(void) { reset_scroll_state_1f960(); }
void guest_fn_2fbc4(ef_addr32 a0) { set_general_view_2fbc4(a0); }
void guest_fn_394e0(void) { apply_pending_394e0(); }
uint8_t guest_fn_3aa8(uint32_t a0) { return map_code_3aa8(a0); }
uint8_t guest_fn_3b1c(uint32_t a0) { return map_code_3b1c(a0); }
void guest_fn_5331c(void) { refresh_tactical_indicator(); }
void guest_fn_5414c(void) { tick_cycle_list_5414c(); }
void guest_fn_54210(void) { cycle_frame_54210(); }
void guest_fn_54274(void) { tick_cycle_list_54274(); }
void guest_fn_54328(void) { step_sequence_54328(); }
void guest_fn_5437c(void) { update_records_5437c(); }
uint8_t guest_fn_56ba8(void) { return all_ready_56ba8(); }
uint8_t guest_fn_56ffc(void) { return all_ready_56ffc(); }
void guest_fn_5f634(void) { reset_menu_page_5f634(); }
void guest_fn_5f8a8(void) { notify_selected_object(); }
void guest_fn_5f8d4(uint32_t a0) { set_indicator_5f8d4(a0); }
void guest_fn_5f944(void) { fill_sine_table_5f944(); }
void guest_fn_64fa4(void) { init_free_list_64fa4(); }
void guest_fn_65960(void) { reset_target_state_65960(); }
void guest_fn_6b1c(void) { update_flag_6b1c(); }
void guest_fn_6b50(void) { copy_pending_name_6b50(); }
void guest_fn_6bf4(void) { clear_command_state_6bf4(); }
void guest_fn_6df0(uint32_t a0) { alloc_zero_5x_6df0(a0); }
void guest_fn_73ec_x(uint32_t a0, uint32_t a1) { handle_unit_contact_73ec(a0, a1); }
ef_addr32 guest_fn_7489c(int32_t a0) { return lookup_filtered_indexed_object(a0); }
uint32_t guest_fn_79ff0(uint32_t a0) { draw_menu_box_79ff0(a0); return 0; }
uint16_t guest_fn_7b2f4(uint32_t a0, int32_t a1, int32_t a2) { return read_plane_cell(a0, a1, a2); }
void guest_fn_7fe8c(void) { ui_release_all_controls(); }
void guest_fn_8748(ef_addr32 a0, ef_addr32 a1, uint32_t a2, int32_t a3) { load_airbase_8748(a0, a1, a2, a3); }
void guest_fn_878c8(ef_addr32 a0) { release_object_878c8(a0); }
void guest_fn_8846c(void) { step_objects_8846c(); }
void guest_fn_8b7e8_x(void) { scan_ui_record_files_8b7e8(); }
uint32_t guest_fn_8bad4_x(uint32_t a0, uint32_t a1) { load_effect_list_8bad4(a0, a1); return 0; }
ef_addr32 guest_fn_8c0bc(int32_t a0) { return indexed_object_direct_slot(a0); }
void guest_fn_8e664(uint32_t a0, uint32_t a1, uint32_t a2) { scan_trigger_zones_8e664(a0, a1, a2); }
void guest_fn_8f4c(uint32_t a0) { update_table_slots_8f4c(a0); }
void guest_fn_980e8(uint32_t a0) { reset_sound_slot_980e8(a0); }
void guest_fn_98658(uint32_t a0) { draw_progress_panel_98658(a0); }
void guest_fn_9e0c4(int32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) { (void)render_page_9e0c4(a0, a1, a2, a3); }
void guest_fn_9e3f8(int32_t a0) { select_page_9e3f8(a0); }
void guest_fn_a00e8_x(void) { age_record_chain_a00e8(); }
void guest_fn_a0174_x(ef_addr32 a0) { advance_object_vectors_a0174(a0); }
void guest_fn_a0c04(int32_t a0, int32_t a1) { step_page_value_script_a0c04(a0, a1); }
uint32_t guest_fn_a0de0(int32_t a0, uint32_t a1) { return select_page_slot_a0de0(a0, a1); }
uint8_t guest_fn_a0e98(int32_t a0) { return record_flag_bit4(a0); }
uint32_t guest_fn_a1a10(int32_t a0) { return record_entry_address(a0); }
uint32_t guest_fn_a1a40_key(ef_addr32 a0) { return lookup_name_value_a1a40(a0); }
uint32_t guest_fn_a1a90(int32_t a0, uint32_t a1) { return find_page_pair_a1a90(a0, a1); }
void guest_fn_a3f30(void) { flush_pending_bytes_a3f30(); }
void guest_fn_a3f74_x(uint32_t a0, uint32_t a1) { append_packet_a3f74(ef_guest_address(a0), a1); }
uint32_t guest_fn_b3db0(uint32_t a0) { return take_pool_block_b3db0(a0); }
void guest_fn_bc570_x(ef_addr32 a0, uint32_t a1, ef_addr32 a2) { list_insert_head(a0, a1, a2); }
uint32_t guest_fn_c3f78(uint32_t a0) { return tail_jump_c3f78(a0); }
uint32_t guest_fn_cd150(int32_t a0) { return open_entry_cd150(a0); }
uint16_t guest_fn_cd258(void) { return cursor_table_word(); }
uint32_t guest_fn_cf94a(uint32_t a0) { return abs_cf94a(a0); }
void guest_fn_d290_w(void) { (void)fill_completion_events_d290(); }
void guest_fn_d5ec0(ef_addr32 a0) { release_block_d5ec0(a0); }
void guest_fn_d5fa8_x(ef_addr32 a0, ef_addr32 a1) { call_103778_if_enabled(a0, a1); }
void guest_fn_d68c_x(void) { build_war_replay_events_d68c(); }
uint32_t guest_fn_d6f88(void) { return read_byte_d6f88(); }
void guest_fn_e2988(uint32_t a0) { wait_for_counter_15f748(a0); }
uint32_t guest_fn_e29e8(uint32_t a0) { return arena_take_e29e8(a0); }
uint32_t guest_fn_e2fdb(void) { return random_lcg(); }
int32_t guest_fn_e3908_w(int32_t a0) { return find_word_backwards_e3908(a0); }
void guest_fn_e393c_w(void) { stream_saved_tables_e393c(); }
void guest_fn_e5db4_x(uint32_t a0, int16_t a1, int16_t a2, ef_addr32 a3) { draw_clipped_text_e5db4(a0, a1, a2, a3); }
void guest_fn_e605c_x(uint32_t a0, int16_t a1, int16_t a2, ef_addr32 a3) { draw_clipped_text_e605c(a0, a1, a2, a3); }
void guest_fn_e67a0(ef_addr32 a0, int32_t a1, int32_t a2, int32_t a3) { quicksort_range_e67a0(a0, a1, a2, a3); }
uint32_t guest_fn_eaf8(void) { return read_parser_enum_30_names(); }
uint32_t guest_fn_ed30(void) { return read_parser_enum_19_names(); }
void guest_fn_f13c(ef_addr32 a0) { read_record_f13c(a0); }
void guest_fn_f314(ef_addr32 a0, uint32_t a1) { (void)parse_component_record_f314(a0, a1); }
uint32_t guest_fn_f60(uint32_t a0) { return random_modulo(a0); }
uint8_t guest_fn_f60_x(uint32_t a0) { return random_modulo(a0); }
void guest_fn_1027f8(uint32_t a0) { trace_call_1027f8(a0); }
void guest_fn_104920(uint32_t a0, uint32_t a1) { stack_range_104920(a0, a1); }
void guest_fn_10677c(uint32_t a0, uint32_t a1) { (void)set_field_10677c(a0, a1); }
void guest_fn_10679c(uint32_t a0, uint32_t a1) { set_field_10679c(a0, a1); }
void guest_fn_10a9c_x(int32_t a0, int32_t a1, int32_t a2) { record_node_result_10a9c(a0, a1, a2); }
void guest_fn_1a3cc_x(void) { step_demo_script_1a3cc(); }
void guest_fn_1a47c_x(void) { dispatch_pending_key_1a47c(); }
void guest_fn_1abbc_x(void) { try_fire_selected_weapon_1abbc(); }
void guest_fn_1c16c_x(void) { pack_key_state_bits_1c16c(); }
void guest_fn_1c3d0_x(void) { latch_input_state_1c3d0(); }
void guest_fn_1c780_x(void) { dispatch_flight_input_1c780(); }
void guest_fn_1cd90_x(void) { adjust_level_1cd90(); }
void guest_fn_1cfd8_x(void) { adjust_view_1cfd8(); }
void guest_fn_1d5cc(ef_addr32 a0, int32_t a1) { dispatch_two_object_events(a0, a1); }
void guest_fn_1d700(int32_t a0) { update_record_1d700(a0); }
void guest_fn_2b708(int32_t a0) { compact_slot_list_2b708(a0); }
void guest_fn_2c778(int32_t a0) { track_flight_2c778(a0); }
void guest_fn_2ced4(int32_t a0, double a1) { move_flight_2ced4(a0, a1); }
void guest_fn_2e184(int32_t a0) { place_group_members_2e184(a0); }
uint32_t guest_fn_2fbc4_r(ef_addr32 a0) { set_general_view_2fbc4(a0); return 0; }
void guest_fn_3122c(void) { update_key_view_3122c(); }
uint32_t guest_fn_37498(int32_t a0, int32_t a1, int32_t a2, uint32_t a3, int32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, int32_t a12) { return make_group_37498(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12); }
void guest_fn_37934(ef_addr32 a0) { refresh_scene_formation_37934(a0); }
uint32_t guest_fn_37c64(int32_t a0, uint32_t a1) { return point_near_unit_37c64(a0, a1); }
uint32_t guest_fn_37cdc(int32_t a0) { return point_near_player_37cdc(a0); }
uint32_t guest_fn_37d88(int32_t a0, uint32_t a1) { return point_not_far_from_unit_37d88(a0, a1); }
uint32_t guest_fn_37e00(int32_t a0) { return point_not_far_from_player_37e00(a0); }
void guest_fn_391d0(void) { init_list_391d0(); }
uint16_t guest_fn_39548_x(ef_addr32 a0, uint32_t a1, int32_t a2) { return classify_view_sample_39548(a0, a1, a2); }
uint32_t guest_fn_39744(int32_t a0, uint32_t a1, int32_t a2, uint32_t a3) { return centre_view_sample_39744(a0, a1, a2, a3); }
void guest_fn_39db0(uint32_t a0) { alloc_slot_table_39db0(a0); }
ef_addr32 guest_fn_3c994(ef_addr32 a0) { return parse_table_line_3c994(a0); }
void guest_fn_3cc28(ef_addr32 a0) { normalize_script_line_endings(a0); }
void guest_fn_401ac(int32_t a0, uint32_t a1, uint32_t a2) { draw_flight_diagnostics_401ac(a0, a1, a2); }
uint8_t guest_fn_40820(ef_addr32 a0) { return reference_clock_reaches(a0); }
void guest_fn_45ba0(void) { reset_tables_45ba0(); }
void guest_fn_46168(int32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { draw_object_entries_46168(a0, a1, a2, a3, a4); }
void guest_fn_46454(int32_t a0, int32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) { apply_unit_event_46454(a0, a1, a2, a3, a4, a5); }
void guest_fn_47f9c(void) { sync_scene_marker(); }
uint8_t guest_fn_4904c_x(void) { return get_byte_4904c(); }
void guest_fn_4ae5c(ef_addr32 a0, uint32_t a1, uint32_t a2) { build_flight_route_4ae5c(a0, a1, a2); }
void guest_fn_50ca4(void) { copy_next_text_line(); }
void guest_fn_50d04(void) { next_token_50d04(); }
void guest_fn_50d9c(void) { transform_string_1a5968(); }
void guest_fn_53270_x(void) { update_frame_time_53270(); }
void guest_fn_5331c_x(void) { refresh_tactical_indicator(); }
void guest_fn_544c0(void) { count_external_grid_markers(); }
void guest_fn_54600(void) { send_marker_packet_26(); }
void guest_fn_546e8(int32_t a0, uint32_t a1) { send_owner_pending_546e8(a0, a1); }
void guest_fn_54c10(int32_t a0) { send_unit_state_packet_54c10(a0); }
void guest_fn_56ed0(void) { send_marker_word_packet_33(); }
void guest_fn_57820(ef_addr32 a0) { format_event_message_57820(ef_guest_address(a0)); }
void guest_fn_5e658_w(void) { reset_unit_counter(); }
void guest_fn_5ea64_w(void) { reset_range_5ea64(); }
void guest_fn_6a538_x(ef_addr32 a0, ef_addr32 a1, int32_t a2) { mul_object_matrix_transpose_vector(a0, a1, a2); }
uint32_t guest_fn_741f0(ef_addr32 a0) { report_tactical_object_action(a0); return 0; }
uint32_t guest_fn_7574c(int32_t a0) { return object_uses_secondary_grid(a0); }
void guest_fn_759c(int32_t a0) { update_tracked_pair_759c(a0); }
void guest_fn_77c34(void) { redraw_message_line_77c34(); }
void guest_fn_78848(void) { draw_entry_list_78848(); }
void guest_fn_78934(void) { draw_clock_text_78934(); }
void guest_fn_789d0(uint32_t a0, ef_addr32 a1) { set_owner_name_789d0(a0, a1); }
void guest_fn_78a0c(void) { update_slot_texts_78a0c(); }
void guest_fn_78aa8(ef_addr32 a0) { configure_navigation_record(a0); }
void guest_fn_78ac0(void) { redraw_pending_message_78ac0(); }
void guest_fn_78b4c(void) { draw_cockpit_messages_78b4c(); }
void guest_fn_78f3c(void) { draw_unit_info_78f3c(); }
void guest_fn_791e0_x(void) { record_flight_snapshot_791e0(); }
void guest_fn_7957c_x(void) { load_saved_flight_7957c(); }
void guest_fn_7a480(void) { check_buffer_capacity(); }
void guest_fn_7e8c0_w(uint32_t a0) { (void)skip_time_7e8c0(a0); }
void guest_fn_7eccc_w(void) { wait_target_count_7eccc(); }
uint32_t guest_fn_81354(ef_addr32 a0) { return find_named_entry_81354(a0); }
void guest_fn_84678(void) { run_state_handler_84678(); }
void guest_fn_8516c_x(int32_t a0) { advance_grid_clock_point_8516c(a0); }
void guest_fn_86920_w(void) { (void)reset_ui_panel_selection(); }
ef_addr32 guest_fn_879c4_x(void) { return rotate_ui_record_ring(); }
ef_addr32 guest_fn_87f9c(uint32_t a0, uint32_t a1) { return find_ui_linked_tag(a0, a1); }
void guest_fn_8873c(int32_t a0, ef_addr32 a1, uint32_t a2, ef_addr32 a3) { relink_random_objects_8873c(a0, a1, a2, a3); }
uint16_t guest_fn_8b9e8(uint32_t a0, uint32_t a1) { return find_cell_8b9e8(a0, a1); }
void guest_fn_8f644(uint32_t a0) { take_control_8f644(a0); }
uint16_t guest_fn_8fdb8(ef_addr32 a0) { return record_type_size_8fdb8(a0); }
uint32_t guest_fn_90438_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { return scan_external_scene_weapons(a0, a1, a2, a3, a4); }
void guest_fn_90828_w(void) { update_ticker_90828(); }
uint32_t guest_fn_9125c(int32_t a0) { return scene_lookup_named_word(a0); }
void guest_fn_91c48(uint32_t a0) { record_scene_event(a0); }
void guest_fn_91df4(void) { nudge_view_orientation_91df4(); }
void guest_fn_9202c(void) { recompute_scene_extents_9202c(); }
void guest_fn_92070(void) { classify_angle_92070(); }
void guest_fn_92ffc_w(void) { step_list_92ffc(); }
void guest_fn_9357c(void) { update_chase_camera_9357c(); }
void guest_fn_93a8c(void) { update_offset_camera_93a8c(); }
void guest_fn_9457c(ef_addr32 a0, ef_addr32 a1) { update_scene_camera_9457c(a0, a1); }
void guest_fn_94d08(void) { update_flyby_camera_94d08(); }
void guest_fn_95018(void) { request_scene_refresh(); }
void guest_fn_957c8_w(uint32_t a0) { lookup_entry_957c8(a0); }
void guest_fn_975f0_x(ef_addr32 a0) { (void)step_scene_script_975f0(a0); }
uint32_t guest_fn_9783c_ret_x(ef_addr32 a0, uint32_t a1) { return reset_record_range(a0, a1); }
void guest_fn_978e8(ef_addr32 a0) { update_record_978e8(a0); }
void guest_fn_9e508(int32_t a0, uint32_t a1) { run_page_text_9e508(a0, a1); }
void guest_fn_a0ea8(int32_t a0, uint32_t a1, int32_t a2, uint32_t a3) { set_record_words(a0, a1, a2, a3); }
void guest_fn_a1cb4(void) { close_log_handle_a1cb4(); }
void guest_fn_a1d00_w(int32_t a0) { select_page_a1d00(a0); }
void guest_fn_a3da0(void) { shutdown_device_a3da0(); }
void guest_fn_a3fe0(void) { poll_device_a3fe0(); }
void guest_fn_a410c(void) { pump_device_events_a410c(); }
uint16_t guest_fn_b3830(int32_t a0, int32_t a1, int32_t a2) { return approx_distance3_16_b3830(a0, a1, a2); }
int32_t guest_fn_b39ec_q(int32_t a0, int32_t a1, int32_t a2) { return approx_distance3_b39ec(a0, a1, a2); }
uint32_t guest_fn_b3b1c(uint32_t a0, uint32_t a1) { return angle_of_b3b1c(a0, a1); }
double guest_fn_b3fd0(double a0) { return square_double_b3fd0(a0); }
double guest_fn_b45fa(double a0) { return tan_b45fa(a0); }
void guest_fn_c34cc(ef_addr32 a0) { (void)start_driver_c34cc(a0); }
uint8_t guest_fn_cbef4(uint32_t a0) { return code_if_one_to_four(a0); }
uint16_t guest_fn_cc1ac(uint32_t a0, uint32_t a1, uint32_t a2) { return group_flag_negative_cc1ac(a0, a1, a2); }
uint16_t guest_fn_cc1ec_x(uint32_t a0, uint32_t a1, uint32_t a2) { return group_flag_zero_cc1ec(a0, a1, a2); }
void guest_fn_cd20c_w(uint32_t a0) { (void)script_store_step_cd20c(a0); }
void guest_fn_cd2e8(int32_t a0) { (void)add_progress_cd2e8(a0); }
uint32_t guest_fn_cd7f0(int32_t a0) { return get_text_slot_cd7f0(a0); }
void guest_fn_ceccc(int32_t a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { fill_rect_ceccc(a0, a1, a2, a3, a4); }
void guest_fn_d099c(ef_addr32 a0, ef_addr32 a1) { transpose_matrix3_d099c(a0, a1); }
void guest_fn_d0ebc(ef_addr32 a0, uint32_t a1) { update_scene_angle_first(a0, a1); }
uint16_t guest_fn_d13ac_w(ef_addr32 a0) { return angle_d13ac(a0); }
void guest_fn_d1e50(uint32_t a0) { switch_display_mode_d1e50(a0); }
void guest_fn_d605c_x(uint32_t a0, uint32_t a1, uint32_t a2) { forward_trace_call_d605c(a0, a1, a2); }
void guest_fn_d6340_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6) { build_curve_tables_d6340(a0, a1, a2, a3, a4, a5, a6); }
uint32_t guest_fn_d771c(uint32_t a0) { return get_high_word_d771c(a0); }
uint64_t guest_fn_d9b30_w(void) { return probe_service_d9b30(); }
void guest_fn_d9ba0_w(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) { (void)query_device_d9ba0(a0, a1, a2, a3, a4, a5); }
uint32_t guest_fn_dec4c(int32_t a0, int32_t a1) { return read_plane_pixel_dec4c(a0, a1); }
ef_addr32 guest_fn_e2fd5(void) { return get_address_e2fd5(); }
uint32_t guest_fn_e6684_x(ef_addr32 a0, int32_t a1, int32_t a2, int32_t a3) { return partition_records_e6684(a0, a1, a2, a3); }
uint32_t guest_fn_e980(void) { return read_parser_decimal(); }
uint32_t guest_fn_e990(void) { return duplicate_parser_token(); }
void guest_fn_eaf80_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) { draw_glyph_6x5_eaf80(a0, a1, a2, a3); }
uint32_t guest_fn_ec8c(void) { return read_parser_enum_106_names(); }
void guest_fn_efe8(ef_addr32 a0) { (void)read_record_efe8(a0); }
uint32_t guest_fn_f0ec(void) { return parse_enum_f0ec(); }
uint32_t guest_fn_f8248_x(void) { return elapsed_centiseconds(); }
uint32_t guest_fn_106718_t(uint32_t a0, uint32_t a1, uint32_t a2) { set_range_106718(a0, a1, a2); return 0; }
uint32_t guest_fn_106740_t(uint32_t a0, uint32_t a1, uint32_t a2) { set_pair_106740(a0, a1, a2); return 0; }
void guest_fn_10683c(uint32_t a0) { stop_selected_10683c(a0); }
uint32_t EF_CDECL guest_fn_106938_t(uint32_t a0, uint32_t a1) { return exchange_callback_106938(a0, a1); }
void guest_fn_109440_w(void) { run_pair_109440(); }
void guest_fn_109a80_w(void) { normalise_globals_109a80(); }
void guest_fn_109b20_w(void) { integrate_angular_rates_109b20(); }
uint32_t guest_fn_121cc(uint32_t a0, uint32_t a1) { return read_runtime_slot_flag(a0, a1); }
void guest_fn_17754_w(void) { update_trigger_hold_17754(); }
void guest_fn_1d778(ef_addr32 a0) { select_stage_byte_1d778(a0); }
void guest_fn_1d7a4(ef_addr32 a0) { init_autopilot_context_1d7a4(a0); }
uint32_t guest_fn_1d8a8(ef_addr32 a0) { return advance_stage_1d8a8(a0); }
void guest_fn_1d954(ef_addr32 a0) { integrate_flight_1d954(a0); }
uint32_t guest_fn_237c8(ef_addr32 a0) { return (uint32_t)translate_and_call_237c8(a0); }
void guest_fn_29b14(int32_t a0) { unit_attack_tick_29b14(a0); }
void guest_fn_29dd0(int32_t a0) { unit_damage_tick_29dd0(a0); }
void guest_fn_2afcc_x(int32_t a0, uint32_t a1) { detach_grid_link_on_mode_change(a0, a1); }
void guest_fn_2b634_x(int32_t a0) { copy_grid_link_position(a0); }
void guest_fn_2b95c_x(int32_t a0) { enable_grid_slot_state(a0); }
double guest_fn_2bab0_x(ef_addr32 a0, int32_t a1) { return grid_distance_to_point(a0, a1); }
double guest_fn_2bae0_x(ef_addr32 a0, int32_t a1) { return scaled_grid_distance_to_point(a0, a1); }
uint32_t guest_fn_2bb64(int32_t a0) { return find_linked_unit_2bb64(a0); }
uint32_t guest_fn_2dba4(int32_t a0) { return grid_is_current_or_external(a0); }
void guest_fn_32414(uint32_t a0, uint32_t a1, uint32_t a2) { rotate_vector_by_angles_32414(a0, a1, a2); }
void guest_fn_38284(int32_t a0) { steer_formation_member_38284(a0); }
uint8_t guest_fn_3a268_x(uint32_t a0) { return cell_changed_3a268(a0); }
void guest_fn_3c5b8(void) { load_table_3c5b8(); }
void guest_fn_46070(void) { shift_history_46070(); }
void guest_fn_47764_x(int32_t a0, uint32_t a1, int32_t a2, uint32_t a3, uint32_t a4) { queue_message_47764(a0, a1, a2, a3, a4); }
void guest_fn_53270(void) { update_frame_time_53270(); }
void guest_fn_548e0(int32_t a0) { send_unit_state_548e0(a0); }
void guest_fn_55aac(ef_addr32 a0) { send_record_state_55aac(a0); }
void guest_fn_56a4c(void) { send_owner_summary_56a4c(); }
uint8_t guest_fn_5ca88_ret_x(ef_addr32 a0, ef_addr32 a1) { return (uint8_t)project_position_5ca88(a0, a1); }
void guest_fn_625d8(void) { collect_radar_contacts_625d8(); }
void guest_fn_6322c(void) { step_damage_level_6322c(); }
void guest_fn_6454c(void) { apply_runtime_word_forward(); }
void guest_fn_725dc(int32_t a0) { park_on_carrier_725dc(a0); }
void guest_fn_740e4(int32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { assign_roster_slot_740e4(a0, a1, a2, a3, a4); }
uint32_t guest_fn_7b7d8_w(void) { return draw_marker_line_7b7d8(); }
void guest_fn_7eda4(void) { draw_roster_list_7eda4(); }
void guest_fn_801e4(uint32_t a0, uint32_t a1, uint32_t a2) { claim_ui_slot_801e4(a0, a1, a2); }
void guest_fn_80b14(ef_addr32 a0) { register_update_message_80b14(a0); }
double guest_fn_80f4(ef_addr32 a0, uint32_t a1) { return entry_distance_80f4(a0, a1); }
void guest_fn_819b0_x(void) { update_player_controls_819b0(); }
double guest_fn_82478(int16_t a0, double a1) { return terrain_pitch_limit_82478(a0, a1); }
uint8_t guest_fn_85bc8_x(ef_addr32 a0) { return classify_cell_85bc8(a0); }
void guest_fn_86720_w(void) { sum_slot_weights_86720(); }
void guest_fn_88574(ef_addr32 a0) { track_closest_link_88574(a0); }
void guest_fn_89e08(ef_addr32 a0) { advance_object_89e08(a0); }
double guest_fn_8a6d4_x(void) { return player_weapon_range_8a6d4(); }
void guest_fn_8ca24_w(ef_addr32 a0, int32_t a1) { init_weapon_slots_8ca24(a0, a1); }
void guest_fn_8cae8_w(ef_addr32 a0) { reset_slot_entries_8cae8(a0); }
void guest_fn_8cd78(int32_t a0) { reset_object_position_8cd78(a0); }
void guest_fn_8d59c(int16_t a0) { update_unit_frame_8d59c(a0); }
void guest_fn_8f9c(int32_t a0) { run_unit_slots_8f9c(a0); }
uint32_t guest_fn_8fdf0(int32_t a0) { return find_entry_by_id_8fdf0(a0); }
void guest_fn_8fe4(int32_t a0, uint32_t a1) { assign_table_slot_8fe4(a0, a1); }
ef_addr32 guest_fn_8ffe8(int32_t a0) { return lookup_scene_node(a0); }
void guest_fn_900c0(int32_t a0, uint32_t a1, int32_t a2) { dispatch_scene_node_event(a0, a1, a2); }
uint32_t guest_fn_92668(void) { return select_target_object_92668(); }
void guest_fn_955c0_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { setup_camera_955c0(a0, a1, a2, a3, a4); }
void guest_fn_95704_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { setup_external_view_95704(a0, a1, a2, a3, a4); }
void guest_fn_97914(ef_addr32 a0) { add_scaled_vector_97914(a0); }
void guest_fn_97950(ef_addr32 a0) { integrate_motion_97950(a0); }
void guest_fn_979c8(ef_addr32 a0) { apply_drag_979c8(a0); }
uint32_t guest_fn_9c960(void) { return half_word_9c960(); }
void guest_fn_9e094(int32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { (void)run_with_hook_9e094(a0, a1, a2, a3, a4); }
uint8_t guest_fn_a292c(void) { return require_device_ready_a292c(); }
void guest_fn_a42f4(void) { stop_device_a42f4(); }
double guest_fn_b415c(ef_addr32 a0, ef_addr32 a1) { return distance_2d_b415c(a0, a1); }
double guest_fn_b42f0(double a0) { return wrap_angle_b42f0(a0); }
double guest_fn_b4620(double a0, double a1) { return atan2_b4620(a0, a1); }
uint32_t guest_fn_c3670(ef_addr32 a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { return alloc_picture_c3670(a0, a1, a2, a3, a4); }
void guest_fn_c36b4(ef_addr32 a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) { draw_iff_to_buffer_c36b4(a0, a1, a2, a3, a4, a5); }
void guest_fn_c4105_x(void) { reset_view_c4105(); }
uint32_t guest_fn_cf960_x(ef_addr32 a0, int32_t a1, int32_t a2) { return point_in_triangle_cf960(a0, a1, a2); }
void guest_fn_d0b68_q(uint32_t a0) { init_bounds_d0b68(a0); }
void guest_fn_d0dbc_q(uint32_t a0, uint32_t a1) { update_scene_angle_second(a0, a1); }
void guest_fn_d0fb8_q(uint32_t a0, uint32_t a1) { update_scene_angle_third(a0, a1); }
void guest_fn_d6090_w(void) { integrate_attitude_d6090(); }
uint32_t guest_fn_d75fc(uint32_t a0) { return device_state_is_4(a0); }
void guest_fn_d9cb4(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2) { (void)read_device_angles_d9cb4(a0, a1, a2); }
uint32_t guest_fn_decde_x(uint32_t a0, uint32_t a1, uint32_t a2) { return find_first_decde(a0, a1, a2); }
uint32_t guest_fn_decfb_x(uint32_t a0) { return find_next_decfb(a0); }
void guest_fn_e3170_w(uint32_t a0, uint32_t a1) { read_resource_e3170(a0, a1); }
void guest_fn_e330c_w(uint32_t a0, uint32_t a1, uint32_t a2) { decode_run_literal_e330c(a0, a1, a2); }
void guest_fn_e4340_w(void) { save_flight_e4340(); }
void guest_fn_e6990_w(void) { update_air_data_e6990(); }
uint32_t guest_fn_e7835(uint32_t a0) { return to_lower_ascii(a0); }
double guest_fn_e86f7_x(double a0) { return floor_e86f7(a0); }
void guest_fn_ea864(ef_addr32 a0, uint32_t a1, uint32_t a2, uint32_t a3) { store_triple_ea864(a0, a1, a2, a3); }
int32_t guest_fn_ea9b8(ef_addr32 a0, ef_addr32 a1) { return dot_product_fixed(a0, a1); }
void guest_fn_ea9ec(ef_addr32 a0, ef_addr32 a1) { transform_vector_by_matrix_ea9ec(a0, a1); }
uint32_t guest_fn_ef98(void) { return parse_enum_ef98(); }
uint32_t guest_fn_106bfc_w(uint32_t a0) { return times_100_div_10(a0); }
uint8_t guest_fn_106d34_w(uint32_t a0, uint32_t a1) { return poll_device_106d34(a0, a1); }
void guest_fn_107060_w(uint32_t a0) { send_command_107060(a0); }
uint8_t guest_fn_107070_w(uint32_t a0, uint32_t a1) { return serial_read_packet_107070(a0, a1); }
void guest_fn_10944c_s(void) { update_control_scaling_10944c(); }
void guest_fn_1101e8_x(uint32_t a0) { (void)report_dos_error_1101e8(a0); }
void guest_fn_118428(uint32_t a0, uint32_t a1) { (void)queue_byte_118428(a0, a1); }
void guest_fn_119844_w(void) { combine_globals_119844(); }
void guest_fn_1198ec_w(void) { update_globals_1198ec(); }
void guest_fn_119938_w(void) { combine_globals_119938(); }
void guest_fn_1199c8_w(void) { combine_globals_1199c8(); }
void guest_fn_119a54_w(void) { combine_globals_119a54(); }
void guest_fn_119acc_w(void) { rotate_view_pair_119acc(); }
void guest_fn_119be0(void) { update_engine_thrust_119be0(); }
void guest_fn_11a6e4(void) { apply_ground_forces_11a6e4(); }
void guest_fn_11d20_x(int32_t a0, int32_t a1) { set_runtime_slot_flag(a0, a1); }
void guest_fn_11e7c_x(int32_t a0) { draw_button_11e7c(a0); }
void guest_fn_11f2d3(void) { disable_interrupts_11f2d3(); }
void guest_fn_11f2d5(void) { enable_interrupts_11f2d5(); }
uint32_t guest_fn_11f4d8_w(uint32_t a0) { return trig_full_circle_11f4d8(a0); }
void guest_fn_12140_x(void) { refresh_all_runtime_slots(); }
void guest_fn_16034(uint32_t a0, uint32_t a1) { scan_engagements_16034(a0, a1); }
uint16_t guest_fn_169b4(uint32_t a0) { return unit_in_state_169b4(a0); }
uint16_t guest_fn_16a04(uint32_t a0) { return unit_kind1_with_target_16a04(a0); }
uint16_t guest_fn_16a3c(uint32_t a0) { return unit_kind_6_or_7_16a3c(a0); }
void guest_fn_1d420(void) { reset_handler_1d420(); }
uint8_t guest_fn_1d8e8(ef_addr32 a0) { return waypoint_near_1d8e8(a0); }
uint32_t guest_fn_2949c(int32_t a0, uint32_t a1) { return query_indexed_object_feature(a0, a1); }
uint16_t guest_fn_2bbd0(int32_t a0) { return find_grid_neighbor_with_detail(a0); }
uint8_t guest_fn_2bfcc(int32_t a0) { return row_has_active_unit_2bfcc(a0); }
uint8_t guest_fn_2c0ec(int32_t a0) { return grid_has_cross_object_relation(a0); }
uint8_t guest_fn_2c17c(int32_t a0) { return has_enemy_link_2c17c(a0); }
uint16_t guest_fn_2c454(ef_addr32 a0, int32_t a1, uint32_t a2, uint32_t a3) { return find_nearest_object_2c454(a0, a1, a2, a3); }
void guest_fn_2da54(int32_t a0) { refresh_grid_category(a0); }
void guest_fn_474b8(int32_t a0, int32_t a1, uint32_t a2) { report_unit_contact_474b8(a0, a1, a2); }
uint16_t guest_fn_631bc(void) { return next_round_robin_record(); }
void guest_fn_65a88_x(void) { select_next_target_65a88(); }
void guest_fn_65c1c_x(void) { pick_nearest_unit_65c1c(); }
void guest_fn_65d24_x(void) { next_target_65d24(); }
void guest_fn_65e10(void) { pick_ground_target_65e10(); }
ef_addr32 guest_fn_6a1b4(int32_t a0) { return lookup_indexed_object(a0); }
double guest_fn_6a760(int32_t a0, int32_t a1) { return axis_offset_6a760(a0, a1); }
uint8_t guest_fn_6aeb4(int32_t a0) { return choose_fighter_target_6aeb4(a0); }
void guest_fn_6d38c(int32_t a0, ef_addr32 a1, double a2, double a3, double a4, double a5, double a6, uint32_t a7) { place_object_6d38c(a0, a1, a2, a3, a4, a5, a6, a7); }
uint32_t guest_fn_7b16c_x(uint32_t a0, uint32_t a1, uint32_t a2) { return cell_distance_at_7b16c(a0, a1, a2); }
uint32_t guest_fn_7b7d8(void) { return draw_marker_line_7b7d8(); }
uint8_t guest_fn_7d20(ef_addr32 a0, ef_addr32 a1) { return point_in_oriented_box_7d20(a0, a1); }
uint8_t guest_fn_7e670(void) { return run_unit_setup_7e670(); }
void guest_fn_7eec4_w(void) { reset_menu_7eec4(); }
uint16_t guest_fn_85d00_w(int32_t a0) { return next_weapon_slot_85d00(a0); }
void guest_fn_86110_x(void) { update_player_weapon_86110(); }
void guest_fn_8f07c(ef_addr32 a0) { set_pylon_shapes_8f07c(a0); }
uint8_t guest_fn_9c430(uint32_t a0) { return inp_9c430(a0); }
void guest_fn_a32e8(uint32_t a0) { request_status_for_a32e8(a0); }
void guest_fn_a334c(uint32_t a0) { request_entry_details_a334c(a0); }
void guest_fn_a3824(uint32_t a0) { dispatch_entry_ratio_a3824(a0); }
void guest_fn_b39ec(uint32_t a0, uint32_t a1, uint32_t a2) { (void)approx_distance3_b39ec(a0, a1, a2); }
double guest_fn_b4230(int32_t a0) { return word_to_scaled_b4230(a0); }
double guest_fn_b45a2(double a0) { return cos_b45a2(a0); }
double guest_fn_b45ac(double a0) { return sin_b45ac(a0); }
void guest_fn_d7158(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) { start_sample_d7158(a0, a1, a2, a3); }
double guest_fn_dc1e9(double a0, double a1) { return atan2_dc1e9(a0, a1); }
uint32_t guest_fn_f8248(void) { return elapsed_centiseconds(); }
void guest_fn_10682c(uint32_t a0, uint32_t a1) { (void)set_field_10682c(a0, a1); }
double guest_fn_11af14_x(double a0) { return sqrt_branch_11af14(a0); }
double guest_fn_11b5a8_x(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2, ef_addr32 a3, double a4, double a5) { return profile_term_11b5a8(a0, a1, a2, a3, a4, a5); }
uint16_t guest_fn_16984(int32_t a0) { return unit_active_16984(a0); }
uint16_t guest_fn_173c4(uint32_t a0) { return find_special_slot_173c4(a0); }
uint8_t guest_fn_174f8(uint32_t a0) { return unit_kind_allows_174f8(a0); }
void guest_fn_26744(ef_addr32 a0) { steer_record_26744(a0); }
void guest_fn_26960(ef_addr32 a0) { update_record_speed_26960(a0); }
void guest_fn_2e04_x(void) { select_aid_group_2e04(); }
uint8_t guest_fn_2e910_x(uint32_t a0, uint32_t a1) { return grid_event_matches(a0, a1); }
void guest_fn_545b8_x(int32_t a0, uint32_t a1) { send_grid_marker_packet(a0, a1); }
void guest_fn_55f0c(int32_t a0, int32_t a1, int32_t a2, int32_t a3) { send_object_words_55f0c(a0, a1, a2, a3); }
void guest_fn_56f0c_x(int32_t a0, uint32_t a1) { send_object_state_packet(a0, a1); }
void guest_fn_6b6c8(int16_t a0) { step_ai_flight_6b6c8(a0); }
void guest_fn_73d50_w(int32_t a0) { store_fixed_point_state_73d50(a0); }
void guest_fn_802ac(uint32_t a0) { ui_release_matching_control(a0); }
void guest_fn_87a20_x(ef_addr32 a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10) { init_unit_record_87a20(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void guest_fn_87db8_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9) { create_unit_87db8(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
void guest_fn_a37c4(uint32_t a0) { send_byte_request_8_a37c4(a0); }
void guest_fn_a37e4(uint32_t a0) { send_byte_request_9_a37e4(a0); }
void guest_fn_a3804(uint32_t a0) { send_byte_request_10_a3804(a0); }
double guest_fn_b41bc(ef_addr32 a0, ef_addr32 a1) { return distance_3d_b41bc(a0, a1); }
double guest_fn_b427c_x(double a0) { return abs_double_b427c(a0); }
uint32_t guest_fn_cd2e8_ret(int32_t a0) { return add_progress_cd2e8(a0); }
void guest_fn_d76f4(uint32_t a0, uint32_t a1) { set_word_d76f4(a0, a1); }
double guest_fn_dc1e9_st(double a0, double a1) { return atan2_dc1e9(a0, a1); }
double guest_fn_deb1a_x(double a0) { return asin_deb1a(a0); }
void guest_fn_10a220(void) { update_flight_coefficients_10a220(); }
void guest_fn_119f88_x(ef_addr32 a0, double a1, double a2, int32_t a3) { wheel_force_119f88(a0, a1, a2, a3); }
double guest_fn_11b540_x(double a0) { return scaled_call_11b540(a0); }
void guest_fn_16e60_x(uint32_t a0, uint32_t a1) { resolve_flight_duel_16e60(a0, a1); }
void guest_fn_7ee8(int32_t a0, uint32_t a1) { place_unit_in_formation_7ee8(a0, a1); }
void guest_fn_913dc(uint32_t a0, uint32_t a1) { (void)step_view_transition_913dc(a0, a1); }
int32_t guest_fn_a312c_w(uint32_t a0) { return find_session_entry_a312c(a0); }
void guest_fn_2479c_x(int32_t a0, int32_t a1, uint32_t a2) { (void)register_view_target_2479c(a0, a1, a2); }
void guest_fn_6be28(void) { follow_target_6be28(); }
void guest_fn_6bee8(void) { update_player_target_6bee8(); }
void guest_fn_6c2a4(void) { update_drag_terms_6c2a4(); }
void guest_fn_74fb4(int32_t a0) { progress_damage_74fb4(a0); }
uint32_t guest_fn_ec0ec(uint32_t a0, uint32_t a1) { return compare_names_ec0ec(a0, a1); }
uint8_t guest_fn_6ae30_x(int32_t a0) { return indexed_object_has_grid_link(a0); }
uint8_t guest_fn_6e320_w(uint32_t a0, uint32_t a1) { return forward_table_entry_6e320(a0, a1); }
uint32_t guest_fn_6e390(uint32_t a0, uint32_t a1) { return apply_step_6e390(a0, a1); }
void guest_fn_6eaf4_w(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, double a4) { compute_turn_rate_6eaf4(a0, a1, a2, a3, a4); }
void guest_fn_73c38(int32_t a0) { hail_next_unit_73c38(a0); }
void guest_fn_73d1c(int32_t a0) { clear_unit_flag_73d1c(a0); }
void guest_fn_76f58(ef_addr32 a0, ef_addr32 a1) { report_formation_76f58(a0, a1); }
void guest_fn_7bc0(int32_t a0, uint32_t a1) { (void)pick_roster_slot_7bc0(a0, a1); }
void guest_fn_239ac(void) { update_object_mode_239ac(); }
void guest_fn_24f08(void) { update_steering_24f08(); }
void guest_fn_24f24_x(void) { update_speed_demand_24f24(); }
void guest_fn_24f94_x(void) { update_bank_demand_24f94(); }
void guest_fn_2541c_x(int32_t a0, uint32_t a1) { set_indexed_object_mode(a0, a1); }
void guest_fn_257d0(uint8_t a0) { run_break_stage_257d0(a0); }
void guest_fn_25c98(uint8_t a0) { run_attack_stage_25c98(a0); }
void guest_fn_294ec(int16_t a0) { fire_unit_weapons_294ec(a0); }
double guest_fn_6a5f0_x(int32_t a0, int32_t a1) { return indexed_object_distance(a0, a1); }
void guest_fn_76b30(uint32_t a0, uint32_t a1, uint32_t a2) { attach_object_link_child(a0, a1, a2); }
int16_t check_special_object_grid_link(int16_t a0) { return advance_to_nearby_object_6aa70(a0); }
/* The alias lists EAX, EBX, EDX: the word index arrives second, the value third. */
void clear_object_pair_reference(int16_t a0, int16_t a1, int32_t a2) { set_page_word_e7c50(a0, (uint16_t)a2, a1); }
void copy_navigation_record(ef_addr32 a0, ef_addr32 a1) { (void)copy_string_9d749(a0, a1); }
void dispatch_indexed_object_event(int16_t a0, int16_t a1, int32_t a2, int32_t a3, int32_t a4) { draw_object_entries_46168(a0, a1, a2, a3, a4); }
uint8_t dispatch_object_grid_link(int16_t a0, int16_t a1) { return assign_unit_object_6abac(a0, a1); }
void dispatch_scene_node_direct(int16_t a0, int16_t a1, uint8_t a2) { apply_slot_result_90124(a0, a1, a2); }
void dispatch_scene_node_external(int16_t a0, int16_t a1, uint8_t a2) { send_object_params_55e1c(a0, a1, a2); }
void emit_command_packet(const uint8_t * a0, uint32_t a1) { append_packet_a3f74(ef_guest_address(a0), a1); }
int32_t evaluate_scene_metric(int32_t a0, ef_addr32 a1, ef_addr32 a2) { return cell_distance_at_7b16c(a0, a1, a2); }
uint8_t external_grid_link_matches(int16_t a0, uint8_t a1) { return unit_has_id_2db64(a0, a1); }
ef_addr32 find_scene_named_entry(int16_t a0, ef_addr32 a1) { return find_page_pair_a1a90(a0, a1); }
uint8_t grid_external_distance_matches(int16_t a0, uint8_t a1) { return record_near_unit_2dbf8(a0, a1); }
uint8_t grid_reference_distance_matches(int16_t a0) { return record_close_and_active_2dc84(a0); }
void guest_apply_marker_update(uint32_t a0, uint8_t a1) { bump_counter_562d8(a0, a1); }
uint32_t guest_convert_parser_decimal(ef_addr32 a0) { return parse_int_cc76d(a0); }
void guest_copy_ui_component(ef_addr32 a0, ef_addr32 a1, uint32_t a2) { (void)memcpy_dc832(a0, a1, a2); }
void guest_dispatch_event_triple(const uint32_t * a0, int32_t a1) { queue_effect_event_1d5f4(ef_guest_address(a0), a1); }
void guest_dispatch_object_event_optional(ef_addr32 a0, int16_t a1) { send_vector_55dac(a0, a1); }
void guest_dispatch_object_event_required(ef_addr32 a0, int16_t a1) { queue_effect_event_1d5f4(ef_guest_address(a0), a1); }
uint32_t guest_forward_high_word(int32_t a0) { compact_slots_3739c(a0); return 0; }
ef_addr32 guest_lookup_object_8ffe8(int32_t a0) { return lookup_scene_node(a0); }
uint32_t guest_lookup_value(ef_addr32 a0) { return call_9de08_9ddfc(a0); }
void guest_object_apply_unlink(ef_addr32 a0, ef_addr32 a1) { update_nearest_link_90880(a0, a1); }
void guest_object_install_link(ef_addr32 a0, ef_addr32 a1) { clear_matching_link_b(a0, a1); }
void guest_object_prepare_unlink(ef_addr32 a0, ef_addr32 a1) { track_closer_object_8f3f4(a0, a1); }
void guest_object_unlink_if_current(ef_addr32 a0, ef_addr32 a1) { clear_matching_link_a(a0, a1); }
void guest_packet_after_send(const uint8_t * a0) { format_event_message_57820(ef_guest_address(a0)); }
void guest_prepare_navigation_component(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2) { direction_angles_dc91c(a0, a1, a2); }
void guest_query_runtime_pair(uint32_t * a0, uint32_t * a1) { mouse_read_motion_ce02c(ef_guest_address(a0), ef_guest_address(a1)); }
uint32_t guest_query_scene_pair(uint8_t a0, int32_t a1) { return find_ui_linked_tag(a0, a1); }
uint32_t guest_random_word(void) { return half_word_9c960(); }
uint32_t guest_record_field_30(ef_addr32 a0, uint32_t a1) { update_scene_camera_9457c(a0, a1); return 0; }
uint32_t guest_record_tail(ef_addr32 a0) { return step_scene_script_975f0(a0); }
void guest_refresh_activity_records(void) { count_external_grid_markers(); }
void guest_refresh_event_slot(int16_t a0) { draw_framed_box_14d58(a0); }
void guest_refresh_runtime_slot(int16_t a0) { draw_button_11e7c(a0); }
void guest_runtime_acquire(ef_addr32 a0) { init_bounds_d0b68(a0); }
void guest_runtime_set(ef_addr32 a0, uint32_t a1) { update_scene_angle_first(a0, a1); }
void guest_scene_apply(void) { update_flyby_camera_94d08(); }
uint32_t guest_square_root_of(int32_t a0) { return integer_sqrt(a0); }
ef_addr32 guest_table_entry_3c730(ef_addr32 a0, int32_t a1) { return find_entry_or_abort_3c730(a0, a1); }
uint32_t guest_tail_8fbc8(uint32_t a0) { push_ring_record_8fbc8(a0); return 0; }
uint32_t guest_tail_c3f70(uint32_t a0) { return tail_jump_c3f70(a0); }
uint32_t guest_tail_fc354(uint32_t a0) { return strdup_fc354(a0); }
void guest_tick_sample(void) { (void)sample_runtime_tick(); }
void initialize_scene_angle_record(ef_addr32 a0) { init_bounds_d0b68(a0); }
void initialize_ui_record_ring(ef_addr32 a0) { release_object_878c8(a0); }
ef_addr32 lookup_ui_record_template(ef_addr32 a0, int32_t a1) { return lookup_by_word(a0, a1); }
void notify_scene_owner(int16_t a0) { compact_slots_3739c(a0); }
void notify_tactical_action(int32_t a0, uint32_t a1) { run_page_text_9e508(a0, a1); }
uint32_t original_record_selection_check(ef_addr32 a0) { return ui_record_current_is_active(a0); }
void perform_scene_pair_request(int16_t a0, int16_t a1) { select_view_angles_91afc(a0, a1); }
void process_object_state_29(ef_addr32 a0) { refresh_object_2a168(a0); }
void process_object_state_30(ef_addr32 a0) { refresh_record_2a1c4(a0); }
void reset_grid_cell_derived(int16_t a0) { recompute_grid_limit(a0); }
void scene_event_callback(void) { (void)reset_ui_panel_selection(); }
void ui_control_activate(uint32_t a0) { channel_call_1027a0_d7490(a0); }
void ui_control_deactivate(uint32_t a0) { channel_call_1027cc_d7530(a0); }
void ui_control_release(uint32_t a0) { channel_start_d74d0(a0); }
void update_grid_visual_state(int16_t a0) { send_unit_state_packet_54c10(a0); }
void visit_scene_node_extended(ef_addr32 a0) { drop_object_near_camera_90378(a0); }
void visit_scene_node_standard(ef_addr32 a0) { update_ground_sound_9021c(a0); }
void guest_fn_1027a0(uint32_t a0) { (void)trace_call_1027a0(a0); }
void guest_fn_1027cc(uint32_t a0) { trace_call_1027cc(a0); }
void guest_fn_6b54c(ef_addr32 a0) { (void)lower_object_limit(a0); }
uint8_t guest_fn_906b4(int32_t a0) { return scene_node_has_active_children(a0); }
void EF_CDECL guest_fn_10687c(uint32_t a0) { return pause_object_10687c(a0); }
void guest_fn_106894(uint32_t a0) { resume_object_106894(a0); }
void guest_fn_10e4dd_s(uint32_t a0, uint32_t a1, uint32_t a2) { (void)eval_binary_record_10e4dd(a0, a1, a2); }
ef_addr32 guest_fn_b3f58_id(uint32_t a0) { return lookup_id_b3f58(a0); }
void guest_fn_d1f88_x(void) { set_resource_addresses_d1f88(); }
void guest_fn_c8c78_si(ef_addr32 a0, uint32_t a1) { render_vertex_list_c8c78(a0, a1); }
void guest_fn_1ff0c_x(int32_t a0, int32_t a1, int32_t a2) { draw_fuel_gauges_1ff0c(a0, a1, a2); }
void guest_fn_2065c_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3, uint32_t a4) { draw_engine_gauge_2065c(a0, a1, a2, a3, a4); }
void guest_fn_387e0_x(uint32_t a0, uint32_t a1) { draw_dial_387e0(a0, a1); }
void guest_fn_38be8_x(uint32_t a0, int32_t a1, int32_t a2) { draw_framed_panel_38be8(a0, a1, a2); }
void guest_fn_5b2f0(void) { draw_heading_tape_5b2f0(); }
void guest_fn_7ac74_w(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { draw_tile_window_7ac74(a0, a1, a2, a3, a4); }
double guest_fn_9d72c_x(double a0) { return truncate_9d72c(a0); }
void guest_fn_c39f0(uint32_t a0, uint32_t a1, uint32_t a2) { enter_scroll_mode_c39f0(a0, a1, a2); }
void guest_fn_cec00(int32_t a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { fill_rect_clipped_cec00(a0, a1, a2, a3, a4); }
uint8_t guest_fn_15c0ea_x(uint32_t a0, uint32_t a1, uint32_t a2, ef_addr32 a3) { return rotate_project_15c0ea(a0, a1, a2, a3); }
void guest_fn_59420_w(uint32_t a0, uint32_t a1, uint32_t a2) { draw_tactical_coordinates(a0, a1, a2); }
void guest_fn_59adc_w(void) { draw_tactical_readout_59adc(); }
void guest_fn_5af50(uint32_t a0) { draw_outline_5af50(a0); }
uint8_t guest_fn_5c8e0(ef_addr32 a0) { return draw_trail_5c8e0(a0); }
void guest_fn_5c9d4_x(uint32_t a0, uint32_t a1) { draw_cursor_ticks_5c9d4(a0, a1); }
uint8_t guest_fn_5cb1c_x(uint32_t a0, int32_t a1, int32_t a2, int32_t a3) { return (uint8_t)project_position_5cb1c(a0, a1, a2, a3); }
void guest_fn_5d080_w(uint32_t a0) { draw_bearing_marker_5d080(a0); }
void guest_fn_5d48c_w(int32_t a0, int32_t a1) { draw_diamond_5d48c(a0, a1); }
void guest_fn_5dbc8_x(int32_t a0, int32_t a1) { draw_tactical_cross(a0, a1); }
uint32_t guest_fn_5f588(uint32_t a0, uint32_t a1, uint32_t a2) { return turn_direction_5f588(a0, a1, a2); }
void guest_fn_84e3c_x(uint32_t a0, uint32_t a1, uint32_t a2) { fetch_entry_pair_84e3c(a0, a1, a2); }
int32_t guest_fn_86f7c_b(int32_t a0, uint32_t a1, int32_t a2) { return query_projected_object_position(a0, a1, a2); }
void guest_fn_cf78c(void) { forward_record_cf78c(); }
void guest_fn_dc7e4(uint32_t a0, uint32_t a1, uint32_t a2) { rotate_point_dc7e4(a0, a1, a2); }
void guest_fn_5de14(uint32_t a0, uint32_t a1, uint32_t a2, ef_addr32 a3) { draw_heading_marker_5de14(a0, a1, a2, a3); }
uint8_t guest_fn_62548(int32_t a0) { return active_unit_record_contains(a0); }
double guest_fn_88ff8_x(ef_addr32 a0, ef_addr32 a1) { return angle_between_88ff8(a0, a1); }
uint8_t guest_fn_906b4_x(uint32_t a0) { return scene_node_has_active_children(a0); }
void guest_fn_d3900_w(void) { draw_perspective_span_d3900(); }
void guest_fn_d3cb0_w(void) { draw_textured_span_d3cb0(); }
/* END GENERATED */

/* Mission loop calls (0x3dd30) to recovered bodies. */
void guest_fn_52f38_x(void) { reset_cockpit_view_52f38(); }
void guest_fn_90c6c_x(void) { move_targets_90c6c(); }
uint8_t guest_fn_7e8c0_x(uint32_t peer) { return skip_time_7e8c0((int32_t)peer); }
void guest_fn_3d4b0_x(void) { draw_debug_view_page_3d4b0(); }
void guest_fn_3f7fc_x(void) { draw_unit_debug_page_3f7fc(); }
void guest_fn_3f370_x(void) { draw_flight_coefficients_page_3f370(); }
void guest_fn_3efa8_x(void) { draw_flight_model_page_3efa8(); }
void guest_fn_11820_x(void) { check_mission_goals_11820(); }
double guest_fn_2ccf0_flight(int16_t index, uint8_t aircraft, double a, double b)
{
    return record_term_2ccf0((uint16_t)index, aircraft, 0, 0, a, b);
}
void guest_fn_b8cf8_x(uint32_t rec, uint32_t d, uint32_t b, uint32_t c, uint32_t s0,
                      uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5)
{
    build_route_points_b8cf8(rec, d, b, c, s0, (uint16_t)s1, (uint16_t)s2, (uint8_t)s3,
                             (uint8_t)s4, (uint16_t)s5);
}

void guest_fn_b59a8(ef_addr32 flight, int32_t x, int32_t y, uint32_t c, uint32_t s0, uint32_t s1,
                    uint32_t s2, uint32_t s3, ef_addr32 s4, ef_addr32 s5, uint32_t s6, uint32_t s7,
                    uint32_t s8)
{
    uint32_t words[2] = { s2, s3 };
    double heading;

    memcpy(&heading, words, sizeof heading);
    plan_orbit_route_b59a8(flight, (int16_t)x, (int16_t)y, (int16_t)c, (int32_t)s0, (int32_t)s1,
                           heading, s4, s5, (int32_t)s6, (int32_t)s7, (int32_t)s8);
}
/* 0xf9ecd is ctime: it calls localtime (0x110123) and falls through into
 * asctime (0xf9ed2) with the record in EAX. */
uint32_t guest_fn_f9ecd(uint32_t value) { return asctime_f9ed2(localtime_110123(value)); }
/* 0x440f4 reads ESI only for selectors above 5; the _s form passes it. */
void guest_fn_440f4_x(uint32_t a, int32_t x, int32_t y, uint32_t w, uint32_t s0, uint32_t s1)
{
    draw_table_sprite_440f4(a, (uint32_t)x, (uint32_t)y, w, s0, s1, 0u);
}
void guest_fn_440f4_s(uint32_t sel, int32_t x, int32_t y, uint32_t w, ef_addr32 sprite, uint32_t s0,
                      uint32_t s1)
{
    draw_table_sprite_440f4(sel, (uint32_t)x, (uint32_t)y, w, s0, s1, sprite);
}
/* 0xca290 leaves CX for its one reader 0x4d24c: X on the early outs, X
 * raised to the clip left when the clipped height is zero, and zero after
 * either span blitter (0xcd82c, 0xcd9a6) counted it down. */
uint16_t guest_fn_ca290_cx(ef_addr32 bitmap, ef_addr32 clip, uint32_t sx, uint32_t sy, uint32_t width,
                           uint32_t height, uint32_t x, uint32_t y, uint32_t stride)
{
    int32_t left = (int16_t)EF_U16(clip), top = (int16_t)EF_U16(clip + 2u);
    int32_t clip_w = (int16_t)EF_U16(clip + 4u), clip_h = (int16_t)EF_U16(clip + 6u);
    int16_t cx = (int16_t)x, ay = (int16_t)y;
    uint16_t bx = (uint16_t)height;

    blit_bitmap_clipped_ca290(bitmap, clip, sx, sy, width, height, x, y, stride);
    if ((int16_t)x + (int32_t)(int16_t)width <= left || (int16_t)y + (int32_t)(int16_t)height <= top ||
        (int16_t)x >= left + clip_w || (int16_t)y >= top + clip_h)
        return (uint16_t)x;
    if (cx < (int16_t)left)
        cx = (int16_t)left;
    if (ay < (int16_t)top) {
        bx = (uint16_t)(bx - (uint16_t)(top - ay));
        ay = (int16_t)top;
    }
    if (ay + (int32_t)(int16_t)bx > top + clip_h)
        bx = (uint16_t)(top + clip_h - ay);
    return bx == 0u ? (uint16_t)cx : 0u;
}
/* 0x440f4 ends with the call to 0xca620 and keeps the CX it leaves. */
static uint16_t ca620_cx;
void guest_fn_ca620(int32_t address, int32_t y, int32_t x, uint32_t a, uint32_t b, uint32_t c)
{
    ca620_cx = draw_scaled_sprite_ca620((ef_addr32)address, (uint32_t)y, (uint32_t)x, a, b, c);
}
uint32_t guest_fn_440f4_e(uint32_t a, int32_t x, int32_t y, uint32_t w, uint32_t s0, uint32_t s1)
{
    draw_table_sprite_440f4(a, (uint32_t)x, (uint32_t)y, w, s0, s1, 0u);
    return ca620_cx;
}

/* 0xdc334 takes only its two stack arguments; the C body lists the
 * unused entry registers first. */
void guest_mode_36_hook(uint32_t first, uint32_t second)
{
    set_view_shift_dc334(0u, 0u, 0u, 0u, first, second);
}

uint32_t guest_fn_106708_t(uint32_t sample) { return get_state_106708(sample); }
void guest_fn_d6fa8(uint32_t entry) { alloc_object_text_d6fa8(entry); }
void ui_reset_panel_memory(ef_addr32 list) { release_record_ranges_d6ffc(list); }

/* Aliases of recovered functions whose parameters differ from the C body,
 * which the generated stubs therefore do not forward. */

/* The original reads its vertex count from DI for an unknown shape; no
 * caller passes one. */
void guest_fn_4110c(int32_t shape, int32_t color, int32_t y, int32_t x, uint32_t angle)
{
    draw_map_marker_outline_4110c((uint32_t)shape, (int16_t)color, (int16_t)y, (int16_t)x, 0, angle);
}

void guest_fn_35de0_x(uint32_t low, uint32_t high)
{
    const uint64_t bits = (uint64_t)high << 32 | low;
    double scale;

    memcpy(&scale, &bits, sizeof(scale));
    rescale_dialog_widgets_35de0(0u, 0u, 0u, 0u, scale);
}

double guest_fn_9d55d(ef_addr32 text, ef_addr32 end)
{
    return parse_decimal_9d55d(text, end);
}

void guest_fn_c9734(uint32_t colour, uint32_t y, uint32_t x, int32_t start, int32_t end,
                    uint32_t y_radius, uint32_t x_radius)
{
    draw_indexed_arc_c9734(colour, y, x, (uint32_t)start, (uint32_t)end, y_radius, x_radius);
}
