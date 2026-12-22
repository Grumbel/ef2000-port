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
/* 0xa45b3 random generator, AX result. */
uint16_t guest_read_selector_word(void) { return (uint16_t)step_generator_a45b3(); }

/* 0x7a290 ignores its EAX input. */
uint32_t guest_tail_7a290(uint32_t a) { (void)a; return low_byte_7a290(); }

void guest_fn_cde00_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    draw_table_sprite_cde00(a, b, c, d);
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
uint32_t guest_fn_b1a10(uint32_t a0) { release_pointer_b1a10(a0); return 0; }
uint32_t guest_fn_a7b70_x(void) { return default_path_a7b70(); }
uint32_t guest_fn_a7be8_w(uint32_t a0) { return handle_key_a7be8(a0); }
void guest_fn_a82f0_w(ef_addr32 a0) { prepare_scrolling_text_a82f0(a0); }
void guest_fn_cd554_x(void) { restore_page_cd554(); }
void guest_fn_f2660_w(uint32_t a0) { load_page_palette_f2660(a0); }
void guest_fn_6b8_w(uint32_t a0) { finish_request_6b8(a0); }
void guest_fn_7b4_w(uint32_t a0) { release_hook_slot_7b4(a0); }
void guest_fn_cd414_w(uint32_t a0) { set_keyboard_leds_cd414(a0); }
void guest_fn_3f8_x(uint32_t a0, uint32_t a1, uint32_t a2) { dosx_int21_2502_3f8(a0, a1, a2); }
uint32_t guest_fn_c34cc_ret(uint32_t a0) { return start_driver_c34cc(a0); }
void guest_fn_dd870_s(void) { restore_saved_block_dd870(); }
void guest_fn_dd870_x(void) { restore_saved_block_dd870(); }
void guest_fn_dd8c0_x(void) { redraw_if_unsaved_dd8c0(); }
void guest_fn_ddae0_s(void) { poll_mouse_ddae0(); }
void guest_fn_eab44(void) { (void)pump_records_eab44(); }
uint32_t guest_fn_eac48_x(uint32_t a0, ef_addr32 a1) { return initialize_data_playback_eac48(a0, a1); }
void guest_fn_f3904_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3) { draw_shadow_box_f3904(a0, a1, a2, a3); }
uint32_t guest_fn_7a194_r(void) { return run_choice_prompt_7a194(); }
uint32_t guest_fn_ed133_f(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2, uint32_t a3) { return format_output_ed133(a0, a1, a2, a3); }
void guest_fn_cbcc5(uint32_t a0, ef_addr32 a1, uint32_t a2) { (void)utoa_cbcc5(a0, a1, a2); }
ef_addr32 guest_fn_ed4e7_x(ef_addr32 a0, ef_addr32 a1) { return parse_format_flags(a0, a1); }
void guest_fn_39204_w(void) { redraw_screen_39204(); }
void guest_fn_68a28_w(void) { nop_68a28(); }
uint16_t guest_fn_9ddfc_n(uint32_t a0) { return call_9de08_9ddfc(a0); }
void guest_fn_c4167_x(void) { renderer_finish_queue_c4167(); }
void guest_fn_d86e0_x(uint32_t a0, uint32_t a1) { draw_horizon_d86e0(a0, a1); }
void guest_fn_1001c(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2, ef_addr32 a3, ef_addr32 a4, ef_addr32 a5, ef_addr32 a6, ef_addr32 a7, ef_addr32 a8, uint32_t a9) {
    (void)load_campaign_variables_1001c((uint32_t *)ef_guest_memory_ptr(a0), a1,
                                        (uint32_t *)ef_guest_memory_ptr(a2), a3, a4, a5, a6,
                                        (uint8_t *)ef_guest_memory_ptr(a7), a8, a9);
}
void guest_fn_15a14_x(uint32_t a0, int16_t a1, int16_t a2, ef_addr32 a3) { draw_prop_text_15a14(a0, a1, a2, a3); }
void guest_fn_73ec_x(uint32_t a0, uint32_t a1) { handle_unit_contact_73ec(a0, a1); }
uint32_t guest_fn_79ff0(uint32_t a0) { draw_menu_box_79ff0(a0); return 0; }
void guest_fn_8b7e8_x(void) { scan_ui_record_files_8b7e8(); }
uint32_t guest_fn_8bad4_x(uint32_t a0, uint32_t a1) { load_effect_list_8bad4(a0, a1); return 0; }
void guest_fn_9e0c4(int32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) { (void)render_page_9e0c4(a0, a1, a2, a3); }
void guest_fn_a00e8_x(void) { age_record_chain_a00e8(); }
void guest_fn_a0174_x(ef_addr32 a0) { advance_object_vectors_a0174(a0); }
uint32_t guest_fn_a1a40_key(ef_addr32 a0) { return lookup_name_value_a1a40(a0); }
void guest_fn_a3f74_x(uint32_t a0, uint32_t a1) { append_packet_a3f74(ef_guest_address(a0), a1); }
void guest_fn_bc570_x(ef_addr32 a0, uint32_t a1, ef_addr32 a2) { list_insert_head(a0, a1, a2); }
void guest_fn_d290_w(void) { (void)fill_completion_events_d290(); }
void guest_fn_d5fa8_x(ef_addr32 a0, ef_addr32 a1) { call_103778_if_enabled(a0, a1); }
void guest_fn_d68c_x(void) { build_war_replay_events_d68c(); }
int32_t guest_fn_e3908_w(int32_t a0) { return find_word_backwards_e3908(a0); }
void guest_fn_e393c_w(void) { stream_saved_tables_e393c(); }
void guest_fn_e5db4_x(uint32_t a0, int16_t a1, int16_t a2, ef_addr32 a3) { draw_clipped_text_e5db4(a0, a1, a2, a3); }
void guest_fn_e605c_x(uint32_t a0, int16_t a1, int16_t a2, ef_addr32 a3) { draw_clipped_text_e605c(a0, a1, a2, a3); }
void guest_fn_f314(ef_addr32 a0, uint32_t a1) { (void)parse_component_record_f314(a0, a1); }
uint8_t guest_fn_f60_x(uint32_t a0) { return random_modulo(a0); }
void guest_fn_10677c(uint32_t a0, uint32_t a1) { (void)set_field_10677c(a0, a1); }
void guest_fn_10a9c_x(int32_t a0, int32_t a1, int32_t a2) { record_node_result_10a9c(a0, a1, a2); }
void guest_fn_1a3cc_x(void) { step_demo_script_1a3cc(); }
void guest_fn_1a47c_x(void) { dispatch_pending_key_1a47c(); }
void guest_fn_1abbc_x(void) { try_fire_selected_weapon_1abbc(); }
void guest_fn_1c16c_x(void) { pack_key_state_bits_1c16c(); }
void guest_fn_1c3d0_x(void) { latch_input_state_1c3d0(); }
void guest_fn_1c780_x(void) { dispatch_flight_input_1c780(); }
void guest_fn_1cd90_x(void) { adjust_level_1cd90(); }
void guest_fn_1cfd8_x(void) { adjust_view_1cfd8(); }
uint32_t guest_fn_2fbc4_r(ef_addr32 a0) { set_general_view_2fbc4(a0); return 0; }
uint16_t guest_fn_39548_x(ef_addr32 a0, uint32_t a1, int32_t a2) { return classify_view_sample_39548(a0, a1, a2); }
uint8_t guest_fn_4904c_x(void) { return get_byte_4904c(); }
void guest_fn_53270_x(void) { update_frame_time_53270(); }
void guest_fn_5331c_x(void) { refresh_tactical_indicator(); }
void guest_fn_57820(ef_addr32 a0) { format_event_message_57820(ef_guest_address(a0)); }
void guest_fn_5e658_w(void) { reset_unit_counter(); }
void guest_fn_5ea64_w(void) { reset_range_5ea64(); }
void guest_fn_6a538_x(ef_addr32 a0, ef_addr32 a1, int32_t a2) { mul_object_matrix_transpose_vector(a0, a1, a2); }
uint32_t guest_fn_741f0(ef_addr32 a0) { report_tactical_object_action(a0); return 0; }
void guest_fn_78848(void) { draw_entry_list_78848(); }
void guest_fn_791e0_x(void) { record_flight_snapshot_791e0(); }
void guest_fn_7957c_x(void) { load_saved_flight_7957c(); }
void guest_fn_7e8c0_w(uint32_t a0) { (void)skip_time_7e8c0(a0); }
void guest_fn_7eccc_w(void) { wait_target_count_7eccc(); }
void guest_fn_8516c_x(int32_t a0) { advance_grid_clock_point_8516c(a0); }
void guest_fn_86920_w(void) { (void)reset_ui_panel_selection(); }
ef_addr32 guest_fn_879c4_x(void) { return rotate_ui_record_ring(); }
uint32_t guest_fn_90438_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { return scan_external_scene_weapons(a0, a1, a2, a3, a4); }
void guest_fn_90828_w(void) { update_ticker_90828(); }
void guest_fn_92ffc_w(void) { step_list_92ffc(); }
void guest_fn_957c8_w(uint32_t a0) { lookup_entry_957c8(a0); }
void guest_fn_975f0_x(ef_addr32 a0) { (void)step_scene_script_975f0(a0); }
uint32_t guest_fn_9783c_ret_x(ef_addr32 a0, uint32_t a1) { return reset_record_range(a0, a1); }
void guest_fn_a1d00_w(int32_t a0) { select_page_a1d00(a0); }
int32_t guest_fn_b39ec_q(int32_t a0, int32_t a1, int32_t a2) { return approx_distance3_b39ec(a0, a1, a2); }
void guest_fn_c34cc(ef_addr32 a0) { (void)start_driver_c34cc(a0); }
uint16_t guest_fn_cc1ec_x(uint32_t a0, uint32_t a1, uint32_t a2) { return group_flag_zero_cc1ec(a0, a1, a2); }
void guest_fn_cd20c_w(uint32_t a0) { (void)script_store_step_cd20c(a0); }
void guest_fn_cd2e8(int32_t a0) { (void)add_progress_cd2e8(a0); }
uint16_t guest_fn_d13ac_w(ef_addr32 a0) { return angle_d13ac(a0); }
void guest_fn_d605c_x(uint32_t a0, uint32_t a1, uint32_t a2) { forward_trace_call_d605c(a0, a1, a2); }
void guest_fn_d6340_x(uint32_t a, uint32_t b, uint32_t c) { build_curve_tables_d6340(a, b, c); }
uint64_t guest_fn_d9b30_w(void) { return probe_service_d9b30(); }
void guest_fn_d9ba0_w(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) { (void)query_device_d9ba0(a0, a1, a2, a3, a4, a5); }
uint32_t guest_fn_e6684_x(ef_addr32 a0, int32_t a1, int32_t a2, int32_t a3) { return partition_records_e6684(a0, a1, a2, a3); }
void guest_fn_eaf80_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) { draw_glyph_6x5_eaf80(a0, a1, a2, a3); }
void guest_fn_efe8(ef_addr32 a0) { (void)read_record_efe8(a0); }
uint32_t guest_fn_f8248_x(void) { return elapsed_centiseconds(); }
uint32_t guest_fn_106718_t(uint32_t a0, uint32_t a1, uint32_t a2) { set_range_106718(a0, a1, a2); return 0; }
uint32_t guest_fn_106740_t(uint32_t a0, uint32_t a1, uint32_t a2) { set_pair_106740(a0, a1, a2); return 0; }
uint32_t EF_CDECL guest_fn_106938_t(uint32_t a0, uint32_t a1) { return exchange_callback_106938(a0, a1); }
void guest_fn_109440_w(void) { run_pair_109440(); }
void guest_fn_109a80_w(void) { normalise_globals_109a80(); }
void guest_fn_109b20_w(void) { integrate_angular_rates_109b20(); }
void guest_fn_17754_w(void) { update_trigger_hold_17754(); }
void guest_fn_2afcc_x(int32_t a0, uint32_t a1) { detach_grid_link_on_mode_change(a0, a1); }
void guest_fn_2b634_x(int32_t a0) { copy_grid_link_position(a0); }
void guest_fn_2b95c_x(int32_t a0) { enable_grid_slot_state(a0); }
double guest_fn_2bab0_x(ef_addr32 a0, int32_t a1) { return grid_distance_to_point(a0, a1); }
double guest_fn_2bae0_x(ef_addr32 a0, int32_t a1) { return scaled_grid_distance_to_point(a0, a1); }
uint8_t guest_fn_3a268_x(uint32_t a0) { return cell_changed_3a268(a0); }
void guest_fn_47764_x(int32_t a0, uint32_t a1, int32_t a2, uint32_t a3, uint32_t a4) { queue_message_47764(a0, a1, a2, a3, a4); }
uint8_t guest_fn_5ca88_ret_x(ef_addr32 a0, ef_addr32 a1) { return (uint8_t)project_position_5ca88(a0, a1); }
uint32_t guest_fn_7b7d8_w(void) { return draw_marker_line_7b7d8(); }
void guest_fn_819b0_x(void) { update_player_controls_819b0(); }
uint8_t guest_fn_85bc8_x(ef_addr32 a0) { return classify_cell_85bc8(a0); }
void guest_fn_86720_w(void) { sum_slot_weights_86720(); }
double guest_fn_8a6d4_x(void) { return player_weapon_range_8a6d4(); }
void guest_fn_8ca24_w(ef_addr32 a0, int32_t a1) { init_weapon_slots_8ca24(a0, a1); }
void guest_fn_8cae8_w(ef_addr32 a0) { reset_slot_entries_8cae8(a0); }
void guest_fn_955c0_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { setup_camera_955c0(a0, a1, a2, a3, a4); }
void guest_fn_95704_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { setup_external_view_95704(a0, a1, a2, a3, a4); }
void guest_fn_9e094(int32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { (void)run_with_hook_9e094(a0, a1, a2, a3, a4); }
void guest_fn_c4105_x(void) { reset_view_c4105(); }
uint32_t guest_fn_cf960_x(ef_addr32 a0, int32_t a1, int32_t a2) { return point_in_triangle_cf960(a0, a1, a2); }
void guest_fn_d0b68_q(uint32_t a0) { init_bounds_d0b68(a0); }
void guest_fn_d0dbc_q(uint32_t a0, uint32_t a1) { update_scene_angle_second(a0, a1); }
void guest_fn_d0fb8_q(uint32_t a0, uint32_t a1) { update_scene_angle_third(a0, a1); }
void guest_fn_d6090_w(void) { integrate_attitude_d6090(); }
void guest_fn_d9cb4(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2) { (void)read_device_angles_d9cb4(a0, a1, a2); }
uint32_t guest_fn_decde_x(uint32_t a0, uint32_t a1, uint32_t a2) { return find_first_decde(a0, a1, a2); }
uint32_t guest_fn_decfb_x(uint32_t a0) { return find_next_decfb(a0); }
void guest_fn_e3170_w(uint32_t a0, uint32_t a1) { read_resource_e3170(a0, a1); }
void guest_fn_e330c_w(uint32_t a0, uint32_t a1, uint32_t a2) { decode_run_literal_e330c(a0, a1, a2); }
void guest_fn_e4340_w(void) { save_flight_e4340(); }
void guest_fn_e6990_w(void) { update_air_data_e6990(); }
double guest_fn_e86f7_x(double a0) { return floor_e86f7(a0); }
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
void guest_fn_11d20_x(int32_t a0, int32_t a1) { set_runtime_slot_flag(a0, a1); }
void guest_fn_11e7c_x(int32_t a0) { draw_button_11e7c(a0); }
uint32_t guest_fn_11f4d8_w(uint32_t a0) { return trig_full_circle_11f4d8(a0); }
void guest_fn_12140_x(void) { refresh_all_runtime_slots(); }
void guest_fn_65a88_x(void) { select_next_target_65a88(); }
void guest_fn_65c1c_x(void) { pick_nearest_unit_65c1c(); }
void guest_fn_65d24_x(void) { next_target_65d24(); }
uint32_t guest_fn_7b16c_x(uint32_t a0, uint32_t a1, uint32_t a2) { return cell_distance_at_7b16c(a0, a1, a2); }
void guest_fn_7eec4_w(void) { reset_menu_7eec4(); }
uint16_t guest_fn_85d00_w(int32_t a0) { return next_weapon_slot_85d00(a0); }
void guest_fn_86110_x(void) { update_player_weapon_86110(); }
void guest_fn_b39ec(uint32_t a0, uint32_t a1, uint32_t a2) { (void)approx_distance3_b39ec(a0, a1, a2); }
void guest_fn_10682c(uint32_t a0, uint32_t a1) { (void)set_field_10682c(a0, a1); }
double guest_fn_11af14_x(double a0) { return sqrt_branch_11af14(a0); }
double guest_fn_11b5a8_x(ef_addr32 a0, ef_addr32 a1, ef_addr32 a2, ef_addr32 a3, double a4, double a5) { return profile_term_11b5a8(a0, a1, a2, a3, a4, a5); }
void guest_fn_2e04_x(void) { select_aid_group_2e04(); }
uint8_t guest_fn_2e910_x(uint32_t a0, uint32_t a1) { return grid_event_matches(a0, a1); }
void guest_fn_545b8_x(int32_t a0, uint32_t a1) { send_grid_marker_packet(a0, a1); }
void guest_fn_56f0c_x(int32_t a0, uint32_t a1) { send_object_state_packet(a0, a1); }
void guest_fn_73d50_w(int32_t a0) { store_fixed_point_state_73d50(a0); }
void guest_fn_87a20_x(ef_addr32 a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10) { init_unit_record_87a20(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void guest_fn_87db8_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9) { create_unit_87db8(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
double guest_fn_b427c_x(double a0) { return abs_double_b427c(a0); }
uint32_t guest_fn_cd2e8_ret(int32_t a0) { return add_progress_cd2e8(a0); }
double guest_fn_dc1e9_st(double a0, double a1) { return atan2_dc1e9(a0, a1); }
double guest_fn_deb1a_x(double a0) { return asin_deb1a(a0); }
void guest_fn_119f88_x(ef_addr32 a0, double a1, double a2, int32_t a3) { wheel_force_119f88(a0, a1, a2, a3); }
double guest_fn_11b540_x(double a0) { return scaled_call_11b540(a0); }
void guest_fn_16e60_x(uint32_t a0, uint32_t a1) { resolve_flight_duel_16e60(a0, a1); }
void guest_fn_913dc(uint32_t a0, uint32_t a1) { (void)step_view_transition_913dc(a0, a1); }
int32_t guest_fn_a312c_w(uint32_t a0) { return find_session_entry_a312c(a0); }
void guest_fn_2479c_x(int32_t a0, int32_t a1, uint32_t a2) { (void)register_view_target_2479c(a0, a1, a2); }
uint8_t guest_fn_6ae30_x(int32_t a0) { return indexed_object_has_grid_link(a0); }
uint8_t guest_fn_6e320_w(uint32_t a0, uint32_t a1) { return forward_table_entry_6e320(a0, a1); }
void guest_fn_6eaf4_w(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, double a4) { (void)a0; (void)a1; (void)a2; (void)a3; compute_turn_rate_6eaf4(a4); }
void guest_fn_7bc0(int32_t a0, uint32_t a1) { (void)pick_roster_slot_7bc0(a0, a1); }
void guest_fn_24f24_x(void) { update_speed_demand_24f24(); }
void guest_fn_24f94_x(void) { update_bank_demand_24f94(); }
void guest_fn_2541c_x(int32_t a0, uint32_t a1) { set_indexed_object_mode(a0, a1); }
double guest_fn_6a5f0_x(int32_t a0, int32_t a1) { return indexed_object_distance(a0, a1); }
int16_t check_special_object_grid_link(int16_t a0) { return advance_to_nearby_object_6aa70(a0); }
/* The alias lists EAX, EBX, EDX: the word index arrives second, the value third. */
void copy_navigation_record(ef_addr32 a0, ef_addr32 a1) { (void)copy_string_9d749(a0, a1); }
void dispatch_indexed_object_event(int16_t a0, int16_t a1, int32_t a2, int32_t a3, int32_t a4) { draw_object_entries_46168(a0, a1, a2, a3, a4); }
uint8_t dispatch_object_grid_link(int16_t a0, int16_t a1) { return assign_unit_object_6abac(a0, a1); }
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
void guest_fn_6b54c(ef_addr32 a0) { (void)lower_object_limit(a0); }
void guest_fn_10e4dd_s(uint32_t a0, uint32_t a1, uint32_t a2) { (void)eval_binary_record_10e4dd(a0, a1, a2); }
ef_addr32 guest_fn_b3f58_id(uint32_t a0) { return lookup_id_b3f58(a0); }
void guest_fn_d1f88_x(void) { set_resource_addresses_d1f88(); }
void guest_fn_c8c78_si(ef_addr32 a0, uint32_t a1) { render_vertex_list_c8c78(a0, a1); }
void guest_fn_1ff0c_x(int32_t a0, int32_t a1, int32_t a2) { draw_fuel_gauges_1ff0c(a0, a1, a2); }
void guest_fn_2065c_x(int32_t a0, int32_t a1, int32_t a2, int32_t a3, uint32_t a4) { draw_engine_gauge_2065c(a0, a1, a2, a3, a4); }
void guest_fn_387e0_x(uint32_t a0, uint32_t a1) { draw_dial_387e0(a0, a1); }
void guest_fn_38be8_x(uint32_t a0, int32_t a1, int32_t a2) { draw_framed_panel_38be8(a0, a1, a2); }
void guest_fn_7ac74_w(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { draw_tile_window_7ac74(a0, a1, a2, a3, a4); }
double guest_fn_9d72c_x(double a0) { return truncate_9d72c(a0); }
uint8_t guest_fn_15c0ea_x(uint32_t a0, uint32_t a1, uint32_t a2, ef_addr32 a3) { return rotate_project_15c0ea(a0, a1, a2, a3); }
void guest_fn_59420_w(uint32_t a0, uint32_t a1, uint32_t a2) { draw_tactical_coordinates(a0, a1, a2); }
void guest_fn_59adc_w(void) { draw_tactical_readout_59adc(); }
void guest_fn_5c9d4_x(uint32_t a0, uint32_t a1) { draw_cursor_ticks_5c9d4(a0, a1); }
uint8_t guest_fn_5cb1c_x(uint32_t a0, int32_t a1, int32_t a2, int32_t a3) { return (uint8_t)project_position_5cb1c(a0, a1, a2, a3); }
void guest_fn_5d080_w(uint32_t a0) { draw_bearing_marker_5d080(a0); }
void guest_fn_5d48c_w(int32_t a0, int32_t a1) { draw_diamond_5d48c(a0, a1); }
void guest_fn_5dbc8_x(int32_t a0, int32_t a1) { draw_tactical_cross(a0, a1); }
void guest_fn_84e3c_x(uint32_t a0, uint32_t a1, uint32_t a2) { fetch_entry_pair_84e3c(a0, a1, a2); }
int32_t guest_fn_86f7c_b(int32_t a0, uint32_t a1, int32_t a2) { return query_projected_object_position(a0, a1, a2); }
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
    return record_term_2ccf0((uint16_t)index, aircraft, a, b);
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
/* 0x440f4 reads ESI only for selectors above 5; the _s form passes it. */
void guest_fn_440f4_x(uint32_t a, int32_t x, int32_t y, uint32_t w, uint32_t s0, uint32_t s1)
{
    draw_table_sprite_440f4(a, (uint32_t)x, (uint32_t)y, w, 0u, s0, s1);
}
void guest_fn_440f4_s(uint32_t sel, int32_t x, int32_t y, uint32_t w, ef_addr32 sprite, uint32_t s0,
                      uint32_t s1)
{
    draw_table_sprite_440f4(sel, (uint32_t)x, (uint32_t)y, w, sprite, s0, s1);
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
    draw_table_sprite_440f4(a, (uint32_t)x, (uint32_t)y, w, 0u, s0, s1);
    return ca620_cx;
}

/* 0xdc334 takes only its two stack arguments; the C body lists the
 * unused entry registers first. */
void guest_mode_36_hook(uint32_t first, uint32_t second)
{
    set_view_shift_dc334(first, second);
}

uint32_t guest_fn_106708_t(uint32_t sample) { return get_state_106708(sample); }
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
    rescale_dialog_widgets_35de0(scale);
}

void guest_fn_c9734(uint32_t colour, uint32_t y, uint32_t x, int32_t start, int32_t end,
                    uint32_t y_radius, uint32_t x_radius)
{
    draw_indexed_arc_c9734(colour, y, x, (uint32_t)start, (uint32_t)end, y_radius, x_radius);
}
