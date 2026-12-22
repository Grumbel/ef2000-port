/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_ABI_H
#define EF_ABI_H

#include "ef_types.h"
uint8_t clip_line_to_viewport(ef_addr32 endpoints);
#ifdef __WATCOMC__
void clip_line_to_viewport_fd518(ef_addr32 endpoints);
#pragma aux clip_line_to_viewport_fd518 parm [esi] modify exact [eax ebx ecx edx ebp]
#endif

ef_addr32 draw_byte_mask_11dab0(ef_addr32 bitmap);
#if defined(__WATCOMC__)
#pragma aux draw_byte_mask_11dab0 parm [eax] value [eax] modify exact [eax]
#endif

void dispatch_flight_input_1c780(void);
void update_player_controls_819b0(void);
#ifdef __WATCOMC__
#pragma aux update_player_controls_819b0 parm [] modify exact [eax]
#endif

void dispatch_midi_event_1123a4(ef_addr32 sequence, uint32_t status,
                               uint32_t data1, int32_t value, uint32_t use_override);
#ifdef __WATCOMC__
#pragma aux dispatch_midi_event_1123a4 parm caller [] modify [eax ebx ecx edx]
#endif

void initialize_key_bindings_1a580(void);
#ifdef __WATCOMC__
#pragma aux initialize_key_bindings_1a580 parm [] modify exact [eax]
#endif

/* Original GUI callback implementations used by the hybrid thunks. */
void finish_enemy_selection_7ccdc(void); /* 0x7ccdc */
void close_simulator_7d2f8(void); /* 0x7d2f8 */
void open_simulator_parameters_7c770(void); /* 0x7c770 */
void select_arcade_level_494c(void); /* 0x494c */
void select_kots_team_4f18(void); /* 0x4f18 */
#ifdef __WATCOMC__
#pragma aux select_kots_team_4f18 parm [] modify exact [eax]
#endif
void initialize_campaign_5630(void); /* 0x5630 */
void load_saved_campaign_bfcc(void); /* 0xbfcc */
void exit_campaign_b1e0(void); /* 0xb1e0 */
uint32_t open_directplay_settings_98bec(void); /* 0x98bec */
#ifdef __WATCOMC__
#pragma aux open_directplay_settings_98bec parm [] value [eax] modify exact [eax]
#endif

/* Named original implementations used by the map and menu callbacks. */
void adjust_route_view_4dcd8(ef_addr32 widget); /* 0x4dcd8 */
void update_route_summary_4ec70(void); /* 0x4ec70 */
void mpToggleIcons(void); /* 0x4eec0, route_summary.c */
void route_fuel_4f0d4(void); /* 0x4f0d4, route_summary.c */
void open_hiscores_a870(ef_addr32 map); /* 0xa870 EAX, float_helpers5.c */
void generate_gui_help_4595c(ef_addr32 widget); /* 0x4595c */
void present_frame_c9fc4(void); /* 0xc9fc4 */
uint8_t hiscore_load_41fc(void); /* 0x41fc */
uint8_t hiscore_save_42a4(void); /* 0x42a4 */
void hiscore_refresh_display_40dc(ef_addr32 window); /* 0x40dc */
void hiscore_generate_defaults_4050(void); /* 0x4050 */
int16_t hiscore_insert_433c(ef_addr32 name); /* 0x433c */

/* Game entry path from the SHA-pinned original, recovered from instruction
 * flow. These C interfaces are not yet Watcom splice-verified. */
int32_t ascii_stricmp_9d524(ef_addr32 left, ef_addr32 right);
uint32_t strlen_ds(ef_addr32 s); /* 0xb1b8b EAX */
uint32_t count_filtered_node_matches(uint8_t kind, ef_addr32 list_addr, ef_addr32 aux); /* 0xb0850 AL/EBX/EDX */
uint32_t count_positive_filtered_node_matches(uint8_t kind, ef_addr32 list_addr, ef_addr32 aux); /* 0xb0954 AL/EBX/EDX */
ef_addr32 allocate_weighted_node_records(ef_addr32 list_addr, ef_addr32 count_addr); /* 0xb0018 EAX/EDX */
int32_t guest_fn_b39ec_q(int32_t a, int32_t b, int32_t c); /* 0xb39ec EAX/EDX/EBX */
int32_t position_delta_metric(ef_addr32 position); /* 0x23760 EAX */
void mul_object_matrix_vector(ef_addr32 out, ef_addr32 vec, int16_t unit); /* 0x6a4c4 EAX/EDX/BX */
void mul_object_matrix_transpose_vector(ef_addr32 vec, ef_addr32 out, int16_t unit); /* 0x6a538 EAX/EDX/BX */
uint32_t list_has_matching_node(ef_addr32 head_addr, uint8_t a, uint8_t b); /* 0xb0208 EAX/DL/BL */
uint32_t candidate_game_main(uint32_t argc, ef_addr32 argv);
void guest_fn_8b2d8(void); /* 0x8b2d8: unresolved playvideo reset path */
void guest_fn_8b39c(void); /* 0x8b39c: unresolved TACTCOM init */
void tactcom_prefix_8b39c(ef_addr32 frame); /* bounded 0x8b39c..0x8b52d */
void tactcom_after_input_8b47c(void); /* conditional devices and final mode */
void guest_tactcom_unbound_service_8b47c(uint32_t address);
void guest_tactcom_low_memory_8b417(ef_addr32 required, ef_addr32 missing);
uint32_t guest_tactcom_file_probe_8b45a(ef_addr32 path);
void guest_tactcom_missing_resource_8b464(ef_addr32 message);
void guest_tactcom_post_options_boundary_8b477(void);
void build_localized_path_9cf2c(ef_addr32 frame, ef_addr32 name);
uint32_t size_localized_file_9cf74(ef_addr32 name);
uint8_t load_localized_file_9cfa4(ef_addr32 name, ef_addr32 dest);
/* Probe helpers with explicit guest-memory scratch; not guest entries. */
uint32_t size_localized_file_in_frame(ef_addr32 name, ef_addr32 frame);
uint32_t load_localized_file_in_frame(ef_addr32 name, ef_addr32 dest,
                                      ef_addr32 frame);
void guest_fn_ea470(uint32_t mode); /* 0xea470: unresolved in main path */
void clump_load(ef_addr32 descriptor); /* 0xea270 EAX */
uint32_t main_control_loop(int32_t argc, ef_addr32 argv); /* 0xaaee8 EAX/EDX */
ef_addr32 find_assignment_e874b(ef_addr32 text, uint32_t character); /* 0xe874b EAX/EDX */
int32_t put_environment_f4347(ef_addr32 assignment); /* 0xf4347 EAX */
void dispatch_menu_state_a9e70(void); /* 0xa9e70 */
void guest_fn_ea270(ef_addr32 descriptor); /* 0xea270: clump loader */
uint32_t guest_fn_aaee8(uint32_t argc, ef_addr32 argv); /* 0xaaee8 */

/* Batch 089: recovered callback entries below have reviewed guest ABIs.
 * The legacy host hook remains declared for existing host models. */
uint32_t gui_guest_call_089(uint32_t entry, uint32_t eax, uint32_t edx);
void gui_kots_init_4b54(ef_addr32 widget);
/* Recovered frontend_warning.c entries use confirmed guest ABIs. */
void gui_campaign_warning_ok_4b1a4(void);
ef_addr32 gui_draw_fuel_bar_50638(void);
/* Recovered type_actions.c entries use confirmed guest widget ABI. */
void gui_type2_click_5089c(ef_addr32 widget);
void gui_type3_click_508fc(ef_addr32 widget);
void gui_type4_click_5095c(ef_addr32 widget);
/* Recovered assignment_actions.c entries use confirmed guest ABIs. */
void gui_previous_assignment_4d9cc(void);
void gui_make_assignment_4da2c(void);
void gui_view_assignment_4da90(void);
void gui_show_summary_info_84ddc(ef_addr32 widget);
/* EAX is an identity input/output so C preserves the original accumulator. */
uint32_t env_clouds_da2b0(uint32_t preserved_eax);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux env_clouds_da2b0 parm [eax] value [eax] modify []
#endif
/* Recovered credits_gate.c entries: no inputs, original guest ABI. */
void gui_open_credits_37260(void);
void gui_new_socket_37254(void);

/* Batch 088: eight original environment commands and twelve GUI callbacks.
 * Hooks are host-only boundaries for unresolved original guest calls. */
void env_normal_dbdd0(void);
uint32_t env_spacecorr_dbe5c(uint32_t eax);
uint32_t env_rings_dbe80(uint32_t eax);
uint32_t env_moon_dbeac(uint32_t eax);
void env_inferno_dbedc(void);
void env_shield_dbee4(void);
void env_city_dbeec(void);
uint32_t env_day_dbef8(uint32_t eax);
void env_day_flag_dbf24(void);
void env_unknown_game_type_dbf2c(void);

void gui_mainloop_4318(ef_addr32 widget);
void gui_change_difficulty_4cf4(ef_addr32 widget);
void gui_change_mode_a960(ef_addr32 widget);
void gui_zoom_map_a974(ef_addr32 widget);
void gui_close_target_view_b574(ef_addr32 widget);
void gui_click_pilot1_bde8(void);
void gpwOpenDebrief(ef_addr32 widget); /* 0xbe38 */
void gui_click_pilot2_be48(ef_addr32 widget);
void gui_click_pilot3_be8c(ef_addr32 widget);
void gui_click_pilot4_bed8(ef_addr32 widget);
void gui_save_conflict_bf24(ef_addr32 widget);
void gui_show_debrief_c838(void);
uint32_t gui_alter_size_ca40(uint32_t eax);

/* Batch 087: 15 original damage/environment parameter readers. The parser
 * hook represents the untouched guest sscanf, not a confirmed Watcom ABI. */
uint32_t environment_scan_value_087(ef_addr32 source, ef_addr32 format,
                                    ef_addr32 output); /* 0xdf26f */
uint32_t env_craft_hit_water_db95c(void); /* 0xdb95c */
uint32_t env_craft_hit_ground_db9a8(void); /* 0xdb9a8 */
uint32_t env_cannon_hit_concrete_db9f4(void); /* 0xdb9f4 */
uint32_t env_missile_hit_dba40(void); /* 0xdba40 */
uint32_t env_cannon_hit_water_dba8c(void); /* 0xdba8c */
uint32_t env_cannon_hit_ground_dbad8(void); /* 0xdbad8 */
uint32_t env_missile_hit_concrete_dbb24(void); /* 0xdbb24 */
uint32_t env_bomb_hit_dbb70(void); /* 0xdbb70 */
uint32_t env_missile_hit_water_dbbbc(void); /* 0xdbbbc */
uint32_t env_missile_hit_ground_dbc08(void); /* 0xdbc08 */
uint32_t env_bomb_hit_concrete_dbc54(void); /* 0xdbc54 */
uint32_t env_craft_hit_building_dbca0(void); /* 0xdbca0 */
uint32_t env_bomb_hit_water_dbcec(void); /* 0xdbcec */
uint32_t env_bomb_hit_ground_dbd38(void); /* 0xdbd38 */
uint32_t env_depth_fade_dbd84(void); /* 0xdbd84 */
void env_unfix_horizon_db8a8(void);
uint32_t env_load_horizon_db8b0(uint32_t eax);
void env_corridor_dbe28(void);
uint32_t env_planet2_dbe30(uint32_t eax);
void env_space_dbe54(void);

/* Batch 086 multiplayer configuration and network UI callbacks. The call
 * hooks describe unresolved guest callees; they are NOT the guest Watcom ABI.
 * The parser and formatter hooks represent the original stack-local output
 * buffers, which are not addressable in the independent host RAM model. */
uint32_t net_ui_guest_call_086(uint32_t entry, uint32_t eax,
                              uint32_t edx, uint32_t ebx);
int net_ui_parse_decimal_086(ef_addr32 text, uint32_t format,
                            int32_t *result);
ef_addr32 net_ui_format_option_086(uint32_t format, uint32_t value);
void net_new_baud_335c0(ef_addr32 widget);
void net_new_parity_3361c(void);
void net_new_fifo_len_336c0(void);
void net_open_ipx_settings_336f0(void);
void net_new_number_33720(ef_addr32 widget);
void net_new_pt_33738(ef_addr32 widget);
void net_open_loops_form_33ad8(ef_addr32 widget);
void net_new_init_string_33760(ef_addr32 widget);
void net_open_modem_status_337ac(ef_addr32 widget);
void net_new_port_337c4(void);
void net_directplay_game_selected_341d8(ef_addr32 widget);
void net_start_arcade_34480(void);
void net_new_channel_344a0(void);
void net_new_end_string_345d4(void);
void net_open_loops_347ac(ef_addr32 widget);
void net_main_loop_349ec(ef_addr32 widget);
void net_open_initialise_35128(void);
void net_open_rx_status_35e68(ef_addr32 widget);
void net_set_nonentry_flag_35e90(ef_addr32 widget);
void net_new_type_35eb8(ef_addr32 widget);

/* Batch 085 named campaign/aircraft GUI callbacks. This is a host-model
 * register hook, not a confirmed Watcom splice ABI. */
uint32_t gc_ui_guest_call_085(uint32_t entry, uint32_t eax, uint32_t edx);
uint32_t gpw_ui_guest_call_085(uint32_t entry, uint32_t eax, uint32_t edx);
void gc_set_difficulty_40e50(void);
void gc_start_new_campaign_40ebc(void);
uint32_t gc_performance_yes_40ec4(uint32_t eax);
int32_t gc_performance_no_40ed0(ef_addr32 widget);
void gc_load_old_campaign_40ee4(void);
void gc_loadfile_accepted_40f18(void);
void gc_init_main_menu_40f64(void);
void gc_set_campaign_difficulty_40f9c(void);
void gpw_plane_side_on_68f40(void);
void gpw_plane_underneath_68f6c(void);
void gpw_plane_angled_68f98(void);
void gpw_use_defaults_68fbc(void);
void gpw_place_missile_68fe0(void);
void gpw_set_clear_missile_6931c(void);
void gpw_set_clear_all_missiles_69338(void);
uint32_t gpw_check_hit_pylon_69354(void);
void gpw_show_current_69914(void);
void gpw_turn_y_plane_69920(ef_addr32 widget);
void gpw_arcade_accepted_69978(ef_addr32 widget);
void gpw_open_big_current_weapon_699d4(ef_addr32 widget);

/* Mission-planning GUI callback entries (batch 084). Guest UI callees are
 * explicit register-call hooks; no guest splice ABI is claimed yet. */
void mp_zoom_in_map_4bc40(ef_addr32 widget);
void mp_redraw_map_4bec0(void);
void mp_map_select_4bef0(void);
void mp_cycle_map_4c610(void);
void mp_ewr_coverage_4c638(void);
void mp_toggle_flags_4c66c(void);
void mp_clear_wp_route_4dae8(void);
void mp_redraw_wp_heights_4e768(void);
uint32_t mp_inc_speed_4eb78(void);
void mp_dec_speed_4ec14(void);
void mp_mission_1_click_4ec44(void);
void mp_click_v8_okay_4f2f8(void);
void mp_warning_ok_click_4f36c(void);
void mp_return_to_campaign_505e4(void);
void mp_no_quit_50604(void);
void mp_miss_plan_task_50750(void);
void mp_set_role_507f4(void);
void mp_set_ac_type_5080c(void);
void mp_change_mode_50c2c(ef_addr32 widget);
void mp_redraw_target_view_50c40(ef_addr32 widget);

/* Renderer depth queue and endianness helpers, original entries c3fd4..c53cf.
 * The queue routines preserve guest-memory state, including the patched
 * branch displacement at c41c4. */
void renderer_partial_quicksort_c3fd4(int32_t low, int32_t high);
void renderer_insertion_sort_c409c(void);
void renderer_finish_queue_c4167(void);
void renderer_enqueue_c41b0(uint16_t key);
void renderer_frame_callback_c4167(ef_addr32 callback);
uint16_t renderer_write_special_word_c5369(ef_addr32 cursor);
uint16_t renderer_swap_word_c5384(ef_addr32 cursor);
uint16_t renderer_index_biased_c53b4(ef_addr32 cursor);
uint16_t renderer_index_absolute_c53cf(ef_addr32 cursor);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux renderer_write_special_word_c5369 parm [ebx] value [ax] modify [eax ebx]
#pragma aux renderer_swap_word_c5384 parm [ebx] value [ax] modify [eax ebx]
#pragma aux renderer_index_biased_c53b4 parm [ebx] value [ax] modify [eax ebx]
#pragma aux renderer_index_absolute_c53cf parm [ebx] value [ax] modify [eax ebx]
#pragma aux renderer_partial_quicksort_c3fd4 parm caller [] modify [eax ebx ecx edi]
#pragma aux renderer_insertion_sort_c409c parm [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux renderer_finish_queue_c4167 parm [] modify []
#pragma aux renderer_enqueue_c41b0 parm [eax] modify [eax ebx ecx]
#endif

/* Buffered Huffman and two-stream decoders. */
void refill_ra_state(ef_addr32 *source, int32_t *remaining);
uint32_t bitstream_decode_extended_fa16e(uint8_t *buffer,
                                          ef_addr32 *source, int32_t *remaining);
#ifdef __WATCOMC__
uint64_t refill_ra_bitstream(uint32_t accumulator);
#pragma aux refill_ra_bitstream parm [eax] value [edx eax] modify exact [eax edx esi]
uint64_t decode_ra_literal_run(uint32_t accumulator, uint32_t remaining, ef_addr32 source);
#pragma aux decode_ra_literal_run parm [eax] [edx] [esi] \
    value [edx eax] modify exact [eax ebx ecx edx esi]
uint64_t decode_ra_match_distance(uint32_t accumulator, uint32_t remaining, ef_addr32 source);
#pragma aux decode_ra_match_distance parm [eax] [edx] [esi] \
    value [edx eax] modify exact [eax ebx edx esi]
uint64_t decode_huffman_symbol_fa16e(uint32_t accumulator, uint32_t remaining,
                                     ef_addr32 source);
#pragma aux decode_huffman_symbol_fa16e parm [eax] [edx] [esi] \
    value [edx eax] modify exact [eax ebx ecx edx esi]
uint16_t decompress_rj_stream(ef_addr32 destination, ef_addr32 packed);
#pragma aux decompress_rj_stream parm routine [] value [ax] modify exact [eax ecx]
uint32_t decompress_ra_stream(uint32_t handle, ef_addr32 destination);
#pragma aux decompress_ra_stream parm routine [] value [eax] modify exact [eax]
uint32_t guest_fn_fa2e4_x(ef_addr32 source, uint32_t count);
#pragma aux guest_fn_fa2e4_x parm [esi] [edx] value [eax] modify exact [eax ebx ecx esi]
uint64_t decode_ra_table_fa251(uint32_t accumulator, uint32_t remaining,
                               ef_addr32 source, ef_addr32 branches,
                               ef_addr32 symbols);
#pragma aux decode_ra_table_fa251 parm [eax] [edx] [esi] [edi] [ebx] \
    value [edx eax] modify exact [eax ebx ecx edx esi edi]
#else
void bitstream_decode_pair_streams_fa251(uint8_t *buffer,
                                        ef_addr32 *source, int32_t *remaining,
                                        ef_addr32 out_a, ef_addr32 out_b);
#endif

/* BE graphics stream / video driver entry points with injected guest calls. */
void renderer_normalize_scene_c4db4(ef_addr32 scene);
void renderer_viewport_five_c8ccc(uint16_t a, uint16_t b, uint16_t c,
                                 uint16_t d, uint16_t e);
void renderer_viewport_six_e7a34(uint16_t a, uint16_t b, uint16_t c,
                                uint16_t d, uint16_t e, uint16_t f);
void restart_modem_if_carrier_e0bcc(void); /* 0xe0bcc */
#ifdef __WATCOMC__
#pragma aux restart_modem_if_carrier_e0bcc parm [] modify exact [eax]
#endif
void EF_CDECL convert_dig_output_buffer_117a0f(ef_addr32 driver, uint32_t buffer);
void dig_output_converter_host(ef_addr32 target, uint32_t ebx,
                                    uint32_t ecx, uint32_t esi, uint32_t edi);

/* Distinct threaded renderer opcode entries (the interpreters remain guest). */
void renderer_toggle_opcode_a_c547f(uint32_t index);
void renderer_reset_opcode_a_c549e(uint32_t index);
void renderer_toggle_opcode_b_c54b7(uint32_t index);
void renderer_reset_opcode_b_c54d6(uint32_t index);

/* DOS INT 21 register-block adapter. */
void dos_int21_register_gate(void); /* 0x9c5bb */
uint32_t wait_display_retrace_1112ed(uint32_t count); /* 0x1112ed */
#ifdef __WATCOMC__
#pragma aux wait_display_retrace_1112ed parm caller [] value [eax] modify exact [eax ecx edx]
#endif
void dos_int2f_register_gate(void); /* 0x9c5e5 */
void dpmi_int31_register_gate(void); /* 0x9c5eb */
uint64_t dos_call_2502_348(uint32_t vector); /* 0x348 */
int32_t install_x32_fpe_hook_81c(void); /* 0x81c */
uint32_t dos_regblock_int21_11f287(ef_addr32 regs, ef_addr32 environment);
uint8_t dos_dispatch_int21_11f287(uint32_t *a, uint32_t *b, uint32_t *c,
                                  uint32_t *d, uint32_t *s, uint32_t *i);
void dos_status_bridge_11f287(uint32_t context, uint32_t carry_mask); /* 0x1101e3 */
#ifdef __WATCOMC__
#pragma aux install_x32_fpe_hook_81c value [eax] modify exact [eax]
#pragma aux dos_call_2502_348 parm [eax] value [edx eax] modify exact [eax edx]
#pragma aux dos_regblock_int21_11f287 parm [eax] [edx] value [eax] modify exact [eax edx]
#pragma aux dos_status_bridge_11f287 parm [eax] [edx] modify exact [eax]
#endif

/* Parser and tactical-activity helpers, host drafts pending guest proof. */
uint32_t mirror_reference_state(void); /* 0x37294 */
void show_campaign_briefing_357ec(ef_addr32 root); /* 0x357ec EAX */
void normalize_script_line_endings(ef_addr32 text); /* 0x3cc28 */
void append_tactical_ring_event(int16_t x, int16_t y, uint8_t code); /* 0x41f64 AX/DX/BL */
void copy_next_text_line(void); /* 0x50ca4 */
uint32_t count_matching_activity_slots(ef_addr32 object); /* 0x5aa10 EAX */
uint8_t active_unit_record_contains(int16_t index); /* 0x62548 AX -> AL */
uint16_t next_round_robin_record(void); /* 0x631bc -> AX */
void clear_runtime_transient_counters(void); /* 0x79524 */

/* Caller-side state and coordinate wrappers; all remain host drafts. */
double convert_signed_short_scale(int16_t value); /* 0x53308 AX -> ST0 */
uint8_t grid_clock_reaches_reference(int32_t row); /* 0x855c8 full EAX -> AL */
void refresh_object_child_slot(ef_addr32 object); /* 0x88100 EAX */
uint8_t first_nonignored_activity_slot(int16_t object); /* 0x860c0 AX -> AL */
uint16_t advance_panel_strip(void); /* 0x80abc -> AX */
void transform_child_coordinates(ef_addr32 object, ef_addr32 output); /* 0x88c80 EAX/EDX */
void transform_signed_angle_pair(ef_addr32 object, ef_addr32 output_a,
                                 ef_addr32 output_b); /* 0x88d4c EAX/EDX/EBX */

/* UI dispatcher cluster, original entry points 0x7fbec..0x80400. */
void ui_dispatch_indexed_control(uint8_t code, int32_t index,
                                  int32_t value, int32_t extra); /* 0x7fbec */
void ui_initialize_releases(void); /* 0x7fe18 */
void ui_finalize_releases(void); /* 0x7fe4c */
void ui_release_all_controls(void); /* 0x7fe8c */
void ui_release_matching_control(uint16_t code); /* 0x802ac */
void ui_reset_active_panel(void); /* 0x803c4 */
void ui_reset_panel_and_release(void); /* 0x80400 */
void ui_emit_selected_message(void); /* 0x42548 */
void mpClickMap(void); /* 0x4c33c */

/* Original helper call interfaces, retained as guest dependencies. */
void ui_control_activate(uint32_t index); /* 0xd7490, EAX */
void ui_control_release(uint32_t index); /* 0xd74d0, EAX */
void ui_control_deactivate(uint32_t index); /* 0xd7530, EAX */
void ui_control_update(uint32_t arg_a, uint32_t arg_d,
                       uint32_t arg_b, uint32_t arg_c); /* 0xd7158, EAX/EDX/EBX/ECX */
void ui_reset_panel_memory(ef_addr32 address); /* 0xd6ffc, EAX */
void ui_report_out_of_range(int32_t index); /* 0x132a74 indirect call */
void ui_show_message(ef_addr32 address); /* 0xa6018, tailcall */

/* Packet writers, two status formatters and guest-side panel refresh. */
void send_packet_15(int16_t ax, int16_t dx, uint8_t tag, uint32_t value,
                    uint32_t stack_a, uint32_t stack_b); /* 0x548a4, ret 8 */
void send_packet_41(int16_t dx, int16_t bx, uint8_t code,
                    uint16_t stack_index); /* 0x55b44, ret 4 */
void send_packet_2b(int16_t ax, int16_t dx, int16_t bx); /* 0x56974 */
void write_ui_status_flags_a(ef_addr32 destination); /* 0x82790 EAX */
void write_ui_status_flags_b(ef_addr32 destination); /* 0x827d0 EAX */
void write_ui_status_float(ef_addr32 destination); /* 0x82bd4 EAX */
void draw_tactical_item_mode(ef_addr32 item); /* 0x59484 EAX */
void refresh_tactical_indicator(void); /* 0x5331c */

/* Original guest sinks for status formatting and tactical drawing. */
void EF_CDECL format_ui_status_pair(ef_addr32 destination, ef_addr32 format,
                           uint32_t first, uint32_t second); /* 0xa4342 */
void EF_CDECL format_ui_status_float(ef_addr32 destination, ef_addr32 format,
                            double value); /* 0xa4342 */
int32_t EF_CDECL draw_tactical_mode_item(uint32_t mode, ef_addr32 item); /* 0x48c34 */
void read_tactical_indicator_callback(void); /* indirect 0x15bab8 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* call dword ptr ds:[0x15bab8]; an out-of-line thunk would need a prologue that corrupts the tail jump. */
#pragma aux read_tactical_indicator_callback = 0xff 0x15 0xb8 0xba 0x15 0x00 parm [] modify [eax ebx ecx edx esi edi ebp]
#endif

/* Runtime record and tactical display operations, separate original sinks. */
void EF_CDECL draw_tactical_coordinate_marker(uint8_t mark, uint32_t mode,
                                     int32_t x, int32_t y, uint32_t aux); /* 0x48bb0 */
int32_t draw_tactical_item_metric(ef_addr32 item); /* 0x594a4 EAX */
void draw_tactical_coordinates(int16_t x, int16_t y, uint32_t aux); /* 0x59420 AX/DX/EBX */
void update_position_bin(void); /* 0x66ac8 */
void report_tactical_object_action(ef_addr32 object); /* 0x741f0 EAX */
void notify_tactical_action(int32_t index, uint32_t action); /* 0x9e508 EAX/EDX */
ef_addr32 build_status_description(ef_addr32 suffix); /* 0x7a3b0 EAX */
void guest_string_copy(ef_addr32 dest, ef_addr32 src); /* 0x9d749 EAX/EDX */
void guest_string_append(ef_addr32 dest, ef_addr32 src); /* 0x9ca57 EAX/EDX */
void scatter_scene_records_89164(ef_addr32 source);
void refresh_record_selection(ef_addr32 record); /* 0x87970 EAX */
uint32_t original_record_selection_check(ef_addr32 record); /* 0x866e0 EAX */
ef_addr32 rotate_ui_record_ring(void); /* 0x879c4 */
void initialize_ui_record_ring(ef_addr32 head); /* 0x878c8 EAX */
void reset_ui_record_pool(void); /* 0x8f5f4 */

/* UI string, tactical and record caller wrappers. Guest sinks are original. */
void send_packet_2c(uint8_t a, uint8_t d, uint8_t b, uint8_t c,
                    uint8_t stack_code); /* 0x577ac AL/DL/BL/CL, ret 4 */
void guest_packet_after_send(const uint8_t *packet); /* 0x57820 EAX */
void draw_tactical_cross(int16_t x, int16_t y); /* 0x5dbc8 AX/DX */
void draw_tactical_line(int32_t y1, int32_t x1, int32_t y2,
                        int32_t x2, uint32_t marker); /* 0xc8ccc cdecl */
#ifdef __WATCOMC__
/* Watcom's default register convention would pass y1..x2 in registers; the
 * original 0xc8ccc takes five stack arguments and pops them itself. */
#define draw_tactical_line guest_fn_c8ccc_x
#endif
void update_ui_record_from_template(int16_t index, ef_addr32 record); /* 0x80d40 AX/EDX */
ef_addr32 lookup_ui_record_template(ef_addr32 table, int32_t index); /* 0x80d20 EAX/EDX */
void update_ui_composite(void); /* 0x84370 */
void compose_ui_relative_vector(ef_addr32 base, uint32_t d,
                                uint32_t b, uint32_t c); /* 0x83708 */
uint32_t ui_record_current_is_active(ef_addr32 record); /* 0x866e0 EAX */
void ui_report_missing_record(ef_addr32 message); /* indirect 0x132a74 */
void update_object_with_link(ef_addr32 object, ef_addr32 link); /* 0x8be54 EAX/EDX */
void guest_object_unlink_if_current(ef_addr32 object, ef_addr32 link); /* 0x8f5d8 */
void guest_object_install_link(ef_addr32 object, ef_addr32 link); /* 0x90924 */
void compact_ui_fragment(ef_addr32 string); /* 0x82dd0 EAX */
ef_addr32 find_matching_ui_fragment(ef_addr32 list, ef_addr32 needle); /* 0x82e00 EAX/EDX */
ef_addr32 next_ui_fragment(ef_addr32 string); /* 0x82da4 EAX */
uint32_t guest_string_length(ef_addr32 string); /* 0xb1b8b EAX */
int32_t guest_prefix_compare(ef_addr32 a, ef_addr32 b,
                             uint32_t length); /* 0xe5c03 EAX/EDX/EBX */

/* Further small UI and object-state functions and their original sinks. */
uint8_t ui_point_near_reference(int32_t x, int32_t y); /* 0x83294 EAX/EDX */
int32_t guest_ui_distance_metric(int32_t dx, int32_t dy); /* 0xb3988 EAX/EDX */
void guest_prepare_ui_vector(ef_addr32 base, uint32_t d,
                             uint32_t b, uint32_t c); /* 0x83200 */
uint8_t initialize_ui_component(void); /* 0x84514 -> AL=0 */
void guest_copy_ui_component(ef_addr32 dest, ef_addr32 src,
                             uint32_t length); /* 0xdc832 EAX/EDX/EBX */
void recalculate_object_temporarily(ef_addr32 object); /* 0x89924 EAX */
void step_flight_object_8a318(ef_addr32 object); /* 0x8a318 EAX */
#define guest_recalculate_object step_flight_object_8a318
void update_object_remove_link(ef_addr32 object, ef_addr32 link); /* 0x8be3c EAX/EDX */
void guest_object_prepare_unlink(ef_addr32 object, ef_addr32 link); /* 0x8f3f4 */
void guest_object_apply_unlink(ef_addr32 object, ef_addr32 link); /* 0x90880 */
ef_addr32 select_validated_ui_record(ef_addr32 owner); /* 0x8b650 EAX */
void prepare_navigation_component(ef_addr32 object, ef_addr32 predicate); /* 0x92254 EAX/EDX */
void guest_prepare_navigation_component(ef_addr32 buffer, ef_addr32 predicate,
                                       ef_addr32 object); /* 0xdc91c EAX/EDX/EBX */

/* Command-file parser and six-field record decoder; source is the game's
 * global 0x1976b0 buffer, token scratch is 0x197abe (both guest RAM). */
void release_parser_buffers(void); /* 0xe710 */
void initialize_parser_records(void); /* 0xe7dc */
uint32_t read_parser_token(void); /* 0xe89c -> EAX length */
uint32_t read_parser_decimal(void); /* 0xe980 -> EAX guest conversion result */
int32_t read_parser_integer(void); /* 0xe95c -> EAX or -1 for empty */
ef_addr32 duplicate_parser_token(void); /* 0xe990 -> EAX allocated text */
uint32_t read_parser_enum(void); /* 0xe9bc -> EAX enum index */
uint32_t read_parser_six_field_record(ef_addr32 destination); /* 0xee5c EAX -> EAX=1 */
uint32_t read_parser_enum_two_families(void); /* 0xea0c -> EAX 0..3 */
uint32_t read_parser_enum_30_names(void); /* 0xeaf8 -> EAX index */
uint32_t read_parser_enum_39_names(void); /* 0xeb48 -> EAX index */
uint32_t read_parser_enum_18_names(void); /* 0xeb9c -> EAX index */
uint32_t read_parser_enum_27_names(void); /* 0xebec -> EAX index */
uint32_t read_parser_enum_106_names(void); /* 0xec8c -> EAX index */
uint32_t read_parser_enum_10_names(void); /* 0xece0 -> EAX index */
uint32_t read_parser_enum_19_names(void); /* 0xed30 -> EAX index */
uint8_t read_parser_line(void); /* 0xe810 -> AL first byte of line */
void release_secondary_parser_text(void); /* 0xf8f8 */
uint32_t read_parser_text_record(ef_addr32 record); /* 0xfe4c EAX -> EAX=1 */
uint8_t guest_parser_next_character(void); /* 0xe774 -> AL */
void guest_parser_line_overflow(ef_addr32 message); /* [0x132a74], one stack arg */

/* Small runtime state, clock, packed-coordinate and word-pair helpers. */
void copy_runtime_input_state(ef_addr32 word_a, ef_addr32 word_b,
                              ef_addr32 byte_c); /* 0xd530 EAX/EDX/EBX */
uint32_t sample_runtime_tick(void); /* 0x10640 -> EAX */
int32_t advance_runtime_tick(void); /* 0x1065c -> EAX >=2 */
uint32_t guest_read_runtime_tick(void); /* [0x15b620] -> EAX */
void pack_runtime_position(int16_t heading, int32_t x,
                           int32_t y, uint8_t code); /* 0x106b0 AX/EDX/ECX/stack, ret4 */
void transform_runtime_word_pair(uint16_t mode, ef_addr32 a,
                                 ef_addr32 b); /* 0x10f28 AX/EDX/EBX */

/* Indexed control and event/dialog wrappers. */
uint32_t encode_runtime_segment_offset(ef_addr32 pointer); /* 0x604 EAX -> EAX */
void reinitialize_runtime_slots(void); /* 0x12160 */
uint8_t read_runtime_slot_flag(int16_t subindex, int16_t group); /* 0x121cc AX/DX -> AL */
void initialize_runtime_probe_latch(void); /* 0x121f0 */
void guest_invoke_runtime_slot(ef_addr32 callback); /* indirect record+25 */
void guest_refresh_runtime_slot(int16_t index); /* 0x11e7c EAX */
void guest_query_runtime_pair(uint32_t *first, uint32_t *second); /* 0xce02c EAX/EDX */
void refresh_all_event_slots(void); /* 0x14ef4 */
void guest_refresh_event_slot(int16_t index); /* 0x14d58 EAX */
void dispatch_two_object_events(ef_addr32 object, int16_t index); /* 0x1d5cc EAX/DX */
void guest_dispatch_object_event_optional(ef_addr32 object, int16_t index); /* 0x55dac */
void guest_dispatch_object_event_required(ef_addr32 object, int16_t index); /* 0x1d5f4 */
void launch_campaign_from_planner_4fe50(void);
void update_dialog_bindings(ef_addr32 first, ef_addr32 second); /* 0x4f314 EAX/EDX */
uint32_t flush_active_dialog_slots(void); /* 0x4f6bc */
ef_addr32 guest_select_dialog_widget(ef_addr32 root, ef_addr32 name); /* 0xa78bc */
void guest_bind_dialog_widget(ef_addr32 widget, ef_addr32 source); /* 0xa7588 */
void guest_emit_dialog_flag(uint8_t flag); /* 0xa4cb4 AL */
void guest_destroy_named_dialog(ef_addr32 dialog); /* 0xac9a0 */

/* Unrecovered original conversion/allocation/diagnostic interfaces. */
void guest_release_parser_buffer(ef_addr32 buffer); /* 0xcc768 EAX */
uint32_t guest_convert_parser_decimal(ef_addr32 text); /* 0xcc76d EAX */
int32_t guest_convert_parser_integer(ef_addr32 text); /* 0x9d4cd EAX */
ef_addr32 guest_allocate_parser_text(uint32_t bytes, ef_addr32 source); /* [0x121ebc] */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* call dword ptr ds:[0x121ebc] with bytes in EAX and source in EDX. */
#pragma aux guest_allocate_parser_text = 0xff 0x15 0xbc 0x1e 0x12 0x00 parm [eax] [edx] value [eax] modify [eax ebx ecx edx esi edi ebp]
#endif
int32_t guest_compare_parser_token(ef_addr32 token, ef_addr32 candidate); /* 0xa4380 */
void guest_report_parser_enum_error(ef_addr32 format, ef_addr32 token,
                                    uint32_t context); /* [0x132a74], cdecl */

/* Short clock, tactical state and coordinate helpers (host drafts). */
uint8_t reference_clock_reaches(ef_addr32 guest_clock); /* 0x40820 EAX -> AL */
uint32_t command_code_is_group_1b(uint8_t code); /* 0x41da4 AL -> EAX */
uint8_t update_tactical_text_entry_48e7c(void); /* 0x48e7c */
#ifdef __WATCOMC__
#pragma aux update_tactical_text_entry_48e7c value [al] modify exact [eax]
#endif
void clear_tactical_accumulators(void); /* 0x49054 */
void reset_tactical_slots(void); /* 0x4d8f4 */
void advance_first_tactical_status(void); /* 0x4dc98 */
void count_external_grid_markers(void); /* 0x544c0 */
uint8_t position_within_tactical_bounds(int16_t x, int16_t y); /* 0x5cb9c AX/DX -> AL */
void sample_active_coordinates(ef_addr32 destination); /* 0x5f1ec EAX */

/* Arithmetic, grid, UI-list and strip helpers (host drafts). */
int32_t clock_words_to_seconds(ef_addr32 clock); /* 0x40774 EAX -> EAX */
uint8_t tactical_lookup_contains(uint8_t code); /* 0x50a1c AL -> AL */
uint8_t clock_triplet_is_present(ef_addr32 clock); /* 0x85144 EAX -> AL */
void decrement_grid_activity(int16_t row); /* 0x85358 AX */
uint32_t reset_ui_panel_selection(void); /* 0x86920 returns EAX=5 */
ef_addr32 find_ui_linked_tag(uint8_t tag, int16_t value); /* 0x87f9c AL/DX -> EAX */
ef_addr32 mark_ui_links_by_slot(int16_t slot); /* 0x8d0e0 AX -> EAX */
int32_t clear_panel_strip(int16_t slot); /* 0x809bc AX -> EAX */

/* The game generally uses Watcom register calling, but individual signatures
 * must be confirmed from callers before adding #pragma aux definitions here.
 * See symbols/signatures.tsv and docs/decompilation-plan.md §3.5. */

/* 0x000432c: no arguments, only AL observed as output (two callers). */
uint8_t hiscore_qualifies(void);

/* 0x000263e0: no arguments or register return; preserves all GPRs. */
void reset_spatial_slot_count(void);

/* 0x000263ec: inputs AX/DX/BL; no observed register return. */
void append_spatial_slot(int16_t x, int16_t y, uint8_t tag);

/* 0x0006a1b4: input AX (signed), output full EAX guest address. */
ef_addr32 lookup_indexed_object(int16_t index);

/* 0x0007489c: AX signed index, EAX pointer/zero; increments a diagnostic
 * counter on every call, including rejected indices. */
ef_addr32 lookup_filtered_indexed_object(int16_t index);

/* Original filtered-lookup wrappers, signed AX input; no return consumed. */
void set_indexed_object_activation(int16_t index);    /* 0x0006a354 */
void clear_indexed_object_activation(int16_t index);  /* 0x0006a378 */
void set_indexed_object_state(int16_t index); /* 0x0006a394 */
void clear_indexed_object_state(int16_t index); /* 0x0006a3d0 */

/* World grid / indexed-object state: drafted only, not guest verified. */
uint8_t grid_slot_matches_object(int16_t index); /* 0x0002b884: AL result */
void set_grid_slot_event(int16_t cell, uint8_t value); /* 0x0002b910: AX,DL */
void enable_grid_slot_state(int16_t cell); /* 0x0002b95c: AX */
void enable_grid_slot_activation(int16_t cell); /* 0x0002ba14: AX */
void set_indexed_object_mode(int16_t index, uint8_t mode); /* 0x0002541c: AX,DL */

/* These are original guest dependencies. Calls are typed from the specific
 * original call sites, not independent recovered implementations. */
uint8_t check_current_object_relation(void); /* 0x00023800, AL */
void update_object_mode_239ac(void); /* 0x239ac */
void run_attack_stage_25c98(uint8_t side); /* 0x25c98, AL */
void update_engine_thrust_119be0(void); /* 0x119be0 */
void save_flight_e4340(void); /* 0xe4340 */
void update_lift_and_drag_6c92c(void); /* 0x6c92c */
void integrate_ai_attitude_71cb8(void); /* 0x71cb8 */
void adjust_view_1cfd8(void); /* 0x1cfd8 */
void move_flight_2ced4(int16_t index, double dt); /* 0x2ced4, AX + stack double, ret 8 */
#ifdef __WATCOMC__
#pragma aux move_flight_2ced4 parm routine [eax]
#endif
void track_flight_2c778(int16_t index); /* 0x2c778, AX */
void run_break_stage_257d0(uint8_t side); /* 0x257d0, AL */
void update_bank_demand_24f94(void); /* 0x24f94 */
void update_speed_demand_24f24(void); /* 0x24f24 */
void update_steering_24f08(void); /* 0x24f08 */
void dispatch_indexed_object_event(int16_t index, int16_t event,
                                    int32_t aux_b, int32_t aux_c,
                                    int32_t stack_arg); /* 0x00046168, ret 4 */
void process_object_state_29(ef_addr32 object); /* 0x0002a168 */
void process_object_state_30(ef_addr32 object); /* 0x0002a1c4 */
void sync_current_object_slot(void); /* 0x000238a0 */

/* Second world-grid batch: signed AX row inputs unless stated otherwise. */
void link_grid_cell(int16_t cell, int16_t neighbor); /* 0x0002b558: AX,DX */
uint8_t grid_has_active_link(int16_t cell); /* 0x0002beb0: AL result */
uint8_t grid_has_object_mode(int16_t cell, uint8_t mode); /* 0x0002bf08: AX,DL; AL */
uint8_t grid_is_current_or_external(int16_t cell); /* 0x0002dba4: AL */
void reset_grid_cell_state(int16_t cell); /* 0x0002e030 */
void select_scene_child_target_270d0(int16_t scene_index, uint8_t child_index);
uint8_t grid_event_matches(uint8_t code, uint8_t mode); /* 0x0002e910: AL,DL; AL */

/* Unrecovered original dependencies, typed at these particular call sites. */
void set_grid_link_state(int16_t cell, int16_t mode); /* 0x0002b1f4 AX, DL */
#ifdef __WATCOMC__
#pragma aux set_grid_link_state parm [eax] [edx] modify exact [eax edx gs]
#endif
uint8_t external_grid_link_matches(int16_t cell, uint8_t external_index); /* 0x0002db64 */
void reset_grid_cell_derived(int16_t cell); /* 0x0002e08c */
void update_grid_visual_state(int16_t cell); /* 0x00054c10 */

/* Grid helper cluster: signed AX row inputs; DX or DL as noted. */
void detach_grid_link_on_mode_change(int16_t cell, uint8_t next_mode); /* 0x0002afcc AX,DL */
void link_external_grid_cell(int16_t cell, int16_t node); /* 0x0002b5c0 AX,DX */
void copy_grid_link_position(int16_t cell); /* 0x0002b634, now recovered */
void refresh_external_grid_position(int16_t cell); /* 0x0002b690 */
void recompute_grid_limit(int16_t cell); /* 0x0002e08c */

/* Grid adjacency, relationship, category and visibility helpers. The x87
 * distance models still require guest differential precision checks. */
void recycle_oldest_grid_node(void); /* 0x0002a934, no arguments */
int16_t find_grid_neighbor_with_detail(int16_t cell); /* 0x0002bbd0, AX -> AX */
double grid_cell_distance(int16_t first, int16_t second); /* 0x0002bb3c, AX/DX -> ST0 */
double grid_neighbor_distance(int16_t cell); /* 0x0002bc3c, AX -> ST0 */
uint8_t grid_has_cross_object_relation(int16_t cell); /* 0x0002c0ec, AX -> AL */
void refresh_grid_category(int16_t cell); /* 0x0002da54, AX */
uint8_t grid_is_visible_from_reference(int16_t cell); /* 0x0002dce0, AX -> AL */

/* Object geometry and limit helpers (drafted, not guest-spliced). */
uint8_t object_kind_is_eligible(uint8_t kind); /* 0x6b3d0, AL -> AL */
double object_type_limit(ef_addr32 object); /* 0x6b4ac, EAX -> ST0 */
uint8_t lower_object_limit(ef_addr32 object); /* 0x6b54c, EAX -> AL */
void reset_object_limit(int16_t object); /* 0x6b58c, AX */
double object_speed_from_clock(ef_addr32 a, ef_addr32 b, ef_addr32 clock); /* 0x6b5a8, EAX/EDX/EBX -> ST0 */
double indexed_object_distance(int16_t a, int16_t b); /* 0x6a5f0, AX/DX -> ST0 */
void report_escort_contact_7030(ef_addr32 source, ef_addr32 contact);
double grid_distance_to_point(ef_addr32 point, int16_t cell); /* 0x2bab0, EAX/DX -> ST0 */
double scaled_grid_distance_to_point(ef_addr32 point, int16_t cell); /* 0x2bae0, EAX/DX -> ST0 */

/* Drafted 0x2949c: AX object, DL feature, AL slot/20; signed-code quirk. */
uint8_t query_indexed_object_feature(int16_t object, uint8_t code);

/* Linked scene-node helpers (0x90000 region). */
uint8_t scene_node_is_registered(ef_addr32 node); /* 0x90050, EAX -> AL */
void clear_scene_node_children(int16_t index); /* 0x90074, AX */
void dispatch_scene_node_event(int16_t index, int16_t event, uint8_t code); /* 0x900c0, AX/BX/DL */
int32_t scan_external_scene_weapons(uint32_t unused, int32_t x, int32_t scale,
                                    int32_t z, int16_t weapon); /* 0x90438 */
void visit_all_scene_nodes(void); /* 0x901ec, no arguments */
ef_addr32 next_scene_node(ef_addr32 node); /* 0x9065c, EAX -> EAX */
uint8_t scene_node_has_active_children(int16_t index); /* 0x906b4, AX -> AL */
ef_addr32 next_scene_node_with_active_children(ef_addr32 node); /* 0x907f0, EAX -> EAX */

/* 0x8ffe8: signed AX scene-node slot, recovered in scene_indexed.c. */
ef_addr32 lookup_scene_node(int16_t index);
void steer_formation_member_38284(int16_t index); /* 0x38284 AX */
void notify_scene_owner(int16_t index); /* 0x3739c, signed AX */
void visit_scene_node_standard(ef_addr32 node); /* 0x9021c */
void visit_scene_node_extended(ef_addr32 node); /* 0x90378 */

/* State/angle and query helpers surrounding 0x9125c..0x91c97. */
int16_t scene_lookup_named_word(int32_t key); /* 0x9125c, full EAX then AX -> AX */
int32_t scene_metric_remaining(void); /* 0x91298, no arguments, EAX */
uint8_t scene_metric_reaches_threshold(int32_t ignored, int32_t threshold); /* 0x918f0, EAX/EDX -> AL */
void set_scene_input_triplet(int32_t x, int32_t y, int32_t z); /* 0x91910, EAX/EDX/EBX */
void set_scene_angles(int16_t x, int16_t y, int16_t z); /* 0x9195c, AX/DX/BX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux set_scene_angles parm [eax] [edx] [ebx] modify [eax edx ebx]
#endif
void request_scene_pair(int32_t left, int32_t right); /* 0x91acc, EAX/EDX */
void clear_scene_event_counters(void); /* 0x91c20 */
void record_scene_event(int32_t packed_event); /* 0x91c48, EAX */

/* Calls into original game/runtime; independent implementations not recovered. */
ef_addr32 find_scene_named_entry(int16_t key, ef_addr32 group); /* 0xa1a90, EAX/EDX */
int32_t evaluate_scene_metric(int32_t initial, ef_addr32 right, ef_addr32 left); /* 0x7b16c, EAX/EDX/EBX */
void configure_scene_angles(int16_t z, int16_t y, int16_t x); /* 0xc4654, stack args */
void perform_scene_pair_request(int16_t left, int16_t right); /* 0x91afc, AX/DX */
void scene_event_callback(void); /* 0x86920, original side effects */

/* Indexed scene / object-link queries and mutations. */
uint32_t classify_object_percentage(uint8_t percentage); /* 0x75620, AL -> full EAX */
uint8_t object_uses_secondary_grid(int16_t index); /* 0x7574c, AX -> AL */
void reset_object_link_controls(void); /* 0x75c84 */
void attach_object_link_child(ef_addr32 parent, int16_t child, uint8_t slot); /* 0x76b30, EAX/BX/DL */
void configure_navigation_record(ef_addr32 source); /* 0x78aa8, EAX */
uint8_t indexed_object_has_grid_link(int16_t index); /* 0x6ae30, AX -> AL */
void clear_paired_object_marks(int16_t index); /* 0x68c18, AX */

/* Guest-only dependencies of the above helpers, not recovered C functions. */
void copy_navigation_record(ef_addr32 target, ef_addr32 source); /* 0x9d749, EAX/EDX */
int16_t check_special_object_grid_link(int16_t index); /* 0x6aa70, AX -> AX */
uint8_t dispatch_object_grid_link(int16_t index, int16_t linked); /* 0x6abac, AX/EDX -> AL */

/* Buffer cursor / planar lookup and indexed-object identity helpers. */
void check_buffer_capacity(void); /* 0x7a480, no inputs */
void buffer_write_word(int16_t value); /* 0x7a584, AX */
int32_t buffer_read_word(void); /* 0x7a5a0, EAX signed */
ef_addr32 select_plane_source(int32_t mode); /* 0x7aac0, EAX */
uint32_t read_plane_cell(int32_t mode, int32_t row, int32_t column); /* 0x7b2f4, EAX/EDX/EBX -> EAX */
uint8_t indexed_object_is_canonical(ef_addr32 object); /* 0x8c09c, EAX -> AL */
ef_addr32 indexed_object_direct_slot(int16_t slot); /* 0x8c0bc, AX -> EAX; unguarded */
void request_scene_refresh(void); /* 0x95018 */
void report_buffer_capacity_exceeded(ef_addr32 message); /* original indirect call via 0x132a74 */

/* Scene controls, selectors and packed angle record. */
void configure_scene_feature(int16_t index); /* 0x8f620, AX */
void set_secondary_object_byte(uint8_t value); /* 0x8bf00, AL */
uint8_t scene_gate_allows(int32_t value); /* 0x8bf1c, EAX -> AL */
void configure_scene_angle_triplet(int16_t first, int16_t second, int16_t third); /* 0x91d9c, AX/DX/BX */
/* Calls made by 0x91d9c; original implementations remain guest-only. */
void initialize_scene_angle_record(ef_addr32 record); /* 0xd0b68 */
void update_scene_angle_first(ef_addr32 record, uint16_t value); /* 0xd0ebc */
void update_scene_angle_second(ef_addr32 record, uint16_t value); /* 0xd0dbc */
void update_scene_angle_third(ef_addr32 record, uint16_t value); /* 0xd0fb8 */

/* Three-component x87 helpers: signed dwords, double-precision guest RAM.
 * Host C results are provisional until x87 extended-precision replay. */
void subtract_scene_vectors(ef_addr32 output, ef_addr32 subtract, ef_addr32 from); /* 0x88d30, EAX/EDX/EBX */
void convert_scene_scalar(ef_addr32 source, ef_addr32 output); /* 0x88d84, EAX/EDX */
void convert_scene_vector(ef_addr32 source, ef_addr32 output); /* 0x88c54, EAX/EDX */
void convert_navigation_vector(ef_addr32 source, ef_addr32 output); /* 0x8fa58, EAX/EDX */

/* Link resolution and short state-setting functions. */
ef_addr32 resolve_link_pointer(int16_t index, ef_addr32 candidate); /* 0x38658, AX/EDX -> EAX */
ef_addr32 refresh_link_pointer(ef_addr32 reference); /* 0x3856c, EAX -> EAX */
void store_runtime_control_word(uint32_t value); /* 0x3cd64, EAX */
void setup_level_3cfc0(ef_addr32 scenery); /* 0x3cfc0 */
void set_runtime_phase_five(void); /* 0x3dcc0 */
void initialize_mode_limits(void); /* 0x58d24 */
void reset_unit_counter(void); /* 0x5e658 */
uint32_t copy_active_buffer_pointer(void); /* 0x7a428, EAX */
uint32_t set_control_mode_a(uint8_t value); /* 0x7eea0, AL -> EAX zero-extended */
uint32_t set_control_mode_b(uint8_t value); /* 0x810d0, AL -> EAX zero-extended */
uint32_t set_control_mode_c(uint8_t value); /* 0x810f4, AL -> EAX zero-extended */

/* Binary command-packet emission through guest helper 0xa3f74. */
void emit_command_packet(const uint8_t *bytes, uint32_t size); /* 0x000a3f74 guest-only entry, EAX/EDX */
void send_object_state_packet(int16_t index, uint8_t value); /* 0x56f0c, AX/DL */
void send_object_code_39(int16_t index); /* 0x57140, AX */
void send_object_code_3a(int16_t index); /* 0x57198, AX */
void send_object_code_4a(int16_t index); /* 0x57684, AX */
void send_object_code_4b(int16_t index); /* 0x576b4, AX */
void send_object_code_4c(int16_t index); /* 0x576e4, AX */
void send_grid_marker_packet(int16_t index, uint8_t value); /* 0x545b8, AX/DL */
void send_grid_marker_short_packet(int16_t index); /* 0x546c0, AX */

/* Original dependencies at 0x2dc84/0x2dbf8; no separately confirmed ABIs. */
uint8_t grid_reference_distance_matches(int16_t cell); /* 0x0002dc84 */
uint8_t grid_external_distance_matches(int16_t cell, uint8_t probe); /* 0x0002dbf8 */

/* Marker packet wrappers and grid-row marker store. */
void send_command_1d(void); /* 0x545e4 */
void send_marker_packet_26(void); /* 0x54600 */
void send_marker_packet_1e(void); /* 0x54624 */
void send_command_1f(void); /* 0x54648 */
void send_word_byte_packet_24(int16_t value, uint8_t flag); /* 0x54664 AX/DL */
void send_marker_packet_1b(void); /* 0x54e5c */
void commit_marker_selection(ef_addr32 record); /* 0x54e9c EAX */
void apply_marker_to_grid_row(ef_addr32 record); /* 0x550b0 EAX */

void send_two_word_packet_4f(uint16_t first, uint16_t second); /* 0x55760 AX/DX */
void send_two_word_byte_packet_42(uint16_t first, uint16_t second, uint8_t flag); /* 0x55bd0 AX/DX/BL */
void clear_scene_word_latches(void); /* 0x56004 */
void send_dword_marker_packet_2a(uint32_t value); /* 0x561bc EAX */
void send_marker_word_packet_30(void); /* 0x56d40 */
void clear_activity_record_flag(ef_addr32 record); /* 0x55860 EAX */
void forward_marker_matched_record(ef_addr32 record); /* 0x561e4 EAX */
void notify_if_scene_pair(ef_addr32 record); /* 0x56954 EAX */
void guest_refresh_activity_records(void); /* 0x544c0 */
void guest_apply_marker_update(uint32_t value, uint8_t flag); /* 0x562d8 EAX/DL */
uint32_t guest_query_scene_pair(uint8_t selector, int32_t high); /* 0x87f9c EAX/EDX */
void guest_notify_scene_pair(ef_addr32 object); /* 0x878c8 EAX */

void send_byte_word_byte_packet_3e(uint8_t first, uint16_t second, uint8_t third); /* 0x571f0 AL/DX/BL */
void send_two_word_byte_packet_3b(uint16_t first, uint16_t second, uint8_t flag); /* 0x5728c AX/DX/BL */
void send_word_byte_packet_3d(uint16_t value, uint8_t flag); /* 0x57348 AX/DL */
void send_two_word_packet_40(uint16_t first, uint16_t second); /* 0x575fc AX/DX */
void send_word_packet_2e(uint16_t value); /* 0x57650 AX */
void bump_counter_19b960(ef_addr32 record); /* 0x576a4 EAX */
void bump_counter_19b96c(ef_addr32 record); /* 0x576d4 EAX */
void bump_counter_19b966(ef_addr32 record); /* 0x57704 EAX */
void set_mode_limits_4_5(void); /* 0x58d04 */
void set_mode_limits_8_10(void); /* 0x58d44 */

void apply_runtime_word_forward(void); /* 0x6454c */
void apply_runtime_word_negated(void); /* 0x64524 */
void load_halfword_pair(void); /* 0x68bf4 */
void load_word_0x1282dc(void); /* 0x69080 */
uint32_t lookup_record_value(uint8_t index); /* 0x6a0f8 AL -> EAX */
uint8_t record_mode_is_four(uint8_t index); /* 0x6b420 AL -> AL */
uint32_t lookup_table_by_quotient(void); /* 0x77afc -> EAX */
void reset_pair_counter(void); /* 0x7772c */
void guest_runtime_acquire(ef_addr32 object); /* 0xd0b68 EAX */
void guest_runtime_set(ef_addr32 object, uint32_t value); /* 0xd0ebc EAX/EDX */
uint32_t guest_lookup_value(ef_addr32 source); /* 0x9ddfc EAX -> EAX */
uint16_t guest_read_selector_word(void); /* 0xa45b3 -> AX */

/* Status value formatters and small state helpers. */
void write_status_byte_1fcb30(ef_addr32 destination); /* 0x82720 EAX */
void write_status_byte_1a5c0d(ef_addr32 destination); /* 0x8273c EAX */
void write_status_high_word(ef_addr32 destination); /* 0x82758 EAX */
void write_status_byte_15b7e4(ef_addr32 destination); /* 0x82774 EAX */
void write_status_queried_value(ef_addr32 destination); /* 0x827b4 EAX */
void write_status_dword_122dc4(ef_addr32 destination); /* 0x827f4 EAX */
void write_status_byte_15bdd0(ef_addr32 destination); /* 0x82bf0 EAX */
uint8_t set_pending_mode_two(void); /* 0x845a4 -> AL */
void load_halfword_1fcaec(void); /* 0x81794 */
void release_block_12afc4(void); /* 0x7a434 */
void EF_CDECL format_ui_status_value(ef_addr32 destination, ef_addr32 format, uint32_t value); /* 0xa4342 */
uint32_t guest_query_status_value(ef_addr32 destination); /* 0x810ec EAX -> EAX */
void guest_release_block(ef_addr32 block); /* 0xc3f80 EAX */

/* misc_state.c: small state helpers. */
void decrement_grid_row_link(int16_t cell); /* 0x85400 AX */
void clear_input_state_block(void); /* 0x8828c */
void adjust_record_scalar(ef_addr32 record); /* 0x89140 EAX */
void clear_dword_12db5c(void); /* 0x8ba78 */
void copy_dword_20f420_to_132ad4(void); /* 0x8bdd4 */
void clear_matching_link_a(ef_addr32 record, uint32_t value); /* 0x8f5d8 EAX/EDX */
void clear_matching_link_b(ef_addr32 record, uint32_t value); /* 0x90924 EAX/EDX */
void begin_mode_35(void); /* 0x91238 */
void end_mode_36(void); /* 0x919b8 */
uint32_t length_squared_word_triple(int16_t x, int16_t y, int16_t z); /* 0x91c00 AX/DX/BX -> EAX */
uint8_t scene_words_differ(void); /* 0x91c34 -> AL */
uint32_t forward_record_field_30(ef_addr32 record); /* 0x94948 EAX -> EAX */
void reset_scene_words_and_update(void); /* 0x94ce8 */
void select_scene_object(void); /* 0x94ffc */
uint32_t reset_record_range(ef_addr32 record, uint32_t count); /* 0x9783c EAX/EDX -> EAX */
uint32_t sample_tick_counter(void); /* 0x97dc0 -> EAX */
uint32_t pointer_or_default(void); /* 0x97f70 -> EAX */
void forward_if_enabled(void); /* 0x98000 */
void install_allocator_hooks(void); /* 0x98558 */
void guest_after_scalar_adjust(ef_addr32 record); /* 0x89924 EAX */
void guest_mode_36_hook(uint32_t first, uint32_t second); /* 0xdc334 stack, callee cleanup */
uint32_t guest_square_root_of(int32_t value); /* 0xe2b60 EAX -> EAX */
uint32_t guest_record_field_30(ef_addr32 record, uint32_t field); /* 0x9457c EAX/EDX -> EAX */
void init_follow_angles_9211c(void);
void update_tracked_camera_94a74(void); /* 0x94a74 */
void guest_scene_apply(void); /* 0x94d08 */
void update_flyby_camera_94d08(void);
uint32_t guest_record_tail(ef_addr32 record); /* 0x975f0 EAX -> EAX */
void guest_tick_sample(void); /* 0x10640 */
uint32_t guest_current_pointer(void); /* 0x9c858 -> EAX */
void guest_forward_value(uint32_t value); /* 0xd5f0c EAX */

int32_t random_modulo(int32_t divisor); /* 0xf60 EAX -> EAX */
int32_t max3_signed(int32_t a, int32_t b, int32_t c); /* 0x3cd4 EAX/EDX/EBX */
void clear_command_state_6bf4(void); /* 0x6bf4 */
uint8_t record_value_not_above_limit(ef_addr32 record); /* 0x73d4 EDX -> AL */
void latch_tick_counter(void); /* 0x1064c */
uint32_t elapsed_ticks(void); /* 0x10688 -> EAX */
void set_runtime_slot_flag(int16_t index, uint8_t value); /* 0x11d20 AX/DL */
void refresh_all_runtime_slots(void); /* 0x12140 */
uint8_t read_event_slot_byte(int16_t index); /* 0x14d3c AX -> AL */
void reset_dialog_latches(void); /* 0x151a0 */
uint32_t flag_object_and_forward(int16_t index); /* 0x17388 AX */
void decrement_grid_row_link_wide(int32_t cell); /* 0x173a4 EAX */
void store_dword_pair_19b430(uint32_t first, uint32_t second); /* 0x27538 EAX/EDX */
uint8_t filtered_object_has_link(int16_t index); /* 0x28a70 AX -> AL */
uint8_t object_has_link(int16_t index); /* 0x28a8c AX -> AL */
uint8_t point_range_contains_limits(int32_t low_x, int32_t low_y, int32_t high_x, int32_t high_y); /* 0x2a4a0 EAX/EDX/EBX/ECX */
void clear_dwords_19bb38(void); /* 0x2a794 */
uint32_t call_32c04_182ad8(void); /* 0x32b3c */
uint32_t call_32c04_182adc(void); /* 0x32b48 */
uint32_t call_32c04_182ae0(void); /* 0x32b54 */
uint32_t call_32c04_182ae4(void); /* 0x32b60 */
uint32_t call_32c04_182ae8(void); /* 0x32b6c */
uint32_t call_32c04_182af8(void); /* 0x32b9c */
uint32_t call_32c04_182afc(void); /* 0x32ba8 */
void forward_if_flag_1357c8(void); /* 0x33750 */
void install_callback_53ecc(void); /* 0x3918c */
uint8_t grid_row_state_allowed(int16_t cell); /* 0x3bd28 AX -> AL */
uint32_t forward_value_1a2e78(void); /* 0x3c434 */
void copy_table_entry_to_record(int16_t index); /* 0x3c768 AX */
uint32_t activate_object_3cc94(ef_addr32 name); /* 0x3cd24 */
uint32_t activate_object_3cb2c(ef_addr32 name); /* 0x3cd40 */
void fill_random_offsets(void); /* 0x3ce04 */
void run_reset_sequence_3dcb0(void); /* 0x3dcb0 */
void reset_world_state_410d0(void); /* 0x410d0 */
uint32_t code_is_0b_or_0c(uint8_t code); /* 0x41df4 AL -> EAX */
uint32_t code_is_26_or_27(uint8_t code); /* 0x41e0c AL -> EAX */
uint32_t code_is_0_16_or_2(uint8_t code); /* 0x41e84 AL -> EAX */
/* Guest dependencies for low_helpers.c. */
uint32_t guest_random_word(void); /* 0x9c960 -> EAX */
ef_addr32 guest_lookup_object_8ffe8(int32_t index); /* 0x8ffe8 EAX -> EAX */
uint32_t guest_forward_high_word(int32_t value); /* 0x3739c EAX tail */
uint32_t select_key_view_32c04(ef_addr32 key_name); /* 0x32c04 */
uint32_t select_key_view_f8_32b90(void); /* 0x32b90 */
uint32_t guest_fn_2fbc4_r(ef_addr32 record); /* 0x2fbc4 EAX, EAX result */
void guest_fn_a41c8(void); /* 0xa41c8 */
uint32_t guest_fn_e2af4(uint32_t value); /* 0xe2af4 EAX */
ef_addr32 guest_table_entry_3c730(ef_addr32 table, int32_t index); /* 0x3c730 EAX/EDX -> EAX */
uint32_t guest_fn_e2fdb(void); /* 0xe2fdb -> EAX */
void guest_fn_394e0(void); /* 0x394e0 */
void guest_fn_8846c(void); /* 0x8846c */
void guest_fn_888cc(void); /* 0x888cc tail */
void guest_fn_53270(void); /* 0x53270 */
void guest_fn_8bd58(ef_addr32 first, ef_addr32 second); /* 0x8bd58 EAX/EDX */
void setup_mission_world_49228(void); /* 0x49228 */

/* mission_world.c */
void guest_fn_1001c(ef_addr32 out_a, ef_addr32 nodes, ef_addr32 out_b, ef_addr32 list, ef_addr32 s0, ef_addr32 s1,
	ef_addr32 s2, ef_addr32 grids, ef_addr32 name, uint32_t flag); /* 0x1001c, ret 0x18 */
void guest_fn_8748(ef_addr32 data, ef_addr32 pos, uint32_t owner, int32_t side); /* 0x8748 */
#ifdef __WATCOMC__
#pragma aux guest_fn_1001c modify [eax ebx ecx edx]
#pragma aux guest_fn_8748 modify [eax ebx ecx edx]
#endif
void load_airbase_8748(ef_addr32 data, ef_addr32 pos, uint8_t owner, int16_t side); /* 0x8748, airbase_load.c */

/* group_flights.c */
void spawn_group_flights_4a210(ef_addr32 group, int16_t index_arg); /* 0x4a210 */
void guest_fn_4ae5c(ef_addr32 group, uint32_t flag, uint32_t index); /* 0x4ae5c EAX/DL/BL */
#ifdef __WATCOMC__
#pragma aux guest_fn_4ae5c modify [eax ebx edx]
#endif
void build_flight_route_4ae5c(ef_addr32 group, uint32_t unused, uint8_t index); /* 0x4ae5c, route_nodes.c */

/* unit_spawn.c */
uint32_t create_unit_2ab54(uint8_t aircraft, uint8_t side_class, uint8_t side_kind, uint8_t flight_kind,
	uint8_t start_kind, uint8_t tag, uint8_t mission_class, ef_addr32 loadout, int16_t index, ef_addr32 block,
	ef_addr32 pos, uint32_t unused_b, uint32_t unused_c, uint8_t entry_count, uint8_t side_kind2,
	ef_addr32 slot_recs, ef_addr32 slot_table); /* 0x2ab54, pops 13 stack arguments */

/* unit_tick.c */
void update_unit_2d488(int16_t n, double rate);
#ifdef __WATCOMC__
#pragma aux update_unit_2d488 parm routine [eax]
#endif

/* unit_damage.c */
void apply_unit_damage_74970(int16_t id, ef_addr32 va, ef_addr32 vb, uint8_t weapon);

/* awacs_route.c */
void build_awacs_routes_b69e4(ef_addr32 group, ef_addr32 station, uint16_t type, int16_t start);
uint32_t guest_fn_cc6c0_3(uint32_t size, ef_addr32 fmt, uint32_t arg); /* 0xcc6c0 cdecl, three stack args */
#ifdef __WATCOMC__
#pragma aux guest_fn_cc6c0_3 parm caller [] modify [eax ebx ecx edx esi edi ebp]
#endif

/* mid_helpers.c */
uint32_t code_is_0_1_5_6_7(uint8_t code); /* 0x41ea0 AL -> EAX */
uint32_t code_is_2_3_18_19(uint8_t code); /* 0x41f00 AL -> EAX */
void reset_pointer_126688(void); /* 0x47ee4 */
void sync_scene_marker(void); /* 0x47f9c */
void transform_string_1a5968(void); /* 0x50d9c */
void mark_filtered_object(ef_addr32 record); /* 0x55084 EAX */
void forward_record_to_46454(ef_addr32 record); /* 0x5511c EAX */
void set_activity_record_flag(ef_addr32 record); /* 0x55884 EAX */
void dispatch_event_triple(ef_addr32 record); /* 0x56928 EAX */
void send_marker_word_packet_4e(void); /* 0x56c90 */
void send_marker_word_packet_33(void); /* 0x56ed0 */
void clear_flag_bit_1a662e(ef_addr32 record); /* 0x56d68 EAX */
void copy_record_words_12583c(ef_addr32 record); /* 0x56fa8 EAX */
void flag_marker_zero(void); /* 0x56fe8 */
uint32_t forward_filtered_object(ef_addr32 record); /* 0x57670 EAX */
void notify_selected_object(void); /* 0x5f8a8 */
uint32_t record_field_16_or_default(ef_addr32 record); /* 0x65498 EAX */
uint32_t forward_object_level(void); /* 0x70418 */
uint32_t nonzero_or_one(uint32_t value); /* 0x757b0 EAX */
uint32_t lookup_by_word_checked(ef_addr32 name, uint16_t word); /* 0x77950 EAX, DX */
uint32_t lookup_by_word(ef_addr32 name, int16_t word); /* 0x80d20 EAX, DX */
uint32_t random_table_77b20(void); /* 0x77b20 */
uint32_t random_table_77b44(void); /* 0x77b44 */
uint32_t random_table_77b68(void); /* 0x77b68 */
uint32_t random_table_77b8c(void); /* 0x77b8c */
uint32_t random_table_77bb0(void); /* 0x77bb0 */
void update_radio_message(void); /* 0x77c90 */
void copy_and_sync_scene_marker(void); /* 0x77c18 */
uint32_t call_79ff0_12af60(void); /* 0x7a298 */
void reset_sound_state_7a454(void); /* 0x7a454 */
uint32_t forward_value_1f8e90(void); /* 0x7a510 */
uint32_t call_b1a10_1379bc(void); /* 0x7ccd0 */
uint8_t scene_slot_valid(void); /* 0x7e89c -> AL */
uint32_t record_mismatches_marker(ef_addr32 record); /* 0x7f6ac EAX */
void wait_for_event_803e8(void); /* 0x803e8 */
void guest_fn_46070(void); /* 0x46070 */
uint32_t guest_fn_e7835(uint32_t value); /* 0xe7835 EAX */
void guest_fn_46454(int32_t a, int32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f); /* 0x46454 EAX/EDX/EBX/ECX + 2 stack, callee cleanup */
void apply_unit_event_46454(uint32_t source_arg, int32_t target_arg, uint32_t kind_arg,
                            uint32_t arg, uint32_t extra_a, uint32_t extra_b);
#if defined(__WATCOMC__)
#pragma aux apply_unit_event_46454 parm routine [eax] [edx] [ebx] [ecx] modify exact [eax ebx ecx edx]
#endif
void guest_dispatch_event_triple(const uint32_t *triple, int32_t high_word); /* 0x1d5f4 EAX/EDX */
void guest_fn_a3f30(void); /* 0xa3f30 */
uint32_t guest_fn_741f0(ef_addr32 object); /* 0x741f0 EAX tail */
void guest_fn_9e508(int32_t value, uint32_t selector); /* 0x9e508 EAX/EDX */
uint32_t guest_fn_6e390(uint32_t level, uint32_t mode); /* 0x6e390 EAX/EDX */
uint32_t guest_fn_a1a40(void); /* 0xa1a40 -> EAX */
uint32_t guest_fn_a1a90(int32_t word, uint32_t base); /* 0xa1a90 EAX/EDX */
uint32_t guest_fn_79ff0(uint32_t value); /* 0x79ff0 EAX tail */
void guest_fn_7a9bc(void); /* 0x7a9bc */
uint32_t guest_fn_b1a10(uint32_t value); /* 0xb1a10 EAX tail */
uint8_t guest_fn_2c358(int32_t slot); /* 0x2c358 EAX -> AL */
uint8_t guest_fn_d7594(uint32_t value); /* 0xd7594 EAX -> AL */

/* scene_helpers.c */
uint32_t play_queued_speech_81448(void);
uint32_t play_voice_if_enabled_815f4(uint8_t channel, ef_addr32 sample, uint32_t length);
void scale_vector_down_16(ef_addr32 vector, int32_t x, int32_t y, int32_t z); /* 0x83734 EAX/EDX/EBX/ECX */
void forward_vector_to_83708(ef_addr32 vector); /* 0x84394 EAX */
uint8_t reset_pending_mode_844e4(void); /* 0x844e4 -> AL */
void reset_target_search(void); /* 0x88548 */
void copy_24_bytes(ef_addr32 destination, ef_addr32 source); /* 0x88d08 EAX/EDX */
void finish_record_89960(ef_addr32 record); /* 0x89960 EAX */
void copy_selected_object(void); /* 0x8b530 */
void select_object_8cd48(void); /* 0x8cd48 */
void clear_blocks_8fe30(void); /* 0x8fe30 */
void reset_scene_update_94194(void); /* 0x94194 */
void reset_scene_update_941bc(void); /* 0x941bc */
void update_record_978e8(ef_addr32 record); /* 0x978e8 EAX */
void draw_pair_97d90(int16_t x, int16_t y, uint32_t extra); /* 0x97d90 AX/DX/EBX */
void reset_sound_state_984b4(void); /* 0x984b4 */
void forward_sound_state_982d4(void); /* 0x982d4 */
uint8_t record_flag_bit4(int16_t index); /* 0xa0e98 AX -> AL */
void set_record_words(int16_t index, uint16_t first, uint16_t second, uint16_t third); /* 0xa0ea8 AX/DX/BX/CX */
uint8_t record_flag_bits56(int16_t index); /* 0xa1858 AX -> AL */
ef_addr32 record_entry_address(int16_t index); /* 0xa1a10 AX -> EAX */
void clear_entry_a2e4c(uint16_t index); /* 0xa2e4c AX */
void clear_all_entries_a2e6c(void); /* 0xa2e6c */
void format_entry_a2e90(uint16_t index); /* 0xa2e90 AX */
uint32_t forward_if_clear_a3108(uint16_t first, uint16_t second); /* 0xa3108 AX/DX */
void clear_tables_a38c8(void); /* 0xa38c8 */
uint8_t string_short_enough(ef_addr32 text); /* 0xa3a10 EAX -> AL */
void fill_block_a3b48(void); /* 0xa3b48 */
void init_entry_table_a3bfc(void); /* 0xa3bfc */
void clear_dwords_135820(void); /* 0xa4318 */
ef_addr32 uppercase_string(ef_addr32 text); /* 0xa4421 EAX -> EAX */
void refresh_widget_a4b5c(ef_addr32 widget); /* 0xa4b5c EAX */
void refresh_all_widgets_a4c84(void); /* 0xa4c84 */
void clear_widget_table_a4e98(void); /* 0xa4e98 */
void init_widget_margins(ef_addr32 widget); /* 0xa4ec0 EAX */
void update_widget_child_a51dc(ef_addr32 widget); /* 0xa51dc EAX */
void forward_widget_position(ef_addr32 widget); /* 0xa54f0 EAX */
void clear_widget_words_a56f8(ef_addr32 widget); /* 0xa56f8 EAX */
void update_all_widgets_a5980(void); /* 0xa5980 */
void clear_child_words_a59ac(ef_addr32 widget); /* 0xa59ac EAX */
void walk_children_a66a0(ef_addr32 parent); /* 0xa66a0 EAX */
void walk_children_a6a64(ef_addr32 parent); /* 0xa6a64 EAX */
void clear_widget_dirty(ef_addr32 widget); /* 0xa7380 EAX */
void set_widget_bit6(ef_addr32 widget, uint8_t value); /* 0xa739c EAX/DL */
void set_children_bit6(ef_addr32 parent, uint8_t value); /* 0xa7408 EAX/DL */
void clear_children_dirty(ef_addr32 parent); /* 0xa7434 EAX */
uint32_t call_9c858_18d57c(void); /* 0xa7b80 */
void latch_b3f48(void); /* 0xa7b8c */
void guest_fn_e99b8(ef_addr32 vector, int32_t x, int32_t y, int32_t z); /* 0xe99b8 EAX/EDX/EBX/ECX */
void guest_fn_83708(ef_addr32 destination, uint32_t x, uint32_t y, uint32_t z); /* 0x83708 EAX/EDX/EBX/ECX */
void guest_fn_dc832(uint32_t first, uint32_t second, uint32_t count); /* 0xdc832 EAX/EDX/EBX */

uint32_t guest_fn_8c0f0(uint32_t value); /* 0x8c0f0 EAX -> EAX */
int32_t allocate_unit_slot_8c0f0(ef_addr32 template_unit);
ef_addr32 guest_fn_8c0bc(int32_t value); /* 0x8c0bc EAX -> EAX */
void guest_fn_b3fb0(uint32_t destination, uint32_t value, uint32_t count); /* 0xb3fb0 EAX/EDX/EBX */
void guest_fn_91df4(void); /* 0x91df4 */
void guest_fn_9202c(void); /* 0x9202c */
void guest_fn_93a8c(void); /* 0x93a8c */
void update_offset_camera_93a8c(void);
void write_combat_log_9b2a4(ef_addr32 stream);
void guest_fn_979c8(ef_addr32 record); /* 0x979c8 EAX */
void guest_fn_97914(ef_addr32 record); /* 0x97914 EAX */
void guest_fn_97950(ef_addr32 record); /* 0x97950 EAX */
void guest_fn_e30e0(uint32_t mode, int32_t x, int32_t y, uint32_t extra); /* 0xe30e0 EAX/EDX/EBX/ECX */
void guest_fn_de4b0(void); /* 0xde4b0 */
void guest_fn_de3b4(int32_t value); /* 0xde3b4 EAX tail */
ef_addr32 guest_fn_b3f58(int32_t index); /* 0xb3f58 EAX -> EAX */
void refresh_menu_name_list_347bc(ef_addr32 root);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux refresh_menu_name_list_347bc parm [eax] modify [eax]
#endif
ef_addr32 copy_blocks_e9a24(uint32_t count, ef_addr32 source, ef_addr32 destination);
void guest_fn_e9a24(uint32_t a, uint32_t b, uint32_t c); /* 0xe9a24 stack, callee cleanup */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux copy_blocks_e9a24 parm routine [] value [eax] modify [eax ecx edx]
#pragma aux guest_fn_e9a24 parm routine [] modify [eax ecx edx]
#endif
uint32_t guest_fn_ec0ec(uint32_t first, uint32_t second); /* 0xec0ec EAX/EDX tail */
uint32_t guest_fn_b1b8b(ef_addr32 text); /* 0xb1b8b EAX -> EAX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_deb87 parm [eax edx ecx] modify [eax ecx]
#endif
void guest_fn_deb87(uint32_t destination, uint32_t value, uint32_t count); /* 0xdeb87 EAX/EDX/ECX */
void guest_fn_a4a94(uint32_t value); /* 0xa4a94 EAX */
void guest_fn_a4a20(uint32_t value); /* 0xa4a20 EAX */
void guest_fn_a6038(void); /* 0xa6038 */
void guest_fn_a4b80(uint32_t index); /* 0xa4b80 EAX */
void guest_fn_a5484(ef_addr32 widget, int32_t x, int32_t y); /* 0xa5484 EAX/EDX/EBX */
void guest_fn_f13ac(ef_addr32 widget); /* 0xf13ac EAX tail */
void guest_fn_a5764(uint32_t value); /* 0xa5764 EAX */
ef_addr32 guest_fn_a788c(ef_addr32 widget, ef_addr32 name); /* 0xa788c EAX/EDX -> EAX */
void position_widget_child_a6438(ef_addr32 parent, ef_addr32 child); /* 0xa6438 EAX/EDX */
void guest_fn_a6438(ef_addr32 parent, ef_addr32 child); /* 0xa6438 alias */
void guest_fn_a69d0(ef_addr32 parent, ef_addr32 child); /* 0xa69d0 EAX/EDX */
void guest_fn_a6d00(ef_addr32 widget); /* 0xa6d00 EAX */
void draw_widget_a6d00(ef_addr32 widget);
void guest_fn_a5ef8(uint32_t value); /* 0xa5ef8 EAX */
uint32_t guest_fn_9c858_arg(uint32_t value); /* 0x9c858 EAX tail */
uint32_t guest_fn_b3f48(void); /* 0xb3f48 -> EAX */

/* list_helpers.c */
ef_addr32 add_to_counter_4191c8(uint32_t delta); /* 0xa7b98 returns previous cursor */
void latch_b3f50(void);
ef_addr32 state_allocate_a7bbc(uint32_t size); /* 0xa7bbc EAX */
void set_latches_1371fc(void);
void save_table_418e38(void);
void restore_table_418e38(void);
void clamp_word_425fa6(void);
void pop_table_entry_4191dc(void);
int32_t random_scaled(int16_t scale);
void save_state_a98d0(void);
void restore_state_a9900(void);
uint32_t restore_state_a9990(void);
void clear_latch_if_idle(void);
void request_by_state(void);
void clear_latch_and_notify(ef_addr32 name);
void resolve_link_at_1(ef_addr32 record);
void resolve_link_at_0(ef_addr32 record);
ef_addr32 walk_chain_from_8(int16_t steps, ef_addr32 record);
void emit_record_pair_ab0b0(ef_addr32 target, ef_addr32 record);
void emit_record_pair_ab260(ef_addr32 target, ef_addr32 record);
void latch_c382c(void);
void clear_pool_ab8c4(void);
void init_pool_ab8e0(uint32_t size);
void clear_block_abe24(void);
void set_eight_pointers(uint32_t value);
void set_view_words_and_update(uint16_t a, uint16_t b, uint16_t c, uint16_t d);
void reset_view_ac9e8(void);
void clear_word_41eeda(void);
void set_word_41eeda(void);
void clear_words_13799e(void);
void free_list_b1814(ef_addr32 head, ef_addr32 tail);
void free_list_b188c(ef_addr32 head, ef_addr32 tail);
void free_list_b1974(ef_addr32 head, ef_addr32 tail);
void free_list_b19e4(ef_addr32 head, ef_addr32 tail);
void free_list_b1ae4(ef_addr32 head, ef_addr32 tail);
void release_pointer_b1a10(ef_addr32 slot);
void release_pointer_b1a3c(ef_addr32 slot);
uint32_t count_active_entries(ef_addr32 record);
uint32_t latch_and_forward_b33ac(void);
int32_t find_free_entry(int16_t start, ef_addr32 record);
int32_t divisor_for_rate(int16_t rate);
int32_t random_modulo_high_word(ef_addr32 record);
void cross_product_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b);
void add_vectors_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b);
void sub_vectors_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b);
uint32_t guest_fn_b3f50(void); /* 0xb3f50 -> EAX */
void guest_fn_f41dc(void); /* 0xf41dc */
void guest_fn_a7a1c(uint32_t a, uint32_t b, uint32_t c); /* 0xa7a1c stack, callee cleanup */
void guest_fn_a79d4(uint32_t a, uint32_t b, uint32_t c); /* 0xa79d4 stack, callee cleanup */
uint32_t guest_fn_c382c(void); /* 0xc382c -> EAX */
uint32_t guest_fn_e29e8(uint32_t size); /* 0xe29e8 EAX -> EAX */
void guest_fn_ac7f0(void); /* 0xac7f0 tail */
void guest_fn_aca14(void); /* 0xaca14 */
void guest_fn_b17d4(ef_addr32 node); /* 0xb17d4 EAX */
void guest_fn_b1840(ef_addr32 node); /* 0xb1840 EAX */
void guest_fn_b1918(ef_addr32 node); /* 0xb1918 EAX */
void guest_fn_b19a0(ef_addr32 node); /* 0xb19a0 EAX */
void guest_fn_b1a68(ef_addr32 node); /* 0xb1a68 EAX */
void guest_fn_cc768(ef_addr32 pointer); /* 0xcc768 EAX */
uint32_t guest_fn_a4574(uint32_t value); /* 0xa4574 EAX -> EAX */
uint32_t guest_fn_f9ecd(uint32_t value); /* 0xf9ecd EAX tail */

/* list_lookup.c */
ef_addr32 find_node_by_key(ef_addr32 head, ef_addr32 record, uint16_t word, uint8_t byte);
void fill_ten_bytes_04(ef_addr32 destination);
void fill_ten_bytes_0d(ef_addr32 destination);
void fill_pair_by_flag(ef_addr32 destination, uint8_t flag);
void fill_four_bytes_2233(ef_addr32 destination);
uint32_t run_if_available_bc34f(ef_addr32 name, ef_addr32 mode, uint32_t flags);
uint32_t run_if_available_bc36a(ef_addr32 name, ef_addr32 mode);
int32_t digit_character(int32_t value);
void list_insert_head(ef_addr32 node, ef_addr32 head, ef_addr32 tail);
uint32_t list_count(ef_addr32 head);
ef_addr32 list_nth(ef_addr32 head, uint32_t index);
uint32_t record_is_strong(ef_addr32 record);
uint32_t record_is_elite(ef_addr32 record);
uint8_t map_code_bcc04(uint8_t code);
uint8_t map_code_bcd78(uint8_t code);
uint8_t map_code_bce98(uint8_t code);
uint32_t record_flag_clear_d(ef_addr32 record);
uint32_t records_share_position(ef_addr32 first, ef_addr32 second);
uint32_t code_is_2_3_4_9_0c(uint8_t code);
uint32_t value_below_word_23(ef_addr32 record, uint8_t value);
uint32_t count_nonzero_entries(ef_addr32 record);
uint32_t record_pending_becf8(ef_addr32 record);
ef_addr32 find_node_by_pair(int16_t first, int16_t second, ef_addr32 head);
uint32_t linked_records_differ(ef_addr32 record);
ef_addr32 find_node_by_record_a(ef_addr32 record, ef_addr32 head);
ef_addr32 find_node_by_record_b(ef_addr32 head, ef_addr32 record);
ef_addr32 find_node_by_word_c1b8c(uint16_t key, ef_addr32 head);
ef_addr32 find_node_by_word_cb5f8(uint16_t key, ef_addr32 head);
void mark_side_nodes_cb800(ef_addr32 nodes, ef_addr32 targets, ef_addr32 entries, ef_addr32 records, int32_t count); /* 0xcb800 */
ef_addr32 list_nth_word(uint16_t index, ef_addr32 head);
void call_e9a24_c3834(void);
void call_e9a24_c3850(void);
void call_e9a24_c386c(void);
void call_e9a24_c3888(void);
void clear_buffer_c38a4(void);
void select_buffer_146e40(void);
void select_buffer_146e44(void);
void select_buffer_15b758(void);
void select_buffer_15b758_both(void);
void swap_buffers_c3a28(void);
void release_buffer_c3a48(void);
uint8_t read_buffer_byte(uint32_t offset, uint32_t row);
void run_e3c20(void);
int32_t grid_index_ca9fc(int32_t x, int32_t y);
uint32_t guest_fn_fa6d3(uint32_t value); /* 0xfa6d3 EAX -> EAX */
uint32_t guest_fn_bc287(ef_addr32 name, ef_addr32 mode, uint32_t flags,
                        ef_addr32 stream); /* 0xbc287 EAX,EDX,EBX,ECX -> EAX */
uint16_t guest_fn_bc7ec(ef_addr32 record); /* 0xbc7ec EAX -> AX */
uint32_t group_knocked_out_bc7ec(ef_addr32 group); /* 0xbc7ec, group_strength.c */
uint16_t guest_fn_becc0(ef_addr32 record); /* 0xbecc0 EAX -> AX */
void guest_fn_c3f80(uint32_t buffer); /* 0xc3f80 EAX */
void guest_fn_e3c20(void); /* 0xe3c20 */

/* code_predicates.c */
uint8_t code_if_one_to_four(uint8_t code);
void release_pointer_1379c8(void);
void mark_list_entry_9c(uint8_t node_index, uint8_t slot, ef_addr32 head);
void mark_list_entry_64(uint8_t node_index, uint8_t slot, ef_addr32 head);
ef_addr32 find_node_by_byte_b(uint8_t key, ef_addr32 head);
uint32_t code_is_10_to_15(uint8_t code);
uint32_t code_is_18_to_1b_1d_1e(uint8_t code);
uint32_t code_is_18_or_1c_to_1f(uint8_t code);
uint32_t code_is_20_or_21(uint8_t code);
uint32_t code_is_23_or_24(uint8_t code);
uint32_t code_is_22(uint8_t code);
uint32_t pair_matches_cc7e8(uint8_t value, uint8_t kind);
uint32_t pair_matches_cc81c(uint8_t value, uint8_t kind);
uint16_t cursor_word_at_2(void);
uint16_t cursor_table_word(void);
int32_t cursor_table_address(void);
uint32_t advance_cursor(void);
void reset_handler_cd6fc(void);
void store_four_dwords_17cf9c(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
void release_buffer_cdc38(void);
void counted_array_append(ef_addr32 array, uint32_t value);
int32_t forward_triple_cff64(ef_addr32 record);
uint32_t forward_pair_d13dc(ef_addr32 record);
int32_t angle_d13ac(ef_addr32 record);
int32_t angle_d13ec(ef_addr32 record);
void call_a7990_420944(void);
void copy_four_dwords_15b87c(void);
void forward_record_d2110(ef_addr32 record);
void call_103778_if_enabled(uint32_t first, uint32_t second);
uint32_t sum_three_bytes(ef_addr32 bytes);
uint8_t store_handle_if_enabled(ef_addr32 destination);
void process_string_list(ef_addr32 list);
uint8_t device_state_is_2(uint8_t index);
uint8_t device_state_is_4(uint8_t index);
int32_t add_to_word_11(ef_addr32 record, uint16_t delta);
void guest_fn_9c3cf(uint32_t handler); /* 0x9c3cf EAX */
void guest_fn_c37ec(void); /* 0xc37ec */
uint16_t guest_fn_b3830(int32_t a, int32_t b, int32_t c); /* 0xb3830 EAX/EDX/EBX -> AX */
uint32_t guest_fn_b3b1c(uint32_t a, uint32_t b); /* 0xb3b1c EAX/EDX -> EAX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_a7990 parm [] modify [eax ebx ecx edx esi edi ebp]
#endif
void guest_fn_a7990(uint32_t value); /* 0xa7990 stack, callee cleanup */
void guest_fn_fc8cc(uint32_t first, uint32_t second); /* 0xfc8cc stack, callee cleanup */
void guest_fn_103778(uint32_t a, uint32_t b, uint32_t c); /* 0x103778 cdecl */
void guest_fn_d6fa8(uint32_t text); /* 0xd6fa8 EAX */

/* math_string.c */
void clear_buffer_dc2c0(void);
void update_view_scale_dc314(void);
void halve_pair_to_fit16(ef_addr32 first, ef_addr32 second);
int32_t to_upper_ascii(int32_t c);
int32_t to_lower_ascii(int32_t c);
void plot_byte(uint8_t value, uint32_t x, uint32_t y);
void plot_byte_clipped(uint8_t value, int32_t x, int32_t y);
uint32_t length_squared_dec90(int16_t x, int16_t y, int16_t z);
uint32_t length_2d_decb0(int32_t x, int32_t y);
uint32_t length_3d_decc4(int32_t x, int32_t y, int32_t z);
uint32_t integer_sqrt(uint32_t value);
uint32_t random_lcg(void);
void advance_counter_15f07d(void);
void reset_table_15f5fd(void);
uint8_t next_enabled_index(uint8_t index);
void clear_block_e17a0(void);
uint8_t read_table_e192c(uint8_t index);
void wait_for_counter_15f748(int32_t count);
void reset_buffer_e2a1c(void);
uint8_t flag_is_one_15f930(void);
void copy_record_words_e599c(ef_addr32 record);
uint8_t apply_record_e5870(ef_addr32 record);
uint8_t apply_record_e588c(ef_addr32 record);
ef_addr32 call_e67a0(ef_addr32 object, int16_t x, int16_t y, int16_t z);
void adjust_list_e6818(ef_addr32 head);
void install_handler_e7fa4(uint32_t value);
void rotate_calls_e8348(uint32_t a, uint32_t b, uint32_t c);
void store_bytes_46437d(uint8_t first, uint8_t second);
ef_addr32 allocate_cleared(uint32_t count, uint32_t size);
ef_addr32 find_char(ef_addr32 text, uint32_t ch);
uint32_t strip_carriage_returns(ef_addr32 text);
ef_addr32 split_line(ef_addr32 text);
int32_t compare_dwords(ef_addr32 first, ef_addr32 second);
void release_record_ea240(ef_addr32 record);
void clear_vector3(ef_addr32 vector);
void copy_vector3(ef_addr32 destination, ef_addr32 source);
void add_vector3(ef_addr32 destination, ef_addr32 source);
void set_vector3_from_words(ef_addr32 vector, int16_t x, int16_t y, int16_t z);
int32_t dot_product_fixed(ef_addr32 first, ef_addr32 second);
ef_addr32 lowercase_string(ef_addr32 text);
void release_pointer_eb4c0(ef_addr32 slot);
void guest_fn_dc3d5(void); /* 0xdc3d5 */
void guest_fn_ce354(void); /* 0xce354 */
ef_addr32 guest_fn_e2fd5(void); /* 0xe2fd5 -> EAX */
void guest_fn_e52a4(uint32_t value, uint32_t mode); /* 0xe52a4 EAX/EDX */
void guest_fn_e5960(ef_addr32 record); /* 0xe5960 EAX */
void guest_fn_e67a0(ef_addr32 object, int32_t x, int32_t y, int32_t z); /* 0xe67a0 EAX/EDX/EBX/ECX */
void draw_shape_line_e81b0(ef_addr32 from, ef_addr32 to); /* 0xe81b0 EAX/EDX, clobbers EDX */
#ifdef __WATCOMC__
#pragma aux draw_shape_line_e81b0 modify [eax edx]
#endif
ef_addr32 guest_fn_fc795(uint32_t size); /* 0xfc795 EAX -> EAX */

/* misc_helpers2.c */
uint32_t lookup_field_eba4c(uint32_t key, uint32_t index);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux initialize_input_services_cd4d4 parm caller [] modify [eax]
#endif
void initialize_input_services_cd4d4(void);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux release_or_forward_ebcd8 parm [eax] [edx] modify [eax]
#endif
void release_or_forward_ebcd8(uint32_t flags, ef_addr32 object);
uint32_t advance_cursor_ebcfc(uint32_t amount, uint32_t flags, ef_addr32 object);
void store_through_ebd30(uint32_t value);
void store_through_ebd36(uint32_t value);
uint8_t compare_names_ec0ec(uint16_t first, uint16_t second);
void reset_table_ece90(void);
int32_t guest_memcmp(ef_addr32 first, ef_addr32 second, uint32_t count);
void uppercase_string_edb15(ef_addr32 text);
void process_words_f17d8(ef_addr32 record);
void process_words_f180c(ef_addr32 record);
int32_t file_position_f227f(ef_addr32 file);
void draw_text_f23ac(uint8_t color, int32_t x, int32_t y, ef_addr32 text);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux result_f2800 parm caller [] value [eax] modify []
#endif
uint32_t result_f2800(void);
uint8_t path_ends_with_colon(void);
void strip_extension(ef_addr32 text);
void copy_path_f2e54(void);
void refresh_f3480(void);
void refresh_f34a0(void);
void load_path_value_f35d8(void);
void refresh_f35f0(void);
void load_path_f3b1c(void);
void load_path_value_f3b40(void);
void load_path_pointer_f3b58(void);
void reset_flags_f4178(void);
ef_addr32 asctime_f9ed2(ef_addr32 time); /* asctime into the static buffer 0x485f80 */
void store_two_digits(int32_t value, ef_addr32 base, int32_t offset);
void update_flags_fa7d2(ef_addr32 file);
uint32_t call_fba6c(uint32_t first, ef_addr32 record);
uint32_t map_address_fddd2(uint32_t address);
void fill_table_fef26(void);
void update_fc9f8(int32_t value);
void trace_call_101f44(uint32_t a);
void trace_call_101ff4(uint32_t a);
void trace_call_1022dc(uint32_t a);
void EF_CDECL trace_call_102330(uint32_t a);
void EF_CDECL trace_call_102384(uint32_t a);
void trace_call_102488(uint32_t a);
void trace_call_102644(uint32_t a);
void trace_call_102670(uint32_t a);
void trace_call_102774(uint32_t a);
void EF_CDECL trace_call_1027a0(uint32_t a);
void trace_call_1027cc(uint32_t a);
void trace_call_1027f8(uint32_t a);
void trace_call_10311c(uint32_t a);
void trace_call_103148(uint32_t a);
void trace_call_1031a0(uint32_t a);
void trace_call_101ed4(uint32_t a, uint32_t b);
void EF_CDECL trace_call_1021f4(uint32_t a, uint32_t b);
void trace_call_102228(uint32_t a, uint32_t b);
void EF_CDECL trace_call_10225c(uint32_t a, uint32_t b);
void EF_CDECL trace_call_102824(uint32_t a, uint32_t b);
void EF_CDECL trace_call_102858(uint32_t a, uint32_t b);
void trace_call_10288c(uint32_t a, uint32_t b);
void EF_CDECL trace_call_1028c0(uint32_t a, uint32_t b);
void trace_call_102a98(uint32_t a, uint32_t b);
void guest_fn_1111ca(uint32_t a); /* 0x1111ca cdecl */
void EF_CDECL guest_fn_11141f(uint32_t a); /* 0x11141f cdecl */
void EF_CDECL guest_fn_111473(uint32_t a); /* 0x111473 cdecl */
void EF_CDECL guest_fn_1113d4(uint32_t a); /* 0x1113d4 cdecl */
void guest_fn_104464(uint32_t a); /* 0x104464 cdecl */
void guest_fn_106634(uint32_t a); /* 0x106634 cdecl */
void guest_fn_106644(uint32_t a); /* 0x106644 cdecl */
void guest_fn_10683c(uint32_t a); /* 0x10683c cdecl */
void EF_CDECL guest_fn_10687c(uint32_t a); /* 0x10687c cdecl */
void guest_fn_106894(uint32_t a); /* 0x106894 cdecl */
void guest_fn_1068b8(uint32_t a); /* 0x1068b8 cdecl */
void guest_fn_11402c(uint32_t a); /* 0x11402c cdecl */
void guest_fn_114058(uint32_t a); /* 0x114058 cdecl */
void guest_fn_114170(uint32_t a); /* 0x114170 cdecl */
void guest_fn_111142(uint32_t a, uint32_t b); /* 0x111142 cdecl */
void EF_CDECL guest_fn_1114c7(uint32_t a, uint32_t b); /* 0x1114c7 cdecl */
void EF_CDECL guest_fn_1114f7(uint32_t a, uint32_t b); /* 0x1114f7 cdecl */
void EF_CDECL guest_fn_111527(uint32_t a, uint32_t b); /* 0x111527 cdecl */
void guest_fn_10677c(uint32_t a, uint32_t b); /* 0x10677c cdecl */
void guest_fn_10679c(uint32_t a, uint32_t b); /* 0x10679c cdecl */
void guest_fn_1067cc(uint32_t a, uint32_t b); /* 0x1067cc cdecl */
void guest_fn_10682c(uint32_t a, uint32_t b); /* 0x10682c cdecl */
void guest_fn_106988(uint32_t a, uint32_t b); /* 0x106988 cdecl */
void guest_fn_bc400(uint32_t stream, uint32_t format, ...); /* 0xbc400 cdecl varargs */
ef_addr32 guest_fn_eb520(uint32_t key, uint32_t index); /* 0xeb520 EAX/EDX */
void guest_fn_a7990(uint32_t flags); /* 0xa7990 stack */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_a7ac8 parm [] value [eax] modify [eax ebx ecx edx esi edi ebp]
#endif
uint32_t guest_fn_a7ac8(uint32_t stack_a, uint32_t stack_b); /* 0xa7ac8 stack, callee cleanup */
ef_addr32 guest_fn_ebd30(uint32_t value); /* 0xebd30 */
ef_addr32 guest_fn_ebd36(uint32_t value); /* 0xebd36 */
void guest_fn_a4cb4(uint32_t value); /* 0xa4cb4 EAX */
void guest_fn_a4b80(uint32_t value); /* 0xa4b80 EAX */
uint32_t guest_fn_10f4df(uint32_t handle); /* 0x10f4df EAX */
void guest_fn_f2320(int32_t x, int32_t y, uint32_t ch); /* 0xf2320 EAX/EDX/EBX */
uint32_t guest_fn_b1b8b(ef_addr32 text); /* 0xb1b8b EAX -> AX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_f2819 modify [eax ebx ecx edx esi edi]
#endif
void guest_fn_f2819(void); /* 0xf2819 */
void guest_fn_f2cd0(void); /* 0xf2cd0 */
void guest_fn_9d749(ef_addr32 destination, ef_addr32 source); /* 0x9d749 EAX/EDX */
void guest_fn_dc250(void); /* 0xdc250 */
void guest_fn_c386c(void); /* 0xc386c */
void guest_fn_ddae0(void); /* 0xddae0 */
void guest_fn_dd8dc(void); /* 0xdd8dc */
void guest_fn_c3974(void); /* 0xc3974 */
void guest_fn_eab44(void); /* 0xeab44 */
void guest_fn_c39ac(void); /* 0xc39ac */
void guest_fn_c3990(void); /* 0xc3990 */
uint32_t guest_fn_9d4cd(ef_addr32 text); /* 0x9d4cd EAX */
void guest_fn_9ca57(ef_addr32 first, ef_addr32 second); /* 0x9ca57 EAX/EDX */
void guest_fn_f3a1c(ef_addr32 text); /* 0xf3a1c EAX */
ef_addr32 guest_fn_a7ec4(ef_addr32 text); /* 0xa7ec4 EAX */
uint32_t guest_fn_cc76d(ef_addr32 text); /* 0xcc76d EAX */
void guest_fn_f2b7c(void); /* 0xf2b7c */
void guest_fn_f3b78(void); /* 0xf3b78 */
void guest_fn_f9dcb(uint32_t value, ef_addr32 buffer); /* 0xf9dcb EAX/EDX */
uint32_t guest_fn_1101be(uint32_t handle); /* 0x1101be EAX */
uint32_t guest_fn_fba6c(uint32_t first, uint32_t second, ef_addr32 listp); /* 0xfba6c EAX/EDX/EBX */
void guest_fn_c24(int32_t high, uint32_t address); /* 0xc24 EAX/EDX */
uint32_t guest_fn_b98(uint32_t base, uint32_t limit); /* 0xb98 EAX/EDX -> EAX */
uint32_t guest_fn_c4c(int16_t selector); /* 0xc4c EAX -> EAX */
uint32_t guest_fn_fcbb0(void); /* 0xfcbb0 -> EAX */
uint32_t guest_fn_fcc20(void); /* 0xfcc20 -> EAX */
#ifdef __WATCOMC__
#pragma aux guest_fn_b98 modify [eax edx]
#pragma aux guest_fn_fcbb0 modify [eax ebx ecx edx]
#pragma aux guest_fn_fcc20 modify [eax ebx ecx edx]
#endif

/* renderer_init.c */
void build_sine_tables_fcca0(void);
uint8_t dither_seed_dies_fef50(uint32_t seed);
void build_dither_seeds_fef70(void);
void init_dither_seeds_fc8c2(void);
void init_texture_window_fc9b0(void);
void init_renderer_c428d(void);
void renderer_crt_init_e3e38(void);

/* runtime_helpers.c */
void trace_call_103244(uint32_t a, uint32_t b);
void trace_call_1033c8(uint32_t a, uint32_t b);
void trace_call_103504(uint32_t a);
void trace_call_1037e0(uint32_t a, uint32_t b);
void trace_call_103b5c(uint32_t a, uint32_t b);
void trace_call_103b90(uint32_t a, uint32_t b, uint32_t c);
void shutdown_103d48(void);
uint32_t EF_CDECL exchange_slot_1041e4(uint32_t index, uint32_t value);
void shutdown_104694(void);
uint32_t allocate_and_init_1047a4(uint32_t size);
void free_block_1047c4(uint32_t block, uint32_t size);
void stack_range_104908(uint32_t base, uint32_t length);
void stack_range_104920(uint32_t base, uint32_t length);
void stop_object_105334(ef_addr32 object);
void EF_CDECL set_state_1_106634(ef_addr32 object);
uint32_t EF_CDECL get_state_106708(ef_addr32 object);
void set_range_106718(ef_addr32 object, uint32_t first, uint32_t second);
void set_pair_106740(ef_addr32 object, uint32_t first, uint32_t second);
void EF_CDECL set_field_10677c(ef_addr32 object, uint32_t value);
void set_field_10679c(ef_addr32 object, uint32_t value);
void set_field_1067cc(ef_addr32 object, uint32_t value);
void EF_CDECL set_field_10682c(ef_addr32 object, uint32_t value);
void stop_selected_10683c(ef_addr32 object);
void EF_CDECL pause_object_10687c(ef_addr32 object);
void resume_object_106894(ef_addr32 object);
uint32_t EF_CDECL exchange_callback_106938(ef_addr32 object, uint32_t value);
void set_and_notify_106988(ef_addr32 object, uint32_t value);
int32_t times_100(int32_t value);
int32_t times_100_div_10(int32_t value);
uint8_t elapsed_at_least(int32_t start, int32_t duration);
void release_object_10703c(ef_addr32 slot);
void send_command_107060(ef_addr32 slot);
ef_addr32 build_char_set(ef_addr32 text, ef_addr32 set);
int32_t hex_digit_value(int32_t c);
ef_addr32 strip_cr_inplace(ef_addr32 text);
ef_addr32 copy_line(ef_addr32 destination, ef_addr32 source);
void skip_class_chars(ef_addr32 pointer);
ef_addr32 copy_padded(ef_addr32 destination, ef_addr32 source, uint32_t count);
ef_addr32 find_last_char(ef_addr32 text, uint8_t ch);
void unlink_node_10d427(ef_addr32 node);
void heap_release_empty_10d466(void); /* 0x10d466; release services pending */
ef_addr32 heap_alloc_mode1_10d689(uint32_t size); /* 0x10d689 EAX -> EAX */
int32_t count_matching_streams(uint32_t mask);
uint32_t field_10dfe0(void);
void guest_fn_1141a0(uint32_t a, uint32_t b); /* 0x1141a0 cdecl */
void guest_fn_1142cc(uint32_t a, uint32_t b); /* 0x1142cc cdecl */
void guest_fn_113c24(uint32_t a); /* 0x113c24 cdecl */
void guest_fn_11458c(uint32_t a, uint32_t b); /* 0x11458c cdecl */
void EF_CDECL release_midi_channel_114878(ef_addr32 driver, uint32_t channel);
void guest_fn_114994(uint32_t a, uint32_t b, uint32_t c); /* 0x114994 cdecl */
/* AIL trace wrappers and their targets: cdecl, EBX not preserved. */
#ifdef __WATCOMC__
#pragma aux trace_call_10311c parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_103148 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_1031a0 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_103244 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_1033c8 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_103504 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_1037e0 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_103b5c parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_103b90 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_11402c parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_114058 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_114170 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_1141a0 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_1142cc parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_113c24 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_11458c parm caller [] modify [eax ebx ecx edx]
#pragma aux release_midi_channel_114878 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_114994 parm caller [] modify [eax ebx ecx edx]
#endif
void guest_fn_1048b4(uint32_t first, uint32_t last); /* 0x1048b4 cdecl */
void guest_fn_104840(uint32_t first, uint32_t last); /* 0x104840 cdecl */
void guest_fn_1023b0(void); /* 0x1023b0 */
void guest_fn_1110c5(void); /* 0x1110c5 */
uint32_t guest_fn_c3f70(uint32_t size); /* 0xc3f70 EAX */
uint32_t guest_fn_101f88(uint32_t handle, uint32_t message, uint32_t a, uint32_t b); /* 0x101f88 cdecl */
void EF_CDECL update_dig_sample_gain_10535c(ef_addr32 sample);
void guest_fn_1052f0(uint32_t handle); /* 0x1052f0 cdecl */
#ifdef __WATCOMC__
#pragma aux guest_fn_1052f0 parm caller [] modify [eax ebx ecx edx]
#endif
uint32_t guest_fn_f8248(void); /* 0xf8248 */
void close_serial_driver_118290(ef_addr32 port);
void guest_fn_fa9d2(uint32_t object); /* 0xfa9d2 EAX */
void guest_fn_118428(uint32_t object, uint32_t command); /* 0x118428 EAX/EDX */
void guest_fn_fa8a0(ef_addr32 stream); /* 0xfa8a0 EAX */

/* runtime_libc.c */
void call_11d258_default(void);
int32_t round_at_decimal_exponent(int32_t exponent, volatile double value,
                                  int32_t requested, ef_addr32 destination);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux round_at_decimal_exponent parm routine [eax] value [eax] modify exact [eax]
#endif
int32_t adjust_decimal_exponent(int32_t exponent, ef_addr32 value);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux adjust_decimal_exponent parm [eax] [edx] value [eax] modify exact [eax edx]
#endif
ef_addr32 unsigned_to_text(uint32_t value, ef_addr32 destination, uint32_t radix);
ef_addr32 signed_to_text(int32_t value, ef_addr32 destination, uint32_t radix);
uint32_t apply_daylight_time_10e97f(ef_addr32 time_address);
#ifdef __WATCOMC__
#pragma aux apply_daylight_time_10e97f parm [eax] value [eax] modify exact [eax]
#endif
uint32_t is_leap_year(int32_t year);
uint32_t compare_dates_10e957(uint32_t first, uint32_t second, uint32_t third);
uint32_t triple_less_than(ef_addr32 first, ef_addr32 second);
ef_addr32 parse_decimal(ef_addr32 text, ef_addr32 result);
int32_t stream_getc(ef_addr32 stream);
uint32_t call_fa95f_from_start(uint32_t handle);
uint32_t elapsed_since_start(void);
uint32_t elapsed_centiseconds(void);
ef_addr32 localtime_110123(ef_addr32 time); /* localtime into the static record 0x4dd988 */
void store_flagged_value(uint32_t index, uint32_t value);
uint32_t lookup_slot_11024e(int32_t index);
void increment_17d7ba(void);
void decrement_17d7ba(void);
uint32_t scale_110f3c(uint32_t value);
uint32_t value_17d7b6(void);
uint32_t value_17d7ae(void);
uint32_t EF_CDECL exchange_slot_1113ac(uint32_t index, uint32_t value);
void for_each_slot_1113fb(void);
void for_each_slot_11144f(void);
void for_each_slot_1114a3(void);
void EF_CDECL set_rate_1114f7(uint32_t slot, uint32_t divisor);
void EF_CDECL set_period_111527(uint32_t slot, uint32_t value);
void guest_fn_11d258(uint32_t a, uint32_t b); /* 0x11d258 EAX/EDX */
uint32_t guest_fn_10e872(uint32_t a, uint32_t b); /* 0x10e872 EAX/EDX */
uint32_t guest_fn_10f1bf(ef_addr32 stream); /* 0x10f1bf EAX */
uint32_t guest_fn_fa95f(uint32_t handle, uint32_t a, uint32_t b); /* 0xfa95f EAX/EDX/EBX */
uint32_t guest_fn_11004b(void); /* 0x11004b */
uint32_t guest_fn_1100d2(uint32_t value, ef_addr32 buffer); /* 0x1100d2 EAX/EDX */
uint32_t guest_fn_110f0c(uint32_t value); /* 0x110f0c cdecl */
uint32_t guest_fn_101e70(void); /* 0x101e70 */
void guest_fn_101e78(void); /* 0x101e78 */

/* game_state_helpers.c */
void init_far_stub_b04(void);
void initialize_x32_services_e20(void); /* 0xe20, pre-main X-32 startup */
ef_addr32 record_for_kind(int32_t kind);
void update_aid_selection_1cd8(void);
uint8_t update_aid_situation_3668(void);
void tick_selector_1ef8(void);
void reset_selection_3cf0(void);
void select_entry_4bf8(void);
void init_sequence_5f60(void);
uint8_t object_category(ef_addr32 object);
void reset_slots_6e18(void);
void update_unit_90c0(int16_t index);
uint8_t read_buffered_char(void);
uint32_t read_record_ee0c(ef_addr32 record);
uint32_t read_record_eefc(ef_addr32 record);
uint32_t read_record_efe8(ef_addr32 record);
void read_record_f13c(ef_addr32 record);
uint8_t has_free_entry_117d4(void);
void sync_flag_12ec8(void);
uint32_t unit_in_state_169b4(int32_t index);
uint32_t record_kind_matches_16ab4(uint32_t index);
uint32_t cell_blocked_17480(uint32_t index, int32_t x);
void adjust_level_1cd90(void);
void select_tables_1d3c4(uint16_t code);
uint32_t guest_fn_a60(void); /* 0xa60 */
uint32_t guest_fn_510(uint32_t value); /* 0x510 EAX */
void guest_fn_a9c(uint32_t first, uint32_t second); /* 0xa9c EAX/EDX */
void guest_fn_9c3cf(uint32_t value); /* 0x9c3cf EAX */
uint32_t guest_fn_f60(uint32_t value); /* 0xf60 EAX */
void guest_fn_2fbc4(ef_addr32 buffer); /* 0x2fbc4 EAX */
void guest_fn_e710(void); /* 0xe710 */
void guest_fn_45a4(void); /* 0x45a4 */
void guest_fn_aca88(void); /* 0xaca88 */
void guest_fn_5f944(void); /* 0x5f944 */
void guest_fn_121f0(void); /* 0x121f0 */
void guest_fn_12160(void); /* 0x12160 */
void guest_fn_64fa4(void); /* 0x64fa4 */
void guest_fn_65960(void); /* 0x65960 */
void guest_fn_5f634(void); /* 0x5f634 */
void guest_fn_1f960(void); /* 0x1f960 */
void guest_fn_1f0c8(void); /* 0x1f0c8 */
void guest_fn_5f8a8(void); /* 0x5f8a8 */
void guest_fn_5f8d4(uint32_t value); /* 0x5f8d4 EAX */
void guest_fn_6bf4(void); /* 0x6bf4 */
void guest_fn_6b1c(void); /* 0x6b1c */
void guest_fn_6b50(void); /* 0x6b50 */
void guest_fn_14ef4(void); /* 0x14ef4 */
void guest_fn_150d4(void); /* 0x150d4 */
void guest_fn_6df0(uint32_t value); /* 0x6df0 EAX */
uint32_t guest_fn_2dba4(int32_t index); /* 0x2dba4 EAX -> AL */
void guest_fn_8f9c(int32_t index); /* 0x8f9c EAX */
void guest_fn_8fe4(int32_t index, uint32_t value); /* 0x8fe4 EAX/EDX */
uint32_t guest_fn_9cde8(ef_addr32 buffer, uint32_t size, uint32_t handle); /* 0x9cde8 EAX/EDX/EBX */
void guest_fn_e810(void); /* 0xe810 */
void guest_fn_e89c(void); /* 0xe89c */
uint32_t guest_fn_e95c(void); /* 0xe95c */
uint32_t guest_fn_ed30(void); /* 0xed30 */
uint32_t guest_fn_eaf8(void); /* 0xeaf8 */
uint32_t guest_fn_ec8c(void); /* 0xec8c */
uint32_t guest_fn_e990(void); /* 0xe990 */
uint32_t guest_fn_e980(void); /* 0xe980 */
uint32_t guest_fn_ef98(void); /* 0xef98 */
uint32_t guest_fn_f0ec(void); /* 0xf0ec */
uint16_t guest_fn_16984(int32_t index); /* 0x16984 EAX -> AX */
uint8_t guest_fn_174f8(uint32_t index); /* 0x174f8 EAX -> AL */

/* game_state_helpers2.c */
void update_record_1d700(int16_t index);
void push_event_1f878(uint32_t entry);
uint8_t confirm_dialog_27858(void);
void init_chain_28830(void);
void refresh_object_2a168(ef_addr32 object);
void init_entries_2a720(void);
void init_entries_2a7ac(ef_addr32 text, uint32_t slot);
void advance_position_316b8(void);
void set_general_view_2fbc4(ef_addr32 name); /* 0x2fbc4 */
void advance_position_31aec(void);
void update_angles_31d10(void);
void save_position_32260(void);
void show_notice_34390(void);
uint8_t check_files_343dc(void);
void compact_table_3458c(void);
void scan_entries_34f30(void);
void reset_flags_35144(void);
void select_screen_35ab8(ef_addr32 widget);
void copy_counts_35bb8(void);
void sync_list_363c4(void);
uint8_t any_accepts_37d3c(int16_t index);
uint8_t all_accept_37e60(int16_t index);
void redraw_screen_39204(void);
void apply_pending_394e0(void);
void reset_table_39dc4(void);
uint32_t guest_fn_121cc(uint32_t a, uint32_t b); /* 0x121cc */
void toggle_page_button(int16_t slot, int16_t page); /* 0x12d90, button_toggle.c */
void select_runtime_slot_group(uint16_t group, int16_t page); /* 0x122a0 */
void select_cockpit_stores_panel(void); /* 0x12f18 */
void step_cockpit_range(void); /* 0x1303c */
void select_entry_lock_mode(void); /* 0x13510 */
void select_cockpit_map_centering(void); /* 0x13a50 */
void select_cockpit_text_panel(void); /* 0x13d8c */
void select_cockpit_radar_panel(void); /* 0x13e14 */
void decrease_cockpit_range(void); /* 0x130a0 */
void select_auto_range(void); /* 0x12f9c */
void select_radar_priority(void); /* 0x13188 */
void show_target_data(void); /* 0x13148 */
void select_sea_eagle(void); /* 0x12fec */
void select_air_to_air_missile(void); /* 0x13108 */
void select_height_radar(void); /* 0x131d8 */
void select_sector_radar(void); /* 0x13234 */
void select_mfd1_attitude_ball(void); /* 0x1332c */
void select_radar_zoom(void); /* 0x1337c */
void select_view_down(void); /* 0x132f8 */
void select_view_forward(void); /* 0x132c0 */
void select_view_up(void); /* 0x1328c */
void toggle_mfd2(void); /* 0x133cc */
void cycle_tiald_camera(void); /* 0x1341c */
void select_tiald_field_of_view(void); /* 0x134a0 */
void toggle_tiald_fine_tracking(void); /* 0x135cc */
void select_tiald_laser(void); /* 0x13664 */
uint8_t aim_tiald_at_waypoint(void); /* 0x136d4 */
void select_tiald(void); /* 0x13854 */
void select_cockpit_map(void); /* 0x13988 */
void select_cockpit_map_zoom(void); /* 0x13a00 */
void increase_jtids_range(void); /* 0x13abc */
void decrease_jtids_range(void); /* 0x13b18 */
void select_jtids_ground_contacts(void); /* 0x13b6c */
void select_jtids_air_contacts(void); /* 0x13bbc */
void select_map_waypoints(void); /* 0x13c0c */
void select_map_target(void); /* 0x13c5c */
void select_mfd2_attitude_ball(void); /* 0x13cac */
void toggle_mfd3(void); /* 0x13cfc */
void show_stores_page(void); /* 0x13d4c */
void show_engine_page(void); /* 0x13dd4 */
void increase_dass_range(void); /* 0x13eb4 */
void decrease_dass_range(void); /* 0x13f08 */
void show_fuel_page(void); /* 0x13f5c */
void show_autopilot_page(void); /* 0x13f9c */
void toggle_autopilot(void); /* 0x13ff0 */
void cycle_autopilot_mode(void); /* 0x14124 */
void select_autopilot_axis(void); /* 0x1442c */
void autopilot_higher(void); /* 0x14504 */
void autopilot_lower(void); /* 0x14830 */
void select_ecm(void); /* 0x14ba0 */
void select_mfd3_attitude_ball(void); /* 0x14c0c */
void refresh_player_row_target(void); /* 0x85a24 */
void step_player_row_back(void); /* 0x85a60 */
int16_t next_station_of_category(uint8_t category); /* 0x85e74 AL -> AX */
void reset_cockpit_scroll_text(void); /* 0x1f910 */

void guest_fn_1d5cc(ef_addr32 p, int32_t v); /* 0x1d5cc */
void guest_fn_1d778(ef_addr32 record); /* 0x1d778 */
void guest_fn_1d7a4(ef_addr32 record); /* 0x1d7a4 */
uint32_t guest_fn_1d8a8(ef_addr32 record); /* 0x1d8a8 */
void guest_fn_1d954(ef_addr32 record); /* 0x1d954 */
uint32_t guest_fn_2949c(int32_t a, uint32_t b); /* 0x2949c */
void guest_fn_2a1fc(int32_t a, uint32_t b); /* 0x2a1fc */
void guest_fn_32414(uint32_t a, uint32_t b, uint32_t c); /* 0x32414 */
void guest_fn_34d94(uint32_t value); /* 0x34d94 */
void guest_fn_35218(void); /* 0x35218 */
uint32_t guest_fn_37c64(int32_t index, uint32_t sub); /* 0x37c64 */
uint32_t guest_fn_37cdc(int32_t index); /* 0x37cdc */
uint32_t guest_fn_37d88(int32_t index, uint32_t sub); /* 0x37d88 */
uint32_t guest_fn_37e00(int32_t index); /* 0x37e00 */
void guest_fn_391d0(void); /* 0x391d0 */
uint32_t guest_fn_39744(int32_t a, uint32_t b, int32_t c, uint32_t d); /* 0x39744 */
void guest_fn_39db0(uint32_t v); /* 0x39db0 */
void guest_fn_6b54c(ef_addr32 object); /* 0x6b54c */
uint32_t guest_fn_a4380(ef_addr32 a, ef_addr32 b); /* 0xa4380 */
ef_addr32 guest_fn_a46cc(ef_addr32 text); /* 0xa46cc */
void guest_fn_a4d90(ef_addr32 text); /* 0xa4d90 */
void guest_fn_a72d8(ef_addr32 node); /* 0xa72d8 */
void guest_fn_a7380(ef_addr32 node); /* 0xa7380 */
void guest_fn_ac7a8(ef_addr32 text); /* 0xac7a8 */
void guest_fn_ac9a0(ef_addr32 dialog); /* 0xac9a0 */
void guest_fn_c34cc(ef_addr32 text); /* 0xc34cc */
void guest_fn_d1e50(uint32_t v); /* 0xd1e50 */
void guest_fn_d65e8(void); /* 0xd65e8 */
void guest_fn_dd370(uint32_t a, uint32_t b, uint32_t c, ef_addr32 d); /* 0xdd370 */
void guest_fn_de580(ef_addr32 p); /* 0xde580 */
uint32_t load_shape_de864(ef_addr32 name); /* 0xde864 */
void guest_fn_e1730(void); /* 0xe1730 */

/* game_state_helpers3.c */
void run_timed_events_3cf08(void);
void run_timed_events_3db9c(void);
uint32_t code_in_set_41e24(uint32_t code);
void set_unit_mode_488f8(int16_t unit, uint8_t mode);
void update_marker_4bc80(ef_addr32 object);
void clear_pending_4ca90(void);
void draw_sprite_4d114(void);
void draw_sprite_4d180(void);
void set_ranges_4d5f0(void);
void step_sequence_54328(void);
void copy_message_54ba0(ef_addr32 message);
void handle_message_54ff4(ef_addr32 message);
void update_view_557e8(void);
uint8_t remember_value_56018(uint32_t value);
void adjust_level_5c07c(void);
void set_indicator_5f8d4(uint8_t mode);
void init_free_list_64fa4(void);
void release_entry_65360(uint8_t type, uint16_t id);
void check_range_65748(ef_addr32 object);
void check_range_657c4(ef_addr32 object);
uint8_t any_special_slot_6a090(void);
void notify_unit_6b444(int16_t unit);
void guest_fn_151c4(uint32_t a); /* 0x151c4 */
void guest_fn_46168(int32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0x46168 */
void guest_fn_4c78c(ef_addr32 a, ef_addr32 b); /* 0x4c78c */
void pick_marker_4c900(ef_addr32 groups, ef_addr32 list_head); /* 0x4c900, tactical_pick.c */
void guest_fn_4f314(ef_addr32 a, ef_addr32 b); /* 0x4f314 */
void guest_fn_4f7d0(void); /* 0x4f7d0 */
void guest_fn_544c0(void); /* 0x544c0 */
void guest_fn_54600(void); /* 0x54600 */
void guest_fn_546e8(int32_t unit, uint32_t v); /* 0x546e8 */
void guest_fn_54c10(int32_t unit); /* 0x54c10 */
ef_addr32 guest_fn_7489c(int32_t unit); /* 0x7489c */
void check_mission_goals_11820(void); /* 0x11820, mission_goals.c */
void guest_fn_759c(int32_t v); /* 0x759c */
ef_addr32 guest_fn_87f9c(uint32_t a, uint32_t b); /* 0x87f9c */
void guest_fn_8f644(uint32_t v); /* 0x8f644 */
void take_control_8f644(int16_t object); /* 0x8f644, player_aircraft.c */
void guest_fn_9e0c4(int32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x9e0c4 */
void guest_fn_ca620(int32_t address, int32_t y, int32_t x, uint32_t a, uint32_t b, uint32_t c); /* 0xca620 */

/* unit_flags.c */
void notify_player_unit_6c3d0(void);
void refresh_player_6c8e0(void);
void advance_state_7104c(void);
void adjust_zoom_7baa4(void);
uint8_t object_glyph_7fb9c(ef_addr32 object);
void reset_menu_80120(void);
uint32_t prepare_block_81308(void);
void trigger_sound_8160c(uint16_t index);
void select_object_895bc(ef_addr32 object);
void select_object_8960c(ef_addr32 object);
void force_select_898d4(ef_addr32 object);
uint32_t find_cell_8b9e8(int16_t x, int16_t z);
void toggle_flag_8daa0(int16_t unit);
void toggle_flag_8db20(int16_t unit);
void toggle_flag_8db80(int16_t unit);
void toggle_flag_8dbe0(int16_t unit);
void toggle_flag_8dc40(int16_t unit);
void toggle_flag_8dc94(int16_t unit);
void transition_indexed_object_state(int16_t index, uint8_t state); /* 0x6a1d0 AX/DL */
void update_approach_710a4(void); /* 0x710a4 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux update_approach_710a4 modify [eax]
#endif
void scan_unit_contact_links_73500(int16_t index);
uint8_t check_unit_link_candidate_73210(int16_t source, int16_t target, double range,
                                        double azimuth, double elevation, double azimuth_limit,
                                        double elevation_limit, uint32_t mode); /* 0x73210 */
void guest_fn_73c38(int32_t a); /* 0x73c38 */
void guest_fn_73d1c(int32_t a); /* 0x73d1c */
void guest_fn_7bc0(int32_t a, uint32_t b); /* 0x7bc0 */
void guest_fn_7fe8c(void); /* 0x7fe8c */
uint32_t guest_fn_d6f88(void); /* 0xd6f88 */
void guest_fn_d7158(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xd7158 */
uint32_t guest_fn_d75fc(uint32_t a); /* 0xd75fc */

/* camera_helpers.c */
void toggle_flag_8dcf4(int16_t unit);
void update_ticker_90828(void);
void init_entries_90a70(void);
void update_viewpoint_92f98(void);
void step_list_92ffc(void);
void update_camera_94484(void);
void look_at_unit_947c4(int16_t unit);
void look_from_player_94830(int16_t unit);
void look_at_target_94a1c(int16_t unit);
void update_progress_985f4(uint8_t channel, int32_t value);
void clear_tables_9a4d8(void);
void guest_fn_38284(int32_t a); /* 0x38284 */
void guest_fn_84678(void); /* 0x84678 */
uint32_t guest_fn_9125c(int32_t a); /* 0x9125c */
void guest_fn_91c48(uint32_t a); /* 0x91c48 */
void guest_fn_92070(void); /* 0x92070 */
void guest_fn_9457c(ef_addr32 a, ef_addr32 b); /* 0x9457c */
void guest_fn_95018(void); /* 0x95018 */
void guest_fn_98658(uint32_t a); /* 0x98658 */
void guest_fn_9a348(void); /* 0x9a348 */
uint32_t guest_fn_9c960(void); /* 0x9c960 */
void guest_fn_9e3f8(int32_t a); /* 0x9e3f8 */
void guest_fn_d099c(ef_addr32 a, ef_addr32 b); /* 0xd099c */
void guest_fn_d0ebc(ef_addr32 a, uint32_t b); /* 0xd0ebc */

/* line_of_sight.c */
void scale_words_1c60c(void);
uint8_t can_support_238c0(int32_t unit);
void latch_vectors_327e0(void);
void setup_dialog_41028(void);
void submit_view_5a8d0(void);
uint8_t request_los_66bf4(ef_addr32 object);
uint8_t request_los_66cd4(int16_t unit, ef_addr32 object);
uint8_t request_los_66d80(ef_addr32 object);
void draw_tactical_status_5aa64(uint8_t marker); /* 0x5aa64 AL */
void guest_fn_5af50(uint32_t a); /* 0x5af50 */
uint32_t guest_fn_7574c(int32_t a); /* 0x7574c */
uint32_t guest_fn_7b7d8(void); /* 0x7b7d8 */
ef_addr32 guest_fn_8ffe8(int32_t a); /* 0x8ffe8 */
void guest_fn_a4db0(ef_addr32 a); /* 0xa4db0 */
void guest_fn_a73cc(ef_addr32 a, ef_addr32 b, uint32_t c); /* 0xa73cc */
void guest_fn_abe44(ef_addr32 a); /* 0xabe44 */
void guest_fn_cf78c(void); /* 0xcf78c */
uint32_t guest_fn_d6694(void); /* 0xd6694 */

/* entity_helpers.c */
uint32_t find_in_archives_9cb20(uint32_t key); /* 0x9cb20 EAX */
uint32_t lookup_in_archives_9cb70(uint32_t key);
void close_request_9ce84(uint32_t flags);
int32_t parse_int(ef_addr32 text);
int32_t guest_strcmp(ef_addr32 first, ef_addr32 second);
void clamp_extents_a5000(ef_addr32 object);
void init_entities_a59d8(void);
void update_entities_a5a68(void);
void init_timers_a6940(ef_addr32 object);
void toggle_active_a7328(ef_addr32 object);
void wait_for_key_a89f0(void);
void script_if_equal_a8f80(ef_addr32 op);
void script_if_not_equal_a8fcc(ef_addr32 op);
void script_if_not_greater_a9014(ef_addr32 op);
void latch_previous_acb68(ef_addr32 record);
void guest_fn_a499c(uint32_t i); /* 0xa499c */
void guest_fn_a4ec0(ef_addr32 object); /* 0xa4ec0 */
void guest_fn_a4eec(ef_addr32 object); /* 0xa4eec */
void limit_widget_size_a5070(ef_addr32 widget); /* 0xa5070 */
void guest_fn_a51dc(ef_addr32 object); /* 0xa51dc */
void guest_fn_a54f0(ef_addr32 object); /* 0xa54f0 */
void guest_fn_a59ac(ef_addr32 object); /* 0xa59ac */
void guest_fn_a66a0(ef_addr32 object); /* 0xa66a0 */
void guest_fn_a6998(ef_addr32 object); /* 0xa6998 */
void guest_fn_a6a64(ef_addr32 object); /* 0xa6a64 */
void guest_fn_a729c(ef_addr32 first, ef_addr32 second); /* 0xa729c */
uint32_t guest_fn_a7b3c(uint32_t a); /* 0xa7b3c */
uint32_t guest_fn_b3b90(uint32_t a); /* 0xb3b90 */
void guest_fn_dc2e0(void); /* 0xdc2e0 */
uint32_t guest_fn_eb9f8(uint32_t a, uint32_t b); /* 0xeb9f8 */

/* entity_helpers2.c */
void randomize_orientation_b038c(void);
void perturb_orientation_b0448(void);
void free_object_b1740(ef_addr32 object);
void reset_view_tables_b1b10(void);
int32_t approx_length_b3988(uint32_t first, uint32_t second);
int32_t angle_of_b3b1c(int32_t x, int32_t y);
uint32_t code_in_set_bcb50(uint32_t code);
uint32_t code_pair_matches_bcec0(uint8_t value, uint8_t code);
uint32_t slot_type_is_special_bd490(uint8_t type, uint8_t flag);
uint32_t slot_usable_bd5a8(ef_addr32 object, int16_t slot);
void reset_slots_bd688(ef_addr32 object);
void count_slots_bd6d8(ef_addr32 object);
uint32_t records_differ_bf980(ef_addr32 object);
uint32_t records_differ_bf9d4(ef_addr32 object);
void guest_fn_b1814(ef_addr32 a, ef_addr32 b); /* 0xb1814 */
void guest_fn_b188c(ef_addr32 a, ef_addr32 b); /* 0xb188c */
void guest_fn_b18b8(ef_addr32 a, ef_addr32 b); /* 0xb18b8 */
void guest_fn_b1974(ef_addr32 a, ef_addr32 b); /* 0xb1974 */
void guest_fn_b19e4(ef_addr32 a, ef_addr32 b); /* 0xb19e4 */
void guest_fn_b1a3c(ef_addr32 a); /* 0xb1a3c */
void guest_fn_b1ae4(ef_addr32 a, ef_addr32 b); /* 0xb1ae4 */
uint32_t guest_fn_b3ae0(int32_t x, int32_t y); /* 0xb3ae0 */
uint32_t guest_fn_bd508(ef_addr32 o); /* 0xbd508 */
uint32_t guest_fn_bd554(ef_addr32 o); /* 0xbd554 */
void guest_fn_cbf00(void); /* 0xcbf00 */
uint32_t guest_fn_cf94a(uint32_t v); /* 0xcf94a */
void guest_fn_f8f8(void); /* 0xf8f8 */

/* engine_helpers.c */
void reset_view_c4105(void);
void redraw_ca17c(void);
void rebuild_tables_ca7e0(void);
uint32_t code_in_set_cc584(uint8_t code);
int32_t parse_int_cc76d(ef_addr32 text);
uint32_t pick_variant_cc894(uint8_t code);
uint8_t open_entry_cd150(int16_t number);
void init_keys_cd430(void);
void install_handlers_d1f10(void);
void count_hit_d37f4(ef_addr32 object);
void copy_block_d7c40(void);
void permute_block_d7e94(void);
void advance_position_d8358(int16_t delta);
void reset_scale_dc3d5(void);
uint32_t query_mouse_ddc88(void);
void mouse_request_de12c(void);
uint32_t mouse_request_de2d8(void);
void mouse_request_de4b0(void);
void guest_fn_8b8(uint32_t code, ef_addr32 block); /* 0x8b8 */
uint32_t guest_fn_a0de0(int32_t n, uint32_t v); /* 0xa0de0 */
uint32_t guest_fn_a1a10(int32_t n); /* 0xa1a10 */
uint32_t guest_fn_a45b3(void); /* 0xa45b3 */
void guest_fn_abde4(void); /* 0xabde4 */
uint32_t guest_fn_c3f50(int32_t x, int32_t y); /* 0xc3f50 */
void guest_fn_c4a50(ef_addr32 a); /* 0xc4a50 */
void guest_fn_ca874(ef_addr32 a, ef_addr32 b); /* 0xca874 */
void purge_groups_cb9f4(ef_addr32 head, ef_addr32 tail, ef_addr32 list, uint32_t extra, ef_addr32 updates, int32_t update_count); /* 0xcb9f4 EAX/EDX/EBX/ECX + 2 stack, ret 8 */
void guest_fn_d663c(ef_addr32 a); /* 0xd663c */
void guest_fn_d7bf0(void); /* 0xd7bf0 */
void render_terrain_quad(ef_addr32 stream); /* 0xd8170 */
void draw_horizon_last_quad(void);
void draw_horizon_clipped_quad(void);
int32_t project_horizon_corners(void);
int32_t rescale_horizon_corners(void);
#ifdef __WATCOMC__
#pragma aux draw_horizon_last_quad parm [] modify exact [eax]
#pragma aux draw_horizon_clipped_quad parm [] modify exact [eax]
#pragma aux project_horizon_corners parm [] value [eax] modify exact [eax]
#pragma aux rescale_horizon_corners parm [] value [eax] modify exact [eax]
#endif

void guest_fn_dc2c0(void); /* 0xdc2c0 */

/* runtime_helpers2.c */
void fill_channel_e0870(void);
uint8_t setup_sound_e1194(void);
uint8_t any_device_e1260(void);
void rewrite_template_ea4c0(void);
uint32_t resolve_entry_eb9f8(uint32_t key, ef_addr32 object);
ef_addr32 parse_format_flags(ef_addr32 text, ef_addr32 spec);
void read_script_line_f2c78(void);
void read_script_token_f2cd0(void);
uint8_t read_buffered_char_f45d8(void);
ef_addr32 push_node_f57d4(void);
void count_slots_f88e8(ef_addr32 object);
void reset_slots_f8938(ef_addr32 object);
uint32_t decrement_f8a78(ef_addr32 object);
uint32_t map_mode_fc08c(uint8_t mode, uint16_t flag);
uint8_t query_video_mode_fc478(uint32_t mode);
void initialize_vesa_fc534(void);
void release_vesa_buffers(void); /* 0xfc440 */
uint32_t find_linear_mode_fc4e4(void);
uint32_t guest_fn_b3db0(uint32_t a); /* 0xb3db0 */
void guest_fn_e06ac(void); /* 0xe06ac */
uint32_t guest_fn_e0b10(ef_addr32 a); /* 0xe0b10 */
uint32_t guest_fn_e0b88(ef_addr32 a); /* 0xe0b88 */
void guest_fn_e10a0(ef_addr32 a); /* 0xe10a0 */
void guest_fn_e1110(uint32_t a); /* 0xe1110 */
void guest_fn_e115c(uint32_t a); /* 0xe115c */
void guest_fn_eb698(uint32_t a, ef_addr32 object); /* 0xeb698 */

/* runtime_helpers3.c */
ef_addr32 insert_heap_block_10d5c7(ef_addr32 block);
ef_addr32 alloc_stream_buffer_10f071(ef_addr32 stream);
uint32_t midi_data_length_111d98(uint32_t status);
uint32_t byte_swap_111f50(uint32_t value);
#ifdef __WATCOMC__
#pragma aux midi_data_length_111d98 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux byte_swap_111f50 parm caller [] value [eax] modify [eax ebx ecx edx]
#endif
void strip_extension_113c24(ef_addr32 path);
void set_owner_slot_114994(ef_addr32 owner, uint32_t slot, uint32_t index);
#ifdef __WATCOMC__
#pragma aux strip_extension_113c24 parm caller [] modify [eax ebx ecx edx]
#pragma aux set_owner_slot_114994 parm caller [] modify [eax ebx ecx edx]
#endif
/* AIL allocation, DPMI range locks and the 0x1112ed trace wrapper: cdecl,
 * EBX not preserved (0x104840 and 0x1048b4 load it from the stack). */
#ifdef __WATCOMC__
#pragma aux allocate_and_init_1047a4 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux free_block_1047c4 parm caller [] modify [eax ebx ecx edx]
#pragma aux stack_range_104908 parm caller [] modify [eax ebx ecx edx]
#pragma aux stack_range_104920 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_104920 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_104840 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_1048b4 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_101ff4 parm caller [] modify [eax ebx ecx edx]
#endif
/* AIL timer trace wrappers: cdecl, EBX/ECX/EDX not preserved. */
#ifdef __WATCOMC__
#pragma aux trace_call_102144 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux trace_call_102198 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux trace_call_102228 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_1022dc parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_101f88 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux apply_default_record_1132b8 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux stop_object_105334 parm caller [] modify [eax ebx ecx edx]
#pragma aux install_xmidi_driver_1133f8 parm caller [] value [eax] modify [eax ebx ecx edx]
#endif
/* AIL digital driver install and its callees: cdecl, EBX/ECX/EDX not preserved. */
#ifdef __WATCOMC__
#pragma aux install_dig_driver_105e38 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux apply_defaults_105c94 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_10585c parm caller [] value [eax] modify [eax ebx ecx edx]
#endif
uint32_t configure_dig_format_10585c(ef_addr32 state);
#ifdef __WATCOMC__
#pragma aux configure_dig_format_10585c parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux trace_call_101f44 parm caller [] modify [eax ebx ecx edx]
#endif
void clear_buffered_record_117ea8(ef_addr32 record);
uint32_t alloc_serial_state_117f14(ef_addr32 record);
int32_t ring_pop_1184c4(ef_addr32 record);
void serial_reset_1185ec(ef_addr32 record);
void serial_set_flow_118664(ef_addr32 record, uint32_t enable);
void serial_set_dtr_118694(ef_addr32 record, uint32_t enable);
void serial_set_rts_1186cc(ef_addr32 record, uint32_t enable);
void alloc_records_11c020(uint32_t count);
void free_records_11c06c(void);
int32_t trig_lookup_11f308(int32_t x);
int32_t trig_lookup_11f460(int32_t x);
int32_t trig_full_circle_11f4d8(int32_t angle);
uint8_t guest_fn_9c430(uint32_t port); /* 0x9c430 EAX -> AL, inb */
void guest_fn_117b0c(uint32_t port, uint32_t value); /* 0x117b0c EAX/EDX, outb */
void guest_fn_11f2d3(void); /* 0x11f2d3 */
void guest_fn_11f2d5(void); /* 0x11f2d5 */
ef_addr32 guest_fn_e8733(uint32_t count, uint32_t size); /* 0xe8733 EAX/EDX -> EAX */

/* ui_widget_helpers.c */
int32_t push_handler_9c3cf(uint32_t handler);
ef_addr32 accept_network_session_title_3444c(ef_addr32 widget);

ef_addr32 copy_string_9d749(ef_addr32 destination, ef_addr32 source); /* 0x9d749 EAX/EDX */
void set_axis_9d7ac(uint32_t a, uint32_t b);
void set_axis_9d80c(uint32_t a, uint32_t b);
void reset_parser_state_9d938(void);
uint32_t parse_decimal_9d964(ef_addr32 text);
ef_addr32 skip_line_9da50(ef_addr32 text);
ef_addr32 page_slot_a0da8(int16_t index);
ef_addr32 select_page_slot_a0de0(int16_t page_id, int16_t index);
void clear_page_slot_a0f4c(int16_t index);
void flag_page_slot_a14c8(int16_t index);
int32_t record_type_value_a17e8(int16_t id);
void copy_record_header_a1824(ef_addr32 destination, int16_t id);
void refresh_children_a6998(ef_addr32 widget);
void redraw_children_a7104(ef_addr32 widget);
void redraw_all_children_a7260(ef_addr32 widget);
void notify_group_a729c(ef_addr32 widget, ef_addr32 other);
void enable_widget_a72d8(ef_addr32 widget);
void save_table_a7e4c(void);
void restore_table_a7e88(void);
void apply_operation_a983c(ef_addr32 op);
void guest_fn_a66cc(ef_addr32 widget, uint32_t mode); /* 0xa66cc EAX/EDX */
void guest_fn_a6808(ef_addr32 widget); /* 0xa6808 EAX */

/* list_helpers.c */
void append_node_aa1e4(ef_addr32 node);
void append_child_aa228(ef_addr32 node);
void append_node_aa270(ef_addr32 node);
void resolve_child_aa2b4(ef_addr32 node);
void advance_counters_b0404(void);
void free_entry_array_b16c0(ef_addr32 record);
void free_entry_array_b1700(ef_addr32 record);
void free_object_array_b17d4(ef_addr32 record);
void update_ring_b3d74(void);
void init_stack_pool_b3e48(void);
void release_stack_pool_b3f0c(void);
void fill_level_table_ba40c(ef_addr32 table, uint8_t mode);
void unlink_node_bc594(ef_addr32 node, ef_addr32 head_a, ef_addr32 head_b);
uint32_t is_kind_bcbc0(uint32_t kind);
uint32_t find_kind10_bd344(ef_addr32 ref, ef_addr32 list);
uint32_t contact_in_range_bd39c(ef_addr32 check, ef_addr32 contact, int32_t x, int32_t y, ef_addr32 list); /* 0xbd39c */
uint32_t is_active_bec84(ef_addr32 object);

/* engine_helpers3.c */
void build_default_path_9c980(ef_addr32 buffer);
void release_mode_buffer_c3328(void);
void free_buffers_c37ec(void);
void clear_record_flags_ca5e4(void);
uint32_t group_flag_negative_cc1ac(uint8_t group, uint32_t index, ef_addr32 head_addr);
uint32_t group_flag_zero_cc1ec(uint8_t group, uint32_t index, ef_addr32 head_addr);
uint32_t group_flag_positive_cc22c(uint8_t group, uint32_t index, ef_addr32 head_addr);
uint32_t script_store_step_cd20c(uint32_t value);
int32_t queue_pop_cd5f4(void);
uint16_t mouse_button_count_cdf60(void);
void mouse_read_motion_ce02c(ef_addr32 out_x, ef_addr32 out_y);
uint32_t mouse_read_buttons_ce064(void);
void latch_values_ce328(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
void collapse_screen_1e480(uint8_t mode, int32_t colour);
ef_addr32 apply_pending_events_ce944(ef_addr32 object);
void forward_record_cf78c(void);
ef_addr32 copy_record9_d0858(ef_addr32 destination, ef_addr32 source);
void init_bounds_d0b68(ef_addr32 record);
void remap_palette_d65a8(ef_addr32 destination, ef_addr32 source);
void init_module_d6dc4(void);
void build_path_d7040(ef_addr32 buffer, ef_addr32 second);
void reset_clip_dcc10(void);
void reset_clip_dcc54(void);
void guest_fn_eb478(ef_addr32 text); /* 0xeb478 EAX */
void guest_fn_ce830(ef_addr32 object, uint32_t value); /* 0xce830 EAX/EDX */
void guest_fn_cf3a4(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0xcf3a4 EAX/EDX/EBX/ECX/stack */
void guest_fn_101c54(void); /* 0x101c54 */
void initialize_ail_trace_101c54(void); /* 0x101c54, cold no-debug branch */
void initialize_ail_irq_tables_110fd4(void); /* 0x110fd4, before INT 21h */
uint16_t guest_ail_irq_enter_110fd9(void);
uint64_t guest_ail_irq8_vector_query_11105b(uint32_t vector);
uint32_t guest_ail_irq8_realmode_query_111065(uint32_t vector);
uint16_t guest_ail_code_selector_111089(void);
void guest_ail_irq8_install_111097(uint32_t vector, uint32_t handler,
                                    uint16_t selector);
void guest_ail_timer_setup_1110ab(uint32_t slot_offset, uint32_t callback);
void guest_ail_irq_exit_1110b3(void);
void guest_fn_d6df0(void); /* 0xd6df0 */
void guest_fn_cdf48(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xcdf48 EAX/EDX/EBX/ECX */

/* runtime_helpers4.c */
uint32_t open_device_e0b88(ef_addr32 value);
uint8_t refresh_slot_e5830(ef_addr32 object);
void compute_rect_e5960(ef_addr32 record);
int32_t compare_strings_e5c03(ef_addr32 a, ef_addr32 b, uint32_t count); /* 0xe5c03 EAX/EDX */
void enter_handler_eb448(uint32_t value);
void uint_to_extended_eff7f(uint32_t value, ef_addr32 destination);
void or_flag_mask_f79b0(void);
uint32_t check_entry_f88a0(ef_addr32 object, int16_t index);
void release_list_node_fa77b(ef_addr32 object);
uint8_t classify_kind_fc050(uint8_t kind);
void query_video_fc6c8(uint32_t value);
void guest_fn_e10e0(void); /* 0xe10e0 */
void place_window_element_e59cc(ef_addr32 window, ef_addr32 element);
void guest_fn_eb25a(uint32_t value); /* 0xeb25a EAX */
void guest_fn_f6124(void); /* 0xf6124 */
uint16_t guest_fn_bd4e0(uint32_t value); /* 0xbd4e0 EAX -> AX */
uint16_t guest_fn_f8a30(ef_addr32 object); /* 0xf8a30 EAX -> AX */
uint16_t guest_fn_f89e0(ef_addr32 object); /* 0xf89e0 EAX -> AX */

/* tiny_helpers.c */
uint32_t far_to_linear_9c024(uint32_t value);
uint32_t high_word_9c1a1(uint32_t value);
uint32_t identity_9c1b1(uint32_t value);
uint32_t half_word_9c960(void);
void copy_head_9d780(ef_addr32 destination, ef_addr32 source);
void set_axis_9d794(uint32_t a, uint32_t b);
uint16_t store_table_entry_9dde0(ef_addr32 destination, uint32_t index);
void set_flag_a41c8(void);
void clear_flag_a41d0(void);
void call_edd49_a455b(uint32_t incoming);
ef_addr32 apply_a4cb4_a4d90(ef_addr32 key);
ef_addr32 apply_a4b80_a4db0(ef_addr32 key);
ef_addr32 apply_a5ef8_a6018(ef_addr32 key);
ef_addr32 enable_found_widget_a7318(ef_addr32 root, ef_addr32 name);
uint32_t first_link_a75fc(ef_addr32 object);
ef_addr32 default_path_a7b70(void);
uint32_t read_counter_b3d68(void);
void clear_pair_baf24(ef_addr32 pair);
uint32_t release_by_key_bc450(ef_addr32 key, uint32_t extra);
void clear_byte_c8e38(void);
void clear_byte_c8fdc(void);
void clear_byte_c90c0(void);
ef_addr32 signed_to_digits_cbd0f(int32_t value, ef_addr32 buffer, uint32_t base);
ef_addr32 script_cursor_data_cd29c(void);
void call_d16d0_d16fc(uint32_t value);
uint32_t read_byte_d6f88(void);
ef_addr32 build_path_d7070(ef_addr32 second);
uint32_t read_field_d7738(ef_addr32 record);
uint32_t read_field_d7748(ef_addr32 record);
void append_two_e7cd0(ef_addr32 first, ef_addr32 second);
uint32_t read_link_ea414(void);
void store_triple_ea864(ef_addr32 destination, uint32_t a, uint32_t b, uint32_t c);
void refresh_object_f13ac(ef_addr32 object);
void scroll_line_up_f13c8(ef_addr32 icon);
void scroll_page_up_f13f0(ef_addr32 icon);
void scroll_line_down_f1418(ef_addr32 icon);
void scroll_page_down_f149c(ef_addr32 icon);
void scroll_line_left_f1520(ef_addr32 icon);
void scroll_page_left_f1548(ef_addr32 icon);
void scroll_line_right_f1570(ef_addr32 icon);
void scroll_page_right_f15f4(ef_addr32 icon);
void drag_vertical_slider_f1678(ef_addr32 icon);
void drag_horizontal_slider_f1728(ef_addr32 icon);
void uninstall_x87_emulation_edd49(uint32_t incoming); /* 0xedd49 */
uint8_t disable_x87_emulator_10e7b5(uint32_t offset, uint32_t selector); /* 0x10e7b5 */
#ifdef __WATCOMC__
#pragma aux disable_x87_emulator_10e7b5 parm [eax] [edx] value [al] modify exact [eax edx]
#endif
uint32_t guest_fn_bc4da(ef_addr32 key, uint32_t extra); /* 0xbc4da EAX/EDX -> EAX */
void guest_fn_cbcc5(uint32_t value, ef_addr32 buffer, uint32_t base); /* 0xcbcc5 EAX/EDX/EBX */
void guest_fn_d16d0(uint32_t value, uint32_t mode); /* 0xd16d0 EAX/EDX */

/* runtime_helpers5.c */
void emit_display_list_d17d0(void);
void reset_engine_e4264(void);
void merge_flag_fields_f8010(void);
uint32_t set_video_mode_fc600(uint32_t mode);
void set_vesa_bank_fc69c(uint32_t bank);
void present_vesa_banked_c3d7c(void);
void guest_fn_d170c(uint32_t value); /* 0xd170c EAX */
void guest_fn_d175c(uint32_t value); /* 0xd175c EAX */
void guest_fn_d1860(uint32_t value); /* 0xd1860 EAX */
void guest_fn_cd7a0(void); /* 0xcd7a0 */

/* ui_state_helpers.c */
void recompute_total_a4030(void);
uint32_t handle_key_a7be8(uint8_t modifier);
void toggle_view_state_a9d48(void);
void swap_records_e65d8(ef_addr32 a, ef_addr32 b);
uint8_t scan_code_class_faa30(uint8_t code);
void guest_fn_a3fe0(void); /* 0xa3fe0 */
void guest_fn_a410c(void); /* 0xa410c */
void guest_fn_a3da0(void); /* 0xa3da0 */
void guest_fn_a7df4(void); /* 0xa7df4 */
void guest_fn_a7e20(void); /* 0xa7e20 */
void guest_fn_f41c4(void); /* 0xf41c4 */

/* game_helpers4.c */
void reinit_screens_5fd8(void);
void update_flag_6b1c(void);
int32_t pick_count_a9a8(void);
void apply_two_a4b80_b544(void);
uint32_t fill_random_ef5c(ef_addr32 destination);
void run_12d90_pair_13950(void);
uint32_t unit_active_16984(uint32_t index);
uint32_t unit_kind1_with_target_16a04(uint32_t index);
uint32_t unit_kind_6_or_7_16a3c(uint32_t index);
uint32_t unit_kind_b_or_flag_16a74(uint32_t index);
uint32_t find_slot_kind_17434(int16_t unit_id);
uint32_t unit_target_differs_174c8(uint32_t index, int32_t value);
uint32_t unit_kind_allows_174f8(uint32_t index);
uint32_t selected_unit_visible_1b52c(void);
uint16_t guest_fn_173c4(uint32_t index); /* 0x173c4 EAX -> AX */

/* game_helpers5.c */
ef_addr32 alloc_cleared_e744(uint32_t count);
void select_stage_byte_1d778(ef_addr32 object);
uint32_t advance_stage_1d8a8(ef_addr32 object);
void forget_record_1e130(int16_t index);
void free_list_node_28a34(void);
void set_flag_ranges_2af20(void);
void reset_flag_ranges_2af64(void);
uint32_t unit_has_id_2db64(int16_t id, uint32_t slot);
void reset_state_35528(void);
void start_screen_357a4(void);
void mark_slot_35cc8(void);
ef_addr32 find_tagged_node_3cd6c(void);
void tick_timer_3ce30(void);
uint32_t is_kind_3_to_10_41ec8(uint32_t kind);
void clear_slots_41f24(void);
void reset_queue_46038(void);
void advance_ticks_48020(void);
void check_flags_4be88(ef_addr32 object);
void reset_text_50c70(void);
uint32_t text_ends_with_colon_50dc8(void);
void note_extension_52128(void);
void mark_slot_54eb4(ef_addr32 message);
void mark_slot_54f04(ef_addr32 message);
void clear_pending_55050(ef_addr32 message);
void copy_payload_550d8(ef_addr32 message);
void set_name_56d18(uint32_t value);
void handle_message_56e94(ef_addr32 message);
void notify_unit_57160(ef_addr32 message);
void notify_unit_571b8(ef_addr32 message);
void handle_entry_57620(ef_addr32 message);
void reset_range_5ea64(void);
void process_entries_62504(void);
void store_631bc_65d18(void);
void copy_table_689f0(void);
void request_68a2c(void);
void clear_unit_flag_73d1c(int16_t unit_id);
void reset_selection_7597c(void);
void reset_slots_77be0(void);
uint8_t guest_fn_1d8e8(ef_addr32 object); /* 0x1d8e8 EAX -> AL */
void guest_fn_a42f4(void); /* 0xa42f4 */
void guest_fn_b1e0(void); /* 0xb1e0 */
void launch_group_mission_b1e0(void);
void guest_fn_ab74(void); /* 0xab74 */
void guest_fn_413b0(void); /* 0x413b0 */
void guest_fn_45ba0(void); /* 0x45ba0 */
void guest_fn_4ce4c(uint32_t a, uint32_t b); /* 0x4ce4c EAX/EDX */
void guest_fn_50d04(void); /* 0x50d04 */
void guest_fn_56d40(uint32_t value); /* 0x56d40 EAX */
void guest_fn_789d0(uint32_t a, ef_addr32 b); /* 0x789d0 EAX/EDX */
void guest_fn_56ed0(void); /* 0x56ed0 */
void guest_fn_cd2e8(int32_t value); /* 0xcd2e8 EAX */
void add_to_rwr_65030(uint8_t kind, int16_t id, uint8_t emitter);
void guest_fn_e7c50(int32_t a, int32_t b, uint32_t c); /* 0xe7c50 EAX/EDX/EBX */
uint16_t guest_fn_631bc(void); /* 0x631bc -> AX */

/* game_helpers6.c */
void refresh_all_624f4(void);
uint32_t unit_slot_value_7556c(int16_t unit_id);
void expand_table_7632c(void);
void pool_append_7a51c(ef_addr32 text);
ef_addr32 pool_take_7a54c(void);
void flush_pool_7a5bc(void);
void alloc_buffers_7b3c8(void);
void reset_menu_7eec4(void);
void show_menu_item_802e0(int16_t item);
void show_menu_item_80314(void);
ef_addr32 find_entry_815b4(ef_addr32 key);
uint8_t advance_state_8461c(void);
uint8_t unit_has_slot_84a80(int16_t unit_id);
void reset_flags_85b70(void);
void process_ring_880c8(void);
void activate_8965c(ef_addr32 object);
void activate_89990(ef_addr32 object);
uint8_t table_contains_8c064(uint32_t value);
void maybe_retarget_8d554(int16_t unit_id);
void update_view_94880(ef_addr32 argument);
void reset_mode_98280(void);
void select_handlers_982a0(void);
ef_addr32 alloc_zeroed_984f0(uint32_t size);
ef_addr32 pool_alloc_zeroed_9850c(uint32_t size);
void shift_tables_9bb64(ef_addr32 record);
void record_tally_history_9b8a0(void);
void guest_fn_6454c(void); /* 0x6454c */
void collect_node_contacts_62edc(void); /* 0x62edc */
void rank_air_contacts_633ac(void); /* 0x633ac */
void guest_fn_62b84(void); /* 0x62b84 */
void collect_view_contacts_62b84(void);
void guest_fn_7a480(void); /* 0x7a480 */
void guest_fn_b3d00(void); /* 0xb3d00 */
void guest_fn_d76f4(uint32_t value, uint32_t flags); /* 0xd76f4 EAX/EDX */
void guest_fn_802ac(uint32_t value); /* 0x802ac EAX */
uint32_t guest_fn_d771c(uint32_t value); /* 0xd771c EAX -> EAX */
void guest_fn_878c8(ef_addr32 node); /* 0x878c8 EAX */
void guest_fn_725dc(int32_t unit); /* 0x725dc EAX */
void park_on_carrier_725dc(int16_t object); /* 0x725dc, carrier_deck.c */
void guest_fn_980e8(uint32_t value); /* 0x980e8 EAX */
uint8_t guest_fn_ddbe0(void); /* 0xddbe0 -> AL */

/* game_helpers7.c */
uint32_t apply_slot_7dec(int16_t unit_id, uint8_t table, uint8_t index);
uint8_t find_free_slot_825c(uint8_t table);
void update_table_slots_8f4c(uint8_t table);
void run_unit_slots_8f9c(int16_t unit_id);
uint32_t random_clamped_ab2c(int16_t center, int16_t spread);
uint32_t find_entry_11770(uint32_t a, uint32_t b, uint32_t c);
uint32_t take_charge_17538(int16_t index);
uint32_t point_in_box_1e1c0(ef_addr32 box, int32_t x, int32_t y, int32_t z);
void age_timers_1e684(void);
uint32_t queue_pop_1f8c4(void);
int32_t translate_and_call_237c8(ef_addr32 vector);
void clear_part_flags_266f8(ef_addr32 object);
uint32_t max_magnitude_2888c(uint32_t a, uint32_t b, uint32_t c);
uint8_t try_assign_2b508(int16_t unit_id);
uint32_t find_linked_unit_2bb64(int16_t unit_id);
void update_buttons_33e78(void);
void set_buttons_35fbc(void);
void set_buttons_36004(void);
void set_buttons_36964(void);
void set_buttons_369ac(void);
int32_t count_live_38674(int16_t index);
uint32_t node_position_386f8(int16_t index);
uint8_t guest_fn_7d20(ef_addr32 a, ef_addr32 b); /* 0x7d20 EAX/EDX -> AL */
void step_table_slot_8cc4(uint8_t table, uint8_t index); /* 0x8cc4 AL/DL */
void dispatch_unit_event_46254(uint32_t source, int32_t target, uint32_t kind, uint32_t arg,
                               uint32_t stack_a, uint32_t stack_b); /* 0x46254, unit_event_dispatch.c; ret 8 */
void guest_fn_b39ec(uint32_t a, uint32_t b, uint32_t c); /* 0xb39ec EAX/EDX/EBX */
void guest_fn_26744(ef_addr32 object); /* 0x26744 EAX */
void guest_fn_26960(ef_addr32 object); /* 0x26960 EAX */
void guest_fn_26b60(int32_t value); /* 0x26b60 EAX */
void update_scene_weapon_26b60(int16_t index, uint8_t part); /* 0x26b60, scene_turret.c */
uint16_t guest_fn_2c454(ef_addr32 a, int32_t b, uint32_t c, uint32_t d); /* 0x2c454 EAX/EDX/EBX/ECX -> AX */
void guest_fn_2b558(int32_t unit, int32_t neighbor); /* 0x2b558 AX/DX */
void guest_fn_33630(void); /* 0x33630 */
void guest_fn_a520c(ef_addr32 button, int32_t value, uint32_t mode, uint32_t flag); /* 0xa520c EAX/EDX/EBX/ECX */

/* game_helpers8.c */
void read_line_3c558(void);
void store_plane_pixel_3c94c(int16_t row, int16_t column, int16_t value);
void draw_grid_3d904(void);
void draw_input_page_3d37c(void); /* 0x3d37c */
uint8_t all_entries_ready_3da24(void);
void reset_words_45694(void);
void reset_tables_45ba0(void);
void retire_entries_46128(ef_addr32 object);
int32_t max_difference_50770(void);
void release_slot_55784(ef_addr32 message);
void apply_action_55b80(ef_addr32 message);
void bump_counter_562d8(uint32_t key, int16_t slot);
void guest_fn_ceccc(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e); /* 0xceccc EAX/EDX/EBX/ECX/stack */
uint8_t guest_fn_a0e98(int32_t id); /* 0xa0e98 EAX -> AL */
ef_addr32 guest_fn_bfcfc(ef_addr32 a, ef_addr32 b); /* 0xbfcfc EAX/EDX -> EAX */
void guest_fn_2b708(int32_t unit); /* 0x2b708 EAX */
void guest_fn_8873c(int32_t a, ef_addr32 unit, uint32_t c, ef_addr32 target); /* 0x8873c EAX/EDX/EBX/ECX */

/* game_helpers9.c */
void handle_owner_message_57218(ef_addr32 message);
void clear_owner_slot_5736c(ef_addr32 message);
void rebuild_slot_mask_58028(void);
ef_addr32 find_node_653d8(uint32_t kind, uint32_t id);
void fill_random_table_685ac(void);
void reset_view_6900c(void);
uint32_t find_named_record_699f4(ef_addr32 text);
uint32_t next_unit_6a148(uint32_t start);
void load_waypoint_752d0(int16_t unit_id);
uint32_t sum_slot_weights_755c8(int16_t unit_id, uint8_t filter);
void assign_slot_77088(ef_addr32 unit, uint8_t slot);
uint32_t map_value_7ae0c(int32_t a, int32_t b);
uint32_t squared_distance_7f7dc(ef_addr32 vector);
void show_menu_value_8018c(int16_t item, uint32_t value);
void guest_fn_56004(void); /* 0x56004 */
void guest_fn_56208(void); /* 0x56208 */
uint32_t guest_fn_9d524(ef_addr32 a, ef_addr32 b); /* 0x9d524 EAX/EDX */
void guest_fn_76f58(ef_addr32 unit, ef_addr32 record); /* 0x76f58 EAX/EDX */
uint8_t guest_fn_d70a0(uint32_t value); /* 0xd70a0 AL -> AL */

/* game_helpers10.c */
void load_resource_1f0c8(void);
void set_owner_pair_2d894(int16_t owner, uint32_t stack_first, uint32_t stack_second);
void show_status_34a04(void);
void show_status_34a38(void);
void show_status_34a68(void);
void init_list_391d0(void);
void send_unit_command_7ae4(int16_t unit_id, uint8_t a, uint8_t b, uint8_t kind);
uint32_t guest_fn_c3670(ef_addr32 a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0xc3670 EAX/EDX/EBX/ECX/stack, ret 4 */
void guest_fn_2da54(int32_t owner); /* 0x2da54 EAX */
void guest_fn_c36b4(ef_addr32 a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f); /* 0xc36b4 EAX/EDX/EBX/ECX/stack, ret 8 */
void guest_fn_740e4(int32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0x740e4 EAX/EDX/EBX/ECX/stack, ret 4 */

/* game_helpers11.c */
void plot_trail_3cc94(ef_addr32 start);
void init_screen_413b0(void);
void refresh_widget_507dc(void);
uint32_t wait_command_50e84(void);
void reset_selection_540d0(void);
void request_name_54e80(uint32_t value);
void send_slot_command_77034(int16_t unit_id, int16_t value, uint8_t kind);
void guest_fn_3cc28(ef_addr32 text); /* 0x3cc28 EAX */
ef_addr32 guest_fn_3c994(ef_addr32 text); /* 0x3c994 EAX -> EAX */
void guest_fn_50ca4(void); /* 0x50ca4 */
void guest_fn_50d9c(void); /* 0x50d9c */

/* game_helpers12.c */
void send_unit_pending_54688(int16_t unit_id, uint8_t value);
void send_owner_pending_546e8(int16_t owner, uint8_t value);
void send_object_block_54720(int16_t object_id);
void refresh_scene_formation_37934(ef_addr32 group);
void send_object_part_54784(int16_t object_id, int16_t part);
void send_vector_55dac(ef_addr32 vector, uint16_t value);
void send_record_word_55dec(ef_addr32 record);
void send_object_params_55e1c(int16_t object_id, uint8_t kind, uint16_t extra);
void send_unit_params_55e94(int16_t unit_id, uint8_t kind);
void send_object_words_55f0c(int16_t object_id, uint16_t b, uint16_t c, uint16_t d);
void send_triple_56f6c(void);
void send_player_57_570c8(void);
void guest_fn_78aa8(ef_addr32 text); /* 0x78aa8 EAX */

/* runtime_helpers6.c */
uint32_t call_9de08_9ddfc(ef_addr32 text);
uint32_t abs_a28f2(int32_t value);
void set_global_ab838(uint32_t value);
uint32_t get_global_b3d60(void);
uint32_t get_global_b3f48(void);
uint32_t get_global_b3f50(void);
uint32_t get_global_c3824(void);
uint32_t get_global_c382c(void);
int32_t random_modulo_b55a4(ef_addr32 record);
uint16_t guest_fn_9de08(ef_addr32 text, uint32_t flag); /* 0x9de08 EAX/EDX */

/* runtime_helpers7.c */
void build_path_9c9c0(ef_addr32 buffer, ef_addr32 name);
void set_clip_9d7d4(int32_t x, int32_t y);
uint32_t append_base_name_9dc88(ef_addr32 scratch, ef_addr32 path, ef_addr32 name);
void clear_page_slot_9f7d0(int16_t index, uint32_t value);
void set_page_slot_9f808(int16_t index, uint32_t value, uint8_t flags, uint32_t position);
void copy_page_words_a0d58(int16_t offset, uint16_t count, ef_addr32 source);
int32_t find_chain_entry_a0018(uint16_t key_high, uint16_t key_low);
uint32_t find_page_pair_a1a90(int16_t page, int32_t key);
void set_page_entry_a2634(int16_t index, int16_t entry, uint32_t value);
uint32_t guest_fn_9c858(ef_addr32 text); /* 0x9c858 EAX -> EAX */
void guest_fn_a207c(ef_addr32 target, ef_addr32 slot); /* 0xa207c EAX/EDX */

/* runtime_helpers8.c */
void install_handlers_a3acc(void);
void dispatch_entry_a33a4(uint32_t entry);
void dispatch_all_a33f0(void);
ef_addr32 find_registered_a4678(ef_addr32 key);
ef_addr32 run_widget_a4dd0(ef_addr32 widget);
void move_widget_a5484(ef_addr32 widget, int16_t x, int16_t y);
void toggle_children_a570c(ef_addr32 widget, uint8_t state);
void guest_fn_a32e8(uint32_t entry); /* 0xa32e8 EAX */
void guest_fn_a334c(uint32_t entry); /* 0xa334c EAX */
void guest_fn_a3824(uint32_t entry); /* 0xa3824 EAX */
void guest_fn_ac5f8(uint32_t value); /* 0xac5f8 EAX */
void guest_fn_ac9e8(void); /* 0xac9e8 */
void guest_fn_a51dc(ef_addr32 widget); /* 0xa51dc EAX */
void guest_fn_a739c(ef_addr32 widget, uint32_t state); /* 0xa739c EAX/EDX */
void guest_fn_a56f8(ef_addr32 widget); /* 0xa56f8 EAX */
void guest_fn_a6038(void); /* 0xa6038 */

/* runtime_helpers9.c */
void store_params_10710(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t stack_e, uint8_t stack_f);
void set_widget_params_a5b1c(ef_addr32 widget, uint32_t a, uint16_t b, uint16_t c, uint16_t stack_d);
uint32_t query_device_d9ba0(uint32_t code, uint32_t arg, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 stack_out_c, ef_addr32 stack_out_d);
void guest_fn_a32e8(uint32_t entry); /* 0xa32e8 EAX */
void guest_fn_a334c(uint32_t entry); /* 0xa334c EAX */
void guest_fn_a3824(uint32_t entry); /* 0xa3824 EAX */
void guest_fn_ac5f8(uint32_t value); /* 0xac5f8 EAX */
void guest_fn_ac9e8(void); /* 0xac9e8 */
void guest_fn_a51dc(ef_addr32 widget); /* 0xa51dc EAX */
void guest_fn_a739c(ef_addr32 widget, uint32_t state); /* 0xa739c EAX/EDX */
void guest_fn_a56f8(ef_addr32 widget); /* 0xa56f8 EAX */
void guest_fn_a6038(void); /* 0xa6038 */

/* game_helpers13.c */
void reset_selection_state_1ad8(void);
uint8_t schedule_allows_2d78(uint8_t owner, uint8_t other, int16_t index, uint32_t time);
uint8_t refresh_selection_3d74(void);
uint8_t slot_matches_unit_7b38(uint8_t group, uint8_t slot, int16_t unit_id);
uint8_t guest_fn_3aa8(uint32_t value); /* 0x3aa8 EAX -> AL */
uint8_t guest_fn_3b1c(uint32_t value); /* 0x3b1c EAX -> AL */

/* game_helpers14.c */
void sort_pairs_946c(void);
void fill_mission_list_94fc(void); /* 0x94fc */
uint8_t find_kind8_entry_9e38(ef_addr32 object, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c);
uint32_t read_record_ed80(ef_addr32 dest);
uint32_t text_width_159a0(ef_addr32 text);
void guest_fn_e810(void); /* 0xe810 */
void guest_fn_e89c(void); /* 0xe89c */
uint32_t guest_fn_e980(void); /* 0xe980 */
uint32_t guest_fn_e95c(void); /* 0xe95c */
uint32_t guest_fn_ed30(void); /* 0xed30 AL */

/* game_helpers15.c */
uint32_t find_special_slot_173c4(int16_t owner);
void reset_loop_state_1d318(void);
void build_circle_1fd88(void);
void build_circle_1fe4c(void);
void guest_fn_1a580(void); /* 0x1a580 */
void guest_fn_18a68(void); /* 0x18a68 */
void guest_fn_5331c(void); /* 0x5331c */

/* game_helpers16.c */
void confirm_dialog_277d8(int16_t slot);
void command_linked_units_2b3b0(int16_t owner, uint8_t kind);
void command_unit_and_peers_2b444(int16_t unit_id, uint8_t kind);
uint8_t owner_check_fails_2c6dc(int16_t owner);
void guest_fn_dd370(uint32_t a, uint32_t b, uint32_t c, ef_addr32 d); /* 0xdd370 EAX/EDX/EBX/ECX */
void guest_fn_dc250(void); /* 0xdc250 */
void guest_fn_474b8(int32_t a, int32_t b, uint32_t c); /* 0x474b8 EAX/EDX/EBX */
void report_unit_contact_474b8(int16_t unit, int16_t other, uint8_t kind); /* 0x474b8, contact_report.c */
uint8_t guest_fn_2c0ec(int32_t a); /* 0x2c0ec EAX -> AL */
uint16_t guest_fn_2bbd0(int32_t a); /* 0x2bbd0 EAX -> AX */
uint8_t guest_fn_2bfcc(int32_t a); /* 0x2bfcc EAX -> AL */
uint8_t guest_fn_2c17c(int32_t a); /* 0x2c17c EAX -> AL */

/* game_helpers17.c */
void draw_markers_2f740(void);
uint32_t find_record_at_cell_37b44(int16_t x, int16_t y);
void set_scaled_table_38750(uint16_t a, uint16_t b, uint16_t scale, uint8_t d, uint8_t stack_e, uint8_t stack_f, uint8_t stack_g);
void build_circle_39960(void);
void draw_percent_ring_39a0c(ef_addr32 point, int16_t percent); /* 0x39a0c EAX/DX */
void refresh_selected_unit_40428(void);
uint32_t classify_entry_48ae8(int16_t unit_id, int16_t entry);
void guest_fn_a0ea8(int32_t a, uint32_t b, int32_t c, uint32_t d); /* 0xa0ea8 EAX/EDX/EBX/ECX */
uint32_t guest_fn_cd7f0(int32_t value); /* 0xcd7f0 EAX -> EAX */
void guest_fn_401ac(int32_t owner, uint32_t b, uint32_t c); /* 0x401ac EAX/EDX/EBX */
void guest_fn_cd12e(ef_addr32 format, uint32_t a, uint32_t b); /* 0xcd12e cdecl */

/* game_helpers18.c */
void next_token_50d04(void);
void refresh_owner_entries_544f8(void);
void apply_part_message_54804(ef_addr32 message);
void apply_unit_message_54f4c(ef_addr32 message);
void send_record_state_55aac(ef_addr32 record);
void send_unit_options_56444(int16_t unit_id, uint16_t word_a, uint16_t word_b);
void guest_fn_548e0(int32_t unit); /* 0x548e0 EAX */
void send_unit_state_548e0(int32_t index); /* 0x548e0, unit_packet.c */

/* game_helpers19.c */
void apply_params_message_566b4(ef_addr32 message);
void forward_command_message_572b4(ef_addr32 message);
void send_table_entry_573d0(int16_t index, uint8_t value);
void place_map_entry_90ac4(int16_t id, int32_t x, int32_t z, int32_t y);

/* game_helpers20.c */
ef_addr32 find_named_entry_81354(ef_addr32 key);
uint8_t find_row_slot_821f8(uint16_t value, int16_t row);
void store_scaled_vector_831a4(ef_addr32 out, int32_t x, int32_t y, int32_t z);
uint32_t page_row_85c90(int16_t index);
void flag_first_hit_887d0(void);
uint32_t guest_fn_a1a40_key(ef_addr32 key); /* 0xa1a40 EAX -> EAX (older no-argument guest_fn_a1a40 omits the EAX input) */
int32_t segment_hits_object_d0470(int16_t id, int32_t x, int32_t y, int32_t z); /* 0xd0470 AX/EDX/EBX/ECX -> EAX */

/* game_helpers21.c */
uint8_t period_elapsed_89bf0(void);
void draw_nearby_effects_8b988(int32_t x, int32_t y);
void link_effect_8ba30(ef_addr32 effect);
void draw_effects_at_camera_8bb18(void);
uint32_t select_slot_8c930(int16_t page_id);
void draw_record_8e5f0(ef_addr32 record);
void scan_trigger_zones_8e664(int32_t x, int32_t y, int32_t z); /* EAX/EDX/EBX */
void install_handlers_8f9e8(void);
uint32_t guest_fn_8fdf0(int32_t value); /* 0x8fdf0 EAX -> EAX */
void guest_fn_8e664(uint32_t x, uint32_t y, uint32_t z); /* 0x8e664 EAX/EDX/EBX */
void guest_fn_9e094(int32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0x9e094 EAX/EDX/EBX/ECX/stack, ret 4 */

/* game_helpers22.c */
void init_menu_entries_8fa84(void);
void build_path_8fd70(ef_addr32 buffer, ef_addr32 first, ef_addr32 second, ef_addr32 third);
void draw_chain_97464(void);
void init_chain_97a4c(void);
void guest_fn_978e8(ef_addr32 record); /* 0x978e8 EAX */
void guest_fn_974b8(void); /* 0x974b8 */

/* game_helpers23.c */
void refresh_record_2a1c4(ef_addr32 record);
uint32_t sum_owner_weights_2af78(int16_t owner, uint8_t filter);
void draw_cross_3bc60(uint32_t marker, int32_t x, int32_t y);
void draw_box_3bc90(int16_t colour, int32_t x, int32_t y);
void blit_cursor_4d1ec(int32_t x, int32_t y, uint32_t key);
void guest_fn_cec00(int32_t colour, int32_t x1, int32_t y1, int32_t x2, int32_t y2); /* 0xcec00 EAX/EDX/EBX/ECX/stack, ret 4 */

/* tiny_helpers2.c */
void nop_106a8(void);
void nop_151c4(void);
void nop_392fc(void);
void nop_3930c(void);
void nop_54b9c(void);
void nop_68a28(void);
void nop_76944(void);
void nop_80d88(void);
void nop_81864(void);
void nop_866d4(void);
void nop_9be0c(void);
void nop_e7a30(void);
void nop_eb259(void);
void nop_fc8c0(void);
void nop_fd162(void);
void nop_10483c(void);
void nop_d7760(void);
void nop_9d770(void);
void nop_54008(void);
void nop_9d774(uint32_t stack_a, uint32_t stack_b);
void set_flag_151c8(void);
uint32_t call_2dba4_17474(int16_t index);
void set_global_39310(int16_t value);
uint8_t return_true_3ce2c(void);
uint8_t get_byte_3efa0(void);
uint8_t get_byte_4904c(void);
uint8_t return_false_4b188(void);
void set_flag_54efc(void);
void copy_byte_57134(ef_addr32 record);
uint32_t get_flag_7eebc(void);
uint32_t get_flag_810ec(void);
void set_mode_85cf8(void);
void set_global_8bde0(uint32_t value);
uint32_t return_zero_8f3c0(void);
uint8_t return_esc_cc8e0(void);
uint32_t get_global_ce08c(void);
uint32_t abs_cf94a(int32_t value);
void set_word_d76f4(ef_addr32 record, uint16_t value);
uint16_t get_word_d76fc(ef_addr32 record);
void set_word_d7714(ef_addr32 record, uint16_t value);
int32_t get_high_word_d771c(ef_addr32 record);
uint32_t get_dword_d7730(ef_addr32 record);
uint32_t get_dword_d7754(ef_addr32 record);
void set_dword_d7758(ef_addr32 record, uint32_t value);
uint32_t get_dword_d775c(ef_addr32 record);
void set_dword_d7800(ef_addr32 record, uint32_t value);
uint32_t get_global_e2b54(void);
uint32_t get_address_e2fd5(void);
uint32_t get_address_ebd30(void);
uint32_t get_address_ebd36(void);
uint32_t get_global_fa89a(void);
int32_t muldiv_fddb0(int32_t a, int32_t b, int32_t c);
#ifdef __WATCOMC__
#pragma aux muldiv_fddb0 parm [eax] [edx] [ebx] value [eax] modify exact [eax]
#endif
uint32_t return_zero_109e6c(void);
uint32_t return_zero_10d9e0(void);
uint32_t block_start_10d1f4(ef_addr32 block);


/* runtime_helpers10.c */
void update_widget_metrics_a63c0(ef_addr32 widget);
ef_addr32 set_widget_bit6_a73cc(ef_addr32 root, ef_addr32 name, uint8_t flag);
void move_widget_a74bc(ef_addr32 widget, int16_t x, int16_t y);
void show_widget_a7588(ef_addr32 widget, ef_addr32 text);
ef_addr32 find_child_by_name_a788c(ef_addr32 widget, ef_addr32 key);
void fill_entries_a8060(void);
uint32_t select_list_node_a9d0c(void);
uint32_t guest_fn_e284c(uint32_t a, uint32_t b); /* 0xe284c EAX/EDX */
void guest_fn_a7510(ef_addr32 widget, ef_addr32 text); /* 0xa7510 EAX/EDX */

/* runtime_helpers11.c */
void redraw_widget_ac9a0(ef_addr32 widget);
uint32_t list_has_match_b0554(ef_addr32 a, ef_addr32 b, ef_addr32 list);
void free_record_b1840(ef_addr32 record);
void free_nested_record_b19a0(ef_addr32 record);
void set_table_entry_b4e74(int16_t index, uint8_t byte_b, uint8_t byte_a, uint16_t word_b, uint32_t stack_word_a, ef_addr32 stack_object);
ef_addr32 find_node_b55f8(ef_addr32 list, ef_addr32 a, ef_addr32 b, uint8_t kind);
void guest_fn_ac980(int32_t a, int32_t b, int32_t c, int32_t d); /* 0xac980 EAX/EDX/EBX/ECX */
uint16_t guest_fn_ca9fc(uint32_t a, uint32_t b); /* 0xca9fc EAX/EDX -> AX */
void guest_fn_cc768(ef_addr32 block); /* 0xcc768 EAX */

/* runtime_helpers12.c */
uint32_t restore_list_state_a992c(void);
void clamp_cursor_ac7f0(void);
void update_columns_b0238(ef_addr32 list, int16_t count);
void free_node_list_b18b8(ef_addr32 head, ef_addr32 other);
void free_record_b1918(ef_addr32 record);
ef_addr32 find_child_b4c20(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context);
ef_addr32 find_sibling_b4c7c(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context);
int32_t frame_index_b56d0(int16_t column, int16_t row, ef_addr32 object);
uint32_t count_special_entries_bd508(ef_addr32 record);
uint32_t count_entries_bd554(ef_addr32 record);
ef_addr32 find_target_be438(uint32_t key_a, uint32_t key_b, ef_addr32 list);
uint16_t guest_fn_b0208(ef_addr32 list, uint32_t column, uint32_t field); /* 0xb0208 EAX/EDX/EBX -> AX */
uint16_t guest_fn_cc1ac(uint32_t a, uint32_t b, uint32_t c); /* 0xcc1ac EAX/EDX/EBX -> AX */
uint16_t guest_fn_b549c(int32_t value); /* 0xb549c EAX -> AX */

/* runtime_helpers13.c */
ef_addr32 find_child_b4cdc(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context);
ef_addr32 find_sibling_b4d38(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context);
uint32_t has_free_run_bd73c(ef_addr32 object, int16_t width);
uint32_t record_has_valid_entry_bd86c(ef_addr32 record);
uint32_t nth_match_exists_bd8c8(uint8_t kind, int16_t index, uint8_t sub, ef_addr32 target, ef_addr32 stack_list);
uint32_t count_valid_entries_becc0(ef_addr32 object);
uint16_t guest_fn_cc22c(uint32_t a, uint32_t b, uint32_t c); /* 0xcc22c EAX/EDX/EBX -> AX */
uint16_t guest_fn_bd7cc(ef_addr32 entry, uint32_t kind); /* 0xbd7cc EAX/EDX -> AX */

/* runtime_helpers14.c */
void set_record_links_ca1c8(ef_addr32 record, uint32_t link, uint16_t word_a, uint16_t word_b,
                            uint32_t stack_word_c, uint8_t stack_set_first, uint8_t stack_set_second);
void free_kind2_nodes_ca838(ef_addr32 head, ef_addr32 other);
void translate_bytes_cabb0(ef_addr32 destination, ef_addr32 source);
void copy_matching_fields_cabe8(ef_addr32 list_a, ef_addr32 list_b);
void tick_slot_timers_cb688(ef_addr32 head);
uint8_t guest_fn_cbef4(uint32_t value); /* 0xcbef4 EAX -> AL */

/* runtime_helpers15.c */
void lookup_tiles_cbc54(ef_addr32 grid, ef_addr32 list);
uint32_t node_has_negative_flag_cc468(uint8_t kind, ef_addr32 list);
uint32_t count_open_entries_cc840(ef_addr32 object);
void free_table_blocks_cd7a0(void);
uint32_t forward_word_cd81c(int16_t stack_value);


/* runtime_helpers16.c */
uint32_t claim_device_slot_d70a0(uint8_t priority);
uint32_t add_word_d7704(ef_addr32 record, uint16_t delta);
int32_t scale_by_magnitude_d77dc(int16_t a, int16_t b);
void shift_window_d7bf0(void);


/* game_helpers24.c */
void set_view_origin_dc21c(uint32_t stack_a, uint32_t stack_b, uint32_t stack_y, uint32_t stack_x);
void rotate_point_dc7e4(ef_addr32 out, int16_t a, int16_t b);
void halve_triple_to_fit16_dc890(ef_addr32 a, ef_addr32 b, ef_addr32 c);
uint32_t text_width_4_dced0(ef_addr32 text);
uint32_t text_width_5_dd10c(ef_addr32 text);
uint32_t text_width_6_dd210(ef_addr32 text);
uint32_t text_width_raw_dd650(ef_addr32 text);
void get_view_state_dd988(ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c, ef_addr32 out_d,
                          ef_addr32 stack_e, ef_addr32 stack_f, ef_addr32 stack_g, ef_addr32 stack_h);
uint32_t read_plane_pixel_dec4c(int32_t x, int32_t y);


/* game_helpers25.c */
int32_t read_stream_byte_df21b(ef_addr32 stream);
void scan_stream_unget_df244(uint32_t character, ef_addr32 stream);
#ifdef __WATCOMC__
#pragma aux scan_stream_unget_df244 parm [eax] [edx] modify exact []
#endif

uint32_t dispatch_clear_latch_1c53c(uint32_t index);
#ifdef __WATCOMC__
#pragma aux dispatch_clear_latch_1c53c parm [eax] value [eax] modify exact [eax]
#endif
uint8_t rows_clear_e17b8(uint32_t column, int32_t first_row, int32_t count);
void draw_glyph_e3040(uint32_t color, uint32_t x, uint32_t y, uint32_t glyph);
void draw_text_e30e0(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text);
uint32_t find_word_backwards_e3908(uint32_t value);


/* runtime_helpers17.c */
void select_page_e3c6c(uint32_t stack_page);
void set_settings_e6120(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t stack_e);
void set_page_word_e7c50(int16_t page, uint16_t value, int16_t index);
uint16_t get_page_word_e7c90(int16_t page, int16_t index);
int32_t compare_nocase_eb374(ef_addr32 a, ef_addr32 b, int32_t count);
ef_addr32 bsearch_entries_eb4dc(ef_addr32 key_ptr, ef_addr32 table, int32_t count);


/* game_helpers26.c */
uint32_t assign_page_words_68e84(uint32_t object);
void record_word_7a5f0(uint32_t index);
void match_default_key_aae6c(void);


/* game_helpers26.c */
uint32_t assign_page_words_68e84(uint32_t object);
void record_word_7a5f0(uint32_t index);
void match_default_key_aae6c(void);


/* game_helpers26.c */
uint32_t assign_page_words_68e84(uint32_t object);
void record_word_7a5f0(uint32_t index);
void match_default_key_aae6c(void);
uint8_t test_indexed_object_bit(int16_t index, uint16_t bit); /* 0x68ccc AX/DX -> AL, object_flags.c */
void initialize_packed_vector_record(ef_addr32 dst, ef_addr32 src); /* 0x11c0b4, packed_vector.c */
#ifdef __WATCOMC__
#pragma aux initialize_packed_vector_record parm [eax] [edx] modify exact []
#endif

/* runtime_helpers18.c */
uint32_t find_node_position_aafe8(ef_addr32 out_index, ef_addr32 out_group, ef_addr32 target);
uint32_t alloc_zeroed_ab840(uint32_t size);


/* game_helpers27.c */
void activate_node_65410(uint32_t a, uint32_t b, uint32_t c, uint8_t kind,
                         uint16_t stack_word, uint8_t stack_b, uint8_t stack_c);
void advance_countdown_y_6583c(void);
void advance_countdown_x_658cc(void);
void pick_random_pair_7aa3c(void);
void claim_slot_82168(int16_t owner, int16_t row, uint8_t kind);
int32_t muldiv_saturate_833a0(int32_t a, int32_t b, int32_t c);
void guest_fn_29dd0(int32_t value); /* 0x29dd0 EAX */
void guest_fn_29b14(int32_t value); /* 0x29b14 EAX */

/* game_helpers28.c */
uint8_t all_ready_56ba8(void);
void mark_ready_56cbc(ef_addr32 message);
void mark_ready_56efc(ef_addr32 message);
void forward_slot_message_56f30(ef_addr32 message);
uint8_t all_ready_56ffc(void);
void mark_ready_570fc(ef_addr32 message);
void count_and_forward_577e8(ef_addr32 message);
void push_history_6319c(uint16_t value);
uint8_t history_contains_631fc(uint16_t value);
void count_pending_77748(void);
void set_owner_name_789d0(uint8_t owner, ef_addr32 name);
void latch_mode_word_8b5f0(ef_addr32 pointer);
uint32_t step_generator_a45b3(void);
uint32_t find_id_a4640(uint16_t id);
void clear_id_table_a4e6c(void);
void update_mouse_request_a9cd0(void);
void set_pending_name_ac7a8(ef_addr32 name);
uint32_t ratio_lookup_b3ae0(uint32_t a, uint32_t b);
void reset_clip_bounds_c58cc(uint32_t stack_a, uint32_t stack_b);
void load_sincos_dc7bc(uint32_t angle);
void update_station_part_8f22c(int16_t unit, uint8_t slot); /* 0x8f22c AX/DL */
void guest_fn_57820(ef_addr32 message); /* 0x57820 EAX */

/* game_helpers28.c */
uint8_t all_ready_56ba8(void);
void mark_ready_56cbc(ef_addr32 message);
void mark_ready_56efc(ef_addr32 message);
void forward_slot_message_56f30(ef_addr32 message);
uint8_t all_ready_56ffc(void);
void mark_ready_570fc(ef_addr32 message);
void count_and_forward_577e8(ef_addr32 message);
void push_history_6319c(uint16_t value);
uint8_t history_contains_631fc(uint16_t value);
void count_pending_77748(void);
void set_owner_name_789d0(uint8_t owner, ef_addr32 name);
void latch_mode_word_8b5f0(ef_addr32 pointer);
uint32_t step_generator_a45b3(void);
uint32_t find_id_a4640(uint16_t id);
void clear_id_table_a4e6c(void);
void update_mouse_request_a9cd0(void);
void set_pending_name_ac7a8(ef_addr32 name);
uint32_t ratio_lookup_b3ae0(uint32_t a, uint32_t b);
void reset_clip_bounds_c58cc(uint32_t stack_a, uint32_t stack_b);
void load_sincos_dc7bc(uint32_t angle);
void update_station_part_8f22c(int16_t unit, uint8_t slot); /* 0x8f22c AX/DL */
void guest_fn_57820(ef_addr32 message); /* 0x57820 EAX */

/* game_helpers29.c */
void clear_word_tables_92f0(void);
void send_chat_line_56ccc(void);
void release_pending_73924(int16_t unit_id, int16_t slot_id);
void fill_random_pairs_81868(void);
void raise_gauge_90c2c(int16_t index);
void move_targets_90c6c(void);
void copy_page_byte_a0b98(int16_t from, int16_t row, int16_t to);
void refresh_flagged_object_a4b08(ef_addr32 object);
int32_t rate_divisor_df2b0(void);
void release_saved_handle_e3b58(void);
uint32_t advance_window_f2141(int32_t count, ef_addr32 window);
void draw_text_f261c(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text);
void draw_text_f29ec(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text);
void remember_request_f41a8(void);
void apply_request_f41c4(void);
void latch_words_f5e6c(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint32_t stack_e, uint32_t stack_f);
void guest_fn_f25b0(uint32_t color, uint32_t x, uint32_t y, uint32_t glyph); /* 0xf25b0 EAX/EDX/EBX/ECX */
void guest_fn_f2960(uint32_t color, uint32_t x, uint32_t y, uint32_t glyph); /* 0xf2960 EAX/EDX/EBX/ECX */

/* game_helpers30.c */
void tick_object_timer_6330(ef_addr32 object);
void tick_countdown_47f48(void);
void copy_row_words_49cd4(ef_addr32 object);
void reset_unit_links_8ccec(int16_t unit_id);
ef_addr32 new_stream_9d114(uint32_t owner);
void rebuild_id_table_a4e14(void);
void tidy_chain_a7204(ef_addr32 object);
void select_draw_handlers_c3a74(void);
uint32_t clear_failed_entry_f8988(ef_addr32 object);
uint32_t count_kind_entries_f89e0(ef_addr32 object);
uint32_t count_filled_entries_f8a30(ef_addr32 object);
uint32_t decrement_last_entry_f8acc(ef_addr32 object);
uint32_t count_set_entries_f8e14(ef_addr32 object);
int32_t has_active_entry_fabf0(ef_addr32 object);
void guest_fn_56a4c(void); /* 0x56a4c */
ef_addr32 guest_fn_9d060(uint32_t size); /* 0x9d060 EAX -> EAX */

/* game_helpers31.c */
uint8_t request_returns_cf_a00(uint32_t argument);
void run_owner_action_15af0(uint32_t slot, uint8_t arg);
void fire_idle_action_1851c(void);
void update_current_mode_2546c(void);
void pop_triple_2a970(void);
void reset_list_view_3711c(void);
void build_ring_table_3a2d0(void);
void probe_cursor_cell_3cd9c(void);
void tick_countdown_47fbc(void);
void cycle_frame_54210(void);
void update_records_5437c(void);
void emit_and_advance_d628(void);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_2b0 parm [eax] [edx] modify []
#endif
void guest_fn_2b0(ef_addr32 request, ef_addr32 result); /* 0x2b0 EAX/EDX */
void guest_fn_15b7c(uint32_t slot, uint32_t extra); /* 0x15b7c EAX/EDX */
uint16_t guest_fn_169b4(uint32_t slot); /* 0x169b4 EAX -> AX */
uint16_t guest_fn_16a04(uint32_t slot); /* 0x16a04 EAX -> AX */
uint16_t guest_fn_16a3c(uint32_t slot); /* 0x16a3c EAX -> AX */
void guest_fn_16034(uint32_t slot, uint32_t extra); /* 0x16034 EAX/EDX */
void scan_engagements_16034(uint32_t index, uint32_t skip); /* 0x16034 EAX/DL */
void send_unit_state_packet_54c10(uint32_t index); /* 0x54c10 EAX */
void handle_unit_contact_73ec(ef_addr32 a, ef_addr32 b); /* 0x73ec EAX/EDX */
void integrate_flight_1d954(ef_addr32 obj); /* 0x1d954 EAX */
void steer_pitch_to_waypoint_1dc20(ef_addr32 obj); /* 0x1dc20 EAX */
void guest_fn_161d4(uint32_t slot, uint32_t extra); /* 0x161d4 EAX/EDX */
void guest_fn_16588(uint32_t slot, uint32_t extra); /* 0x16588 EAX/EDX */
void guest_fn_1d420(void); /* 0x1d420 */
void guest_fn_801e4(uint32_t a, uint32_t b, uint32_t c); /* 0x801e4 EAX/EDX/EBX */
uint8_t guest_fn_6aeb4(int32_t index); /* 0x6aeb4 EAX -> AL */
uint8_t choose_fighter_target_6aeb4(int16_t index); /* 0x6aeb4 AX -> AL, fighter_target.c */
void guest_fn_abe44(ef_addr32 text); /* 0xabe44 EAX */
void guest_fn_a42f4(void); /* 0xa42f4 */
void guest_fn_a4030(void); /* 0xa4030 */
uint16_t guest_fn_7b2f4(uint32_t a, int32_t b, int32_t c); /* 0x7b2f4 EAX/EDX/EBX -> AX */
void guest_fn_47f9c(void); /* 0x47f9c */
void guest_fn_8f4c(uint32_t frame); /* 0x8f4c EAX */
uint8_t guest_fn_40820(ef_addr32 address); /* 0x40820 EAX -> AL */
void guest_fn_1d700(int32_t index); /* 0x1d700 EAX */
void guest_fn_1e130(void); /* 0x1e130 */
void guest_fn_a78bc_name(ef_addr32 root, ef_addr32 name); /* 0xa78bc EAX/EDX */
void guest_fn_43020(void); /* 0x43020 */

/* game_helpers32.c */
void clear_counters_56208(void);
void run_with_temp_state_5b288(uint8_t a, uint16_t b, uint16_t c, uint8_t d);
void build_ring_table_5b9a8(void);
void draw_tactical_flight_readout_5bd8c(void); /* 0x5bd8c */
void draw_tactical_altitude_scale_5ba10(int16_t x, int16_t y); /* 0x5ba10 AX/DX */
void build_ring_table_64498(void);
void send_or_defer_748f4(int16_t unit_id, uint32_t b, uint32_t c, uint8_t kind);
void reset_slot_entries_8cae8(ef_addr32 object);
uint32_t next_free_object_9075c(uint32_t start);
void pair_with_target_948c4(int16_t target_id);
void apply_camera_record_97a94(int16_t index);
int32_t advance_camera_chain_97b18(void); /* 0x97b18 */
void step_camera_chain_974b8(void); /* 0x974b8 */
void read_camera_record_97ca8(ef_addr32 out_x, ef_addr32 out_y, ef_addr32 out_z, ef_addr32 out_a,
                              ef_addr32 stack_b, ef_addr32 stack_c);
void guest_fn_5b2f0(void); /* 0x5b2f0 */
void guest_fn_8f07c(ef_addr32 object); /* 0x8f07c EAX */
uint8_t guest_fn_906b4(int32_t id); /* 0x906b4 EAX -> AL */

/* game_helpers33.c */
void store_pending_name_57714(void);
void update_flight_62454(void);
void collect_marked_objects_7775c(void);
void install_input_tables_97f90(void);
uint8_t read_stream_char_9d170(ef_addr32 stream);
void guest_fn_625d8(void); /* 0x625d8 */
void collect_radar_contacts_625d8(void); /* 0x625d8, view_contacts.c */
void guest_fn_6322c(void); /* 0x6322c */
uint32_t guest_fn_d5d18(ef_addr32 name); /* 0xd5d18 EAX -> EAX */
uint32_t guest_fn_9cde8(ef_addr32 buffer, uint32_t count, uint32_t owner); /* 0x9cde8 EAX/EDX/EBX -> EAX */

/* game_helpers34.c */
void unlink_record_9fe1c(int16_t id);
void fill_page_cell_a0ebc(ef_addr32 source);
void apply_page_cell_a2698(int16_t slot, int16_t column);
void accumulate_offsets_a36b0(void);
void remove_id_a4718(uint16_t id);
void append_id_a479c(uint16_t id);
void push_front_id_a4820(uint16_t id);
void guest_fn_a2728(int32_t slot, int32_t a, int32_t b, int32_t c); /* 0xa2728 EAX/EDX/EBX/ECX */

/* game_helpers35.c */
uint8_t has_enemy_link_2c17c(int16_t owner);
void shift_queue_4e6bc(void);
void send_owner_summary_56a4c(void);
void update_hud_79128(void);
void init_name_entries_80a18(void);
void release_object_878c8(ef_addr32 object);
void update_nearest_link_90880(ef_addr32 object, ef_addr32 candidate);
void guest_fn_78848(void); /* 0x78848 */
void guest_fn_77c34(void); /* 0x77c34 */
void guest_fn_78934(void); /* 0x78934 */
void guest_fn_78a0c(void); /* 0x78a0c */
void guest_fn_78ac0(void); /* 0x78ac0 */
void guest_fn_78b4c(void); /* 0x78b4c */
void publish_view_799d4(void); /* 0x799d4, view_matrix.c */
void start_flight_79d18(ef_addr32 position, double angle_x, double angle_y, double angle_z,
                        double accel_scale, double altitude, uint32_t trimmed, uint32_t mode,
                        uint32_t keep_engines); /* 0x79d18, flight_setup.c */
#ifdef __WATCOMC__
#pragma aux start_flight_79d18 parm routine [eax]
#endif
void draw_cockpit_messages_78b4c(void); /* 0x78b4c, cockpit_messages.c */
void guest_fn_78f3c(void); /* 0x78f3c */

/* game_helpers36.c */
void classify_angle_92070(void);
void select_page_layout_9dfc0(int16_t page, uint16_t b, uint16_t c, uint16_t d);
void stamp_page_cell_a1424(int16_t column, int16_t value, uint32_t code, uint8_t flag);
void latch_order_target_a905c(ef_addr32 message);
void notify_group_links_ab0dc(uint32_t target);
void guest_fn_a0c04(int32_t column, int32_t row); /* 0xa0c04 EAX/EDX */
void guest_fn_ab0b0(uint32_t target, uint32_t link); /* 0xab0b0 EAX/EDX */
void guest_fn_ab060(uint32_t target); /* 0xab060 EAX */

/* game_helpers37.c */
void draw_text_4_dccd8(uint8_t color, int32_t x, uint16_t y, ef_addr32 text);
void draw_text_5_dd1b0(uint8_t color, int32_t x, uint16_t y, ef_addr32 text);
uint32_t text_width_17_dd460(ef_addr32 text);
uint32_t text_width_5_dd55c(ef_addr32 text);
uint32_t text_width_6_dd728(ef_addr32 text);
void init_time_constants_e7850(void);
void initialize_default_flight_geometry_10c1b0(void);
#ifdef __WATCOMC__
#pragma aux initialize_default_flight_geometry_10c1b0 parm [] modify exact [eax]
#endif
void initialize_flight_model3_10a580(void);
#ifdef __WATCOMC__
#pragma aux initialize_flight_model3_10a580 parm [] modify exact [eax]
#endif
void initialize_flight_model4_10b4e0(void);
#ifdef __WATCOMC__
#pragma aux initialize_flight_model4_10b4e0 parm [] modify exact [eax]
#endif
void restore_flight_state_e740c(void); /* 0xe740c, flight_restore.c */
void load_flight_inputs_e70fc(void); /* 0xe70fc, flight_inputs.c */
void update_air_data_e6990(void); /* 0xe6990, flight_step.c */
void reset_flight_model_e78b4(void); /* 0xe78b4 */
void reset_cockpit_view_52f38(void); /* 0x52f38, cockpit_reset.c */
void derive_geometry_records_109ec0(void); /* 0x109ec0 */
void guest_fn_10a220(void); /* 0x10a220, preserves all but EAX */
void update_aero_scales_e6e58(void); /* 0xe6e58, aero_scales.c */
void release_sink_warning_109704(void);
void update_sink_warning_10958c(void); /* 0x10958c */
void update_group_weights_cbff0(ef_addr32 list_holder, ef_addr32 groups); /* 0xcbff0 */
void interpolate_line_e85f0(ef_addr32 out_x, ef_addr32 out_y);
uint8_t guest_fn_dcc98(uint32_t glyph, int32_t x, int32_t y, uint32_t color); /* 0xdcc98 AL/EDX/EBX/ECX -> AL */
uint8_t guest_fn_dd164(uint32_t glyph, int32_t x, int32_t y, uint32_t color); /* 0xdd164 AL/EDX/EBX/ECX -> AL */

/* game_helpers38.c */
void shift_history_46070(void);
void update_timers_48064(void);
void share_link_48798(int16_t first, int16_t second, uint8_t mode);
void share_link_48848(int16_t first, int16_t second, uint8_t mode);
void reset_flight_state_54010(void);
void reset_unit_teams_54410(void);
void apply_owner_summary_56af4(ef_addr32 message);
uint8_t turn_direction_5f588(ef_addr32 a, ef_addr32 b, ef_addr32 c);
uint32_t guest_fn_7574c(int32_t value); /* 0x7574c EAX -> AL */

/* game_helpers39.c */
void rotate_vector_6456c(ef_addr32 vector);
void rotate_vector_64618(ef_addr32 vector);
uint32_t find_next_unit_663a4(uint32_t start, uint8_t mode);
void transform_point_69680(ef_addr32 out_xyz, ef_addr32 out_base, int16_t x, int16_t y);
void blend_palette_758c0(uint16_t factor, ef_addr32 source, ef_addr32 dest, uint8_t red,
                         uint8_t stack_green, uint8_t stack_blue);
void trigger_linked_event_77534(uint32_t id);


/* tiny_helpers3.c */
void reset_handler_1d420(void);
void set_limit_768fc(void);
void set_timer_77c28(void);
void set_handler_9854c(void);
void reseed_generator_a45a8(void);
void set_pointer_e3c60(void);
void set_limit_eb24e(void);
void set_pointer_fd371(void);


/* game_helpers40.c */
void step_damage_level_6322c(void);
void reset_target_state_65960(void);
uint8_t is_valid_target_6a82c(int16_t first, int16_t second);
void fade_palette_76948(void);
void report_formation_76f58(uint32_t roster, ef_addr32 formation);

/* game_helpers41.c */
void select_chord_mode_5488(void);
void count_down_slots_16d60(ef_addr32 base, uint8_t kind, int16_t amount);
void latch_input_state_1c3d0(void);

/* game_helpers42.c */
void select_mode_from_record_45a4(void);
void reset_menu_state_4738(void);
uint32_t guest_fn_105a4(ef_addr32 a, ef_addr32 b, ef_addr32 c, ef_addr32 d, ef_addr32 name); /* 0x105a4 EAX/EDX/EBX/ECX + stack */

/* game_helpers43.c */
void check_data_file_283c8(void);
void draw_debug_counters_404bc(void);
void guest_fn_275a4(void); /* 0x275a4 */
uint16_t prompt_name_27fec(ef_addr32 key, ef_addr32 fallback, int32_t row, int32_t half_width);
void EF_CDECL guest_fn_a4342_plain(ef_addr32 destination, ef_addr32 format); /* 0xa4342 cdecl */
uint32_t guest_fn_a7900(ef_addr32 name); /* 0xa7900 cdecl */
void EF_CDECL guest_fn_48c90(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text); /* 0x48c90 cdecl, caller cleanup */

/* runtime_helpers19.c */
uint32_t dos_call_350b_880(void);
void dos_call_2505_a9c(uint32_t first, uint32_t second);
void dos_call_3502_c74(int16_t value);
uint32_t open_checked_cac(uint32_t name, uint32_t mode);
void alloc_zero_5x_6df0(uint8_t count);
uint32_t alloc_zero_product_7780(int32_t count, int32_t size);
uint32_t parse_enum_ec3c(void);
uint32_t parse_enum_eea0(void);
uint32_t parse_enum_ef98(void);
uint32_t parse_enum_f0ec(void);
uint32_t read_record_list_f038(ef_addr32 list);
uint32_t read_group_list_f08c(ef_addr32 list);
uint32_t guest_fn_9c2d3(uint32_t name, uint32_t mode); /* 0x9c2d3 cdecl */
void guest_fn_efe8(ef_addr32 entry); /* 0xefe8 EAX */

/* runtime_helpers20.c */
void draw_centered_entries_27544(ef_addr32 list, int16_t y, int32_t step);
void alloc_unit_table_2aef8(int16_t count);
void run_progress_delay_34d50(void);
void arm_timer_record_35748(uint8_t kind, uint16_t duration, uint8_t flag);
void alloc_record_table_372d4(int16_t count);
uint32_t take_free_slot_38584(void);
void alloc_work_area_3c410(void);
void register_string_3c6c0(ef_addr32 text);
ef_addr32 find_entry_or_abort_3c730(ef_addr32 name, int16_t page);
ef_addr32 duplicate_string_3ccec(ef_addr32 text);
void alloc_table_25_76b10(uint8_t count);
void clear_buffer_7a3e8(void);
ef_addr32 make_record_17_82000(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint8_t e);
ef_addr32 make_record_16_82024(uint32_t a, uint32_t b,
                               uint32_t c, uint32_t d);
void set_table_value_8c0c8(int16_t index, uint32_t value);
void guest_fn_a3eac_args(uint32_t a, uint32_t b); /* 0xa3eac EAX/EDX */
uint32_t guest_fn_e2a94(uint32_t size); /* 0xe2a94 EAX -> EAX */
void guest_fn_3c5b8(void); /* 0x3c5b8 */

/* runtime_helpers21.c */
ef_addr32 find_entry_by_id_8fdf0(int16_t id);
void init_buffer_8fee0(void);
ef_addr32 alloc_zero_68_8ff20(uint8_t count);
void reset_sound_slot_980e8(uint8_t slot);
void start_transfer_985b0(uint8_t mode, uint32_t target, uint32_t start, uint32_t end);
ef_addr32 alloc_or_abort_9d060(uint32_t size);
uint32_t countdown_record_a00a4(ef_addr32 record);
void read_checked_a1afc(uint32_t buffer, uint32_t count);
void write_checked_a1b28(uint32_t buffer, uint32_t count);
uint8_t check_count_a2900(uint16_t count);
void check_name_a39ec(void);
void cache_current_slot_a3bdc(void);
void shutdown_device_a3da0(void);
void close_device_a3e04(void);
void issue_request_a3e50(uint32_t request, uint16_t size, uint8_t flag);
void issue_request_ready_a3eac(uint32_t request, uint16_t size);
void poll_device_a3fe0(void);
void start_device_a42d0(void);
void stop_device_a42f4(void);
ef_addr32 find_named_or_abort_a46cc(ef_addr32 name);
void guest_fatal_arg(ef_addr32 format, uint32_t value); /* [0x132a74] cdecl, one argument */
void guest_fn_d5ec0(ef_addr32 slot); /* 0xd5ec0 EAX */
uint32_t guest_fn_a79d4_ret(uint32_t a, uint32_t b, uint32_t c); /* 0xa79d4 stack -> EAX */
uint32_t guest_fn_a7a1c_ret(uint32_t a, uint32_t b, uint32_t c); /* 0xa7a1c stack -> EAX */
void guest_fn_a42f4(void); /* 0xa42f4 */
void guest_fn_a3fe0(void); /* 0xa3fe0 */
uint8_t guest_fn_a292c(void); /* 0xa292c -> AL */
ef_addr32 guest_fn_a4678(ef_addr32 name); /* 0xa4678 EAX -> EAX */

/* runtime_helpers22.c */
void set_object_name_a75cc(ef_addr32 object, ef_addr32 name);
ef_addr32 find_widget_checked_a78bc(ef_addr32 root, ef_addr32 name);
void close_handle_a7990(uint32_t stack_handle);
uint32_t read_handle_a79d4(uint32_t stack_handle, uint32_t stack_count, uint32_t stack_buffer);
uint32_t write_handle_a7a1c(uint32_t stack_handle, uint32_t stack_count, uint32_t stack_buffer);
void seek_handle_a7a64(uint32_t first, uint32_t second, uint32_t handle);
int32_t clock_delta_a7d40(void);
void run_entry_callbacks_abde4(void);
void report_fatal_ac7c8(uint32_t value);
uint8_t write_whole_file_b3d00(ef_addr32 name, uint32_t buffer, uint32_t count);
uint32_t lookup_id_b3f58(int16_t id);
void alloc_work_block_c32dc(int32_t size);
uint32_t start_driver_c34cc(uint32_t request);
ef_addr32 guest_fn_a788c(ef_addr32 root, ef_addr32 name); /* 0xa788c EAX/EDX */
uint32_t read_stream_elements_f1d90(ef_addr32 destination, uint32_t element_size,
                                  uint32_t count, ef_addr32 stream);
uint32_t write_stream_elements_f1f5a(ef_addr32 source, uint32_t element_size,
                                    uint32_t count, ef_addr32 stream);
uint32_t guest_fn_f1d90(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xf1d90 EAX/EDX/EBX/ECX */
uint32_t guest_fn_f1f5a(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xf1f5a EAX/EDX/EBX/ECX */
void guest_fn_f2183(uint32_t a, uint32_t b, uint32_t c); /* 0xf2183 EAX/EDX/EBX */
void guest_fn_f227f(uint32_t a); /* 0xf227f EAX */
uint32_t guest_fn_a7948(ef_addr32 name); /* 0xa7948 cdecl */
uint32_t guest_fn_e2b54(void); /* 0xe2b54 -> EAX */
uint8_t guest_fn_c3430(uint32_t a); /* 0xc3430 EAX -> AL */
uint8_t load_iff_file_c3430(ef_addr32 name); /* 0xc3430, misc_drafts1.c */
void guest_fn_c3364(ef_addr32 path, ef_addr32 name); /* 0xc3364 EAX/EDX */
void guest_fn_c3584(int32_t x, int32_t y, int32_t w, int32_t h, ef_addr32 dest); /* 0xc3584 EAX/EDX/EBX/ECX + 1 stack, callee pops */
void decode_iff_body_c3584(int32_t x, int32_t y, int32_t w, int32_t h, ef_addr32 dest); /* 0xc3584, misc_drafts1.c */
void planes_to_pixels_c1ee8(ef_addr32 pixels, ef_addr32 planes, ef_addr32 pattern); /* 0xc1ee8 EAX/EDX/EBX, keeps ECX/ESI/EDI/EBP */
void draw_iff_to_buffer_c36b4(ef_addr32 name, uint32_t x, uint32_t y, uint32_t w, uint32_t h, ef_addr32 dest); /* 0xc36b4, misc_drafts1.c */
void guest_fn_e3cac(ef_addr32 name); /* 0xe3cac one stack argument, callee pops */
uint8_t guest_callptr_esi_carry_x(ef_addr32 fn, uint32_t esi); /* indirect call, ESI in, carry out as AL; EBP saved */
void guest_callptr_esi_x(ef_addr32 fn, uint32_t esi); /* indirect call, ESI in; EBP saved */
void guest_callptr_esi_frame_x(ef_addr32 fn, uint32_t esi, uint32_t frame_arg); /* indirect call, ESI in, [EBP+8] = frame_arg */
void guest_callptr_ebp_x(ef_addr32 fn, uint32_t eax, uint32_t ebp); /* indirect call, EAX in, EBP = context */
uint32_t format_nonfinite_double(uint32_t lo, uint32_t hi, ef_addr32 out); /* 0x1204dc, runtime_float.c */
char *convert_double_digits_120560(double value, int32_t ndigits, int32_t *dec,
                                   int32_t *sign, int32_t fmt, char *buf); /* 0x120560, float_format.c */
char *format_float_field_11d3f0(char *out, const double *value, int32_t precision,
                                uint8_t plus, int32_t width, int32_t scale,
                                int32_t exp_width, uint8_t exp_char, uint8_t fmt); /* 0x11d3f0 */
void double_to_extended_effb4(uint32_t lo, uint32_t hi, ef_addr32 out); /* 0xeffb4, runtime_float.c */
void guest_fn_c3328(void); /* 0xc3328 */

/* runtime_helpers23.c */
uint8_t query_driver_words_c3714(uint32_t request, ef_addr32 first, ef_addr32 second);
void blit_screen_c3f1c(void);
uint32_t find_name_index_ca780(ef_addr32 name);
uint32_t alloc_checked_cc744(uint32_t size);
void guest_fn_c3a28(void); /* 0xc3a28 */
uint32_t guest_fn_9d524(ef_addr32 a, ef_addr32 b); /* 0x9d524 EAX/EDX */
uint32_t guest_fn_c3f78(uint32_t size); /* 0xc3f78 EAX */

/* runtime_helpers24.c */
void store_offset_cd2a8(uint32_t pointer);
void ensure_text_block_cd640(int16_t slot);
void copy_text_to_slot_cd67c(int16_t slot, ef_addr32 text);
void set_text_slot_cd724(int16_t slot, ef_addr32 text);
uint32_t add_text_slot_cd754(ef_addr32 text);
uint32_t get_text_slot_cd7f0(int16_t slot);
void draw_dial_387e0(uint16_t angle, uint16_t rotation); /* 0x387e0 AX/DX */
void wave_image_region_233c4(int16_t index, int16_t flags); /* 0x233c4 AX/DX */
void write_log_d16d0(uint32_t buffer, uint32_t count);
void open_log_d1774(ef_addr32 name);
void set_mode_640x400_d1da8(uint32_t first, uint32_t second);
void set_video_mode_d1de8(uint32_t mode, uint32_t mode_id, uint32_t height, uint32_t width);
void alloc_object_text_d6fa8(ef_addr32 object);
void channel_call_102858_d73b8(uint8_t channel, uint32_t value);
void channel_call_102824_d7458(uint8_t channel, uint32_t value);
void channel_call_1027a0_d7490(uint8_t channel);
void channel_start_d74d0(uint8_t channel);
void channel_call_1027cc_d7530(uint8_t channel);
void run_named_handler_da190(ef_addr32 table, ef_addr32 name);
void toggle_page_dc250(void);
void cycle_page_dc280(void);
void guest_fn_eb35c(void); /* 0xeb35c */
void guest_fn_fc534(void); /* 0xfc534 */
uint8_t guest_fn_fc600(uint32_t mode); /* 0xfc600 EAX -> AL */
void guest_fn_d1d40(uint32_t width, uint32_t height); /* 0xd1d40 EAX/EDX */
void guest_fn_d16fc(ef_addr32 text); /* 0xd16fc EAX */
void guest_fn_d170c(uint32_t value); /* 0xd170c EAX */
void guest_fn_104920(uint32_t a, uint32_t b); /* 0x104920 cdecl */
void guest_fn_1027f8(uint32_t a); /* 0x1027f8 cdecl */
void guest_fn_1027a0(uint32_t a); /* 0x1027a0 cdecl */
void guest_fn_1027cc(uint32_t a); /* 0x1027cc cdecl */

/* runtime_helpers25.c */
uint32_t find_table_entry_dead0(uint32_t stack_key);
void wait_ticks_or_key_e1130(uint32_t ticks);
void wait_ticks_or_press_e115c(uint32_t ticks);
void init_arena_e29a0(void);
uint32_t arena_take_e29e8(uint32_t bytes);
uint32_t arena_alloc_e2a94(uint32_t bytes);
void arena_free_e2af4(uint32_t block);
void read_resource_e3170(uint32_t buffer, uint16_t count);
ef_addr32 next_pool_record_e3c20(void);
void append_translated_e3fbc(uint32_t value);
void release_buffer_e9574(void);
uint32_t alloc_zeroed_checked_ea100(uint32_t size);
void read_chunk_header_ea1a0(ef_addr32 object, uint32_t source);
void decode_chunk_ea420(uint32_t destination);
void install_exit_handler_ea470(uint32_t mode);
void open_data_file_eaab0(void);
void read_data_block_eaaf4(void);
void guest_fn_e2a1c(void); /* 0xe2a1c */
uint32_t guest_fn_1092b0(ef_addr32 pointer); /* 0x1092b0 EAX */
void guest_fn_9cc28(uint32_t a, uint32_t b); /* 0x9cc28 EAX/EDX */
uint8_t guest_fn_10da50(ef_addr32 a, uint32_t b); /* 0x10da50 cdecl -> AL */
void guest_fn_10dc7f(uint32_t a, uint32_t b); /* 0x10dc7f EAX/EDX */
void guest_fn_81c(void); /* 0x81c */
uint32_t guest_fn_9ccb8(ef_addr32 name); /* 0x9ccb8 EAX -> EAX */

/* runtime_helpers26.c */
void build_data_path_eabe8(ef_addr32 name);
uint32_t alloc_block_checked_eb4a0(uint32_t size);
void select_entry_kind_f1850(ef_addr32 entry);
void restart_driver_f2dfc(void);
void guest_fn_f2cd0(void); /* 0xf2cd0 */
void guest_fn_f2dcc(ef_addr32 path); /* 0xf2dcc EAX */
uint32_t guest_fn_c34cc_ret(uint32_t request); /* 0xc34cc EAX -> EAX */
void guest_fn_c3f80(uint32_t block); /* 0xc3f80 EAX */

/* x32_pool.c: X-32 request/timer pools; runtime_helpers27.c: other helpers */
uint32_t alloc_aligned_510(uint32_t size);
uint32_t start_request_628(uint32_t first, uint32_t second, int32_t third);
void finish_request_6b8(uint32_t index);
uint32_t start_timer_734(uint32_t source, uint32_t unused_dx, uint32_t flags,
                         uint32_t selector);
void copy_pending_name_6b50(void);
uint32_t read_header_list_f198(void);
uint32_t read_record_header_f604(ef_addr32 record);
uint32_t read_point_list_fb10(ef_addr32 list);
uint32_t read_polyline_list_fbcc(ef_addr32 record);
uint32_t read_group_header_fc54(ef_addr32 group);
ef_addr32 find_unique_node_ffb4(ef_addr32 name, ef_addr32 head);
uint32_t EF_CDECL allocate_conventional_block_9be38(uint32_t size);
uint32_t EF_CDECL guest_fn_9c220(uint32_t a, uint32_t b, uint32_t c); /* 0x9c220 cdecl */
uint32_t EF_CDECL guest_fn_9c23d(uint32_t a, uint32_t b, uint32_t c); /* 0x9c23d cdecl */
uint32_t guest_fn_324(uint32_t a); /* 0x324 EAX */
uint64_t guest_fn_348(uint32_t a); /* 0x348 EAX -> EDX:EAX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* The original helper uses EBP as its temporary register-block pointer and
 * returns without restoring it.  C callers must treat that as a clobber. */
#pragma aux guest_fn_348 parm [eax] value [eax edx] modify [ebp]
#endif
void guest_fn_484(uint32_t a, uint32_t b, uint32_t c,
                  uint32_t selector); /* 0x484 EAX/EDX/EBX/ECX */
void guest_fn_b3c04(uint32_t a, uint32_t b); /* 0xb3c04 EAX/EDX */
void guest_fn_f13c(ef_addr32 entry); /* 0xf13c EAX */
void guest_fn_f314(ef_addr32 entry, uint32_t value); /* 0xf314 EAX/EDX */
void guest_fn_ed80(ef_addr32 point); /* 0xed80 EAX */

/* runtime_helpers28.c */
uint32_t read_four_words_105a4(ef_addr32 first, ef_addr32 second, ef_addr32 third, ef_addr32 fourth,
                               ef_addr32 stack_name);
void reroll_list_entries_1e3c4(void);
void write_save_header_285b8(void);
void read_save_header_2863c(void);
void start_session_34ca4(void);
void clear_session_34ea4(void);
void end_session_34e18(void);
void open_stream_36054(ef_addr32 name, uint8_t volume);
uint32_t take_table_record_3730c(void);
void claim_unit_slot_39e0c(int16_t unit_id);
uint32_t guest_fn_cd150(int32_t cell); /* 0xcd150 EAX */
uint32_t guest_fn_1e214(int32_t a, int32_t b, int32_t c, int32_t d); /* 0x1e214 EAX/EDX/EBX/ECX */
uint16_t guest_fn_cd258(void); /* 0xcd258 -> AX */
uint32_t save_parser_state_ab324(uint32_t handle, uint32_t mode); /* 0xab324 */
#ifdef __WATCOMC__
#pragma aux save_parser_state_ab324 parm [eax] [edx] value [eax] modify exact [eax edx]
#endif
void guest_fn_ab47c(uint32_t a); /* 0xab47c EAX */
void guest_fn_a29f8(void); /* 0xa29f8 */
void guest_fn_a2bdc(void); /* 0xa2bdc */
void guest_fn_a41d0(void); /* 0xa41d0 */
uint8_t guest_fn_e1780(void); /* 0xe1780 -> AL */
uint8_t guest_fn_e1744(uint32_t a); /* 0xe1744 EAX -> AL */
void guest_fn_a3da0(void); /* 0xa3da0 */
void guest_fn_a3e04(void); /* 0xa3e04 */
void guest_fn_35fbc(void); /* 0x35fbc */
void guest_fn_9ce84(uint32_t handle); /* 0x9ce84 EAX */

/* runtime_helpers29.c */
void resolve_entry_cells_3ce70(void);
void run_matching_handler_f478c(void);
void store_range_fddf0(ef_addr32 center, uint32_t radius);
uint16_t guest_fn_8b9e8(uint32_t a, uint32_t b); /* 0x8b9e8 EAX/EDX -> AX */

/* game_helpers44.c */
void seek_segment_49d2c(ef_addr32 list);
uint16_t grid_cell_word_49f28(int16_t a, int16_t b, int16_t c);
void locate_segment_4b0d0(ef_addr32 list);
uint8_t dispatch_command_50f54(uint8_t mask);
void skip_to_word_50fcc(ef_addr32 name);
void guest_fatal_arg3(ef_addr32 format, uint32_t a, uint32_t b, uint32_t c); /* [0x132a74] cdecl, three arguments */
void guest_fn_50ca4(void); /* 0x50ca4 */
void guest_fn_50d04(void); /* 0x50d04 */

/* game_helpers45.c */
void finish_marker_round_558b0(void);
void announce_ready_56bdc(void);
void announce_ready_57030(void);
void init_status_text_7a4a4(void);
void set_session_text_7c4fc(ef_addr32 name, uint32_t target);
uint8_t claim_players_7e5a0(void);
uint8_t sync_players_7e758(void);
void wait_round_clear_7e7e0(void);
uint8_t guest_fn_56ba8(void); /* 0x56ba8 -> AL */
uint8_t guest_fn_56ffc(void); /* 0x56ffc -> AL */
void guest_fn_e2988(uint32_t ticks); /* 0xe2988 EAX */
void guest_fn_58094(void); /* 0x58094 */
void guest_fn_e1e6c_3(uint32_t a, uint32_t b, uint32_t c); /* 0xe1e6c EAX/EDX/EBX */
uint8_t guest_fn_7e670(void); /* 0x7e670 -> AL */

/* game_helpers46.c */
void wait_target_count_7eccc(void);
void init_sound_bank_80058(void);
void init_sound_bank_81230(void);
void alloc_grid_table_82060(int16_t rows);
void rewrite_settings_830b8(void);
uint8_t project_point_83424(int16_t x, int16_t y, uint32_t scale, ef_addr32 out_x, ef_addr32 out_y);
void guest_fn_7eda4(void); /* 0x7eda4 */
uint8_t guest_fn_e94ec(ef_addr32 path, uint32_t flags); /* 0xe94ec EAX/EDX -> AL */
void guest_fn_e93dc(uint32_t a, uint32_t b); /* 0xe93dc EAX/EDX */
void guest_fn_d6f90(ef_addr32 list); /* 0xd6f90 */
uint32_t guest_fn_d7764_7(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s1, uint32_t s2, uint32_t s3); /* 0xd7764 EAX/EDX/EBX/ECX + stack */
void guest_fn_d7758(uint32_t a, uint32_t b); /* 0xd7758 EAX/EDX */

/* game_helpers47.c */
void center_view_842b4(void);
void reset_unit_view_846c8(ef_addr32 unit);
void dispatch_named_handler_84cfc(int16_t count, ef_addr32 args);
void fill_unit_entry_84ff0(int16_t unit, ef_addr32 position,
                           uint32_t stack_a, uint32_t stack_b, uint32_t stack_index, uint32_t stack_flag,
                           ef_addr32 stack_words);
void alloc_unit_entries_850a4(int16_t unit, uint8_t count);
uint16_t find_next_slot_8600c(uint8_t kind);
void guest_fn_dc91c(ef_addr32 out, ef_addr32 a, ef_addr32 b); /* 0xdc91c EAX/EDX/EBX */
void guest_fn_91afc(int32_t a, uint32_t b); /* 0x91afc EAX/EDX */
void guest_fn_c4654(uint32_t a, uint32_t b, uint32_t c); /* 0xc4654 cdecl */
void guest_fn_c5d8f(uint32_t id); /* 0xc5d8f stack word, callee pops 4 */
void guest_fn_6d38c(int32_t index, ef_addr32 pos, double heading, double a, double b, double c, double d, uint32_t mode); /* 0x6d38c EAX/EDX + 0x2c stack bytes, callee pops */
void guest_fn_6d38c_w(int32_t index, ef_addr32 pos, uint32_t heading_lo, uint32_t heading_hi, uint32_t a_lo, uint32_t a_hi,
                      uint32_t b_lo, uint32_t b_hi, uint32_t c_lo, uint32_t c_hi, uint32_t d_lo, uint32_t d_hi, uint32_t mode); /* 0x6d38c doubles as dword pairs, 0x2c stack bytes, callee pops */
#ifdef __WATCOMC__
#pragma aux guest_fn_6d38c_w parm [eax] [edx] modify [eax ebx ecx edx]
#endif
void place_object_6d38c(int16_t object, ef_addr32 position, double angle_x, double angle_y,
                        double angle_z, double accel_scale, double altitude, uint32_t state); /* 0x6d38c, object_place.c */
#ifdef __WATCOMC__
#pragma aux place_object_6d38c parm routine [eax] [edx]
#endif
void place_unit_at_slot_7e44(int16_t unit_id, uint8_t table); /* 0x7e44, game_helpers7.c */
void place_unit_in_formation_7ee8(int16_t unit_id, uint8_t table); /* 0x7ee8, game_helpers7.c */
void tilt_page_matrix_8e494(int16_t page); /* 0x8e494, object_restart.c */
void draw_part_8e0f0(int16_t page); /* 0x8e0f0, object_restart.c */
void draw_part_8e1ac(int16_t page); /* 0x8e1ac, object_restart.c */
void draw_part_8e1fc(int16_t page); /* 0x8e1fc, object_restart.c */
void draw_part_8e2b8(int16_t page); /* 0x8e2b8, object_restart.c */
void draw_part_8e374(int16_t page); /* 0x8e374, object_restart.c */
void draw_part_8e430(int16_t page); /* 0x8e430, object_restart.c */
void draw_part_8e518(int16_t page); /* 0x8e518, object_restart.c */
void draw_part_8e584(int16_t page); /* 0x8e584, object_restart.c */
void shift_view_back_9199c(void); /* 0x9199c, game_helpers54.c */
void shift_view_forward_919b8(void); /* 0x919b8, game_helpers54.c */
void draw_cockpit_panels_58fa4(void); /* 0x58fa4, cockpit_panels.c */
void draw_tactical_map_5951c(uint8_t layout); /* 0x5951c, cockpit_panels.c */
void draw_left_display_2301c(int16_t page); /* 0x2301c, cockpit_panels.c */
void draw_centre_display_2310c(int16_t page); /* 0x2310c, cockpit_panels.c */
void draw_right_display_2326c(int16_t page); /* 0x2326c, cockpit_panels.c */
void draw_radar_page_632fc(int32_t page); /* 0x632fc AX */
void draw_zoomed_display_636e8(int32_t display); /* 0x636e8 AL */
void draw_display_cursor_12318(int32_t display); /* 0x12318 AL */
void draw_visual_contacts_6423c(int16_t panel); /* 0x6423c, cockpit_panels.c */
ef_addr32 next_live_object_8f384(int16_t restart); /* 0x8f384, cockpit_panels.c */
uint8_t terrain_hides_object_7ba04(ef_addr32 obj); /* 0x7ba04, cockpit_panels.c */
void draw_target_camera_2206c(int16_t panel); /* 0x2206c, cockpit_panels.c */
void draw_compass_38ce4(int32_t heading, int32_t tape); /* 0x38ce4 EAX/EDX */
void draw_climb_ladder_390a4(int32_t climb); /* 0x390a4 EAX */

/* game_helpers48.c */
void step_object_883cc(ef_addr32 object);
void step_objects_8846c(void);
void set_unit_speed_8cc40(int16_t unit_id);
void check_cell_trigger_8d030(void);
void guest_fn_55aac(ef_addr32 object); /* 0x55aac EAX */
void guest_fn_89e08(ef_addr32 object); /* 0x89e08 EAX */
void check_object_contact_88134(ef_addr32 object); /* 0x88134 EAX */
void guest_fn_88574(ef_addr32 object); /* 0x88574 EAX */
uint32_t guest_fn_237c8(ef_addr32 point); /* 0x237c8 EAX */
void guest_fn_80b14(ef_addr32 record); /* 0x80b14 EAX */
void guest_fn_8cd78(int32_t unit); /* 0x8cd78 EAX */

/* game_helpers49.c */
void track_closer_object_8f3f4(ef_addr32 object, ef_addr32 other);
void publish_entry_position_8f930(void);
void fade_effect_slots_8fc24(void);
void name_formation_units_8fcec(int16_t player);
void load_record_table_8fe58(void);
uint16_t guest_fn_8fdb8(ef_addr32 record); /* 0x8fdb8 EAX -> AX */
uint32_t guest_fn_81354(ef_addr32 text); /* 0x81354 EAX */

/* game_helpers50.c */
uint16_t create_effect_record_8ff48(void);
void apply_slot_result_90124(int16_t slot, int16_t kind, uint16_t extra);
void drop_object_near_camera_90378(ef_addr32 object);
void reset_angle_limits_93f44(void);
void update_navigation_target_94954(int16_t unit_id);
uint32_t guest_fn_cd2e8_ret(int32_t value); /* 0xcd2e8 EAX -> EAX */
void guest_fn_10a9c(int32_t a, int32_t b); /* 0x10a9c EAX/EDX */
void guest_fn_55f0c(int32_t a, int32_t b, int32_t c, int32_t d); /* 0x55f0c EAX/EDX/EBX/ECX */
void guest_fn_d9cb4(ef_addr32 a, ef_addr32 b, ef_addr32 c); /* 0xd9cb4 EAX/EDX/EBX */

/* runtime_helpers30.c */
void alloc_slot_table_39db0(uint8_t count);
ef_addr32 make_node_8204c(uint32_t value);
uint8_t unsupported_84650(void);
uint8_t require_device_ready_a292c(void);
void run_idle_callback_a41a0(void);
void timer_tick_e28c4(void);
uint32_t read_ticks_e28e0(void);
void remember_clock_a7d34(void);
void run_word_callback_ab820(uint32_t value);
void wait_ticks_e1110(uint32_t ticks);
uint8_t unsupported_query_e1730(void);
uint8_t unsupported_query_e1744(void);
uint8_t unsupported_query_e1758(void);
uint8_t unsupported_query_e1780(void);
void fatal_with_arg_e1948(uint32_t value);
void switch_page_eb25a(uint32_t page);
void switch_page_eb272(uint32_t page);
void check_error_flag_eb35c(void);
void forward_callback_ed6c5(void);
void guest_fn_20d(uint32_t value); /* 0x20d EAX */
void switch_page_eb272(uint32_t page);

/* runtime_helpers31.c */
void select_sound_slot_98050(uint8_t slot);
void update_records_9a624(void);
void count_event_9aa78(int16_t kind);
void read_text_line_9d1e8(ef_addr32 stream);
void load_string_table_9d990(void);
uint32_t guest_fn_d5e0c(ef_addr32 slot); /* 0xd5e0c EAX -> EAX */
void guest_fn_82e40(void); /* 0x82e40 */
uint32_t guest_fn_9a6fc(ef_addr32 record); /* 0x9a6fc EAX -> EAX */
void guest_fn_9a8b4(ef_addr32 record, int32_t value); /* 0x9a8b4 EAX/EDX */
void guest_fn_9a998(ef_addr32 record); /* 0x9a998 EAX */
void guest_fn_9b780(void); /* 0x9b780 */
void guest_fn_9b8a0(void); /* 0x9b8a0 */
uint16_t guest_fn_9d964(ef_addr32 text); /* 0x9d964 EAX -> AX */
void guest_fatal_arg0(ef_addr32 format); /* [0x132a74] cdecl, no extra argument */
void count_event_9aa78(int16_t kind);

/* game_helpers51.c */
void create_state_file_a1b54(ef_addr32 name, uint16_t version);
void open_state_file_a1bf4(ef_addr32 name, uint16_t version);
void blend_linear_a2188(ef_addr32 key);
void blend_quadratic_a2434(ef_addr32 key);
void append_packet_a3f74(ef_addr32 bytes, uint16_t size);
void update_frame_delta_a4138(void);
uint8_t start_device_a41dc(void);
void activate_widget_a4cb4(uint16_t index);
void guest_fn_a1cb4(void); /* 0xa1cb4 */
void guest_fn_a4104(void); /* 0xa4104 */
uint8_t guest_fn_a2f70(void); /* 0xa2f70 -> AL */

/* runtime_helpers32.c */
void draw_widget_text_a6c20(ef_addr32 widget);
void draw_widget_frame_a713c(ef_addr32 widget);
void set_record_name_a7510(ef_addr32 record, ef_addr32 name);
ef_addr32 lookup_key_a7ec4(ef_addr32 name);
ef_addr32 find_key_checked_a7f64(ef_addr32 name);
void reset_key_tables_a9bfc(void);
void resolve_scene_groups_aa350(void);
void guest_fn_e26bc(uint32_t a, int32_t x, int32_t y, ef_addr32 text, uint32_t color); /* 0xe26bc */
void draw_styled_text_e26bc(uint32_t unused, uint32_t x, uint32_t y, ef_addr32 text, uint32_t style);
void blit_bitmap_clipped_ca290(ef_addr32 bitmap, ef_addr32 clip, uint32_t sx, uint32_t sy, uint32_t width, uint32_t height, uint32_t x, uint32_t y, uint32_t stride);
void guest_masked_blit_cd82c(uint32_t y, uint32_t x, uint32_t height, uint32_t width, uint32_t sy, uint32_t sx, ef_addr32 bitmap); /* 0xcd82c */
void packed_blit_cd9a6(uint32_t stride, uint32_t y, uint32_t x, uint32_t height, uint32_t width, uint32_t sy, uint32_t sx, ef_addr32 bitmap);
#ifdef __WATCOMC__
#pragma aux blit_bitmap_clipped_ca290 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#pragma aux guest_masked_blit_cd82c parm routine [] modify [eax ebx ecx edx]
#pragma aux packed_blit_cd9a6 parm routine [] modify [eax ebx ecx edx]
#endif
void guest_blit_clip_ca290(ef_addr32 bitmap, ef_addr32 clip, uint32_t sx, uint32_t sy, uint32_t width, uint32_t height, uint32_t x, uint32_t y, uint32_t stride); /* 0xca290 */
#ifdef __WATCOMC__
#pragma aux draw_styled_text_e26bc parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#pragma aux guest_blit_clip_ca290 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#endif
uint16_t guest_fn_ca290_cx(ef_addr32 bitmap, ef_addr32 clip, uint32_t sx, uint32_t sy, uint32_t width, uint32_t height, uint32_t x, uint32_t y, uint32_t stride); /* 0xca290, returns the CX it leaves */
uint16_t draw_scaled_sprite_ca620(ef_addr32 bitmap, uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t stride);
#ifdef __WATCOMC__
#pragma aux guest_fn_ca290_cx parm routine [eax] [edx] [ebx] [ecx] value [cx] modify [eax ebx ecx edx]
#pragma aux draw_scaled_sprite_ca620 parm routine [eax] [edx] [ebx] [ecx] value [cx] modify [eax ebx ecx edx]
#endif
#ifdef __WATCOMC__
#pragma aux guest_fn_e26bc parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#endif
void guest_fn_c92e4(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, int32_t g, uint32_t color); /* 0xc92e4 */
uint16_t guest_fn_aa2f8(ef_addr32 node); /* 0xaa2f8 */
void guest_fn_aa198(ef_addr32 node); /* 0xaa198 */
void guest_fn_aa1c0(ef_addr32 node); /* 0xaa1c0 */

/* runtime_helpers33.c */
void patch_group_pointers_aa4d4(void);
void visit_group_nodes_ab28c(ef_addr32 context);
void select_default_video_aca14(void);
void select_video_mode_acac0(ef_addr32 name);
void clear_ui_state_ac16c(void);
void reset_ui_state_ac0e0(void);
void run_page_callbacks_ac240(ef_addr32 arg, uint8_t flag);
ef_addr32 alloc_completion_array_b00d0(ef_addr32 listp, ef_addr32 countp);
ef_addr32 alloc_record_pool_b0138(ef_addr32 listp, ef_addr32 countp);
void free_record_tree_b1a68(ef_addr32 rec);
void print_record_b21ec(ef_addr32 rec, uint32_t out);
void dump_table_a_b2810(ef_addr32 rec, uint32_t out);
void dump_table_b_b28b8(ef_addr32 rec, uint32_t out);
void dump_group_list_b29a8(ef_addr32 list, uint32_t out);
uint32_t guest_fn_aa4b8(int32_t value, ef_addr32 group); /* 0xaa4b8 */
void guest_fn_ab260(ef_addr32 context, ef_addr32 pointer); /* 0xab260 */
void guest_fn_ab174(ef_addr32 context); /* 0xab174 */
uint8_t guest_fn_e4304(void); /* 0xe4304 -> AL */
void guest_fn_e4264(void); /* 0xe4264 */
void guest_fn_e4188(void); /* 0xe4188 */
void guest_fn_ab8b0(void); /* 0xab8b0 */
void guest_fn_ca200(ef_addr32 name); /* 0xca200 */
void guest_fn_e17f8(uint32_t a, uint32_t b); /* 0xe17f8 */
uint32_t guest_fn_ab8c4(void); /* 0xab8c4 -> EAX */
void guest_fn_ca5e4(uint32_t a, uint32_t b); /* 0xca5e4 */
void guest_fn_ac2e4(ef_addr32 a, uint32_t b); /* 0xac2e4 */
void guest_fn_a5abc(void); /* 0xa5abc */
uint32_t guest_fn_cc6c0(uint32_t size, ef_addr32 tag, uint32_t size2, uint32_t count); /* 0xcc6c0 cdecl */
void guest_fn_b1bb0(uint32_t handle, ef_addr32 format, ...); /* 0xb1bb0 cdecl, variadic */
void guest_fn_b2a2c(ef_addr32 pointer, uint32_t handle); /* 0xb2a2c */
void guest_fn_b2504(ef_addr32 pointer, uint32_t index, uint32_t handle); /* 0xb2504 */
void guest_fn_b2960(ef_addr32 pointer, uint32_t handle); /* 0xb2960 */

/* runtime_helpers34.c */
void print_point_b2d8c(ef_addr32 rec, uint32_t out);
void print_object_b2e98(ef_addr32 rec, uint32_t out);
uint32_t read_file_payload_size_b3b90(ef_addr32 name);
uint32_t take_pool_block_b3db0(uint32_t size);
uint32_t parse_open_mode_bc1d3(ef_addr32 mode);
uint32_t clear_unusable_slots_bd5f8(ef_addr32 rec);
void link_matching_entries_be320(ef_addr32 listp, ef_addr32 otherp);
uint16_t guest_fn_b2e64(ef_addr32 record); /* 0xb2e64 -> AX */
uint32_t guest_fn_a7ae0(uint32_t handle, uint32_t flag); /* 0xa7ae0 stack */
void guest_fn_ebe6d(uint32_t code); /* 0xebe6d EAX */
uint16_t guest_fn_bdbc8(ef_addr32 record); /* 0xbdbc8 -> AX */
uint16_t guest_fn_bd5a8(ef_addr32 record); /* 0xbd5a8 -> AX */
uint16_t guest_fn_bb7c0(ef_addr32 entry); /* 0xbb7c0 -> AX */

/* runtime_helpers35.c */
void init_video_d1d40(uint32_t width, uint32_t height);
uint64_t fill_dwords_deb87(ef_addr32 dst, uint32_t value, uint32_t count);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux fill_dwords_deb87 parm [eax] [edx] [ecx] value [eax ecx] modify [eax ecx]
#endif
uint32_t text_width_e284c(ef_addr32 text, uint16_t font);
void build_rotation_e994c(uint32_t flags, uint32_t a, uint32_t b, uint32_t c);
void transform_vector_e99b8(ef_addr32 out, int32_t x, int32_t y, int32_t z);
int32_t set_file_buffer_f22af(ef_addr32 file, ef_addr32 buffer, uint32_t mode, uint32_t size);
void draw_glyph_f25b0(uint8_t value, uint32_t x, uint32_t row, uint32_t glyph);
void step_animation_f36a4(void);
uint32_t count_matching_entries_fba6c(uint32_t a, uint32_t b, ef_addr32 listp);
uint32_t guest_fn_fc6c8(void); /* 0xfc6c8 -> EAX */
void guest_fn_fc39c(uint32_t count, uint32_t step); /* 0xfc39c two stack arguments */
void guest_fn_c3ae8(void); /* 0xc3ae8 */
void guest_fn_fef26(void); /* 0xfef26 */
void guest_fn_d663c(ef_addr32 table); /* 0xd663c EAX */
void guest_fn_c37ec(void); /* 0xc37ec */
void guest_fn_c3770(void); /* 0xc3770 */
void guest_fn_dc2c0(void); /* 0xdc2c0 */
void guest_fn_e95c0(uint32_t a, uint32_t b, uint32_t c); /* 0xe95c0 EAX/EDX/EBX */
void guest_fn_e977c(uint32_t a, uint32_t b, uint32_t c); /* 0xe977c EAX/EDX/EBX */
void guest_fn_10f071(ef_addr32 file); /* 0x10f071 EAX */
void guest_fn_f3610(int32_t value); /* 0xf3610 EAX */
void guest_fn_f35f0(void); /* 0xf35f0 */
uint16_t guest_fn_bcbc0(uint32_t value); /* 0xbcbc0 EAX -> AX */

/* float_helpers1.c */
int32_t vector_length_3c74(int32_t x, int32_t y, int32_t z);
int32_t current_object_metric_66c4(void);
void scaled_entry_point_7ca8(ef_addr32 out, uint8_t index, uint8_t sub);
uint8_t find_min_metric_index_8184(ef_addr32 context);
double sub_entry_value_81ec(uint8_t index, uint8_t sub);
double report_waypoint_offset_1d844(ef_addr32 context);
uint8_t waypoint_near_1d8e8(ef_addr32 context);
void scaled_rotation_29adc(ef_addr32 record, ef_addr32 out1, ef_addr32 out2);
void unpack_pair_2aa08(ef_addr32 out, ef_addr32 in);
uint8_t record_close_and_active_2dc84(int16_t index);
double scaled_pair_distance_37bc8(ef_addr32 out, int16_t index);
double guest_fn_a4470(double value); /* 0xa4470 ST0 -> ST0 */
double guest_fn_9d72c_x(double value); /* 0x9d72c ST0 truncate, ST0 -> ST0 */
double guest_fn_6a760(int32_t a, int32_t b); /* 0x6a760 EAX/EDX -> ST0 */
void select_nearest_route_point_78c0(uint32_t unit, uint32_t roster, uint32_t feature,
                                    uint32_t direction, uint32_t first_point, uint32_t path_list);
#ifdef __WATCOMC__
#pragma aux select_nearest_route_point_78c0 parm routine [eax] [edx] [ebx] [ecx] modify exact [eax edx ebx ecx]
#endif
double guest_fn_b4230(int32_t value); /* 0xb4230 EAX -> ST0 */
double guest_fn_80f4(ef_addr32 context, uint32_t index); /* 0x80f4 EAX/EDX -> ST0 */
double guest_fn_b42f0(double value); /* 0xb42f0 stack -> ST0 */
double guest_fn_b4620(double first, double second); /* 0xb4620 stack -> ST0 */
double guest_fn_b415c(ef_addr32 a, ef_addr32 b); /* 0xb415c EAX/EDX -> ST0 */

/* float_helpers2.c */
uint8_t record_near_unit_2dbf8(int16_t index, uint8_t unit);
double report_point_offset_37c0c(ef_addr32 position, int16_t index);
uint8_t point_near_unit_37c64(int16_t index, uint8_t unit);
uint8_t point_near_player_37cdc(int16_t index);
uint8_t point_not_far_from_unit_37d88(int16_t index, uint8_t unit);
uint8_t point_not_far_from_player_37e00(int16_t index);
double clock_rate_difference_40870(uint32_t a, ef_addr32 b, uint32_t c, double divisor);
double object_double_value_45b60(ef_addr32 object);
int32_t scale_to_angle_45fc4(double value);
uint8_t scale_to_byte_4600c(double value);
void add_float_time_4fdf4(ef_addr32 minutes, ef_addr32 seconds, float amount);
double float_vector_length_53330(float x, float y, float z);
void refresh_frame_tables_54110(void);
void fill_sine_table_5f944(void);
void guest_fn_5414c(void); /* 0x5414c */
void guest_fn_54210(void); /* 0x54210 */
void guest_fn_54274(void); /* 0x54274 */
void guest_fn_54328(void); /* 0x54328 */
void guest_fn_5437c(void); /* 0x5437c */
double guest_fn_b45fa(double value); /* 0xb45fa ST0 -> ST0 */
double guest_fn_b45ac(double value); /* 0xb45ac ST0 sin */
double guest_fn_b45a2(double value); /* 0xb45a2 ST0 cos */
double guest_fn_b427c_x(double value); /* 0xb427c stack double, callee cleanup, ST0 result */
double guest_fn_e86f7_x(double value); /* 0xe86f7 floor: stack double, callee cleanup, ST0 result */
double guest_fn_b42b0_x(double value); /* 0xb42b0 stack double, callee cleanup, ST0 result */

/* float_helpers3.c */
double entry_distance_80f4(ef_addr32 context, uint32_t index);
void flag_sub_entry_side_8394(uint8_t index, uint8_t sub);
int32_t sub_entry_heading_8424(uint8_t index, uint8_t sub);
void toggle_hint_flag_18118(void);
void init_autopilot_context_1d7a4(ef_addr32 context);
double unit_offset_value_6a5ac(ef_addr32 position, int16_t unit);
double unit_distance_6a66c(int16_t first, int16_t second);
void unit_axis_difference_6a6e8(ef_addr32 out, int16_t first, int16_t second);
void update_camera_state_6bd88(void);
double unit_slot_value_84f60(int16_t unit, uint8_t slot);
void sum_slot_weights_86720(void);
void scale_vector_to_ints_88d90(ef_addr32 out, ef_addr32 vec);
ef_addr32 guest_fn_6a1b4(int32_t unit); /* 0x6a1b4 EAX */
double guest_fn_b41bc(ef_addr32 a, ef_addr32 b); /* 0xb41bc EAX/EDX -> ST0 */
void guest_fn_6c2a4(void); /* 0x6c2a4 */
void guest_fn_6bee8(void); /* 0x6bee8 */
void guest_fn_6be28(void); /* 0x6be28 */

/* float_helpers4.c */
void store_scaled_angles_88ddc(ef_addr32 out, double a0, double a1, double a2);
void build_flight_direction_88fb4(ef_addr32 out, double heading, double pitch); /* 0x88fb4 */
void write_flight_angles_88ddc(ef_addr32 out, double pitch, double heading, double speed); /* 0x88ddc */
void update_player_speed_response_6cf00(void); /* 0x6cf00 */
void update_player_speed_response_6cc5c(void); /* 0x6cc5c */
void steer_flight_vector_89fbc(void); /* 0x89fbc */
void build_flight_rotation_88e98(double heading, double pitch, double bank, ef_addr32 out); /* 0x88e98 */
void matrix_vector_88e50(ef_addr32 out, ef_addr32 vec, ef_addr32 m);
void matrix_vector_88f6c(ef_addr32 out, ef_addr32 vec, ef_addr32 m);
int32_t unit_vector_distance_8bf58(int16_t unit, ef_addr32 vec);
void reset_scene_record_92f10(void);
uint8_t object_faces_camera_97534(ef_addr32 object);
void guest_fn_18a68(void); /* 0x18a68 */
void guest_fn_9357c(void); /* 0x9357c */
void update_scene_intro_9596c(void);
void guest_fn_d0ebc(ef_addr32 record, uint32_t value); /* 0xd0ebc EAX/EDX */
void guest_fn_ea864(ef_addr32 vec, uint32_t a, uint32_t b, uint32_t c); /* 0xea864 EAX/EDX/EBX/ECX */
void guest_fn_ea9ec(ef_addr32 a, ef_addr32 b); /* 0xea9ec EAX/EDX */
int32_t guest_fn_ea9b8(ef_addr32 a, ef_addr32 b); /* 0xea9b8 EAX/EDX -> EAX */

/* float_helpers5.c */
void convert_entry_vector_9ffc8(int16_t index, int16_t value);
void set_record_offsets_a5508(ef_addr32 record, int16_t a, int16_t b);
void set_record_scale_a56b0(ef_addr32 record, double scale);
void mp_zoom_out_map_4c6a0(void); /* 0x4c6a0 no args */
void mp_strike_list_selected_4c718(void); /* 0x4c718 no args */
void kots_click_play_type_51d4(ef_addr32 widget); /* 0x51d4 EAX */
void onleaveOptions(void); /* 0xbf70 no inputs */
void gnInitSettingsWindow(ef_addr32 root); /* 0xab908 EAX */
void gpw_map_mode_selected_42a98(ef_addr32 root); /* 0x42a98 EAX */
double distance_2d_b415c(ef_addr32 a, ef_addr32 b);
double distance_3d_b41bc(ef_addr32 a, ef_addr32 b);
double word_to_scaled_b4230(int16_t value);
void fly_to_target_waypoint_6f504(void); /* 0x6f504 */
void follow_target_flight_6f758(ef_addr32 point, uint8_t mode, double heading);
#ifdef __WATCOMC__
#pragma aux follow_target_flight_6f758 parm routine [eax] [edx] modify exact [eax edx]
#endif
int32_t double_to_scaled_b4250(double value);
int32_t fill_completion_events_d290(void); /* 0xd290, EAX = entry count */
double abs_double_b427c(double value);
double sign_double_b42b0(double value);
double wrap_angle_b42f0(double value);
double vector_length_b4364(ef_addr32 vec);
void guest_fn_ea9a0(ef_addr32 out, int32_t a, int32_t b, int32_t c); /* 0xea9a0 EAX/EDX/EBX/ECX */
void guest_fn_a558c(ef_addr32 record); /* 0xa558c EAX */
double guest_fn_b3fd0(double value); /* 0xb3fd0 stack -> ST0 */

/* float_helpers6.c */
void dispatch_entry_ratio_a3824(uint8_t index);
double match_ratio_b0718(uint8_t type, uint32_t arg, ef_addr32 listp);
double match_ratio_b07b4(uint8_t type, uint32_t arg, ef_addr32 listp);
uint16_t first_goal_met_b0c34(uint8_t kind, ef_addr32 list, ef_addr32 head, ef_addr32 listp, uint32_t arg); /* 0xb0c34 AL/EDX/EBX/ECX + stack, float_helpers6.c */
uint16_t second_goal_met_b0c9c(uint8_t kind, ef_addr32 list, ef_addr32 head, ef_addr32 listp); /* 0xb0c9c AL/EDX/EBX/ECX, float_helpers6.c */
double dot_product_b43dc(ef_addr32 a, ef_addr32 b);
uint8_t normalize_vector_b4424(ef_addr32 out, ef_addr32 in);
void project_vector_b4468(ef_addr32 out, ef_addr32 dir, ef_addr32 vec);
void reject_vector_b449c(ef_addr32 out, ef_addr32 dir, ef_addr32 vec);
double atan2_b4620(double y, double x);
int32_t default_range_cbfa0(ef_addr32 object);
double scale_view_x_ce0b0(float value, float factor);
double scale_view_y_ce0cc(float value, float factor);
void guest_fn_a3804(uint32_t kind); /* 0xa3804 EAX */
void guest_fn_a37c4(uint32_t kind); /* 0xa37c4 EAX */
void guest_fn_a37e4(uint32_t kind); /* 0xa37e4 EAX */
uint16_t guest_fn_cc1ac(uint32_t a, uint32_t b, uint32_t c); /* 0xcc1ac EAX/EDX/EBX -> AX */
uint16_t guest_fn_cc22c(uint32_t a, uint32_t b, uint32_t c); /* 0xcc22c EAX/EDX/EBX -> AX */
double guest_fn_dc1e9(double a, double b); /* 0xdc1e9 ST1/ST0 -> ST0 */

/* leaf_helpers1.c */
ef_addr32 log_alloc_e764(uint32_t a);
void build_marker_rects_f918(ef_addr32 head);
uint32_t constant_44_35218(void);
uint32_t store_word_39300(ef_addr32 name);
double scale_float_52eb0(float value);
void run_mode_one_56c7c(uint32_t a);
uint8_t low_byte_7a290(void);
void register_handler_7a38c(void);
uint8_t return_zero_9d778(void);
void nop_9d77c(void);
void nop_9dddc(void);
void poll_device_a4104(void);
ef_addr32 apply_to_widget_a75b4(ef_addr32 root, ef_addr32 name, uint32_t value);
uint32_t seek_start_a7ab4(uint32_t stack_a, uint32_t stack_b);
uint32_t seek_current_a7ac8(uint32_t stack_a, uint32_t stack_b);
uint32_t seek_end_a7ae0(uint32_t stack_a, uint32_t stack_b);
void build_default_path_abaf0(ef_addr32 buffer);
void fill_bytes_b3fb0(ef_addr32 dst, uint8_t value, uint32_t count);
double square_double_b3fd0(double x);
double cube_double_b3fdc(double x);
uint16_t swap_word_c5390(ef_addr32 ptr);
uint16_t swap_word_c539c(ef_addr32 ptr);
uint16_t swap_word_c53a8(ef_addr32 ptr);
uint32_t swap_dword_c53df(ef_addr32 ptr);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux swap_word_c5390 parm [ebx] value [ax] modify [eax ebx]
#pragma aux swap_word_c539c parm [ebx] value [ax] modify [eax ebx]
#pragma aux swap_word_c53a8 parm [ebx] value [ax] modify [eax ebx]
#pragma aux swap_dword_c53df parm [ebx] value [eax] modify [eax ebx]
#endif
void log_value_d175c(uint32_t value);
uint32_t stack_used_dcb74(void);
void run_shutdown_pair_dd8d0(void);
uint32_t format_to_buffer_e3022(ef_addr32 buffer, ef_addr32 format, ef_addr32 args);
void set_scratch_name_e3ffc(ef_addr32 name);
uint32_t forward_or_clear_ea4a7(uint32_t value);
void report_error_14_ebe79(void);
void call_110123_f9ecd(void);
uint32_t reset_with_saved_byte_109070(ef_addr32 text, ef_addr32 caret,
                                      ef_addr32 insert_mode, uint32_t limit);
uint32_t edit_buffer_key_e6144(uint32_t key); /* 0xe6144 EAX */
void run_pair_109440(void);
int32_t flush_all_streams_10ddf7(void);
void run_with_ebx_10e4d3(uint32_t a, uint32_t b);
uint32_t return_zero_1105c3(void);
void discard_three_1105d0(uint32_t stack_a, uint32_t stack_b,
                          uint32_t stack_c);
void discard_two_1105d4(uint32_t stack_a, uint32_t stack_b);
uint32_t dword_shr8_1115f0(ef_addr32 stack_ptr);
void set_record_field_1141a0(ef_addr32 stack_record,
                             uint32_t stack_value);
double box_width_11af88(ef_addr32 box);
double box_extent_sum_11af9c(ef_addr32 box);
double box_extent_ratio_11afe4(ef_addr32 box);
double constant_double_11b3c0(void);
double level_below_11b694(ef_addr32 box, double value);
double level_above_11b6a8(ef_addr32 box, double value);
void disable_interrupts_11f2d3(void);
void enable_interrupts_11f2d5(void);
int32_t record_word_16010e(uint32_t stack_id);
uint32_t tail_jump_39180(uint32_t a);
uint32_t tail_jump_56a44(uint32_t a);
uint32_t tail_jump_58094(uint32_t a);
uint32_t tail_jump_9d088(uint32_t a);
uint32_t tail_jump_cc768(uint32_t a);
uint32_t tail_jump_ab954(uint32_t a);
uint32_t tail_jump_ac7c0(uint32_t a);
uint32_t tail_jump_c3f70(uint32_t a);
uint32_t tail_jump_c3f78(uint32_t a);
uint32_t tail_jump_c3f80(uint32_t a);
uint32_t tail_jump_cbc9b(uint32_t a);
uint32_t tail_jump_11c0a4(uint32_t a);
uint32_t tail_jump_e5bfe(uint32_t a);
uint32_t tail_jump_101e70(uint32_t a);
uint32_t tail_jump_101e78(uint32_t a);
uint32_t tail_jump_101f70(uint32_t a);
uint32_t tail_jump_102020(uint32_t a);
uint32_t tail_jump_106be0(uint32_t a);
uint32_t tail_jump_115984(uint32_t a);
uint32_t tail_jump_11d24e(uint32_t a);
void tail_jump_c9ec4(void);
uint32_t tail_jump_9c23d(void);
uint32_t guest_tail_109e6c(uint32_t a); /* 0x109e6c EAX */
uint32_t guest_tail_110dcc(uint32_t a); /* 0x110dcc EAX */
uint32_t guest_tail_110dd9(uint32_t a); /* 0x110dd9 EAX */
uint32_t guest_tail_1111e1(uint32_t a); /* 0x1111e1 EAX */
uint32_t guest_tail_111359(uint32_t a); /* 0x111359 EAX */
uint32_t guest_tail_120485(uint32_t a); /* 0x120485 EAX */
uint32_t guest_tail_7a290(uint32_t a); /* 0x7a290 EAX */
uint32_t guest_tail_8fbc8(uint32_t a); /* 0x8fbc8 EAX */
uint32_t guest_tail_9c224(uint32_t a); /* 0x9c224 EAX */
uint32_t guest_tail_a3f30(uint32_t a); /* 0xa3f30 EAX */
uint32_t guest_tail_abec4(uint32_t a); /* 0xabec4 EAX */
uint32_t guest_tail_c3f70(uint32_t a); /* 0xc3f70 EAX */
uint32_t guest_tail_c3f80(uint32_t a); /* 0xc3f80 EAX */
uint32_t guest_tail_c9fc4(uint32_t a); /* 0xc9fc4 EAX */
uint32_t guest_tail_f8248(uint32_t a); /* 0xf8248 EAX */
uint32_t guest_tail_fa9a0(uint32_t a); /* 0xfa9a0 EAX */
uint32_t guest_tail_fa9d2(uint32_t a); /* 0xfa9d2 EAX */
uint32_t guest_tail_fc354(uint32_t a); /* 0xfc354 EAX */
uint32_t guest_tail_fc795(uint32_t a); /* 0xfc795 EAX */
uint32_t guest_tail_fe541(uint32_t a); /* 0xfe541 EAX */
void guest_tail_dc2c0(void); /* 0xdc2c0 */
uint16_t guest_fn_9ddfc_w(void); /* 0x9ddfc -> AX */
void guest_fn_56c90_m(uint32_t a, uint32_t mode); /* 0x56c90 EAX/EDX */
uint32_t guest_fn_7a194_r(void); /* 0x7a194 -> EAX */
void guest_fn_a3fe0_p(void); /* 0xa3fe0 */
void guest_fn_a7588_v(ef_addr32 widget, uint32_t value); /* 0xa7588 EAX/EDX */
uint32_t guest_fn_a7a64_r(uint32_t handle, uint32_t mode, uint32_t offset); /* 0xa7a64 EAX/EDX/EBX -> EAX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_deb50_f parm [eax edx ecx] modify [eax ecx edx]
#endif
void guest_fn_deb50_f(ef_addr32 dst, uint32_t value, uint32_t count); /* 0xdeb50 EAX/EDX/ECX */
void guest_fn_dd870_s(void); /* 0xdd870 */
void guest_fn_ddae0_s(void); /* 0xddae0 */
uint32_t format_output_ed133(ef_addr32 destination, ef_addr32 format,
                             ef_addr32 args, ef_addr32 emit);
#ifdef __WATCOMC__
#pragma aux format_output_ed133 parm [eax] [edx] [ebx] [ecx] value [eax] \
    modify exact [eax ebx ecx edx]
#endif
uint64_t convert_output_field_ed6cc(ef_addr32 scratch, ef_addr32 args,
                                    ef_addr32 spec, ef_addr32 float_state);
#ifdef __WATCOMC__
#pragma aux convert_output_field_ed6cc parm [eax] [edx] [ebx] [ecx] \
    value [edx eax] modify exact [eax ebx ecx edx]
#endif
uint64_t format_stream_putc_fa804(ef_addr32 spec, uint32_t character);
uint64_t format_buffer_putc_e300f(ef_addr32 spec, uint32_t character);
#ifdef __WATCOMC__
#pragma aux format_stream_putc_fa804 parm [eax] [edx] value [edx eax] modify exact [eax edx]
#pragma aux format_buffer_putc_e300f parm [eax] [edx] value [edx eax] modify exact [eax edx]
#endif
uint32_t guest_fn_ed133_f(ef_addr32 buffer, ef_addr32 format, ef_addr32 args, uint32_t callback); /* 0xed133 EAX/EDX/EBX/ECX */
void guest_fn_107310_s(void); /* 0x107310 */
uint32_t guest_tail_fa8a0(uint32_t a); /* 0xfa8a0 EAX */
int32_t guest_fn_10ddf7_s(void); /* 0x10ddf7 */
void guest_fn_110123_s(void); /* 0x110123 */
void guest_fn_e6120_s(uint32_t a); /* 0xe6120 EAX */
void guest_fn_e6144_s(uint32_t a); /* 0xe6144 EAX */
void guest_fn_10944c_s(void); /* 0x10944c */
void update_flight_control_response_118b60(void);
void update_approach_autopilot_11fd90(void);
#ifdef __WATCOMC__
#pragma aux update_flight_control_response_118b60 parm [] modify exact [eax]
#pragma aux update_approach_autopilot_11fd90 parm [] modify exact [eax]
#endif
void guest_fn_10e4dd_s(uint32_t a, uint32_t b, uint32_t c); /* 0x10e4dd EAX/EDX/EBX */
ef_addr32 guest_fn_b3f58_id(uint32_t id); /* 0xb3f58 EAX */

/* leaf_helpers2.c */
uint32_t dos_call_2503_324(uint32_t a);
void dos_call_2505_3d0(uint32_t a, uint32_t b);
void dos_call_3503_c24(int16_t a, uint32_t b);
void run_named_widget_a5bc(void);
void run_named_widget_7cc38(void);
void register_callback_84d94(void);
uint8_t latch_decoded_key_a29cc(uint8_t key);
void issue_state_request_a32c8(uint8_t value);
void copy_constants_c469b(void);
void restore_video_mode_cdc64(void);
uint8_t refresh_cached_chunk_ea3ec(ef_addr32 descriptor, ef_addr32 text);
int32_t set_default_file_buffer_11159a(ef_addr32 file, ef_addr32 buffer);
uint32_t entry_empty_118520(ef_addr32 record);
void run_table_initialisers_1196a0(void);
void store_derived_pair_11f538(ef_addr32 out, uint32_t value);
void guest_fn_c868_w(ef_addr32 widget); /* 0xc868 EAX */
void guest_fn_c768_w(uint32_t value); /* 0xc768 EAX */
void show_debrief_status_7bc40(ef_addr32 widget); /* 0x7bc40 EAX, debrief_status.c */
void initialize_title_bitmaps_abf8c(uint8_t theme, ef_addr32 shared_pointers, ef_addr32 lookup);
void guest_fn_ab838_w(uint32_t callback); /* 0xab838 EAX */
void guest_fn_cdc38_w(void); /* 0xcdc38 */
uint16_t guest_fn_fe700_w(void); /* 0xfe700 -> AX */
void guest_fn_fe710_w(int32_t mode); /* 0xfe710 EAX */
uint32_t guest_fn_ea20c_w(ef_addr32 descriptor, ef_addr32 text); /* 0xea20c EAX/EDX -> EAX */
void update_lift_coefficient_1196c8(void); /* 0x1196c8 */
void guest_fn_119844_w(void); /* 0x119844 */
void guest_fn_1198ec_w(void); /* 0x1198ec */
void guest_fn_119938_w(void); /* 0x119938 */
void guest_fn_1199c8_w(void); /* 0x1199c8 */
void guest_fn_119a54_w(void); /* 0x119a54 */
void guest_fn_119acc_w(void); /* 0x119acc */
void update_contact_points_11c20c(void); /* 0x11c20c */
void calculate_contact_load_11c584(ef_addr32 force, ef_addr32 moment, ef_addr32 record,
                                  double density, double speed, double mach, double unused); /* 0x11c584 EAX/EDX/EBX, four stack doubles; ret 0x20 */
void accumulate_contact_load_11c350(ef_addr32 force, ef_addr32 moment, ef_addr32 rotation, ef_addr32 record); /* 0x11c350 EAX/EDX/EBX/ECX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux update_contact_points_11c20c modify [eax]
#pragma aux calculate_contact_load_11c584 parm routine [eax] [edx] [ebx] modify exact [eax ebx edx]
#pragma aux accumulate_contact_load_11c350 parm [eax] [edx] [ebx] [ecx] modify [eax ebx edx]
#endif
uint32_t guest_fn_11f4d8_w(uint32_t value); /* 0x11f4d8 EAX -> EAX */

/* leaf_helpers3.c */
uint32_t find_pending_key_a60(void);
void reset_scroll_state_1f960(void);
void toggle_named_widget_7bc00(void);
uint8_t refresh_view_844b0(void);
void recompute_scene_extents_9202c(void);
void update_sound_chain_9ab30(void);
void flush_pending_bytes_a3f30(void);
void refresh_named_widget_abce8(void);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux fill_pattern_deb50 parm [eax edx ecx] modify [eax ecx edx]
#endif
void fill_pattern_deb50(ef_addr32 dst, uint32_t pattern, uint32_t count);
void store_args_and_shutdown_e474c(uint32_t stack_a,
                                   uint32_t stack_b);
uint8_t guest_fn_843b0_w(void); /* 0x843b0 -> AL */
void guest_fn_84370_w(void); /* 0x84370 */
uint16_t guest_fn_d13ac_w(ef_addr32 a); /* 0xd13ac EAX -> AX */
uint32_t guest_fn_9a544_w(void); /* 0x9a544 -> EAX */
void guest_fn_9ab6c_w(uint32_t obj); /* 0x9ab6c EAX */
void guest_fn_9ac84_w(uint32_t obj); /* 0x9ac84 EAX */
void guest_fn_9ae44_w(uint32_t obj); /* 0x9ae44 EAX */
void guest_fn_9b04c_w(uint32_t obj); /* 0x9b04c EAX */
void guest_fn_ca5c_w(uint32_t obj); /* 0xca5c EAX */
void guest_fn_9b2a4_w(uint32_t obj); /* 0x9b2a4 EAX */
void guest_fn_bc421(uint32_t stream); /* 0xbc421, closing a numbered file slot */
void guest_fn_bc421_w(uint32_t obj); /* 0xbc421 EAX */
void guest_fn_e6990_w(void); /* 0xe6990 */
void guest_fn_109440_w(void); /* 0x109440 */
void total_forces_1098f0(void); /* 0x1098f0 */
void guest_fn_119be0(void); /* 0x119be0 */
void guest_fn_11a6e4(void); /* 0x11a6e4 */
void apply_ground_forces_11a6e4(void); /* 0x11a6e4, ground_forces.c */
#ifdef __WATCOMC__
#pragma aux apply_ground_forces_11a6e4 modify [eax]
#endif
void guest_fn_119f88_x(ef_addr32 wheel, double a, double b, int32_t index); /* 0x119f88 EAX + 0x14 stack bytes, callee pops */
#ifdef __WATCOMC__
#pragma aux guest_fn_119f88_x parm routine [eax] modify [eax]
#endif
void wheel_force_119f88(ef_addr32 wheel, double steer, double brake, int32_t index); /* 0x119f88, wheel_force.c */
#ifdef __WATCOMC__
#pragma aux wheel_force_119f88 parm routine [eax]
#endif
void guest_fn_109a80_w(void); /* 0x109a80 */
void guest_fn_109b20_w(void); /* 0x109b20 */
void integrate_angular_rates_109b20(void); /* 0x109b20, rate_damping.c */
void guest_fn_d6090_w(void); /* 0xd6090 */
void integrate_attitude_d6090(void); /* 0xd6090, attitude_rates.c */
void guest_fn_e4340_w(void); /* 0xe4340 */

/* leaf_helpers4.c */
void reset_menu_page_5f634(void);
uint8_t apply_step_6e390(uint8_t a, uint8_t b);
void select_page_handler_81110(void);
void advance_page_counter_83b50(void);
uint8_t refresh_panel_84544(void);
void play_queued_messages_84c84(void);
void request_status_string_a3280(uint16_t index);
void request_entry_details_a334c(uint16_t index);
void run_pending_callbacks_a5abc(void);
void step_list_cursor_a9490(ef_addr32 list, int16_t n);
void guest_fn_5e658_w(void); /* 0x5e658 */
void layout_menu_ring_5e4c4(int16_t x, int16_t y, int16_t radius, int16_t count, uint32_t style, int16_t width);
void guest_fn_5ea64_w(void); /* 0x5ea64 */
void guest_fn_86920_w(void); /* 0x86920 */
uint8_t guest_fn_6e320_w(uint32_t a, uint32_t b); /* 0x6e320 EAX/EDX -> AL */
uint32_t guest_fn_d6e58_w(void); /* 0xd6e58 -> EAX */
void guest_fn_82e40_w(void); /* 0x82e40 */
void guest_fn_7fe8c_w(void); /* 0x7fe8c */
void guest_fn_810d0_w(uint32_t a); /* 0x810d0 EAX */
void guest_fn_810f4_w(uint32_t a); /* 0x810f4 EAX */
uint8_t shift_cursor_ray_834e8(int32_t screen_x, int32_t screen_y);
void guest_fn_dc832_w(uint32_t a, uint32_t b, uint32_t c); /* 0xdc832 EAX/EDX/EBX */
void guest_fn_ac7c0_w(void); /* 0xac7c0 */
void guest_fn_ac0e0_w(void); /* 0xac0e0 */
void guest_fn_ac408_w(uint32_t text); /* 0xac408 EAX */
uint32_t guest_fn_ac5f8_w(uint32_t a); /* 0xac5f8 EAX -> EAX */

/* leaf_helpers5.c */
uint8_t probe_data_file_a2948(uint8_t key);
void relabel_named_widget_abc34(void);
void draw_named_widget_abc98(void);
void init_camera_table_d7b6c(void);
uint32_t open_stream_formats_d9c30(void);
void read_stream_header_d9dc0(void);
void draw_active_marker_e5088(void);
void mpWPZoomToggle(void); /* 0x4eb8c */
void guest_fn_4f0d4(void); /* 0x4f0d4 */
void WarWonLostStartup(uint32_t arg); /* 0x42b04 EAX */
void build_war_replay_events_d68c(void);
void draw_war_replay_456e8(void); /* 0x456e8 */
ef_addr32 create_route_slots_fc1e8(uint8_t side, uint8_t kind);
int16_t create_site_pair_missions_f9448(int16_t next_id, ef_addr32 site_list,
                                        uint32_t weights, ef_addr32 head,
                                        ef_addr32 tail, ef_addr32 ships,
                                        uint32_t claim_context, ef_addr32 group);
uint32_t validate_entry_slots_f8b14(ef_addr32 list, ef_addr32 object,
                                    ef_addr32 key, uint32_t packed,
                                    uint32_t claim_context,
                                    ef_addr32 group_head,
                                    ef_addr32 find_key);
#ifdef __WATCOMC__
#pragma aux validate_entry_slots_f8b14 parm routine [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx ecx edx]
#pragma aux create_site_pair_missions_f9448 parm routine [eax] [edx] [ebx] [ecx] value [ax] modify [eax ebx ecx edx]
#pragma aux forward_word_args_f8600 parm routine [eax] [edx] [ebx] [ecx] value [ax] modify [eax ebx ecx edx]
#endif
uint32_t create_mission_f8e44(ef_addr32 template_, uint32_t arg_edx, ef_addr32 owner, uint32_t arg_ecx,
                              ef_addr32 formation, uint32_t id, ef_addr32 head, ef_addr32 tail,
                              uint32_t arg_s4, ef_addr32 ships, uint32_t weights, uint32_t arg_s7,
                              uint32_t arg_s8, uint32_t arg_s9); /* 0xf8e44, ret 0x28 */
uint32_t setup_mission_type_b47e4(ef_addr32 mission, uint32_t escort, uint32_t value,
		ef_addr32 weights, ef_addr32 anchor, ef_addr32 owner, uint32_t area,
		uint32_t target, uint32_t kind, uint32_t mask, ef_addr32 head); /* 0xb47e4, ret 0x1c */
void build_cap_route_b5fe8(ef_addr32 group, ef_addr32 station, int32_t start_slot);
void build_mission_route_slots_b8510(ef_addr32 mission, ef_addr32 escort, ef_addr32 owner, ef_addr32 target,
		int32_t kind, ef_addr32 routes, ef_addr32 head); /* 0xb8510, ret 0xc */
void guest_fn_b7d4c(ef_addr32 mission, ef_addr32 owner, uint32_t target, int32_t kind, uint32_t value); /* 0xb7d4c, ret 4 */
void guest_fn_b80ac(ef_addr32 mission, ef_addr32 owner, uint32_t target, int32_t kind,
		uint32_t value, ef_addr32 weights, ef_addr32 head); /* 0xb80ac, ret 0xc */
uint8_t guest_fn_e93dc_r(uint32_t a, uint32_t b); /* 0xe93dc EAX/EDX -> AL */
uint8_t guest_fn_107004_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x107004 EAX/EDX/EBX/ECX -> AL */
void guest_fn_10703c_w(uint32_t a); /* 0x10703c EAX */
uint8_t guest_fn_106e2c_w(uint32_t a, uint32_t b, uint32_t c); /* 0x106e2c EAX/EDX/EBX -> AL */
uint8_t guest_fn_107070_w(uint32_t a, uint32_t b); /* 0x107070 EAX/EDX -> AL */
uint8_t guest_fn_106d34_w(uint32_t a, uint32_t b); /* 0x106d34 EAX/EDX -> AL */
uint32_t guest_fn_106bfc_w(uint32_t a); /* 0x106bfc EAX -> EAX */
void guest_fn_107060_w(uint32_t a); /* 0x107060 EAX */
void guest_fn_e4c9c_w(ef_addr32 unit); /* 0xe4c9c EAX */
void draw_window_background_e4c9c(ef_addr32 win);

/* leaf_helpers6.c */
void load_settings_39254(void);
void bind_page_widgets_42f7c(void);
void redraw_panel_5cff0(void);
void apply_options_82cec(void);
void run_animation_loop_a8958(ef_addr32 record);
void restore_page_cd554(void);
uint16_t guest_fn_9ddfc_n(uint32_t name); /* 0x9ddfc EAX -> AX */
void guest_fn_68a28_w(void); /* 0x68a28 */
void guest_fn_39204_w(void); /* 0x39204 */
void guest_fn_ce328_w(int32_t a, int32_t b, int32_t c, int32_t d); /* 0xce328 EAX/EDX/EBX/ECX */
void guest_fn_5d48c_w(int32_t a, int32_t b); /* 0x5d48c EAX/EDX */
void guest_fn_5d080_w(uint32_t a); /* 0x5d080 EAX */
void guest_fn_9cfdc_w(uint32_t a); /* 0x9cfdc EAX */
void guest_fn_30214_w(void); /* 0x30214 */
void read_gen_sequences_30214(void);
#if defined(__WATCOMC__)
#pragma aux read_gen_sequences_30214 modify exact [eax]
#pragma aux guest_fn_30214_w modify exact [eax]
#endif
void guest_fn_2ff44_w(void); /* 0x2ff44 */
void guest_fn_f80_w(void); /* 0xf80 */
void read_aid_data_f80(ef_addr32 fallback_stream);
#if defined(__WATCOMC__)
#pragma aux read_aid_data_f80 parm [ebx] modify exact [eax]
#pragma aux guest_fn_f80_w modify exact [eax]
#endif
void init_aid_data_tables_f80(void);
void read_aid_data_prefix_f80(ef_addr32 frame);
void guest_tactcom_aid_row_guard_f80(ef_addr32 stream, uint32_t site);
void guest_tactcom_aid_enum_boundary_f80(ef_addr32 stream, uint32_t site);
void guest_tactcom_aid_name_guard_f80(ef_addr32 stream, uint32_t site);
void guest_tactcom_aid_count_guard_f80(ef_addr32 stream, uint32_t object_index,
                                      uint32_t row, uint32_t column, uint32_t site);
void guest_tactcom_aid_unknown_special_f80(ef_addr32 stream);
void guest_fn_f2660_w(uint32_t a); /* 0xf2660 EAX */
void guest_fn_a82f0_w(ef_addr32 a); /* 0xa82f0 EAX */
void guest_fn_a8718_w(ef_addr32 a); /* 0xa8718 EAX */
uint32_t guest_fn_a7be8_w(uint32_t a); /* 0xa7be8 EAX -> EAX */
void guest_fn_de648_w(uint32_t a); /* 0xde648 EAX */
void guest_fn_6b8_w(uint32_t a); /* 0x6b8 EAX */
void guest_fn_7b4_w(uint32_t a); /* 0x7b4 EAX */
void guest_fn_cd414_w(uint32_t a); /* 0xcd414 EAX */

/* game_helpers53.c */
void try_fire_selected_weapon_1abbc(void);
void refresh_weapon_state_8cb60(void);
void init_scene_angles_94000(void);
void count_ground_kill_9a8b4(ef_addr32 record, uint32_t kind);
void count_air_kill_9a998(ef_addr32 record);
void guest_fn_17754_w(void); /* 0x17754 */
void guest_fn_8cae8_w(ef_addr32 unit); /* 0x8cae8 EAX */
void guest_fn_8ca24_w(ef_addr32 unit, int32_t index); /* 0x8ca24 EAX/EDX */
void guest_fn_86720_w(void); /* 0x86720 */
void guest_fn_d9ba0_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f); /* 0xd9ba0 EAX/EDX/EBX/ECX/stack */
ef_addr32 guest_fn_c1b8c_w(int32_t a, ef_addr32 b); /* 0xc1b8c EAX/EDX -> EAX */
uint16_t guest_fn_cc584_w(uint32_t a); /* 0xcc584 EAX -> AX */
uint16_t guest_fn_cc5fc_w(uint32_t a); /* 0xcc5fc EAX -> AX */
uint16_t guest_fn_cc628_w(uint32_t a); /* 0xcc628 EAX -> AX */
uint16_t guest_fn_cc654_w(uint32_t a); /* 0xcc654 EAX -> AX */
uint16_t guest_fn_cc67c_w(uint32_t a); /* 0xcc67c EAX -> AX */
uint16_t guest_fn_cc694_w(uint32_t a); /* 0xcc694 EAX -> AX */
uint16_t guest_fn_cc6ac_w(uint32_t a); /* 0xcc6ac EAX -> AX */
uint32_t guest_fn_41e24_w(uint32_t a); /* 0x41e24 EAX -> EAX */
uint32_t guest_fn_41f00_w(uint32_t a); /* 0x41f00 EAX -> EAX */
uint32_t guest_fn_41ea0_w(uint32_t a); /* 0x41ea0 EAX -> EAX */
uint32_t guest_fn_41df4_w(uint32_t a); /* 0x41df4 EAX -> EAX */
uint32_t guest_fn_41ec8_w(uint32_t a); /* 0x41ec8 EAX -> EAX */
uint32_t guest_fn_41e84_w(uint32_t a); /* 0x41e84 EAX -> EAX */

/* game_helpers54.c */
void update_panel_pages_42e8c(void);
uint8_t box_outside_bounds_832b8(int32_t a, int32_t b, int32_t c);
void reset_scene_angle_state_919d4(void);
void init_scene_angles_93e58(void);
void apply_orientation_input_91f30(void);
void guest_fn_a4c84_w(void); /* 0xa4c84 */
void guest_fn_cbc9b_w(uint32_t a); /* 0xcbc9b EAX */
void guest_fn_ac7a8_w(uint32_t a); /* 0xac7a8 EAX */
void show_flight_info_421c0(void);
void create_defence_sites_afc5c(ef_addr32 head, ef_addr32 tail, ef_addr32 sources);
void guest_fn_aca88_w(void); /* 0xaca88 */
void guest_fn_d290_w(void); /* 0xd290 */
void return_to_campaign_ba5c(void);
void guest_fn_94fc(void); /* 0x94fc */
uint32_t initialize_global_node_state(void); /* 0xb0f5c, returns zero */
uint16_t run_node_passes_bc610(int16_t value, ef_addr32 list, uint32_t arg_b, uint32_t arg_c,
                               uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5); /* 0xbc610, ret 0x14 */
void guest_fn_a6018_w(uint32_t a); /* 0xa6018 EAX */
void guest_fn_aca94_w(void); /* 0xaca94 */
void guest_fn_a4d90_w(uint32_t a); /* 0xa4d90 EAX */
uint32_t guest_fn_7b7d8_w(void); /* 0x7b7d8 -> EAX */
uint64_t guest_fn_d9b30_w(void); /* 0xd9b30 -> EDX:EAX */

/* game_helpers55.c */
void step_activity_slot_8654(uint8_t group, uint8_t slot);

/* game_helpers55.c */
void step_activity_slot_8654(uint8_t group, uint8_t slot);

/* game_helpers55.c */
void step_activity_slot_8654(uint8_t group, uint8_t slot);
void accumulate_ticks_53c10(void);
void reset_motion_limits_70698(void);
void start_page_7feb0(void);
void leave_scroll_mode_c39ac(void);
void enter_scroll_mode_c39f0(uint32_t value, uint32_t width, uint32_t height);
void guest_fn_53350_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, float s1, uint32_t s2); /* 0x53350 stack */
void build_view_basis_53350(float x, float y, float z); /* 0x53350, view_basis.c */
#ifdef __WATCOMC__
#pragma aux build_view_basis_53350 parm routine [] modify [eax]
#endif
void guest_fn_6e8d8_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double v); /* 0x6e8d8 stack */
void guest_fn_6eaf4_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double v); /* 0x6eaf4 stack */
void guest_fn_80120_w(void); /* 0x80120 */

/* game_helpers56.c */
void accumulate_ticks_53c10(void);
void reset_motion_limits_70698(void);
void start_page_7feb0(void);
void leave_scroll_mode_c39ac(void);
void enter_scroll_mode_c39f0(uint32_t value, uint32_t width, uint32_t height);
void guest_fn_53350_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, float s1, uint32_t s2); /* 0x53350 stack */
void guest_fn_6e8d8_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double v); /* 0x6e8d8 stack */
void guest_fn_6eaf4_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double v); /* 0x6eaf4 stack */
void guest_fn_80120_w(void); /* 0x80120 */

/* game_helpers57.c */
int32_t open_slot_a7900(uint32_t stack_arg);
int32_t open_slot_a7948(uint32_t stack_arg);
void release_pending_handle_eae10(void);
void apply_selection_f1d54(void);
uint32_t guest_fn_bc36a_w(uint32_t a, uint32_t b); /* 0xbc36a EAX/EDX */

/* game_helpers58.c */
void reset_table_record_112b1c(ef_addr32 stack_rec);

/* float_helpers7.c */
double divide_by_scaled_word_f8314(int16_t n, double value);
void update_route_point_times_b52bc(ef_addr32 route, int16_t speed);
double int_distance_2d_f83d0(int32_t x1, int32_t x2, int32_t y1, int32_t y2);

/* float_helpers8.c */
double cos_b45a2(double angle);
double sin_b45ac(double angle);
#if defined(__WATCOMC__)
/* Original trig entries consume and replace ST0, with no stack arguments. */
#pragma aux cos_b45a2 parm [8087] value [8087] modify exact []
#pragma aux sin_b45ac parm [8087] value [8087] modify exact []
#endif
uint8_t point_in_oriented_box_7d20(ef_addr32 point, ef_addr32 box);
ef_addr32 mark_entry_at_point_82b8(int32_t x, int32_t y);

/* float_helpers9.c */
void update_match_ratio_c964(void);
double pick_best_weapon_16bac(int32_t record_index, ef_addr32 kind_out, ef_addr32 id_out);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux pick_best_weapon_16bac parm [eax] [edx] [ebx] value [8087] modify [eax ebx edx]
#endif

/* game_helpers59.c */
void store_descriptor_entry_57480(ef_addr32 src);
void refresh_selection_frame_8bb50(void);
void aim_scene_at_station_93060(void);
void setup_scene_camera_95ae0(void);
void guest_fn_cd20c_w(uint32_t a); /* 0xcd20c EAX */
void run_grid_unit_passes_8dd48(void);
void guest_fn_8d59c(int16_t unit); /* 0x8d59c */
void update_unit_frame_8d59c(int16_t index); /* 0x8d59c AX */
void guest_fn_6b6c8(int16_t unit); /* 0x6b6c8 AX */
void step_ai_flight_6b6c8(int16_t index); /* 0x6b6c8, ai_flight_step.c */
void update_unit_pass_8d3d4(int16_t unit);
void guest_fn_90828_w(void); /* 0x90828 */
void guest_fn_7eccc_w(void); /* 0x7eccc */
void guest_fn_7e8c0_w(uint32_t a); /* 0x7e8c0 EAX */
uint8_t skip_time_7e8c0(int32_t limit);
void guest_fn_7e7e0_w(uint32_t a, uint32_t b); /* 0x7e7e0 EAX/EDX */
void guest_fn_92ffc_w(void); /* 0x92ffc */
void guest_fn_957c8_w(uint32_t a); /* 0x957c8 EAX */

/* game_helpers60.c */
uint32_t scan_code_to_function_key_beb20(uint8_t code);

/* game_helpers60.c */
uint32_t scan_code_to_function_key_beb20(uint8_t code);

/* game_helpers61.c */
void reset_working_state_e76c8(void);
void read_plain_entry_f2e74(void);
void read_entry_f2fbc(void);

/* game_helpers62.c */
uint32_t alias_code_address_fd404(uint32_t address);

/* game_helpers62.c */
uint32_t alias_code_address_fd404(uint32_t address);

/* game_helpers63.c */
void apply_tactical_code_509bc(ef_addr32 record);
void check_unit_leaves_map_3dbf0(void);
void replay_plane_grid_7a9bc(void);
void draw_player_coordinates_5a998(void);
void guest_fn_50b68_w(uint32_t a, uint32_t b); /* 0x50b68 EAX/EDX */
void guest_fn_5086c_w(void); /* 0x5086c; alias of refresh_type_widgets_5086c */
void refresh_type_widgets_5086c(void);
void guest_fn_a1d00_w(int32_t a); /* 0xa1d00 EAX */
void guest_fn_5c7dc_w(uint32_t a); /* 0x5c7dc EAX */
void guest_fn_59adc_w(void); /* 0x59adc */
void draw_tactical_readout_59adc(void); /* 0x59adc, tactical_readout.c */

/* game_helpers64.c */
void request_status_for_a32e8(uint16_t key);
void redraw_wide_span_d3c50(void);
int32_t guest_fn_a312c_w(uint32_t a); /* 0xa312c EAX */
void guest_fn_d3900_w(void); /* 0xd3900 */
void guest_fn_d3cb0_w(void); /* 0xd3cb0 */
void draw_textured_span_d3cb0(void);
void draw_wide_texture_span_ffdb0(void); /* 0xffdb0, texture_spans.c */
void draw_atlas_texture_span_d53ff(void);
void draw_blended_texture_span_d5a90(void);
void draw_perspective_transparent_span_d3e50(void);
void draw_perspective_span_d3900(void);
void draw_masked_perspective_span_ff498(void);
void draw_masked_perspective_span_ff81c(void);
#ifdef __WATCOMC__
#pragma aux draw_masked_perspective_span_ff498 parm [] modify exact [eax ebx ecx edx esi edi]
#pragma aux draw_masked_perspective_span_ff81c parm [] modify exact [eax ebx ecx edx esi edi]
#endif
void draw_masked_transparent_span_d4370(void);
void draw_transparent_span_d4250(void);
#ifdef __WATCOMC__
#pragma aux draw_atlas_texture_span_d53ff parm [] modify exact [eax ebx ecx edx esi edi]
#pragma aux guest_fn_d3900_w parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_d3cb0_w parm caller [] modify [eax ebx ecx edx esi edi]
#endif

/* game_helpers65.c */
uint8_t latch_menu_entry_df65c(void);
uint8_t reload_halfword_table_e3ad0(void);
void guest_fn_e393c_w(void); /* 0xe393c */
int32_t guest_fn_e3908_w(int32_t a); /* 0xe3908 EAX */

/* game_helpers66.c */
uint8_t weapon_flags_any_69a40(int16_t index);
void clear_named_references_8ef38(ef_addr32 object);
void switch_player_mode_17f10(void);
void guest_fn_7eec4_w(void); /* 0x7eec4 */
uint16_t guest_fn_85d00_w(int32_t a); /* 0x85d00 EAX -> AX */

/* game_helpers67.c */
void snapshot_unit_state_7222c(int16_t unit);
void select_cursor_mode_6697c(void);
void select_panel_target_66548(void);
void guest_fn_65e10(void); /* 0x65e10: blocked ground pick, preserves all but EAX */
void pick_ground_target_65e10(void); /* 0x65e10, ground_pick.c */
void guest_fn_73d50_w(int32_t a); /* 0x73d50 EAX */

/* game_helpers68.c */
uint8_t menu_step_back_df4f4(void);
void stream_saved_tables_e393c(void);
void guest_fn_e3170_w(uint32_t addr, uint32_t size); /* 0xe3170 EAX/EDX */
void guest_fn_e330c_w(uint32_t flag, uint32_t addr, uint32_t size); /* 0xe330c EAX/EDX/EBX */

/* matrix_fixed.c */
void matrix_mul_transposed_fceb4(ef_addr32 a, ef_addr32 b, ef_addr32 out);
void matrix_mul_fcffb(ef_addr32 a, ef_addr32 b, ef_addr32 out);

/* game_helpers69.c */
void update_trigger_hold_17754(void);
void simulation_frame_1cde8(void);
void guest_fn_86110_x(void); /* 0x86110 */
uint8_t guest_fn_4904c_x(void); /* 0x4904c -> AL */
void guest_fn_1c16c_x(void); /* 0x1c16c */
void guest_fn_1a3cc_x(void); /* 0x1a3cc */
void guest_fn_1a47c_x(void); /* 0x1a47c */
void guest_fn_1c3d0_x(void); /* 0x1c3d0 */
void guest_fn_1c780_x(void); /* 0x1c780 */
void guest_fn_1abbc_x(void); /* 0x1abbc */
void guest_fn_53270_x(void); /* 0x53270 */
void guest_fn_5331c_x(void); /* 0x5331c */
void guest_fn_1cfd8_x(void); /* 0x1cfd8 */
void guest_fn_791e0_x(void); /* 0x791e0 */
void record_flight_snapshot_791e0(void); /* 0x791e0, flight_snapshot.c */
void advance_player_frame_53ecc(void); /* 0x53ecc */
void guest_fn_819b0_x(void); /* 0x819b0 */
double guest_fn_82478(int16_t unit, double depth); /* 0x82478 AX, [ESP+4] double -> ST0 */
void step_replay_drift(void); /* 0x53c80 */
double terrain_pitch_limit_82478(int16_t unit, double depth); /* 0x82478, terrain_pitch.c */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux advance_player_frame_53ecc modify [eax]
#pragma aux guest_fn_819b0_x modify [eax]
#pragma aux guest_fn_82478 parm routine [eax] value [8087] modify [eax]
#pragma aux terrain_pitch_limit_82478 parm routine [eax] value [8087] modify [eax]
#pragma aux step_replay_drift modify exact [eax]
#endif
void guest_fn_7957c_x(void); /* 0x7957c */
void load_saved_flight_7957c(void); /* 0x7957c, saved_flight.c */
void guest_fn_1cd90_x(void); /* 0x1cd90 */

/* game_helpers70.c */
uint8_t select_contact_icon_7f9e4(ef_addr32 unit);
void update_rolling_sound_7f850(ef_addr32 unit); /* 0x7f850 EAX, rolling_sound.c */

/* game_helpers71.c */
uint8_t scan_code_weight_cbd30(uint8_t code);
uint8_t read_saved_tables_e34e8(void);

/* game_helpers72.c */
uint8_t forward_cursor_vector_845c0(void);
void latch_scene_camera_944f4(void);
void guest_fn_842b4_x(void); /* 0x842b4 */

/* game_helpers73.c */
void step_letter_table_11d44(void);
void refresh_group_entries_12210(int16_t group);
void guest_fn_11e7c_x(int32_t a); /* 0x11e7c EAX */
void guest_fn_12140_x(void); /* 0x12140 */
void guest_fn_11d20_x(int32_t a, int32_t b); /* 0x11d20 EAX/EDX */

/* game_helpers74.c */
void update_scene_roll_941e4(void);
void update_chase_distance_9586c(void);
void draw_hud_frame_9bba4(void);
void guest_fn_c4105_x(void); /* 0xc4105 */
void guest_fn_c99ac_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s); /* 0xc99ac EAX/EDX/EBX/ECX + stack */
void guest_fn_c9a98_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s); /* 0xc9a98 EAX/EDX/EBX/ECX + stack */
void guest_fn_c95ac_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s); /* 0xc95ac EAX/EDX/EBX/ECX + stack */

/* game_helpers75.c */
void install_graphics_dispatch_c448b(void);
void merge_pending_flags_f75e0(void);
uint32_t switch_active_object_f1c58(ef_addr32 state);
uint32_t set_channel_mode_10dc7f(int32_t channel, int32_t mode);
void guest_fn_d1f88_x(void); /* 0xd1f88 */
void guest_fn_abb00_x(uint32_t a); /* 0xabb00 EAX */
void guest_fn_a4b08_x(void); /* 0xa4b08 */
void guest_fn_11ce30_x(void); /* 0x11ce30 */
void guest_fn_11d01c_x(void); /* 0x11d01c */
void guest_fn_11cfe4_x(void); /* 0x11cfe4 */
void guest_fn_11d135_x(void); /* 0x11d135 */
void guest_fn_11d24e_x(void); /* 0x11d24e */

/* game_helpers76.c */
void select_active_entry_1f64(void);
void compute_box_padding_a66cc(ef_addr32 box, uint8_t grow);
uint8_t guest_fn_f60_x(uint32_t a); /* 0xf60 EAX -> AL */
void guest_fn_a63c0_x(uint32_t a); /* 0xa63c0 EAX */

/* game_helpers77.c */
void update_mission_page_34f94(void);
void guest_fn_a4138_x(void); /* 0xa4138 */
uint8_t guest_fn_a41dc_x(void); /* 0xa41dc -> AL */
void guest_fn_a42c4_x(void); /* 0xa42c4 */
void guest_fn_34f30_x(void); /* 0x34f30 */
void guest_fn_a3f0c_x(void); /* 0xa3f0c */
uint32_t guest_fn_a46cc_x(uint32_t name); /* 0xa46cc EAX -> EAX */
void guest_fn_33b5c_x(uint32_t dialog); /* 0x33b5c EAX */
void guest_fn_33888_x(uint32_t dialog); /* 0x33888 EAX */
uint8_t guest_fn_a3bdc_x(void); /* 0xa3bdc -> AL */
void guest_fn_34b2c_x(void); /* 0x34b2c */
void guest_fn_34ea4_x(void); /* 0x34ea4 */

/* float_helpers10.c */
double truncate_9d72c(double value);
void smooth_camera_view_angles_32068(void);
void smooth_camera_view_position_31e2c(void);
void update_key_view_3122c(void);
void advance_key_view_31514(void);
void fill_group_slot_b513c(ef_addr32 owner, int16_t slot, ef_addr32 key, ef_addr32 head); /* 0xb513c EAX/DX/EBX/ECX */
void plan_group_route_b914c(ef_addr32 target, int32_t home_x, int32_t home_y,
	uint16_t home_altitude, uint16_t home_heading, ef_addr32 group,
	int16_t first_entry, uint8_t escorted, ef_addr32 slot_head); /* 0xb914c */
void store_scaled_angle_difference_6ebbc(void);
double lookup_scaled_cell_7b040(ef_addr32 point);
void direction_vector_88fb4(ef_addr32 out, double a, double b);
void matrix_transpose_mul_vector_b4508(ef_addr32 out, ef_addr32 vec, ef_addr32 mat);
void matrix_mul_vector_b4550(ef_addr32 out, ef_addr32 vec, ef_addr32 mat);
uint32_t guest_fn_7b16c_x(uint32_t a, uint32_t b, uint32_t c); /* 0x7b16c EAX/EDX/EBX -> EAX */

/* float_helpers11.c */
void transform_by_global_matrix_ea038(ef_addr32 out, ef_addr32 vec);
void update_tick_rate_e3120(void);
uint32_t guest_fn_f8248_x(void); /* 0xf8248 -> EAX */

/* leaf_helpers7.c */
void send_byte_request_8_a37c4(uint8_t value);
void send_byte_request_9_a37e4(uint8_t value);
void send_byte_request_10_a3804(uint8_t value);
void send_zero_request_5_a3f0c(void);
uint8_t map_code_9_10_bbae4(uint8_t code);
uint8_t map_code_5_6_bbb34(uint8_t code);
uint8_t map_code_flag_bbbe4(uint8_t code);
uint8_t map_code_class_bbd8c(uint8_t code);
uint8_t scene_record_unset_940e0(void);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux real_mode_to_linear_9c1bb parm caller [] value [eax] modify [eax ecx edx]
#endif
uint32_t real_mode_to_linear_9c1bb(uint32_t seg_off);
void apply_stream_value_5ca60(void);
void guest_fn_5c9d4_x(uint32_t a, uint32_t b); /* 0x5c9d4 EAX/EDX */

/* game_helpers78.c */
void enter_mode_1a358(uint32_t stack_arg);
void leave_mode_1a390(void);
void reset_channels_3dccc(void);
uint32_t open_list_node_bc421(uint32_t key);
void run_pending_handlers_a61b0(void);
void install_runtime_hook_120485(void);
void guest_fn_d6340_x(uint32_t a, uint32_t b, uint32_t c); /* 0xd6340 stack */
void guest_fn_dc2c0_x(uint32_t a, uint32_t i); /* 0xdc2c0 EDX */
void guest_fn_dc280_x(uint32_t a, uint32_t i); /* 0xdc280 EDX */
uint32_t guest_fn_bc450_x(uint32_t a, uint32_t b); /* 0xbc450 EAX/EDX */
void guest_fn_a60a8_x(uint32_t a); /* 0xa60a8 EAX */
uint64_t dos_int21_vector_bridge(uint32_t vector); /* 0x120451 */
void initialize_x87_runtime_120746(void); /* 0x120746 */
void install_dos_x87_vector_mode0(void); /* 0x120c06 */
void install_dos_x87_vector_mode1(void); /* 0x120bc0 */
void install_extender_x87_vector(void); /* 0x120ad0 */
void install_dpmi_x87_vector(void); /* 0x120c5e */
#ifdef __WATCOMC__
#pragma aux dos_int21_vector_bridge parm [eax] value [edx eax] modify exact [eax edx]
#pragma aux initialize_x87_runtime_120746 modify exact []
#pragma aux install_dos_x87_vector_mode0 modify exact [eax ebx ecx edx]
#pragma aux install_dos_x87_vector_mode1 modify exact [eax ebx ecx edx]
#pragma aux install_extender_x87_vector modify exact [eax ebx ecx edx]
#pragma aux install_dpmi_x87_vector modify exact [eax ebx ecx edx]
#endif
void guest_fn_120800_x(void); /* 0x120800 */
void x87_unmask_exceptions(void); /* 0x120800 */
void emulate_x87_atan_10848c(void); /* 0x10848c */
void evaluate_x87_tangent_fa3d4(void); /* 0xfa3d4 */
void calculate_x87_atan(void); /* 0x118910 */
void store_x87_st0_via_es(uint32_t format, ef_addr32 destination); /* 0x120a52 */
void substitute_signed_x87_limit(uint32_t opcode); /* 0x120a07 */
void substitute_extended_x87_operand(uint32_t opcode, ef_addr32 source); /* 0x120a2d */
void handle_x87_overflow_1209b5(uint32_t opcode, ef_addr32 destination); /* 0x1209b5 */
uint8_t handle_invalid_x87_120928(uint32_t status, uint32_t opcode,
                                  ef_addr32 destination); /* 0x120928 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux x87_unmask_exceptions modify exact []
#pragma aux emulate_x87_atan_10848c modify exact []
#pragma aux evaluate_x87_tangent_fa3d4 modify exact []
#pragma aux calculate_x87_atan modify exact []
#pragma aux store_x87_st0_via_es parm [ebx] [edi] modify exact []
#pragma aux substitute_signed_x87_limit parm [ebx] modify exact []
#pragma aux substitute_extended_x87_operand parm [ebx] [esi] modify exact [edx]
#pragma aux handle_invalid_x87_120928 parm [eax] [ebx] [edi] value [cl] modify exact [ecx edx]
#pragma aux handle_x87_overflow_1209b5 parm [ebx] [edi] modify exact [edx esi]
#endif

/* game_helpers79.c */
void merge_pending_flags2_f7518(void);
void guest_fn_f6124_x(void); /* 0xf6124 */

/* game_helpers80.c */
void copy_detail_fields_88cd0(ef_addr32 object, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c);
uint8_t forward_table_entry_6e320(uint8_t slot, uint32_t kind);
void resolve_weapon_names_68efc(void);
void apply_position_record_569b4(ef_addr32 rec);
void bind_dialog_values_4f388(ef_addr32 first, ef_addr32 second);
ef_addr32 rebuild_child_dialog_34a98(ef_addr32 text);
int32_t list_directory_names_32de8(ef_addr32 path, ef_addr32 mask);
uint8_t formation_offset_6e1c4(ef_addr32 station); /* 0x6e1c4 EAX -> AL */
void check_link_contact_772d0(int16_t object, int16_t unit); /* 0x772d0 AX/DX */
void calculate_route_point_706dc(ef_addr32 out, uint8_t roster, uint8_t point); /* 0x706dc EAX/DL/BL */
void place_link_point_70438(void); /* 0x70438 */
void update_g_vision_75ca0(void); /* 0x75ca0 */
void update_target_info_6924(void); /* 0x6924, clobbers EAX */
#ifdef __WATCOMC__
#pragma aux update_target_info_6924 modify [eax]
#endif
void get_standard_info_6460(void); /* 0x6460 */
void guest_fn_106b0_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s); /* 0x106b0 EAX/EDX/EBX/ECX + stack */
void record_combat_result_10750(int16_t unit, int16_t outcome, int16_t damage); /* 0x10750 AX/DX/BX, combat_result.c */
void guest_fn_a4dd0_x(uint32_t a); /* 0xa4dd0 EAX */
uint32_t guest_fn_decde_x(uint32_t a, uint32_t b, uint32_t c); /* 0xdecde EAX/EDX/EBX */
uint32_t guest_fn_decfb_x(uint32_t a); /* 0xdecfb EAX */
void sort_records_dedde(ef_addr32 first, uint32_t count, uint32_t width,
                        ef_addr32 compare);
void guest_fn_dedde_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xdedde EAX/EDX/EBX/ECX */

/* game_helpers81.c */
ef_addr32 format_number_commas_8b328(ef_addr32 dest, int32_t width, int32_t value);
uint8_t scan_directory_entry_8b684(int16_t mode, ef_addr32 name, ef_addr32 suffix, ef_addr32 buf);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux add_far_offset_9bfe3 parm caller [] value [eax] modify [eax ecx edx]
#endif
uint32_t add_far_offset_9bfe3(uint32_t far_ptr, int32_t delta);
int32_t select_lowest_rated_entry_9fdd4(void);
void build_status_line_a9878(ef_addr32 name);
void guest_fn_9fe1c_x(int32_t a); /* 0x9fe1c EAX */
uint32_t guest_fn_a7b70_x(void); /* 0xa7b70 -> EAX */
void guest_fn_cd554_x(void); /* 0xcd554 */
void guest_fn_cd4d4_x(void); /* 0xcd4d4 */

/* game_helpers81.c */
ef_addr32 format_number_commas_8b328(ef_addr32 dest, int32_t width, int32_t value);
uint8_t scan_directory_entry_8b684(int16_t mode, ef_addr32 name, ef_addr32 suffix, ef_addr32 buf);
uint32_t add_far_offset_9bfe3(uint32_t far_ptr, int32_t delta);
int32_t select_lowest_rated_entry_9fdd4(void);
void build_status_line_a9878(ef_addr32 name);

/* game_helpers82.c */
void print_move_record_b2504(ef_addr32 rec, int16_t value, uint32_t handle);
void print_class_record_b2960(ef_addr32 rec, uint32_t handle);
void print_coordinate_record_b2a2c(ef_addr32 rec, uint32_t handle);

/* game_helpers83.c */
void dump_buffer_b3580(ef_addr32 buffer, uint32_t handle, uint32_t title);
void make_temp_name_bc471(ef_addr32 name, uint32_t index);
uint32_t guest_fn_fa89a_x(void); /* 0xfa89a -> EAX */
uint8_t guest_fn_bc465_x(uint32_t nibble); /* 0xbc465 EAX -> AL */

/* game_helpers84.c */
void rotate_vector_by_angles_32414(ef_addr32 angles, ef_addr32 vec, ef_addr32 out);
void clamp_box_to_container_a69d0(ef_addr32 container, ef_addr32 box);

/* game_helpers85.c */
void copy_ids_of_colocated_records_be3f4(ef_addr32 first_list, ef_addr32 second_list);
void transfer_entry_weights_be77c(ef_addr32 object, ef_addr32 list);
uint32_t instantiate_list_records_bd2f4(ef_addr32 list, uint32_t arg_b, uint32_t dest_head, uint32_t dest_tail, uint32_t extra);
uint16_t guest_fn_bcc2c_x(ef_addr32 node); /* 0xbcc2c EAX -> AX */
uint32_t guest_fn_bcf44_x(ef_addr32 node, uint32_t b, uint32_t c); /* 0xbcf44 EAX EDX EBX -> EAX */
ef_addr32 create_site_record_bcf44(ef_addr32 template_record, ef_addr32 units, ef_addr32 groups);
int16_t add_virtual_ports_f90ac(ef_addr32 head, ef_addr32 tail, ef_addr32 units, int16_t first);

/* game_helpers86.c */
uint32_t byte_swap32_c1bd0(uint32_t value);
uint32_t swap_low_word_c1c1c(uint32_t value);
uint8_t read_ilbm_header_c1cbc(void);
/* iff_screen.c */
void read_ilbm_palette_c1d94(void);
void copy_screen_row_c2f14(uint32_t row, ef_addr32 pixels);
void scale_row_c2f3c(ef_addr32 dest, ef_addr32 source);
void decode_iff_screen_c3000(void);
void mark_matching_records_cb184(uint32_t x, uint32_t y, uint32_t type, uint32_t count, ef_addr32 list);
void apply_campaign_record_events_cafc8(ef_addr32 list, ef_addr32 events, int32_t count); /* 0xcafc8 EAX/EDX/EBX */
void clear_indexed_subentry_flags_cb614(ef_addr32 list, ef_addr32 table, uint32_t count);
uint32_t list_has_matching_entry_cb984(ef_addr32 object, ef_addr32 list, uint32_t extra);
uint16_t guest_fn_cc1ac_x(uint32_t a, uint32_t b, uint32_t c); /* 0xcc1ac EAX EDX EBX -> AX */

/* game_helpers87.c */
uint8_t triangle_is_clockwise_d22d0(ef_addr32 triangle);
void write_log_word_swapped_d1860(uint16_t value);
uint8_t nearest_entry_index_d642c(int32_t value, ef_addr32 table, int32_t count);
void midi_reset_channels_d6024(void);
uint8_t dispatch_code_table_a_dcc98(uint8_t code, int16_t dx_val, int16_t bx_val, int16_t cx_val);
uint8_t dispatch_code_table_b_dd164(uint8_t code, int16_t dx_val, int16_t bx_val, int16_t cx_val);
/* mono_glyph.c */
typedef struct ef_mono_glyph_clip {
	ef_addr32 src;   /* first source byte of the visible part */
	int32_t x, y;    /* top left visible pixel */
	uint32_t width;  /* visible width and height (bytes, 0 means 256) */
	uint32_t height;
	uint32_t shift;  /* leading bits to skip in each row's first byte */
	uint32_t skip;   /* source bytes to skip after each row */
} ef_mono_glyph_clip;
int32_t clip_mono_glyph_cf83c(ef_mono_glyph_clip *clip);
void draw_mono_glyph_cf7c4(ef_addr32 glyph, uint32_t y, uint32_t x, uint32_t colour); /* 0xcf7c4, ret 0x10 */
void guest_fn_d605c_x(uint32_t a, uint32_t b, uint32_t c); /* 0xd605c EAX EDX EBX */

/* game_helpers88.c */
void fill_bit_pattern_table_c2f80(ef_addr32 table);
int32_t approx_distance3_ce578(int32_t a, int32_t b, int32_t c);
void compute_vertex_bounds_d1fc0(ef_addr32 object);
void classify_render_bounds_d2130(ef_addr32 object);
void mark_records_by_map_cell_cb55c(ef_addr32 list, ef_addr32 map, uint32_t extra);

/* game_helpers89.c */
void fade_palette_in_de580(ef_addr32 palette);
void fade_palette_out_de648(ef_addr32 palette);
void fade_palette_out_slow_de6c4(ef_addr32 palette);
int32_t text_width_e1df0(ef_addr32 text, int16_t len, uint8_t font);
int32_t half_active_entry_count_fab80(ef_addr32 object);

/* game_helpers90.c */
void draw_rect_outline_e83d8(ef_addr32 p, ef_addr32 q);
void draw_box_outline_e853c(ef_addr32 p, ef_addr32 q);

/* runtime_helpers30.c */
uint32_t parse_decimal_1092b0(ef_addr32 cursor);
void copy_identifier_10934c(ef_addr32 dest, ef_addr32 cursor);
void decode_rle_rows_110894(ef_addr32 src, ef_addr32 dst, int16_t stride, int16_t rows);

/* game_helpers91.c */
void fade_palette_in_slow_de5f4(ef_addr32 palette);
void build_path_with_name_e7cec(ef_addr32 part_a, ef_addr32 part_b, ef_addr32 name, ef_addr32 buffer);
void build_path_from_record_ea17c(ef_addr32 buffer, ef_addr32 record, ef_addr32 extra);
void draw_glyph_string_eb008(uint32_t ctx, uint32_t x, uint32_t y, ef_addr32 text);
void guest_fn_eaf80_x(uint32_t ctx, uint32_t x, uint32_t y, uint32_t glyph); /* 0xeaf80 EAX EDX EBX ECX */

/* game_helpers92.c */
void quicksort_range_e67a0(ef_addr32 object, int16_t lo, int16_t hi, int16_t extra);
uint8_t vertex_depth_range_flat_10162c(ef_addr32 object);
uint32_t guest_fn_e6684_x(ef_addr32 obj, int32_t lo, int32_t hi, int32_t extra); /* 0xe6684 EAX EDX EBX ECX -> EAX */

/* game_helpers93.c */
void update_scene_angle_first(ef_addr32 record, uint16_t value);
void update_scene_angle_second(ef_addr32 record, uint16_t value);
void update_scene_angle_third(ef_addr32 record, uint16_t value);

/* game_helpers94.c */
uint32_t reactivate_records_at_cell_c10c4(int16_t x, int16_t y, uint32_t count, uint8_t type, ef_addr32 head_addr, ef_addr32 list);

/* game_helpers95.c */
void bearing_between_positions_dcaa4(ef_addr32 out, ef_addr32 a, ef_addr32 b);

/* runtime_helpers31.c */
void run_pair_106e2c(uint32_t object, uint32_t u1, uint32_t second);
void reset_table_record_and_link_112bbc(ef_addr32 rec);
void trace_and_mark_113cf4(ef_addr32 rec);
void EF_CDECL clear_table_entry_1113d4(uint32_t index);
void guest_fn_106d00_x(uint32_t a); /* 0x106d00 EAX */
void guest_fn_106dc4_x(uint32_t a, uint32_t b); /* 0x106dc4 EAX EDX */

/* runtime_helpers32.c */
void clear_rows_110b70(ef_addr32 dest, int16_t stride, int16_t len, int16_t count);
uint32_t EF_CDECL claim_table_slot_111365(uint32_t value);
void EF_CDECL table_slot_1_to_2_11141f(uint32_t slot);
void EF_CDECL table_slot_2_to_1_111473(uint32_t slot);
void EF_CDECL set_table_slot_value_1114c7(uint32_t slot, uint32_t value);
uint32_t read_varlen_111f20(ef_addr32 cursor);
void guest_fn_110f6f_x(void); /* 0x110f6f */

/* runtime_helpers33.c */
uint32_t file_size_115989(uint32_t handle);
void start_value_ramp_1141b0(ef_addr32 obj, int32_t target, int32_t time);
void send_channel_volumes_112bd8(ef_addr32 player);
void EF_CDECL serve_xmidi_112c10(ef_addr32 timer); /* 0x112c10 */
void guest_fn_1123a4_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4); /* 0x1123a4 5 stack args, caller cleanup */

/* game_helpers96.c */
void split_path_e7fc0(ef_addr32 path, ef_addr32 drive, ef_addr32 dir, ef_addr32 name, ef_addr32 ext);
void transform_vector_by_matrix_ea9ec(ef_addr32 vec, ef_addr32 matrix);
uint32_t name_hash_ebfd0(ef_addr32 text);

/* game_helpers97.c */
void make_path_e80d0(ef_addr32 path, ef_addr32 drive, ef_addr32 dir, ef_addr32 name, ef_addr32 ext);

/* game_helpers98.c */
uint32_t partition_records_e6684(ef_addr32 base, int16_t lo, int16_t hi, uint32_t descending);
uint32_t guest_fn_cc6c0_x(uint32_t size, ef_addr32 tag); /* 0xcc6c0 cdecl, two stack args */

/* game_helpers99.c */
uint8_t plane_eval_z_ce550(ef_addr32 plane, uint32_t u1, uint32_t u2, int32_t c);
uint32_t plane_eval_hi_ce4dc(ef_addr32 plane, int32_t x, int32_t y, int32_t z);
uint8_t plane_eval_sign_ce498(ef_addr32 plane, int32_t x, int32_t y, int32_t z);
uint8_t plane_eval_yz_ce51c(ef_addr32 plane, int32_t x, int32_t y, int32_t z);
uint8_t plane_eval_xz_ce538(ef_addr32 plane, int32_t x, int32_t y, int32_t z);
int32_t compare_nocase_10901d(ef_addr32 a, ef_addr32 b, uint32_t n);
void palette_8_to_6bit_11082c(ef_addr32 data);

/* game_helpers100.c */
void compute_point_bounds_d2040(ef_addr32 object);
void fill_current_table_entry_b570c(ef_addr32 object, ef_addr32 source, uint8_t flag);
void blend_by_angle_weight_a2244(ef_addr32 rec);

/* game_helpers101.c */
void blend_by_complement_weight_a2334(ef_addr32 rec);
void read_next_token_9d278(ef_addr32 ctx);

/* game_helpers102.c */
uint32_t count_records_at_cell_bfb2c(int16_t x, int16_t y, ef_addr32 head);
ef_addr32 parse_format_modifiers_1086f4(ef_addr32 fmt, ef_addr32 spec);
uint16_t guest_fn_bcf18_x(ef_addr32 rec); /* 0xbcf18 EAX -> AX */

/* game_helpers103.c */
int32_t approx_distance3_16_b3830(int16_t a, int16_t b, int16_t c);
uint32_t object_has_ready_entry_bcc2c(ef_addr32 obj);

/* game_helpers104.c */
ef_addr32 parse_output_spec_ed3b4(ef_addr32 fmt, ef_addr32 va_ptr, ef_addr32 spec);
ef_addr32 guest_fn_ed4e7_x(ef_addr32 fmt, ef_addr32 spec); /* 0xed4e7 EAX EDX -> EAX */

/* game_helpers105.c */
ef_addr32 parse_output_flags_ed4e7(ef_addr32 fmt, ef_addr32 spec);
uint32_t get_channel_value_112048(ef_addr32 player, uint32_t status, uint32_t controller);

/* game_helpers106.c */
void set_black_palette_d65e8(void);
void forward_word_args_cc7d0(int16_t a, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, uint32_t s1);
int16_t forward_word_args_f8600(int16_t next_id, ef_addr32 site_list,
                                 uint32_t weights, ef_addr32 head,
                                 ef_addr32 tail, ef_addr32 ships,
                                 uint32_t claim_context, ef_addr32 group);
void guest_fn_cc90c_x(int32_t a, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, uint32_t s1); /* 0xcc90c EAX + 2 stack, callee cleanup */

/* game_helpers107.c */
void copy_screen_lines_110b30(ef_addr32 src, ef_addr32 dst, int16_t stride);
void dispatch_record_event_1e0ec(ef_addr32 rec, int16_t value);
uint32_t dos_time_hundredths_11004b(void);
uint16_t guest_fn_39548_x(ef_addr32 rec, uint32_t code, int32_t value); /* 0x39548 EAX EDX EBX -> AX */
void guest_fn_11f287_x(ef_addr32 in_regs, ef_addr32 out_regs); /* 0x11f287 EAX EDX (DOS int call) */

/* game_helpers108.c */
ef_addr32 find_entry_at_point_cfa24(uint32_t count, ef_addr32 base, int32_t x, int32_t y);
ef_addr32 flatten_record_blocks_cbf20(ef_addr32 out, ef_addr32 list);
uint32_t guest_fn_cf960_x(ef_addr32 entry, int32_t x, int32_t y); /* 0xcf960 EAX EDX EBX -> EAX */
uint32_t guest_fn_cc6c0_z(uint32_t size, ef_addr32 tag, uint32_t n); /* 0xcc6c0 cdecl, three stack args */

/* game_helpers109.c */
uint8_t draw_glyph_dcf28(uint8_t code, int16_t dx_val, int16_t bx_val, int16_t cx_val);

/* game_helpers110.c */
void draw_widget_rect_49144(int16_t idx);
void highlight_widget_22e98(int16_t idx);

/* game_helpers111.c */
void drop_target_if_far_3df8(ef_addr32 position, ef_addr32 current, uint32_t limit);
int32_t stream_fgetc_10f107(ef_addr32 stream);

/* game_helpers112.c */
void reactivate_records_at_object_c08d4(uint8_t type, ef_addr32 object, ef_addr32 list);
void refill_object_cell_c09e4(ef_addr32 object, ef_addr32 list);

/* game_helpers113.c */
void recharge_sub_entries_cac4c(ef_addr32 list);

/* game_helpers114.c */
uint8_t count_ready_entries_bcda0(ef_addr32 obj);

/* game_helpers115.c */
void shuffle_words_b0cfc(ef_addr32 array, int16_t n, uint8_t start, int16_t limit);

/* game_helpers116.c */
int32_t approx_distance3_b39ec(int32_t a, int32_t b, int32_t c);
void update_loadout_maxima_a4eec(ef_addr32 rec);

/* game_helpers117.c */
void deactivate_records_at_object_c07a0(ef_addr32 object, ef_addr32 list);

/* runtime_helpers34.c */
void put_two_digits_f9d98(int32_t value, uint32_t pos, ef_addr32 buffer);
ef_addr32 format_time_f9dcb(ef_addr32 tm, ef_addr32 out);

/* runtime_helpers35.c */
void write_log_dword_swapped_d170c(uint32_t value);
uint32_t attach_buffer_117ed4(ef_addr32 obj, ef_addr32 holder, uint16_t size);
void refresh_player_channels_1142cc(ef_addr32 player, uint32_t value);

/* game_helpers118.c */
int32_t find_free_slot_run_b58a8(ef_addr32 obj, int16_t start, int16_t need);

/* game_helpers119.c */
void register_status_description_7aa2c(void);
uint32_t remap_address_d5c84(int32_t addr);

/* game_helpers120.c */
void activate_record_114170(ef_addr32 rec);
void teardown_record_1115fc(ef_addr32 rec);
int32_t compare_remapped_palette_d660c(ef_addr32 palette);
void register_stack_ranges_d6df0(void);
int32_t angle_of_fitted_pair_dc8d8(int32_t x, int32_t y);
void guest_callptr1_x(ef_addr32 fn, ef_addr32 arg); /* indirect cdecl call with one stack argument */
uint32_t guest_callptr_stack1_ret_x(ef_addr32 fn, uint32_t arg); /* one callee-cleaned stack argument, EAX result */
void guest_callptr_ebxesi_x(ef_addr32 fn, uint32_t kind, uint32_t index);
#if defined(__WATCOMC__)
#pragma aux guest_callptr1_x parm [eax] [edx] modify [eax ecx edx]
#pragma aux guest_callptr_stack1_ret_x parm [eax] [edx] value [eax] modify [eax ebx ecx edx esi edi]
#pragma aux guest_callptr_ebxesi_x parm [eax] [edx] [ebx] modify [eax ebx ecx edx esi edi ebp]
#endif

/* game_helpers121.c */
void deactivate_record_1068b8(ef_addr32 rec);
void seek_record_eb698(ef_addr32 pos, ef_addr32 ctx);
void copy_name_and_flag_a3424(uint16_t index);

/* runtime_helpers36.c */
void release_record_array_113398(ef_addr32 ctx);
ef_addr32 stream_fgets_11580e(ef_addr32 buf, int32_t n, ef_addr32 stream);

/* game_helpers122.c */
void refresh_weapon_widgets_69b70(void);
uint32_t count_group_entries_faafc(ef_addr32 group);

/* game_helpers123.c */
void log_palette_d1894(ef_addr32 source, int16_t mode);
void update_frame_slot_b5800(ef_addr32 owner, ef_addr32 obj, int16_t need);

/* game_helpers124.c */
uint32_t point_in_view_volume_ceb40(int32_t margin, int32_t z, int32_t y, int32_t x);
void register_code_ranges_111575(void);

/* game_helpers125.c */
void draw_tactical_rect_1f7d4(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e);
void draw_autopilot_panel_20b10(uint32_t panel_arg);
void draw_fuel_panel_21654(uint32_t panel_arg);
void draw_fuel_gauges_1ff0c(uint32_t large_arg, uint32_t x_arg, uint32_t y_arg);
void draw_engine_gauge_2065c(int16_t rpm, uint8_t reheat, int16_t x, int16_t y, uint8_t large); /* 0x2065c AX/DL/BX/CX + stack, engine_gauge.c */
void upload_vga_palette_feec8(ef_addr32 palette);
void send_record_size_message_1052f0(ef_addr32 rec);
void send_pending_count_message_111df0(ef_addr32 rec);

/* runtime_helpers37.c */
int32_t set_serial_rate_117e0c(ef_addr32 obj, int32_t rate);
int32_t stream_fputc_10f43b(uint32_t c, ef_addr32 stream);
void destroy_record_104464(ef_addr32 rec);

/* runtime_helpers38.c */
int32_t stream_flush_fa8a0(ef_addr32 stream);
uint32_t guest_fn_110393_x(uint32_t handle, ef_addr32 buf, uint32_t count); /* 0x110393 EAX/EDX/EBX, DOS write */


/* game_helpers126.c */
void print_to_handle_b1bb0(uint32_t handle, ef_addr32 fmt, ...);

/* game_helpers127.c */
void dump_group_b2f48(ef_addr32 group, uint32_t handle);
void dump_group_list_b3038(ef_addr32 list_head, uint32_t handle, uint32_t title);
void dump_entry_list_b1c34(ef_addr32 list_head, uint32_t handle, ef_addr32 fmt);
void dump_point_list_b2e28(uint32_t handle, ef_addr32 list_ptr, int16_t value, ef_addr32 fmt);
void guest_fn_b1f80_x(ef_addr32 node, uint32_t handle); /* 0xb1f80 EAX/EDX */
void guest_fn_b2e98_x(ef_addr32 node, uint32_t handle); /* 0xb2e98 EAX/EDX */

/* flight_record_write.c */
void write_flight_record_b2560(ef_addr32 flight, uint32_t handle);
/* game_helpers128.c */
void dump_record_b23bc(ef_addr32 rec, int16_t index, uint32_t handle, int16_t fallback);
void classify_entries_b059c(ef_addr32 list_holder, ef_addr32 head_a, ef_addr32 list_b);
uint16_t guest_fn_b04e8_x(ef_addr32 a, ef_addr32 b); /* 0xb04e8 EAX/EDX -> AX (x87 distance test) */

/* game_helpers129.c */
void guest_memmove_109e6f(ef_addr32 dst, ef_addr32 src, uint32_t n);
void append_midi_event_111e40(ef_addr32 rec, uint32_t status, uint32_t data1, uint32_t data2);
void append_midi_block_111ed4(ef_addr32 rec, ef_addr32 data, uint32_t length);
void direction_angles_dc91c(ef_addr32 out, ef_addr32 a, ef_addr32 b);
int32_t can_reactivate_c117c(ef_addr32 rec, ef_addr32 list_a, ef_addr32 list_b);

/* image_dump1.c */
void write_planar_image_d1afc(void);

/* memory_blocks1.c */
uint32_t guest_fn_10d63b(void); /* 0x10d63b: segment limit based size, EAX */
uint32_t align_block_size_10d94f(uint32_t *size);

/* game_helpers130.c */
void init_sub_records_b4fb4(ef_addr32 obj, ef_addr32 tmpl);
void dump_area_list_b31f0(ef_addr32 list_holder, uint32_t handle);
uint32_t position_in_box_bfb88(ef_addr32 obj, ef_addr32 b, ef_addr32 head);
uint16_t create_group_requests_c1210(int16_t value, uint8_t index, ef_addr32 records, ef_addr32 list, uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5); /* 0xc1210, ret 0x18 */
void guest_fn_4161c(int32_t a, int32_t b, uint32_t c, int32_t d, int32_t s1); /* 0x4161c, ret 4 */
void draw_segment_records_418c4(ef_addr32 obj, int16_t arg);
uint32_t fit_slot_record_bdbf8(ef_addr32 record, ef_addr32 node, int16_t limit, ef_addr32 requirements, ef_addr32 group);
uint16_t create_request_mission_be59c(ef_addr32 template_, uint32_t arg_edx, ef_addr32 escort, ef_addr32 owner,
                                      uint32_t id, uint32_t node_value, uint32_t node_limit, ef_addr32 head,
                                      ef_addr32 tail, uint32_t arg_s5, uint32_t node_head, ef_addr32 weights,
                                      uint32_t arg_s8, uint32_t arg_s9, uint32_t arg_s10); /* 0xbe59c, ret 0x2c, result AX */
uint16_t scan_nodes_bfa58(uint16_t value, ef_addr32 head, uint32_t arg_b, uint32_t arg_c, uint32_t s1, uint32_t s2, uint32_t s3);
void guest_fn_b3648(uint32_t a, uint32_t handle, ef_addr32 header); /* 0xb3648 */
void dump_state_b3084(ef_addr32 name, ef_addr32 targets, ef_addr32 mobiles, uint32_t sides,
                      ef_addr32 territory, uint32_t day, uint32_t hour, uint32_t minute,
                      uint32_t orientation_kind, uint32_t orientation_spread,
                      uint32_t orientation_heading);
void parse_angle_line_db32c(void);
void pick_target_at_4e204(int16_t x, int16_t y);
uint8_t ray_hits_plane_cfde4(ef_addr32 out, ef_addr32 dir, ef_addr32 origin, ef_addr32 plane);
void init_nodes_from_grids_caa28(ef_addr32 head, ef_addr32 table_a, ef_addr32 table_b);
void select_next_target_65a88(void);
void draw_framed_box_14d58(int16_t index);
ef_addr32 lookup_name_entry_eb520(ef_addr32 name, ef_addr32 context);
ef_addr32 build_object_records_b9c68(uint8_t mode, uint8_t slot, uint8_t flag);
uint32_t classify_target_flags_9a6fc(ef_addr32 request);
void update_damage_flags_6c1c(void);
void place_midpoint_camera_31818(void); /* 0x31818 */
void update_view_angles_31b40(void);
void aim_angles_to_point_324b0(ef_addr32 from, ef_addr32 angles, ef_addr32 to, ef_addr32 out);
void apply_camera_keys_3287c(void);
void dump_selected_group_a3dc(void);
void rewrite_status_file_82e40(void);
void dump_node_list_b3648(ef_addr32 list_head, uint32_t stream, uint32_t tag);
void draw_unit_info_78f3c(void);
void draw_stat_row_275e0(int16_t x, int16_t y, uint32_t colour, int16_t row, uint16_t selected_row);
void update_scene_camera_9457c(ef_addr32 object, uint32_t enabled);
int32_t collect_list_entries_c193c(ef_addr32 collection, ef_addr32 listHead, uint32_t keyA, uint32_t keyB);
void find_nearest_object_33b4(int16_t group);
void select_aid_group_2e04(void);
void draw_button_11e7c(int16_t index);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* The original also reads the caller's EDI as the destination bitmap when the record has no text slot. */
#endif
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* The original also reads the caller's EDI as the destination bitmap when the record has no text slot. */
#pragma aux draw_text_box_1f994 parm [eax] [edi]
#endif
void draw_text_box_1f994(int16_t index, ef_addr32 fallbackBitmap);
void record_track_sample_2e494(void);
void draw_debug_overlay_58714(void);
void odometer_text_5e21c(int32_t xOffset, int32_t yOffset, ef_addr32 text);
int32_t update_screen_palette_76370(uint32_t xIndex, uint32_t yIndex);
ef_addr32 select_target_object_92668(void);
void update_scene_camera_node_92984(void);
void draw_progress_panel_98658(uint8_t highRes);
void hit_test_pointer_acbe4(ef_addr32 result);
void dump_record_b1f80(ef_addr32 rec, uint32_t handle);
uint32_t reserve_requirements_bd92c(ef_addr32 obj, ef_addr32 desc, ef_addr32 owner, uint16_t cx);
void collect_group_nodes_be7e4(ef_addr32 ctx, ef_addr32 headPtr, uint32_t value, uint8_t limit);
uint32_t build_group_request_ccdbc(uint32_t a, uint8_t b, uint8_t count, ef_addr32 key, ef_addr32 owner, uint32_t arg1, ef_addr32 headPtr, uint32_t arg3, uint32_t arg4);
uint16_t request_slot_groups_cc90c(int16_t next_id, uint32_t arg1, uint32_t head, ef_addr32 nodes, ef_addr32 owners, uint32_t arg4);
uint32_t nearest_segment_hit_cff80(ef_addr32 seg, uint32_t count, ef_addr32 planes);
void wrap_text_lines_e1e6c(ef_addr32 obj, ef_addr32 text, uint8_t font);
uint8_t clip_against_windows_e52a4(uint32_t id, uint8_t record);
void select_view_angles_91afc(uint32_t yaw, uint32_t pitch);
void guest_fn_d86e0_x(uint32_t a, uint32_t b); /* 0xd86e0 EAX/EDX */
void guest_fn_dc519_x(uint32_t first, uint32_t second); /* 0xdc519 two callee-cleaned stack words */
uint8_t centre_view_sample_39744(int16_t a, uint16_t d, int16_t b, uint16_t c);
void guest_fn_d68c_x(void); /* 0xd68c, no inputs, preserves registers */
void replay_elapsed_steps_c630(void);
void draw_outline_segments_3d7b0(uint8_t a, uint8_t d, uint16_t b);
void draw_group_markers_43df4(ef_addr32 head, ef_addr32 list);
void draw_group_markers2_43f48(ef_addr32 head, ef_addr32 list);
uint32_t guest_fn_ca620_e(int32_t address, int32_t x, int32_t y, uint32_t a, uint32_t b, uint32_t c); /* 0xca620, returns the ECX it leaves */
uint32_t guest_fn_440f4_e(uint32_t a, int32_t x, int32_t y, uint32_t w, uint32_t s0, uint32_t s1); /* 0x440f4, returns the ECX it leaves */
void draw_group_markers3_441fc(ef_addr32 head, ef_addr32 list);
uint16_t process_pending_nodes_bf81c(uint16_t acc, ef_addr32 list, uint32_t p3, uint32_t p4, uint32_t p5, uint32_t p6, uint32_t p7, uint32_t p8, uint32_t p9);
void claim_map_cells_cb3c4(int32_t x, int32_t y, uint8_t group, ef_addr32 cells, ef_addr32 head);
void assign_slot_flags_b0df4(ef_addr32 ptr, ef_addr32 list, ef_addr32 head);
void draw_group_markers4_43b14(ef_addr32 head, ef_addr32 list);
uint16_t process_group_nodes_c0624(uint16_t value, uint8_t type, uint8_t group, ef_addr32 head, uint32_t p0, uint32_t p1, ef_addr32 list, uint32_t p3, uint32_t p4, uint32_t p5);
ef_addr32 alloc_plane_formation_fbad8(ef_addr32 group, uint32_t variant,
                                      ef_addr32 grid, ef_addr32 alternate_group,
                                      uint32_t type);
uint32_t guest_fn_fbad8_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0xfbad8 EAX/EDX/EBX/ECX + 1 stack, ret 4, result EAX */
ef_addr32 find_contact_bdd64(ef_addr32 record, ef_addr32 first, ef_addr32 second, int32_t x, int32_t y,
		int16_t limit, ef_addr32 requirements, ef_addr32 group, ef_addr32 references); /* 0xbdd64 */
void release_object_74584(int16_t id);
void progress_damage_74fb4(int16_t slot); /* 0x74fb4, damage_progress.c */
void draw_tile_window_7ac74(int32_t mode, int32_t x, uint32_t unused_ebx, int32_t y, uint32_t s0); /* EAX, EDX, (EBX unused), ECX + 1 stack, ret 4 */
void draw_menu_box_79ff0(ef_addr32 menu);
uint32_t draw_tile_cross_7b3fc(int32_t x, int32_t y); /* 0x7b3fc */
uint32_t trace_line_cells_7b5d4(int32_t ax, int32_t ay, int32_t bx, int32_t by); /* 0x7b5d4 */
uint32_t draw_marker_line_7b7d8(void); /* 0x7b7d8 */
void update_tracked_pair_759c(int32_t id); /* 0x759c */
void guest_fn_73ec_x(uint32_t a, uint32_t b); /* 0x73ec EAX/EDX */
int16_t classify_view_sample_39548(ef_addr32 p, int16_t d, int16_t m); /* 0x39548 */
void init_angle_tables_3bd50(void); /* 0x3bd50 */
void draw_compass_strip_3bf44(int16_t col, int16_t dy, int16_t ang); /* 0x3bf44 */
void draw_horizon_d86e0(uint32_t pitch_bits, uint32_t heading_bits);
#ifdef __WATCOMC__
#pragma aux draw_horizon_d86e0 parm [eax] [edx] modify exact [eax edx]
#endif
void draw_terrain_horizon_d8fd8(uint32_t pitch_bits, uint32_t heading_bits);
#ifdef __WATCOMC__
#pragma aux draw_terrain_horizon_d8fd8 parm [eax] [edx] modify exact [eax edx]
#endif
void pair_word_dc5a9(int32_t x, int32_t y, ef_addr32 dst); /* 0xdc5a9 stack-only, ret 0xc */
void assign_object_sub_entry_84b8(int16_t obj, uint32_t esi_in); /* 0x84b8 */
#ifdef __WATCOMC__
#pragma aux assign_object_sub_entry_84b8 parm [eax] [esi]
#endif
void scatter_probe_afbc(int16_t x, int16_t y, int16_t count, int16_t w, int16_t s); /* 0xafbc */
uint32_t guest_fn_befb8_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9); /* 0xbefb8 EAX/EDX/EBX/ECX + 10 stack */
void fill_record_dialog_bc38(ef_addr32 name, uint8_t idx); /* 0xbc38 */
ef_addr32 guest_fn_a78bc_x(ef_addr32 root, ef_addr32 name); /* 0xa78bc EAX/EDX -> EAX */
void print_page_entries_ca5c(ef_addr32 fp); /* 0xca5c */
void draw_marker_box_21e04(int16_t n); /* 0x21e04 */
void guest_fn_2065c_x(int32_t a, int32_t b, int32_t c, int32_t d, uint32_t s0); /* 0x2065c EAX/EDX/EBX/ECX + 1 stack, callee cleanup */
void guest_fn_1ff0c_x(int32_t a, int32_t b, int32_t c); /* 0x1ff0c EAX/EDX/EBX */
void fire_object_slot_2a1fc(int16_t id, uint8_t slot, uint32_t arg);
uint8_t object_fire_request_298f0(int16_t id, uint8_t slot);
uint8_t weapon_usable_291fc(uint8_t type); /* 0x291fc AL -> AL, preserves all */
void draw_map_layers_4bf1c(uint32_t a, uint32_t b, uint32_t c);
void guest_fn_4c120_x(uint32_t a, uint32_t b); /* 0x4c120 EAX/EDX */
void draw_map_nodes_4c3bc(uint32_t a, ef_addr32 list);
void draw_route_overlay_4e360(void);
void init_game_state_58d64(void); /* 0x58d64 */
void load_record_a1ec8(void); /* 0xa1ec8 */
void reset_object_position_8cd78(int16_t id); /* 0x8cd78 */
void show_title_sequence_97dcc(void); /* 0x97dcc */
uint16_t scan_list_bed1c(ef_addr32 list, uint16_t value, uint8_t kind, uint32_t ctx, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5); /* 0xbed1c */
void refresh_selected_label_5c354(void); /* 0x5c354 */
void init_record_tables_87700(void); /* 0x87700 */
void draw_corner_table_5e87c(int16_t count); /* 0x5e87c */
void draw_offset_frame_5b080(void); /* 0x5b080 */
void draw_view_box_5f698(void); /* 0x5f698 */
void animate_corner_table_5e664(void); /* 0x5e664 */
uint8_t scan_neighbours_8ecdc(uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t unused); /* 0x8ecdc */
void guest_fn_8e940_x(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t stack); /* 0x8e940 EAX/EDX/EBX/ECX + 1 stack, callee cleanup */
void build_clip_records_d7f0c(void); /* 0xd7f0c */
void draw_tactical_marker_5c518(void); /* 0x5c518 */
void guest_fn_39cb4(uint32_t out, uint32_t out_pct); /* 0x39cb4 EAX/EDX */
uint8_t guest_fn_5c8e0(ef_addr32 out); /* 0x5c8e0 EAX -> AL */
int32_t guest_fn_86f7c_b(int32_t a, uint32_t b, int32_t c); /* 0x86f7c EAX/EDX/EBX -> EAX */
int32_t guest_fn_48da0(ef_addr32 fmt); /* 0x48da0 1 stack, caller cleanup -> EAX */
void guest_fn_48bb0(uint32_t color, uint32_t mode, int32_t x, int32_t y, ef_addr32 fmt); /* 0x48bb0 5 stack, caller cleanup */
void draw_range_marker_5df08(void); /* 0x5df08 */
void draw_contact_labels_5d1c4(void); /* 0x5d1c4 */
void draw_dashed_tactical_marker_5d87c(int16_t x, int16_t y, ef_addr32 object); /* 0x5d87c AX/DX/EBX */
void guest_fn_5de14(uint32_t a, uint32_t b, uint32_t c, ef_addr32 obj); /* 0x5de14 EAX/EDX/EBX/ECX */
uint8_t guest_fn_62548(int32_t unit); /* 0x62548 AX -> AL */
void update_player_target_6bee8(void); /* 0x6bee8 */
void report_contact_73964(int16_t a, int16_t b); /* 0x73964 AX/DX */
uint32_t guest_fn_2bb64(int32_t id); /* 0x2bb64 AX -> AX */
void compute_view_marker_75f00(void);
void update_frame_display(void);
void update_tactical_cursor_5cbc8(void); /* 0x5cbc8 */
void update_cockpit_frame(void);
void prepare_cockpit_geometry(void);
void update_warning_lamps(ef_addr32 previous_unit);
#ifdef __WATCOMC__
#pragma aux update_warning_lamps parm [ecx] modify exact [eax]
#endif
void select_frame_palette(void);
uint32_t guest_fn_dec4c(int32_t x, int32_t y); /* 0xdec4c EAX/EDX */
void draw_object_marker_5d520(int32_t a, int32_t b, ef_addr32 obj);
void draw_tactical_bearing_5dc20(int16_t x, int16_t y, int16_t size, ef_addr32 object); /* 0x5dc20 AX/DX/BX/ECX */
void update_flight_options_widgets_7e2a8(void);
void guest_fn_7e0a4(uint32_t widget); /* 0x7e0a4 EAX */
void build_slot_records_b97a4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg);
void build_path_slot_records_b9aa4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg);
uint32_t guest_fn_b55f8(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xb55f8 EAX/EDX/EBX/CL */
uint32_t guest_fn_b5580(uint32_t a); /* 0xb5580 EAX */
uint32_t guest_fn_b55a4(uint32_t a); /* 0xb55a4 EAX */
uint32_t guest_fn_cc6c0_q(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xcc6c0 4 stack, caller cleanup */
void guest_fn_b8cf8_x(uint32_t rec, uint32_t d, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5); /* 0xb8cf8 EAX/EDX/EBX/ECX + 6 stack */
void build_route_points_b8cf8(ef_addr32 flight, ef_addr32 outbound, ef_addr32 return_path, uint32_t x, uint32_t y, uint16_t w8, uint16_t wa, uint8_t skip_first, uint8_t return_direct, uint16_t speed);
void guest_fn_b5640(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0xb5640 EAX/EDX/EBX/ECX + 1 stack */
void guest_fn_b52bc_x(uint32_t a, uint32_t b, uint32_t c); /* 0xb52bc EAX/EDX/EBX */
void guest_fn_b914c_x(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4); /* 0xb914c EAX/EDX/EBX/ECX + 5 stack */
void guest_fn_b5800(uint32_t a, uint32_t b, uint32_t c); /* 0xb5800 EAX/EDX/EBX */
void guest_fn_b570c(uint32_t a, uint32_t b, uint32_t c); /* 0xb570c EAX/EDX/EBX */
void guest_fn_b4e74(int16_t a, uint8_t d, uint8_t b, uint16_t c, uint32_t s0, uint32_t s1); /* 0xb4e74 AX/DL/BL/CX + 2 stack */
void render_table_entry_63d5c(uint32_t ax);
void guest_fn_c39f0(uint32_t value, uint32_t width, uint32_t height); /* 0xc39f0 EAX/EDX/EBX */
void guest_fn_dc21c_s(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xdc21c 4 stack, callee cleanup */
void guest_fn_dc334_s(uint32_t a, uint32_t b); /* 0xdc334 2 stack, callee cleanup */
void guest_fn_d86e0_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xd86e0 EAX/EDX/EBX/ECX */
void guest_fn_7ac74_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0x7ac74 EAX/EDX/EBX/ECX + 1 stack */
void guest_fn_87fe4(void); /* 0x87fe4 */
void guest_fn_dc314(void); /* 0xdc314 */
void guest_fn_5fc80(uint32_t a); /* 0x5fc80 EAX */
void draw_waypoint_boxes_5f220(void);
uint32_t guest_fn_5f588(uint32_t a, uint32_t b, uint32_t c); /* 0x5f588 EAX/EDX/EBX -> AL */
void guest_fn_59420_w(uint32_t a, uint32_t b, uint32_t c); /* 0x59420 EAX/EDX/EBX */
void draw_tactical_gear_indicator_5c0cc(void); /* 0x5c0cc */
void show_next_arcade_mission(void);
void arcEndgameAccept(ef_addr32 widget);
void select_view_target_92290(uint32_t edxin);
uint32_t guest_fn_92668(void); /* 0x92668 -> EAX */
void guest_fn_d0fb8_q(uint32_t record, uint32_t value); /* 0xd0fb8 EAX/EDX */
void guest_fn_d0b68_q(uint32_t record); /* 0xd0b68 EAX */
void guest_fn_d0dbc_q(uint32_t record, uint32_t value); /* 0xd0dbc EAX/EDX */
void guest_fn_dc7bc(uint32_t angle); /* 0xdc7bc EAX */
void guest_fn_dc7e4(uint32_t out, uint32_t a, uint32_t b); /* 0xdc7e4 EAX/EDX/EBX */
void project_preview_record_873a4(int16_t kind, ef_addr32 out); /* 0x873a4 AX/EDX */
#ifdef __WATCOMC__
#pragma aux project_preview_record_873a4 parm [eax] [edx] modify exact [eax edx]
#endif
void draw_target_box_5a468(void); /* 0x5a468 */
uint32_t spawn_event_record_befb8(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9);
void build_waypoint_route_b5d8c(ef_addr32 object, int16_t x, int16_t y, int16_t time); /* 0xb5d8c EAX/EDX/BX/CX */
void guest_fn_b59a8(ef_addr32 flight, int32_t x, int32_t y, uint32_t c, uint32_t s0, uint32_t s1,
                    uint32_t s2, uint32_t s3, ef_addr32 s4, ef_addr32 s5, uint32_t s6, uint32_t s7,
                    uint32_t s8); /* 0xb59a8, ret 0x24 */
void plan_orbit_route_b59a8(ef_addr32 flight, int16_t x, int16_t y, int16_t centre_x, int32_t centre_y,
                            int32_t speed, double heading, ef_addr32 shape_x, ef_addr32 shape_y, int32_t last,
                            int32_t first, int32_t end); /* 0xb59a8, orbit_route.c */
void update_player_weapon_86110(void); /* 0x86110, no inputs */
void draw_heading_tape_5b2f0(void);
uint32_t loop_objects_c1034(int32_t di, uint32_t bp, ef_addr32 list, uint32_t arg4, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5);
void dump_lists_to_file_b3168(ef_addr32 name, ef_addr32 list, uint32_t e, ef_addr32 points,
                              uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4);
uint32_t guest_alloc_fmt_cc6c0(uint32_t size, ef_addr32 fmt, ...); /* 0xcc6c0 cdecl, variadic */

/* runtime_helpers39.c */
ef_addr32 parse_tz_rule_10eef0(ef_addr32 text, ef_addr32 out);
ef_addr32 find_chunk_111f84(ef_addr32 data, int32_t n);
ef_addr32 break_down_time_10ec62(uint32_t days, uint32_t secs, int32_t offset, ef_addr32 tm);

/* runtime_helpers40.c */
void EF_CDECL service_digital_audio_105648(ef_addr32 driver);
void EF_CDECL mix_digital_sample_1177f4(ef_addr32 sample);
void EF_CDECL cache_midi_channel_event_1121e0(ef_addr32 cache, uint32_t status,
                                              uint32_t data1, uint32_t data2);
void EF_CDECL restore_midi_channel_1128e4(ef_addr32 sequence, uint32_t channel);
void clear_buffer_117aa2(ef_addr32 rec);
void destroy_sound_object_105da0(ef_addr32 rec);
void reset_controllers_114058(ef_addr32 rec);
int32_t stream_refill_10f1bf(ef_addr32 stream);
void guest_fn_112808_x(ef_addr32 rec); /* 0x112808 cdecl */
uint32_t guest_fn_11d63f_x(void); /* 0x11d63f: console getch with pushback (DOS int 21h) */
int32_t guest_fn_10f0e8_x(uint32_t handle, ef_addr32 buf, uint32_t count); /* 0x10f0e8 EAX/EDX/EBX: DOS read */

/* runtime_helpers41.c */
void dispatch_midi_event_1149e0(ef_addr32 rec, uint32_t port, uint32_t status, uint32_t data1, int32_t data2);
uint32_t guest_callptr5_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* indirect cdecl call with five stack arguments */
void guest_fn_1123a4_x(uint32_t port, uint32_t status, uint32_t data1, uint32_t data2, uint32_t zero); /* 0x1123a4 cdecl */

/* runtime_helpers42.c */
int32_t stream_vprintf_fa815(ef_addr32 stream, ef_addr32 fmt, ef_addr32 args);
int32_t stream_printf_bc400(ef_addr32 stream, ef_addr32 fmt, ...);
int32_t stdout_printf_cd12e(ef_addr32 fmt, ...);
int32_t open_file_fa485(ef_addr32 name, uint32_t flags, ...);
int32_t file_size_a7b3c(ef_addr32 name);
uint32_t write_handle_10f26a(uint32_t handle, ef_addr32 source, uint32_t count);
int32_t open_shared_fa4a9(ef_addr32 name, uint32_t flags, uint32_t share, uint32_t mode);
int32_t guest_fn_fa4a9_x(ef_addr32 name, uint32_t oflag, uint32_t shflag, uint32_t pmode); /* 0xfa4a9 cdecl (open/sopen) */

void apply_palette_d663c(ef_addr32 palette);
void finish_record_range_d710c(ef_addr32 rec);

/* game_helpers131.c */
int32_t formatted_text_width_48c34(uint32_t mode, ef_addr32 fmt, ...);
void draw_formatted_text_3d308(int32_t col, int32_t row, ef_addr32 fmt, ...);
void draw_debug_view_page_3d4b0(void); /* 0x3d4b0, debug_page_view.c */
uint8_t read_entry_block_ebb10(uint32_t key, ef_addr32 buffer, ef_addr32 ctx);
uint32_t for_each_entry_beebc(ef_addr32 a, int16_t arg2, ef_addr32 list, ef_addr32 arg4, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4);
ef_addr32 guest_fn_eb520_x(uint32_t key, ef_addr32 ctx); /* 0xeb520 EAX/EDX */
uint32_t guest_fn_bed1c_x(ef_addr32 a, uint32_t arg2, uint32_t index, ef_addr32 list, ef_addr32 arg4, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4); /* 0xbed1c EAX/EDX/EBX/ECX + 6 stack */

void draw_formatted_text_mode_48bb0(uint32_t color, uint32_t mode, int32_t x, int32_t y, ef_addr32 fmt, ...);
void place_numbered_widgets_7e01c(int16_t lo, int16_t hi);
void update_box_view_97d10(int16_t x1, int16_t x2, int16_t y1, int16_t y2);
void guest_fn_15a14_x(uint32_t color, int16_t x, int16_t y, ef_addr32 text); /* 0x15a14 EAX/EDX/EBX/ECX */
void guest_fn_e5db4_x(uint32_t color, int16_t x, int16_t y, ef_addr32 text); /* 0xe5db4 EAX/EDX/EBX/ECX */
void guest_fn_e605c_x(uint32_t color, int16_t x, int16_t y, ef_addr32 text); /* 0xe605c EAX/EDX/EBX/ECX */
void guest_fn_dc71b_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0xdc71b stack */

void start_record_11402c(ef_addr32 rec);

void copy_rows_109dd0(ef_addr32 dst, ef_addr32 src, uint32_t len, int32_t count);
void copy_rows_at_109e40(uint32_t x, uint32_t idx, uint32_t len, int32_t count);

/* game_helpers132.c */
void set_resource_addresses_d1f88(void);
void reset_name_record_40e20(void);
int32_t guest_sprintf_a4342(ef_addr32 buf, ef_addr32 fmt, ...);
void note_value_d5fc8(uint32_t value);

/* trace_wrappers1.c */
uint32_t trace_call_101ddc(void);
uint32_t EF_CDECL trace_call_101e14(uint32_t a0, uint32_t a1);
uint32_t trace_call_101e80(uint32_t a0);
uint32_t trace_call_101f08(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t trace_call_101f88(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t trace_call_102144(uint32_t a0);
uint32_t trace_call_102198(uint32_t a0, uint32_t a1);
uint32_t trace_call_1023d8(uint32_t a0);
uint32_t trace_call_10242c(uint32_t a0, uint32_t a1);
uint32_t trace_call_1024b4(uint32_t a0);
uint32_t trace_call_102508(uint32_t a0, uint32_t a1);
uint32_t trace_call_102590(uint32_t a0);
uint32_t trace_call_1026fc(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t trace_call_102738(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t trace_call_1028f4(uint32_t a0);
uint32_t EF_CDECL trace_call_102dbc(uint32_t a0, uint32_t a1);
uint32_t trace_call_102f60(uint32_t a0);
uint32_t trace_call_102fb4(uint32_t a0, uint32_t a1);
uint32_t trace_call_10303c(uint32_t a0);
uint32_t trace_call_1030bc(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t trace_call_1031cc(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t trace_call_1034b0(uint32_t a0);
uint32_t trace_call_103778(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t trace_call_103b08(uint32_t a0);
uint32_t trace_call_103c28(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);
uint32_t trace_call_1023b0(void);
uint32_t guest_fn_104694_t(void); /* 0x104694 cdecl */
uint32_t EF_CDECL guest_fn_1041e4_t(uint32_t a0, uint32_t a1); /* 0x1041e4 cdecl */
uint32_t guest_fn_111118_t(uint32_t a0); /* 0x111118 cdecl */
uint32_t guest_fn_1111b1_t(uint32_t a0, uint32_t a1, uint32_t a2); /* 0x1111b1 cdecl */
int32_t call_ail_driver_11124c(uint32_t initial_si, uint32_t initial_dx,
                             ef_addr32 driver, uint32_t command,
                             ef_addr32 input, ef_addr32 output);
#ifdef __WATCOMC__
#pragma aux call_ail_driver_11124c parm caller [esi] [edx] value [eax] modify exact [eax ecx edx]
#pragma aux guest_fn_11124c_t parm caller [] value [eax] modify exact [eax ecx edx]
#endif
uint32_t guest_fn_11124c_t(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3); /* 0x11124c cdecl */
uint32_t EF_CDECL guest_fn_111365_t(uint32_t a0); /* 0x111365 cdecl */
uint32_t EF_CDECL guest_fn_1113ac_t(uint32_t a0, uint32_t a1); /* 0x1113ac cdecl */
uint32_t guest_fn_104504_t(uint32_t a0); /* 0x104504 cdecl */
uint32_t EF_CDECL install_driver_104200(ef_addr32 image, uint32_t size); /* 0x104200 */
void EF_CDECL guest_fn_101ed4_c(uint32_t a, uint32_t b); /* 0x101ed4 cdecl */
uint32_t guest_fn_106514_t(uint32_t a0); /* 0x106514 cdecl */
uint32_t guest_fn_106464_t(uint32_t a0, uint32_t a1); /* 0x106464 cdecl */
uint32_t guest_fn_1065c8_t(uint32_t a0); /* 0x1065c8 cdecl */
uint32_t guest_fn_106718_t(uint32_t a0, uint32_t a1, uint32_t a2); /* 0x106718 cdecl */
uint32_t guest_fn_106740_t(uint32_t a0, uint32_t a1, uint32_t a2); /* 0x106740 cdecl */
uint32_t guest_fn_106708_t(uint32_t a0); /* 0x106708 cdecl */
uint32_t EF_CDECL guest_fn_106938_t(uint32_t a0, uint32_t a1); /* 0x106938 cdecl */
uint32_t guest_fn_113af0_t(uint32_t a0); /* 0x113af0 cdecl */
uint32_t guest_fn_113a40_t(uint32_t a0, uint32_t a1); /* 0x113a40 cdecl */
uint32_t guest_fn_113c7c_t(uint32_t a0); /* 0x113c7c cdecl */
uint32_t guest_fn_113d10_t(uint32_t a0, uint32_t a1, uint32_t a2); /* 0x113d10 cdecl */
uint32_t guest_fn_1141b0_t(uint32_t a0, uint32_t a1, uint32_t a2); /* 0x1141b0 cdecl */
uint32_t guest_fn_113b78_t(uint32_t a0); /* 0x113b78 cdecl */
uint32_t guest_fn_11451c_t(uint32_t a0, uint32_t a1, uint32_t a2); /* 0x11451c cdecl */
uint32_t EF_CDECL lock_midi_channel_1146ec(ef_addr32 driver);
uint32_t guest_fn_1149e0_t(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4); /* 0x1149e0 cdecl */
uint32_t guest_fn_1113fb_t(void); /* 0x1113fb cdecl */

/* hotspot_draw.c */
void draw_hotspots_447ec(ef_addr32 head, ef_addr32 holder);
void draw_hotspots_4496c(ef_addr32 head, ef_addr32 holder);
void draw_hotspots_44c68(ef_addr32 head, ef_addr32 holder);
void draw_hotspots_44de8(ef_addr32 head, ef_addr32 holder);
void draw_hotspots_450f4(ef_addr32 head, ef_addr32 holder);
void draw_hotspots_45274(ef_addr32 head, ef_addr32 holder);
void draw_hotspots_453f4(ef_addr32 head, ef_addr32 holder);
void guest_fn_440f4_x(uint32_t a, int32_t x, int32_t y, uint32_t w, uint32_t s0, uint32_t s1); /* 0x440f4 EAX/EDX/EBX/ECX + 2 stack */
void guest_fn_440f4_s(uint32_t sel, int32_t x, int32_t y, uint32_t w, ef_addr32 sprite, uint32_t s0, uint32_t s1); /* 0x440f4 EAX/EDX/EBX/ECX, ESI sprite for selectors above 5, 2 stack */
#ifdef __WATCOMC__
#pragma aux guest_fn_440f4_s parm [eax] [edx] [ebx] [ecx] [esi] modify [eax ebx ecx edx]
#endif

/* box_rows.c */
void draw_box_rows_99ee4(void);
void draw_box_rows_99fe0(void);
void draw_box_rows_9a0dc(void);
void draw_box_rows_9a1d8(void);

void draw_extent_markers_43834(ef_addr32 head, ef_addr32 holder);
void draw_extent_markers_439a4(ef_addr32 head, ef_addr32 holder);
void draw_extent_markers_43c84(ef_addr32 head, ef_addr32 holder);

/* colour_tables.c */
void fill_colour_record_ba9c4(ef_addr32 rec, uint8_t key);
void fill_colour_record_baa4c(ef_addr32 rec, uint8_t key);
void fill_colour_record_baad4(ef_addr32 rec, uint8_t key);

/* colour_tables2.c */
void fill_colour_record_ba2c0(ef_addr32 rec, uint8_t key);
void fill_colour_record_ba460(ef_addr32 rec, uint8_t key);
void fill_colour_record_ba580(ef_addr32 rec, uint8_t key);
void fill_colour_record_ba6a0(ef_addr32 rec, uint8_t key);
void fill_colour_record_ba804(ef_addr32 rec, uint8_t key);
void fill_colour_record_ba8dc(ef_addr32 rec, uint8_t key);
void fill_colour_record_bab5c(ef_addr32 rec, uint8_t key);
void fill_colour_record_babd0(ef_addr32 rec, uint8_t key);
void fill_colour_record_bac90(ef_addr32 rec, uint8_t key);
void fill_colour_record_bad70(ef_addr32 rec, uint8_t key);
void fill_colour_record_bae78(ef_addr32 rec, uint8_t key);
void fill_colour_record_baf48(ef_addr32 rec, uint8_t key);
void fill_colour_record_bafe4(ef_addr32 rec, uint8_t key);
void fill_colour_record_bb0ac(ef_addr32 rec, uint8_t key);
void fill_colour_record_bb1ac(ef_addr32 rec, uint8_t key);

/* code_maps1.c */
uint8_t map_code_3aa8(uint32_t code);
uint8_t map_code_3b1c(uint32_t code);
uint32_t map_code_74448(uint32_t code);
uint8_t map_code_ba0e4(uint32_t code);

/* small_wrappers1.c */
void forward_trace_call_d605c(uint32_t a, uint32_t b, uint32_t c);

/* small_wrappers2.c */
void close_log_handle_a1cb4(void);
uint32_t file_size_by_name_105024(ef_addr32 name);
int32_t lookup_name_value_a1a40(ef_addr32 name);

/* small_wrappers3.c */
uint32_t position_out_of_range_aa2f8(ef_addr32 rec);
void select_table_entry_10922c(ef_addr32 name);

/* small_wrappers4.c */
void release_matching_slots_11288c(ef_addr32 rec, uint32_t id);
void redraw_message_line_77c34(void);
void copy_rows_to_screen_eb0b0(uint32_t x, uint32_t y, uint32_t width, uint32_t rows, uint32_t src_stride, ef_addr32 src);



/* small_wrappers5.c */
void put_screen_rows_eb050(uint32_t x, uint32_t y, uint32_t width, uint32_t rows, ef_addr32 buf);
#ifdef __WATCOMC__
#pragma aux put_screen_rows_eb050 parm caller [] modify [eax ebx ecx edx]
#endif
void get_screen_rows_eb1f0(uint32_t x, uint32_t y, uint32_t width, uint32_t rows, ef_addr32 buf);
#ifdef __WATCOMC__
#pragma aux get_screen_rows_eb1f0 parm caller [] modify [eax ebx ecx edx]
#endif

/* script_helpers1.c */
void run_text_script_1093d8(ef_addr32 text, uint32_t table, uint32_t count);
uint32_t try_handlers_9cbc4(uint32_t a, uint32_t b); /* 0x9cbc4 EAX/EDX */
void guest_callptr_eax_x(ef_addr32 fn, ef_addr32 arg); /* indirect call with the argument in EAX */
uint32_t guest_fn_b3c04_x(uint32_t a, uint32_t b); /* 0xb3c04 EAX/EDX, returns EAX */

/* fill_rects1.c */
void fill_rect_ceccc(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1);

/* key_helpers1.c */
int32_t report_dos_error_1101e8(uint32_t code);



/* table_switches1.c */
void notify_record_action_8c988(ef_addr32 rec);
uint32_t find_node_matching_cc51c(uint32_t id, uint32_t list, uint32_t kind);

/* dos_slots1.c */
void release_hook_slot_7b4(uint32_t idx);
void guest_fn_3f8_x(uint32_t vector, uint32_t offset, uint32_t selector); /* 0x3f8 EAX/EBX/ECX */

uint32_t wait_ring_data_106dc4(ef_addr32 rec, uint32_t timeout);

/* colour_tables3.c */
void fill_colour_record_ba77c(ef_addr32 rec, uint32_t key);

/* draw_loops1.c */
void draw_record_entries_461e8(uint32_t x, uint32_t index, uint32_t y, uint32_t c, uint32_t s0, uint32_t s1);

/* unit_events1.c */
void unit_event_88664(ef_addr32 unit, uint32_t arg);
void unit_event_886d0(ef_addr32 unit, uint32_t arg);
void guest_fn_87db8_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5); /* 0x87db8 EAX/EDX/EBX/ECX + 6 stack, callee cleanup */

/* init_tables1.c */
void init_record_pool_80d8c(ef_addr32 text);

void select_handlers_9cfdc(ef_addr32 name);

/* fill_rects2.c */
void fill_rect_clipped_c91c8(uint32_t colour, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1);
void set_param_block_dd9e4(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3);
void guest_fn_dd870_x(void); /* 0xdd870 no arguments */
void guest_fn_dd8c0_x(void); /* 0xdd8c0 no arguments */

/* page_rotate1.c */
void rotate_page_entries_e8368(uint32_t page, uint32_t p0, uint32_t p1, uint32_t p2);

void rebuild_remap_table_e7e30(uint32_t a, uint32_t b, uint32_t c);

/* list_ops1.c */
void remove_entry_and_children_a4a94(uint32_t id);
void draw_record_text_f3aa8(uint32_t index);
void guest_fn_f3904_x(int32_t a, int32_t b, int32_t c, int32_t d); /* 0xf3904 EAX/EDX/EBX/ECX */

void open_named_file_287bc(void);

void step_page_slot_a0a2c(uint32_t index);
void guest_callptr4s2_x(ef_addr32 fn, int32_t a, int32_t b, int32_t c, int32_t d, int32_t s0, int32_t s1); /* indirect call: EAX/EDX/EBX/ECX plus two stack arguments, callee cleanup */

void promote_entry_and_children_a4a20(uint32_t id);
void run_text_on_page_9e494(uint32_t page, ef_addr32 text);
void guest_fn_a48ac_x(uint32_t index); /* 0xa48ac EAX */
void run_page_script_9e7bc(ef_addr32 script); /* 0x9e7bc EAX */

/* probe_helpers1.c */
uint32_t probe_service_d9b30(void);
uint32_t run_probe_e9ac0(void);
void guest_callptr2_x(ef_addr32 fn, uint32_t a, uint32_t b); /* indirect cdecl call with two stack arguments, caller cleanup */

uint32_t point_in_entry_boxes_1e214(uint32_t entry, int32_t x, int32_t y, int32_t z);

/* screen_clip1.c */
void init_work_buffers_c3770(void);
uint32_t reset_ui_state_8bd58(uint32_t a, uint32_t b);
void draw_clipped_c92e4(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3);
#ifdef __WATCOMC__
#pragma aux draw_clipped_c92e4 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#endif
void guest_fn_8b7e8_x(void); /* 0x8b7e8 no arguments */
uint32_t guest_fn_8bad4_x(uint32_t a, uint32_t b); /* 0x8bad4 EAX/EDX, returns EAX */
void guest_fn_eb174_x(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7); /* 0xeb174 cdecl, eight stack arguments */

void draw_page_entries_c8e8(void);
void tally_unit_records_11560(int32_t side, int32_t group, int32_t member, ef_addr32 idle,
                              ef_addr32 home, ef_addr32 percent, ef_addr32 ready, ef_addr32 match); /* 0x11560, unit_tally.c; ret 0x10 */

/* state_reset1.c */
void reset_input_state_a29f8(void);
void reset_page_record_2ce18(uint32_t page);

void draw_object_entries_46168(uint32_t key, uint32_t b, uint32_t c, uint32_t d, uint32_t s0);

/* load_planes1.c */
void interleave_planes_cdc90(ef_addr32 dst, ef_addr32 src);
uint8_t load_text_file_e94ec(ef_addr32 name, uint32_t flag); /* 0xe94ec EAX/EDX -> AL: 0 loaded, 1 missing, 2 no memory */
uint32_t guest_callptr_eax_ret_x(ef_addr32 fn, uint32_t a); /* indirect call, argument in EAX, result in EAX */
void guest_callptr_eaxedx_x(ef_addr32 fn, uint32_t a, uint32_t b); /* indirect call, arguments in EAX and EDX */

void init_locked_ranges_103d80(void);
void redraw_pending_message_78ac0(void);
uint32_t guest_fn_48d5c_x(ef_addr32 text); /* 0x48d5c cdecl, one stack argument, caller cleanup */

void commit_mode_selection_35b2c(void);

/* tactical_marks1.c */
void draw_diamond_5d48c(uint32_t x, uint32_t y);

void relink_random_objects_8873c(int32_t chance, ef_addr32 link, uint32_t kind, ef_addr32 new_link);

void draw_path_segments_f3610(uint32_t index);
void guest_fn_e7a34_x(uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5); /* 0xe7a34 six stack arguments, callee cleanup */

uint16_t next_matching_slot_85f78(uint32_t key);

void select_page_9e3f8(uint32_t page);

void load_palette_blocks_110790(ef_addr32 data);

void set_clip_and_shade_c9238(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t shade);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_c4b95_x parm [] modify [eax ebx ecx edx esi edi ebp]
#endif
void guest_fn_c4b95_x(ef_addr32 block); /* 0xc4b95 one stack argument, callee cleanup */

void save_and_draw_block_dd8dc(void);
void guest_fn_cde00_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0xcde00 four stack arguments, callee cleanup */

void load_companion_files_dbf3c(ef_addr32 dest, ef_addr32 part_b, ef_addr32 dest2);

void switch_display_mode_d1e50(uint32_t mode);
void guest_fn_cdb20_x(void); /* 0xcdb20 no arguments */

void measure_page_point_a0aa0(uint32_t index);
void guest_callptr2r_x(ef_addr32 fn, int32_t a, int32_t b); /* indirect call: EAX/EDX register arguments */
void draw_text_node_e2374(ef_addr32 view, ef_addr32 node);

void visit_overlapping_nodes_e2564(ef_addr32 obj);

void decode_rle_image_11092c(ef_addr32 src, ef_addr32 dst, uint32_t stride, ef_addr32 end);

void raise_random_counters_74ed8(uint32_t key, uint32_t n);

void draw_linked_pages_2c600(uint32_t page, uint32_t arg);
void guest_fn_47764_x(int32_t a, uint32_t b, int32_t c, uint32_t d, uint32_t s0); /* 0x47764 EAX/EDX/EBX/ECX + 1 stack, callee cleanup */

void draw_indicator_22f28(uint32_t index);
void guest_fn_387e0_x(uint32_t a, uint32_t b); /* 0x387e0 EAX/EDX */
void guest_fn_38be8_x(uint32_t a, int32_t b, int32_t c); /* 0x38be8 EAX/EDX/EBX */

uint32_t draw_trail_5c8e0(ef_addr32 out);
uint8_t guest_fn_15c0ea_x(uint32_t a0, uint32_t a1, uint32_t a2, ef_addr32 out); /* 0x15c0ea four stack arguments, callee cleanup, result in AL */

/* small_wrappers6.c */
void redraw_if_unsaved_dd8c0(void);
void forward_to_1111e5_101f78(uint32_t value);
void guest_fn_1111e5_x(uint32_t a); /* 0x1111e5 cdecl, one stack argument, caller cleanup */

uint32_t release_ref_108ffa(ef_addr32 obj);
void expect_byte_109328(ef_addr32 cursor, uint32_t expected);
double forward_to_11b134_11b1b0(uint32_t obj, double arg, double unused);
uint8_t run_with_hook_9e094(uint32_t value, uint32_t x, uint32_t y, uint32_t z, uint32_t arg);

void print_status_lines_b1bf8(uint32_t handle);
uint32_t report_message_b3374(uint32_t value);
void refresh_for_mode_65a50(void);
void guest_fn_65a88_x(void); /* 0x65a88 no arguments */
void guest_fn_65d24_x(void); /* 0x65d24 no arguments */
void guest_fn_65c1c_x(void); /* 0x65c1c no arguments */

/* small_wrappers7.c */
uint32_t random_step_aaec(void);
uint32_t sum_list_9c1e0(void);
void query_pointer_cdfe8(ef_addr32 x_out, ef_addr32 y_out, ef_addr32 buttons_out);
void run_entry_chain_a0060(void);
uint32_t guest_fn_eb2a8_x(void); /* 0xeb2a8 no arguments, result in EAX */
void guest_fn_a0174_x(ef_addr32 entry); /* 0xa0174 EAX */
void guest_fn_a00e8_x(void); /* 0xa00e8 no arguments */

uint32_t random_delay_a9fc(void);
ef_addr32 utoa_cbcc5(uint32_t value, ef_addr32 dst, uint32_t base);

uint32_t owner_has_weight_8557c(uint32_t owner);
void release_block_d5ec0(ef_addr32 block);

void run_state_handler_84678(void);
void draw_pending_message_912b8(ef_addr32 text);
uint32_t read_ring_bytes_106cb0(ef_addr32 rec, ef_addr32 buf, uint32_t count, uint32_t timeout);
void guest_callptr0_x(ef_addr32 fn); /* indirect call, no arguments */
void guest_callptr_point_x(ef_addr32 fn, uint32_t x, uint32_t y, uint8_t colour); /* EBX, ESI, CH */
void shape_stream_run(ef_addr32 cursor); /* native shape bytecode loop */
void patch_object_position_c4824(uint32_t index); /* 0xc4824 EDI */
void render_object_stream_a_c5551(uint32_t index); /* 0xc5551 ESI */
void render_object_stream_b_c5681(uint32_t index); /* 0xc5681 ESI */
uint32_t guest_callptr0_ret_x(ef_addr32 fn); /* indirect call, no arguments, result in EAX */
#if defined(__WATCOMC__)
#pragma aux draw_polygon_spans_1016e0 parm [eax] modify exact [eax]
#pragma aux draw_polygon_spans_near_1018a0 parm [eax] modify exact [eax]
#pragma aux guest_callptr0_x parm [eax] modify [eax ebx ecx edx esi edi]
#pragma aux guest_callptr0_ret_x parm [eax] modify [eax ebx ecx edx esi edi]
#endif

uint32_t compare_variable_a9640(uint32_t index, uint32_t op, int32_t value);
void restore_saved_block_dd870(void);

uint32_t random_code_aa6c(void);

/* copy_rects1.c */
void copy_rows_from_screen_109e08(uint32_t x, uint32_t idx, uint32_t len, int32_t count);
void save_rect_list_e5114(void);
void restore_rect_list_e516c(void);

/* script_helpers2.c */
void run_section_one_f4c60(void);
void run_section_two_f4d0c(void);


void guest_fn_f46cc(void); /* 0xf46cc no arguments */

uint32_t select_slot_count_fac78(uint32_t sel, uint32_t cls, uint32_t divisor, uint32_t list);
uint32_t select_slot_count_fad54(uint32_t sel, uint32_t cls, uint32_t divisor, uint32_t list);

uint32_t select_wide_slot_count_faf0c(uint32_t sel, uint32_t cls, uint32_t divisor, uint32_t list);
uint32_t select_wide_slot_count_faff0(uint32_t sel, uint32_t cls, uint32_t divisor, uint32_t list);

/* page_lookup1.c */
void lookup_entry_95660(ef_addr32 name);
void lookup_entry_957c8(ef_addr32 name);
void guest_fn_955c0_x(int32_t a, int32_t b, int32_t c, int32_t d, int32_t s0); /* 0x955c0 EAX/EDX/EBX/ECX + 1 stack, callee cleanup */
void guest_fn_95704_x(int32_t a, int32_t b, int32_t c, int32_t d, int32_t s0); /* 0x95704 EAX/EDX/EBX/ECX + 1 stack, callee cleanup */

void draw_glyph_e5c30(uint32_t x, uint32_t y, uint32_t glyph);
void draw_glyph_f2320(uint32_t x, uint32_t y, uint32_t glyph);

/* trace_loaders1.c */
uint32_t load_resource_106464(uint32_t name, uint32_t arg);
uint32_t load_resource_113a40(uint32_t name, uint32_t arg);
uint32_t guest_fn_105070_x(uint32_t a0, uint32_t a1); /* 0x105070 cdecl, two stack arguments, caller cleanup */
uint32_t guest_fn_105e38_x(uint32_t a0, uint32_t a1); /* 0x105e38 cdecl, two stack arguments, caller cleanup */
uint32_t guest_fn_1133f8_x(uint32_t a0, uint32_t a1); /* 0x1133f8 cdecl, two stack arguments, caller cleanup */
uint32_t install_xmidi_driver_1133f8(ef_addr32 driver, ef_addr32 io_params);
uint32_t install_dig_driver_105e38(ef_addr32 driver, ef_addr32 io_params);
uint32_t guest_fn_10585c(ef_addr32 state); /* 0x10585c cdecl */

/* text_metrics1.c */
uint32_t formatted_width_48d5c(ef_addr32 fmt, ...);
uint32_t formatted_width_48da0(ef_addr32 fmt, ...);

void transfer_link_485a8(uint32_t a, uint32_t b);
void transfer_link_486a0(uint32_t a, uint32_t b);

void reload_game_data_8b2d8(void);
void guest_fn_97dcc_x(void); /* 0x97dcc no arguments */

void draw_bar_9bca4(uint32_t colour, uint32_t unused, uint32_t x, uint32_t h);
void draw_class_summary_98eac(ef_addr32 screen); /* 0x98eac EAX, summary_screen.c */
void sumgengraph(ef_addr32 screen); /* 0x98c1c EAX, summary_screen.c */
void guest_fn_c9734(uint32_t colour, uint32_t cx, uint32_t cy, int32_t start, int32_t end, uint32_t rx, uint32_t ry); /* 0xc9734 pie slice, EAX/EDX/EBX/ECX + 3 stack, callee pops */
double guest_fn_9d55d(ef_addr32 text, ef_addr32 end); /* 0x9d55d EAX/EDX -> ST0, decimal reader */
void draw_air_summary_9921c(ef_addr32 screen); /* 0x9921c EAX, summary_screen.c */
void draw_site_summary_99660(ef_addr32 screen); /* 0x99660 EAX, summary_screen.c */
void draw_summary_key_99c38(ef_addr32 screen); /* 0x99c38 EAX, summary_screen.c */





/* search_helpers1.c */
uint32_t find_text_in_buffer_e0b10(ef_addr32 text);
uint32_t cell_changed_3a268(uint32_t index);
uint8_t guest_fn_85bc8_x(ef_addr32 point); /* 0x85bc8 EAX, result in AL */

void place_rotated_vector_3170c(void);
void drain_kind_two_chain_85380(uint32_t owner);

uint32_t lookup_mapped_code_bbdc4(uint32_t kind, uint32_t index, uint32_t row);

ef_addr32 claim_page_slot_a1770(uint32_t page, uint32_t idx);

void fill_record_f8da8(ef_addr32 dst, ef_addr32 src1, ef_addr32 src2, ef_addr32 owner, uint32_t extra);

uint32_t find_open_entry_1065c8(ef_addr32 obj);



void find_free_save_slot_ac57c(void);
void guest_fn_d1c54_x(ef_addr32 name, uint32_t a, uint32_t mode); /* 0xd1c54 EAX/EDX/EBX */

uint32_t scan_entries_a2ef4(void);

/* misc_drafts1.c */
void open_named_file_28744(void);
void queue_request_36100(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1);
void draw_mode_dispatch_a8660(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t index);
void guest_fn_35de0_x(uint32_t s0, uint32_t s1); /* 0x35de0 2 stack, callee cleanup */
void guest_fn_a8578_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d);



void decode_rle_rows_c1e3c(uint32_t dst);
void unit_owner_update_6b344(uint32_t unit);

uint32_t close_stream_record_bc4da(uint32_t rec, uint32_t extra);
uint32_t project_position_5ca88(uint32_t pos, uint32_t arg);
uint32_t project_fixedpoint_pair_from_stack(uint32_t z, uint32_t y, uint32_t x, ef_addr32 out); /* 0x15c0c4, projected_sprite.c */

uint8_t load_resource_9cc28(uint32_t key, uint32_t buffer);
void run_script_conditions_a9694(uint32_t rec);
void guest_fn_a94e4_x(uint32_t rec, uint32_t edx_in);

void update_distance_minima_3237c(void);

void rotate_offset_c8d30(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1);
void rotate_offset_shift_c8d10(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1);

/* float_helpers9.c */
double sin_scaled_f8278(double angle);
double cos_scaled_f8298(double angle);
double degrees_to_radians_f8250(double degrees); /* 0xf8250 [ESP+4] double, ST0 */

void decode_soft_x87_next_ee22c(void); /* 0xee22c */
#if defined(__WATCOMC__)
#pragma aux decode_soft_x87_next_ee22c parm [] modify exact [eax ebx ecx edx esi edi ebp]
#endif
void pop_soft_x87_compare_ee3ce(void); /* 0xee3ce */
#ifdef __WATCOMC__
#pragma aux pop_soft_x87_compare_ee3ce parm [] modify exact [eax ebx edx edi]
#endif
void add_soft_x87_single_ee589(void); /* 0xee589 */
void add_soft_x87_stack_eed92(void); /* 0xeed92 */
#ifdef __WATCOMC__
#pragma aux add_soft_x87_single_ee589 parm [] modify exact [eax ebx edx]
#pragma aux add_soft_x87_stack_eed92 parm [] modify exact [eax ebx edx]
#endif
void combine_records_ef950(uint32_t a, uint32_t b, uint32_t out);
void combine_records_efbaf(uint32_t a, uint32_t b, uint32_t out);
void log_times_extended_f07cd(ef_addr32 operand, ef_addr32 result); /* 0xf07cd */
uint32_t evaluate_soft_extended_trig_f0aa8(ef_addr32 operand,
                                           uint32_t operation); /* 0xf0aa8 */
void soft_extended_atan2(ef_addr32 y, ef_addr32 x,
                         ef_addr32 result); /* 0xf03cc */
void soft_extended_atan_in_place(ef_addr32 operand); /* 0xf0482 */
uint64_t raise_soft_float_exception(uint32_t signal, uint32_t high, uint32_t saved_bx); /* 0xee43c */
uint64_t soft_extended_to_double_bits_f00b3(ef_addr32 operand); /* 0xf00b3 */
uint8_t examine_soft_extended_f06c6(ef_addr32 operand,
                                   uint32_t stack_offset); /* 0xf06c6 */
void soft_extended_exp2_minus_one(ef_addr32 operand); /* 0xf0cec */
void soft_extended_ln_in_place(ef_addr32 operand); /* 0xf0810 */
void soft_extended_product_record(ef_addr32 left, ef_addr32 right,
                                  ef_addr32 result); /* 0xefd84 */
uint64_t evaluate_soft_extended_polynomial_f0fac(uint32_t low, uint32_t high,
                                                uint32_t degree,
                                                ef_addr32 coefficients,
                                                uint32_t exponent); /* 0xf0fac */
uint64_t evaluate_odd_extended_polynomial_f0ffe(ef_addr32 operand,
                                               ef_addr32 coefficients,
                                               uint32_t degree); /* 0xf0ffe */
uint64_t divide_soft_extended_efbd9(uint32_t left_low, uint32_t left_high,
                                   uint32_t right_low, uint32_t right_high,
                                   uint32_t exponents); /* 0xefbd9 */
uint64_t add_soft_extended_ef9aa(uint32_t left_low, uint32_t left_high,
                                uint32_t right_low, uint32_t right_high,
                                uint32_t exponents); /* 0xef9aa */
uint64_t multiply_soft_extended_efdae(uint32_t left_low, uint32_t left_high,
                                     uint32_t right_low, uint32_t right_high,
                                     uint32_t exponents); /* 0xefdae */
#ifdef __WATCOMC__
#pragma aux divide_soft_extended_efbd9 parm [eax] [edx] [ebx] [ecx] [esi] frame \
    value [edx eax] modify exact [eax ebx ecx edx esi]
#pragma aux add_soft_extended_ef9aa parm [eax] [edx] [ebx] [ecx] [esi] \
    value [edx eax] modify exact [eax ebx ecx edx esi]
#pragma aux multiply_soft_extended_efdae parm [eax] [edx] [ebx] [ecx] [esi] \
    value [edx eax] modify exact [eax ebx ecx edx esi]
#pragma aux evaluate_soft_extended_polynomial_f0fac parm [eax] [edx] [ebx] [ecx] [esi] \
    value [edx eax] modify exact [eax ebx edx esi]
#pragma aux evaluate_odd_extended_polynomial_f0ffe parm [eax] [edx] [ebx] \
    value [edx eax] modify exact [eax ebx edx]
#pragma aux evaluate_soft_extended_trig_f0aa8 parm [eax] [esi] frame \
    value [eax] modify exact [eax esi]
#pragma aux soft_extended_atan2 parm [eax] [edx] [ebx] frame modify exact [eax edx]
#pragma aux soft_extended_atan_in_place parm [eax] frame modify exact [eax]
#pragma aux soft_extended_exp2_minus_one parm [eax] frame modify exact [eax]
#pragma aux raise_soft_float_exception parm [eax] [edx] [ebx] frame \
    value [edx eax] modify exact [eax ebx edx]
#pragma aux soft_extended_to_double_bits_f00b3 parm [eax] frame \
    value [edx eax] modify exact [eax edx]
#pragma aux examine_soft_extended_f06c6 parm [eax] [edi] frame \
    value [al] modify exact [eax]
#pragma aux soft_extended_ln_in_place parm [eax] frame modify exact [eax]
#pragma aux soft_extended_product_record parm [eax] [edx] [ebx] modify exact [eax edx]
#endif
void combine_records_efd84(uint32_t a, uint32_t b, uint32_t out);
void combine_record_value_ef97a(uint32_t a, uint32_t edx, uint32_t out, uint32_t ecx, uint32_t y0, uint32_t y1, uint32_t y2);
void feed_string_106d00(uint32_t obj, uint32_t str);
uint32_t record_type_size_8fdb8(uint32_t rec);
uint32_t skip_and_dispatch_1087cd(uint32_t obj);
void guest_fn_ef9aa_x(uint32_t x0, uint32_t x1, uint32_t y0, uint32_t y1, uint32_t esi_in, ef_addr32 out); /* 0xef9aa EAX/EDX/EBX/ECX/ESI; results EAX, EDX, SI stored as dword, dword, word at out */
void guest_fn_efbd9_x(uint32_t x0, uint32_t x1, uint32_t y0, uint32_t y1, uint32_t esi_in, ef_addr32 out); /* 0xefbd9, same convention */
void guest_fn_efdae_x(uint32_t x0, uint32_t x1, uint32_t y0, uint32_t y1, uint32_t esi_in, ef_addr32 out); /* 0xefdae, same convention */

void release_record_ranges_d6ffc(uint32_t list);
uint32_t seek_context_9cee8(uint32_t amount, uint32_t flags);
void add_scaled_vector_97914(uint32_t obj);
void walk_effect_records_8ba98(uint32_t rec);
void load_effect_list_8bad4(uint32_t first, uint32_t second);
void guest_fn_ea8cc_x(uint32_t vec, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t scale_bits); /* 0xea8cc EAX + one stack float, callee cleanup */

uint32_t mode_code_a7dac(void);
void format_state_bytes_82b6c(uint32_t buf);
void init_sound_entries_80374(uint32_t eax);

void enable_state_widget_362c4(void);
void draw_polygon_spans_1016e0(ef_addr32 job);
void draw_polygon_spans_near_1018a0(ef_addr32 job);
void pulse_delay_101688(int32_t n);
int32_t setup_affine_edge_10157c(ef_addr32 out, ef_addr32 step, ef_addr32 p0, ef_addr32 p1);
void advance_affine_edges_101040(void);
int32_t setup_depth_edge_101370(ef_addr32 out, ef_addr32 step, ef_addr32 p0, ef_addr32 p1);
void advance_depth_edges_1011f8(void);
void advance_flat_depth_edges_1010f4(void);
void move_window_group_a5400(ef_addr32 window, int16_t x, int16_t y);
void show_word_menu_value_84dbc(uint32_t value);
void close_quit_dialog_84ad4(ef_addr32 widget); /* 0x84ad4 EAX */
void default_view_entry_e1d14(ef_addr32 address);
#if defined(__WATCOMC__)
#pragma aux setup_affine_edge_10157c parm [eax] [edx] [ebx] [ecx] value [eax] modify exact [eax ecx edx]
#pragma aux advance_affine_edges_101040 modify exact [eax]
#pragma aux setup_depth_edge_101370 parm [eax] [edx] [ebx] [ecx] value [eax] modify exact [eax ecx edx]
#pragma aux advance_depth_edges_1011f8 modify exact [eax]
#pragma aux advance_flat_depth_edges_1010f4 modify exact [eax]
#pragma aux move_window_group_a5400 parm [eax] [edx] [ebx] modify exact [eax ebx edx]
#pragma aux show_word_menu_value_84dbc parm [eax] modify exact [eax]
#pragma aux close_quit_dialog_84ad4 parm [eax] modify exact [eax]
#pragma aux default_view_entry_e1d14 parm [eax] modify exact [eax]
#endif
void append_entry_7ff0c(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1, uint32_t s2);
void write_node_position_ab060(uint32_t handle);
void guest_fn_a7318_2_x(uint32_t node, uint32_t key); /* 0xa7318 EAX/EDX */


void guest_fn_a7318_2_x(uint32_t node, uint32_t key); /* 0xa7318 EAX/EDX */

void send_key_request_35220(uint32_t key);
void update_widget_chain_7ca78(void);
void init_view_corners_c9ecc(void);
uint32_t queue_byte_118428(uint32_t obj, uint32_t ch);
void guest_fn_117b18_x(uint32_t obj); /* 0x117b18 EAX */



uint32_t layout_digits_11d322(uint32_t out, uint32_t src, int32_t intdigits, int32_t frac);

void right_align_number_11d385(uint32_t buf, int32_t len, int32_t width);
void advance_text_cursor_11451c(uint32_t obj, uint32_t out_col, uint32_t out_row);
void redraw_entries_a6038(void);

void integrate_motion_97950(uint32_t obj);
void apply_drag_979c8(uint32_t obj); /* 0x979c8, misc_drafts1.c */
void flush_pending_a374c(uint32_t code);
uint32_t create_entry_d7764(uint32_t name, uint32_t b13, uint32_t b14, uint32_t w15, uint32_t w17, uint32_t d19, uint32_t b23);
uint32_t text_width_dd2f4(uint32_t str);

uint32_t project_position_5cb1c(uint32_t arg, int32_t x, int32_t y, int32_t z);
uint8_t within_unit_radius_66b74(uint32_t pos);
void draw_ratio_text_40624(void);
int32_t guest_fn_23760_x(ef_addr32 vec); /* 0x23760 EAX -> EAX */



void write_marker_file_286c0(void);
void append_entry_and_children_a499c(uint32_t id);
void run_command_loop_f4bdc(void);
void enable_state_widget_36340(void);
void draw_status_counter_48df8(void);

uint32_t step_animation_97860(uint32_t obj);
void release_runtime_buffers_1046c4(void);
void guest_fn_975f0_x(ef_addr32 record); /* 0x975f0 EAX */
uint32_t guest_fn_9783c_ret_x(ef_addr32 record, uint32_t count); /* 0x9783c EAX/EDX -> EAX */
uint32_t guest_fn_9775c_x(ef_addr32 record); /* 0x9775c EAX -> EAX */

void draw_glyph_6x5_eaf80(uint32_t colour, uint32_t x, uint32_t y, uint32_t glyph);
void draw_glyph_6x6_f2960(uint32_t colour, uint32_t x, uint32_t y, uint32_t glyph);
void unpack_planes_c38cc(uint32_t src);
void reset_colour_tables_767f4(void);

void append_list_node_385cc(uint32_t idx, uint32_t byte_val, uint32_t val0, uint32_t val4, uint32_t s0, uint32_t s1);
void rescale_window_d8610(void);

uint8_t step_timer_entry_a1500(uint32_t idx);

void init_slot_record_b5640(uint32_t obj, uint32_t src, uint32_t ecx, uint32_t ebx, uint32_t need);
void send_param_block_f2a30(void);
void guest_fn_b54d0_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0xb54d0 EAX/EDX/EBX/ECX + one stack argument, callee cleanup */

void draw_text_large_dd4c4(uint32_t colour, uint32_t x, uint32_t y, uint32_t str);
void draw_text_medium_dd5bc(uint32_t colour, uint32_t x, uint32_t y, uint32_t str);
void draw_text_small_dd6a0(uint32_t colour, uint32_t x, uint32_t y, uint32_t str);

uint32_t tree_find_or_insert_de7d0(uint32_t text);
uint32_t tree_find_or_insert_9dbf0(uint32_t text);

uint32_t find_chunk_c1c24(uint32_t id);
void set_view_rect_c9f28(uint32_t obj);
void draw_clock_text_78934(void);

uint32_t read_archive_ebc50(uint32_t dst, uint32_t count, uint32_t flags, uint32_t ctx);
uint32_t read_bytes_9cde8(uint32_t dst, uint32_t count, uint32_t flags);

double tan_b45fa(double angle);
double atan_dc1d4(double value);
double table_double_11ac3c(uint32_t obj, uint32_t a, uint32_t b, uint32_t c);
double interpolate_table_11acb0(ef_addr32 table, ef_addr32 point, ef_addr32 cells); /* 0x11acb0 trilinear table interpolation -> ST0 */
double guest_fn_dc1e9_st(double st0, double st1); /* 0xdc1e9 atan2(ST0, ST1); Watcom loads the first [8087] argument last, into ST0 */
double surface_coefficient_11bcc4(ef_addr32 surface, double eta, double mach); /* 0x11bcc4 */
double surface_coefficient_delta_11bdc0(ef_addr32 surface, ef_addr32 offset, ef_addr32 points, double mach,
                                        double unused); /* 0x11bdc0 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux interpolate_table_11acb0 value [8087] modify [eax ebx edx]
#pragma aux guest_fn_dc1e9_st parm [8087] [8087] value [8087] modify [eax ebx edi]
#pragma aux surface_coefficient_11bcc4 parm routine [eax] value [8087] modify [eax]
#pragma aux surface_coefficient_delta_11bdc0 parm routine [eax] [edx] [ebx] value [8087] modify [eax]
#endif
double modf_10d9c6(double x, uint32_t ip);
double scaled_call_11b588(double x);
double combine_11bf00(uint32_t v, double a0, double a1);
double guest_fn_11b540_x(double x); /* 0x11b540 one double on the stack, callee cleanup, result in ST0 */

double atan2_dc1e9(double st0, double st1);
double abs_area_11af60(uint32_t p);
double slope_angle_11b0ec(uint32_t p);
double floor_e86f7(double x);

void build_extent_record_10a030(uint32_t dst, uint32_t src);
void scale_vector3_ea8cc(uint32_t vec, uint32_t scale_bits);
double blend_angle_11aff4(uint32_t p, double d);
double scaled_ratio_11bfc8(uint32_t p, double a0, double a1);
double scaled_call_11b540(double x);
double guest_fn_11af14_x(double x); /* 0x11af14 one double on the stack, callee cleanup, result in ST0 */



void update_globals_1198ec(void);
double sqrt_branch_11af14(double a);
void fdiv_bug_probe_11016c(void);

void build_segment_record_10a078(uint32_t dst, uint32_t src);
void derive_coefficients_10a1c4(uint32_t dst, uint32_t src);

double pow_b3fec(double x, double y);
double guest_fn_fa362_x(double x); /* 0xfa362 ST0 -> ST0, natural logarithm */
double guest_fn_dcb96_x(double x); /* 0xdcb96 ST0 -> ST0, exponential */
void guest_callptr7_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g); /* indirect cdecl call with seven stack arguments */



double falloff_11bbdc(double a0, double a1);
void project_triple_11c484(uint32_t dst, uint32_t src);

void update_slot_texts_78a0c(void);
void dispatch_dialog_state_34b2c(void);
uint32_t shrink_counter_bd7cc(uint32_t p, uint32_t edx);

void draw_glyph_7x9_e5e90(uint32_t x, uint32_t y, uint32_t code);
uint8_t best_slot_kind_6f6b8(uint32_t unit);

void load_string_table_e3868(void);

void circle_walk_down_fdec0(int32_t x, int32_t y, int32_t err, int32_t y_end, uint32_t fn, uint32_t ctx);
void circle_walk_up_fde20(int32_t x, int32_t y, int32_t err, int32_t y_end, uint32_t fn, uint32_t ctx);

void init_pattern_buffer_e40e4(void);
void process_render_object_d23d8(uint32_t obj);
void build_textured_polygon_d27c4(ef_addr32 list, uint32_t count);
void build_shaded_textured_polygon_d28e0(ef_addr32 list, uint32_t count);
void build_transparent_textured_polygon_d2e88(ef_addr32 list, uint32_t count);
void build_masked_textured_polygon_d2fb0(ef_addr32 list, uint32_t count);
void build_transparent_masked_polygon_d321c(ef_addr32 list, uint32_t count);
void guest_fn_d2130_x(ef_addr32 obj); /* 0xd2130 EAX */
void guest_fn_d2320_x(ef_addr32 obj); /* 0xd2320 EAX */



uint8_t class_selector_code_b9e9c(uint32_t obj, uint32_t sel);
void finish_resource_file_e3444(void);
void guest_fn_e36bc_x(void); /* 0xe36bc no arguments */

void restore_strip_98ac0(uint32_t a);
uint32_t format_signed_11d27b(uint32_t out, int32_t value, int32_t width, int32_t room);
uint32_t add_progress_cd2e8(uint32_t delta);
int32_t parse_number_103e5c(uint32_t str, int32_t base, uint32_t endp);
uint8_t classify_cell_85bc8(ef_addr32 pos);

uint8_t init_mouse_ddbe0(void);
void read_cd_track_table_ddce8(void); /* 0xddce8, cd_track_table.c */
void round_extended_f023f(ef_addr32 x, uint32_t control); /* 0xf023f EAX/DX, extended_round.c */

void init_once_101a90(void);
ef_addr32 alloc_stream_slot_fa6d3(void);

void blit_transparent_cd957(uint32_t skip, uint32_t rows, uint32_t width, int32_t y, int32_t x, ef_addr32 src);
void save_and_draw_strip_98b68(uint32_t x, uint32_t y);
void finish_log_d1bec(void);
void draw_cell_text_5e1b0(int32_t a, int32_t b, ef_addr32 fmt, int32_t c);
void draw_marked_box_3bcc0(int32_t a, int32_t b, ef_addr32 ptr, int32_t c, uint32_t mode);
void guest_fn_5e21c_x(uint32_t a, uint32_t b, uint32_t c); /* 0x5e21c EAX/EDX/EBX, no stack arguments */
void guest_fn_c8ccc_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4); /* 0xc8ccc 5 stack, callee cleanup */

void round_double_to_int64_10e28a(ef_addr32 p);
void show_main_widgets_7cc5c(void);
void guest_fn_7bee8_x(uint32_t a); /* 0x7bee8 EAX */
void load_ui_mission_list_7bee8(ef_addr32 rows);

void write_log_d1c54(ef_addr32 name, ef_addr32 src, int32_t mode);
void classify_double_110130(uint32_t s0, uint32_t s1, uint32_t s2);
void float_to_extended_f017a(uint32_t bits, ef_addr32 out);
double parse_decimal_9d55d(ef_addr32 text, ef_addr32 end_pointer);
double guest_fn_ebee4(uint32_t low, uint32_t high, int32_t exponent);
void decimal_string_to_double_ebdcc(ef_addr32 text, ef_addr32 out);
void guest_fn_d1afc_x(void); /* 0xd1afc unknown, no arguments */

void segread_9be0d(ef_addr32 out);
void int386x_core_9c47a(uint32_t intno, uint32_t in, uint32_t out, uint32_t sregs);
#ifdef __WATCOMC__
uint64_t dispatch_dos_interrupt(uint32_t vector, ef_addr32 input, ef_addr32 segments);
#pragma aux dispatch_dos_interrupt parm [esi] [edi] [ebx] value [edx eax] \
    modify exact [eax ebx ecx edx esi edi ebp]
#endif

#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* The entry consumes the interrupt number and input block in ESI/EDI. */
#pragma aux int386x_core_9c47a parm [esi] [edi] [edx] [ebx] \
    modify [eax ecx esi edi]
#endif
uint32_t int386x_9c461(uint32_t intno, uint32_t in, uint32_t out, uint32_t sregs);
uint32_t int386_9c446(uint32_t intno, uint32_t in, uint32_t out);
uint32_t guest_seg_x(uint32_t which); /* segment register selector: 0 ES, 1 CS, 2 SS, 3 DS, 4 FS, 5 GS */
void guest_dos_int_x(uint32_t intno, uint32_t in, uint32_t out, uint32_t sregs); /* software interrupt through the stub table at 0x9c558 */

uint32_t run_steps_d6694(void);
uint8_t try_open_slot_107004(ef_addr32 a, ef_addr32 out, uint32_t rate, uint32_t duration);
uint32_t hash_and_run_ea20c(ef_addr32 obj, ef_addr32 text);
uint32_t poll_gameport_d66c2(void);
void poll_gameport_cursor_d6960(void);
uint32_t guest_fn_d66c2_x(void); /* 0xd66c2 unknown, no arguments, result in EAX */
uint8_t guest_fn_106f10_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x106f10 EAX/EDX/EBX/ECX -> AL */
uint8_t open_tracker_106f10(ef_addr32 slot, uint8_t port, uint32_t rate, uint32_t duration);
int32_t open_serial_driver_117f68(ef_addr32 record, uint32_t port,
                                 uint32_t options, uint32_t tx_size, uint32_t rx_size);
#ifdef __WATCOMC__
#pragma aux open_serial_driver_117f68 parm routine [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx ecx edx]
#endif
/* Head tracker open: EBX/ECX/EDX are not preserved. */
#ifdef __WATCOMC__
#pragma aux guest_fn_106f10_x parm [eax] [edx] [ebx] [ecx] value [al] modify [eax ebx ecx edx]
#pragma aux open_tracker_106f10 parm [eax] [edx] [ebx] [ecx] value [al] modify [eax ebx ecx edx]
#endif
void draw_quad_curve_fd164(uint32_t shift, uint32_t control, uint32_t end, uint32_t start);
void guest_fn_c8c78_si(ef_addr32 points, uint32_t count); /* 0xc8c78 ESI/ECX, may clobber EBP */
/* Curve drawer: four stack arguments popped by the callee; the polyline renderer it calls clobbers everything. */
#ifdef __WATCOMC__
#pragma aux draw_quad_curve_fd164 parm routine [] modify [eax ecx edx edi]
#pragma aux guest_fn_c8c78_si parm [esi] [ecx] modify [eax ebx ecx edx esi edi ebp]
#pragma aux try_open_slot_107004 parm [eax] [edx] [ebx] [ecx] value [al] modify [eax ebx ecx edx]
#pragma aux guest_fn_107004_w parm [eax] [edx] [ebx] [ecx] value [al] modify [eax ebx ecx edx]
#endif
void guest_fn_10d9e3_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x10d9e3 EAX/EDX/EBX/ECX */

uint32_t classify_record_113b78(ef_addr32 ctx);
void reload_text_file_f819c(ef_addr32 name);
void update_bearing_9f664(int32_t index);
void guest_callptr3_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c); /* indirect cdecl call with three stack arguments */

uint32_t select_wide_slot_count_fae30(uint32_t sel, uint32_t cls, uint32_t divisor, uint32_t list);
uint32_t select_wide_slot_count_fb0d4(uint32_t sel, uint32_t cls, uint32_t divisor, uint32_t list);
uint32_t select_slot_count_by_variant_fb1a0(uint32_t sel, uint32_t cls, uint32_t variant, uint32_t divisor, uint32_t list);

void add_time_offset_b54d0(ef_addr32 hours, ef_addr32 minutes, ef_addr32 seconds, int32_t rate, uint32_t rate_code);
void refresh_current_object_598e8(void);
void guest_fn_5a2d0_x(void); /* 0x5a2d0 unknown, no arguments */
void guest_fn_5a220_x(void); /* 0x5a220 unknown, no arguments */
void guest_fn_5a468_x(void); /* 0x5a468 unknown, no arguments */
void guest_fn_5e87c_x(uint32_t a); /* 0x5e87c EAX */
void guest_fn_5c518_x(void); /* 0x5c518 unknown, no arguments */
void update_tactical_cursor_59fa4(void); /* 0x59fa4 */
void guest_fn_59998_x(void); /* 0x59998 unknown, no arguments */

void advance_object_vectors_a0174(ef_addr32 obj);
void step_demo_script_1a3cc(void);
void load_list_names_aa3dc(void);

void count_matching_tiles_d3844(ef_addr32 obj);
void update_grid_nodes_2a7f8(void);
uint32_t register_trace_block_d5e0c(ef_addr32 rec);

void add_direction_offset_cee88(ef_addr32 vec, uint32_t a, uint32_t b, int32_t k);
void set_clip_rect_c94f4(uint32_t colour, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1);
#ifdef __WATCOMC__
#pragma aux set_clip_rect_c94f4 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#endif
void prepare_shape_list_d2320(ef_addr32 obj);



void clip_rect_to_screen_e58a8(void);
void select_button_state_4f718(uint32_t idx, uint32_t mode);
void decode_run_literal_e330c(uint32_t fill, uint32_t dst, uint32_t count);

void teardown_once_106b1c(void);
void mark_matching_slots_35f04(void);
uint32_t start_trace_d5d18(uint32_t a);

void init_once_105230(void);
void set_slot_state_50b68(uint32_t index, uint32_t kind);
uint32_t point_in_triangle_cf960(ef_addr32 tri, int32_t px, int32_t py);
void transform_and_relate_9f710(int32_t a, uint32_t y, int32_t z, int32_t c);
void guest_fn_117ace_x(void); /* 0x117ace unknown, no arguments */
void guest_callptr3r_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c); /* indirect call: EAX/EDX/EBX register arguments */

void draw_glyph_7x7_e5cf0(int32_t x, int32_t y, int32_t glyph);

uint32_t rle_encode_d1924(ef_addr32 dst, ef_addr32 src);
ef_addr32 find_entry_in_range_5ee80(void);
void check_base_contact_9114(void);
void claim_ui_slot_801e4(int32_t index, uint32_t arg, uint32_t flag);

void draw_multiplayer_scoreboard_5795c(uint8_t paused);
void draw_shadowed_text_48c90(uint32_t color, int32_t x, int32_t y, ef_addr32 fmt, ...);
void read_pair_list_f314c(void);



void fill_rect_clipped_cec00(uint32_t color, int32_t x0, int32_t y0, int32_t x1, int32_t y1);
void draw_spatial_route_26424(uint32_t dim, uint32_t flags);

void insert_nearest_65570(ef_addr32 rec);

void write_string_table_e36bc(void);

void scan_triggers_3d950(void);
void bind_object_slot_6e74(uint32_t id);

uint32_t heading_to_current_object_66fc(void);
uint32_t lookup_plane_cell_7ae88(uint32_t mode, int32_t x, uint32_t y, int32_t z);
void guest_fn_84e3c_x(uint32_t a, uint32_t b, uint32_t c); /* 0x84e3c EAX/EDX/EBX */

uint8_t setup_line_query_28aa8(ef_addr32 a, ef_addr32 b, uint32_t kind);
uint8_t should_fire_weapon_28ed8(uint8_t weapon); /* 0x28ed8 AL -> AL, weapon_launch.c */
uint32_t find_entry_at_cursor_11014(ef_addr32 obj);

void build_offset_rings_5ae70(void);
uint32_t lookup_plane_cell_7af60(uint32_t mode, int32_t x, uint32_t y, int32_t z);
uint32_t open_numbered_log_9a544(void);
uint32_t hit_tile_shape_d0278(int16_t shape, int32_t x, int32_t y, int32_t z); /* 0xd0278 */

void set_record_state_14c5c(int32_t idx, uint32_t state);
void guest_fn_14d58_x(uint32_t a); /* 0x14d58 EAX */

void draw_text_font0_dd788(uint32_t colour, uint32_t x, uint32_t y, uint32_t str);
void draw_text_font6_dd370(uint32_t colour, uint32_t x, uint32_t y, uint32_t str);
void draw_text_upper_dd26c(uint32_t colour, uint32_t x, uint32_t y, uint32_t str);
void draw_text_by_font_a8578(int32_t x, int32_t y, uint32_t colour, uint32_t text);



ef_addr32 strcat_9ca57(ef_addr32 dst, ef_addr32 src); /* 0x9ca57 EAX/EDX */
void outp_117b0c(uint32_t port, uint32_t value);
uint32_t inp_9c430(uint32_t port);
ef_addr32 memcpy_dc832(ef_addr32 dst, ef_addr32 src, uint32_t count);
ef_addr32 getenv_9c858(ef_addr32 name);
void transpose_matrix3_d099c(ef_addr32 dst, ef_addr32 src);
void guest_outpw_x(uint32_t port, uint32_t value);
ef_addr32 configure_vesa_framebuffer_c3ae8(void);
#ifdef __WATCOMC__
#pragma aux configure_vesa_framebuffer_c3ae8 parm [] value [eax] modify exact [eax]
#endif
void guest_outp_x(uint32_t port, uint32_t value); /* OUT DX, AL */
uint32_t guest_inp_x(uint32_t port); /* IN AL, DX */
void keyboard_irq_fe61f(void); /* IRQ 1 handler body, native build only */

void wait_vsync_dc2e0(void);
uint32_t lseek_fa95f(uint32_t handle, uint32_t offset, uint32_t whence);
void intdos_2b0(uint32_t in, uint32_t out);
uint32_t dos_range_104840(uint32_t first, uint32_t last);
uint32_t dos_range_1048b4(uint32_t first, uint32_t last);
void guest_fn_1101e8_x(uint32_t a); /* 0x1101e8 EAX */
void guest_dos_intdos_x(uint32_t in, uint32_t out, uint32_t sregs); /* int 21h without storing the flags */

void run_page_text_9e508(int32_t page, uint32_t index);

int32_t sum_char_table_diff_bef2c(uint32_t a, uint32_t b, uint32_t obj);
void format_and_enter_eb2c0(ef_addr32 fmt, ...);
void copy_rows_eb174(uint32_t x, uint32_t y, uint32_t len, uint32_t count,
                     uint32_t step, uint32_t x0, uint32_t rows, uint32_t base);
ef_addr32 alloc_plane_priority_fb87c(uint32_t plane_class, uint32_t subclass,
                                    uint32_t variant);
#ifdef __WATCOMC__
#pragma aux alloc_plane_priority_fb87c parm routine [eax] [edx] [ebx] value [eax] modify exact [eax ebx edx]
#endif

void draw_cursor_ticks_5c9d4(uint32_t obj, uint32_t arg);
void load_record_file_ca200(uint32_t name);
void guest_fn_dec18_x(uint32_t a, uint32_t b, uint32_t c); /* 0xdec18 EAX/EDX/EBX */
uint32_t guest_callptr_eaxedx_ret_x(ef_addr32 fn, uint32_t a, uint32_t b); /* indirect call, arguments in EAX and EDX, result in EAX */

uint32_t find_node_b4db0(uint32_t head_a, uint32_t head_b, uint32_t kind, uint32_t param);

void try_take_target_89ac0(uint32_t obj);
uint8_t guest_fn_89b58_x(uint32_t obj); /* 0x89b58 EAX -> AL */

uint8_t check_data_file_e3b7c(uint32_t name);
void fill_diamond_e2ba0(uint32_t color, uint32_t x, uint32_t y, uint32_t size);
void fill_clipped_diamond_e2c40(uint32_t color, int32_t x, int32_t y, int32_t radius);

void draw_entry_boxes_e8484(int32_t key, uint32_t x, uint32_t y, uint32_t z);

void retire_unit_8d330(int32_t index);
void guest_fn_8ca24_x(uint32_t obj, int32_t value); /* 0x8ca24 EAX/EDX */

uint32_t pump_records_eab44(void);
void guest_fn_f9ee0_x(uint32_t a, uint32_t b); /* 0xf9ee0 2 stack, callee cleanup */
void guest_fn_10dfec_x(uint32_t a, uint32_t b); /* 0x10dfec 2 stack, callee cleanup */

void draw_clipped_text_e605c(uint32_t color, int32_t x, int32_t y, uint32_t str);
void guest_fn_e5f64_x(uint32_t x, uint32_t y, uint32_t code); /* 0xe5f64 EAX/EDX/EBX */

void reset_stream_block_106644(uint32_t p);

uint32_t remaining_share_7fc34(uint32_t scale, uint32_t index);
uint32_t write_status_lines_101ba8(void);
void update_remote_view_f2ac0(void);
void guest_fn_a7bd4_x(void); /* 0xa7bd4 */

void draw_clipped_text_e5db4(uint32_t color, int32_t x, int32_t y, uint32_t str);

int32_t classify_object_b4ee0(uint32_t obj);

void draw_prop_text_15a14(uint32_t color, int32_t x, int32_t y, uint32_t str);

void show_splash_c90e0(void);

void draw_planar_sprite_cdd18(uint32_t dst, uint32_t src, uint32_t xmin, uint32_t xmax, uint32_t ymin, uint32_t ymax);

void compute_view_corners_d8528(void);

int32_t dos_date_request_dde80(uint32_t value);

void set_unit_target_73734(int32_t a, int32_t b);

void update_group_flags_cb6fc(uint32_t head, uint32_t arg);
uint16_t guest_fn_cc1ec_x(uint32_t a, uint32_t b, uint32_t c); /* 0xcc1ec EAX/EDX/EBX -> AX */
uint16_t guest_fn_b0954_x(uint32_t a, uint32_t b, uint32_t c); /* 0xb0954 EAX/EDX/EBX -> AX */
void guest_fn_cc188_x(uint32_t a, uint32_t b, uint32_t c); /* 0xcc188 EAX/EDX/EBX */
void guest_fn_cc164_x(uint32_t a, uint32_t b, uint32_t c); /* 0xcc164 EAX/EDX/EBX */

void draw_entry_list_78848(void);

void insert_ordered_id_a48ac(uint32_t id, uint32_t after);

void compute_unit_distance_39cb4(uint32_t out, uint32_t out_pct);
uint8_t guest_fn_86968_x(uint32_t value, uint32_t out); /* 0x86968 EAX/EDX -> AL */

void accumulate_samples_a35bc(void);
void guest_fn_a3e50_x(uint32_t buf, uint32_t code, uint32_t len); /* 0xa3e50 EAX/EDX/EBX */

void rebuild_group_tables_49bdc(uint32_t p);

void draw_glyph_clipped_e5f64(int32_t x, int32_t y, uint32_t code);

void tally_roster_kinds_50658(void);

void reset_remote_cursor_f2b7c(void);

void compact_slots_3739c(int32_t unit);
uint32_t guest_fn_8ffe8_x(uint32_t id); /* 0x8ffe8 EAX -> EAX */

uint32_t map_key_to_command_8ae6c(uint32_t key);

void start_script_record_a060c(int32_t n);
void start_script_record_9fb00(int32_t n);
void guest_callptr4_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* indirect call: EAX/EDX/EBX/ECX register arguments */
void append_positioned_script_entry_160255(void); /* 0x160255 */

uint32_t make_route_record_fb954(uint32_t a, uint32_t b, uint32_t c);

void dispatch_pending_key_1a47c(void);
void guest_fn_11de0_x(uint32_t key); /* 0x11de0 EAX */

void find_letter_entry_11de0(uint32_t key);

void credit_hit_74480(int32_t a);

void blend_palette_757bc(int32_t t, uint32_t to, uint32_t from, uint32_t dest, uint32_t count, uint32_t start);

void register_ranges_111c90(void);

void randomize_pilot_779f4(uint32_t obj);

void step_animation_script_a207c(uint32_t obj, uint32_t other);

uint32_t pack_bit_planes_d19ec(uint32_t dst, uint32_t src);

void assign_roster_slot_740e4(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t slot);

void reset_settings_104580(void);
void guest_fn_110fd4_x(void); /* 0x110fd4 (tail jump) */

void init_video_mode_cdb20(void);
void guest_fn_fe710_s(uint32_t mode); /* 0xfe710 1 stack argument, callee cleanup */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_fe710_s parm routine [] modify [eax ebx ecx edx esi edi ebp]
#endif
void guest_fn_fc39c_s(uint32_t a, uint32_t b); /* 0xfc39c 2 stack arguments, callee cleanup */

void dump_page_header_9ab6c(uint32_t stream);

void init_roster_state_77a8(uint32_t n);
uint32_t guest_fn_7780_x(uint32_t count, uint32_t size); /* 0x7780 EAX/EDX -> EAX */

uint32_t traced_lookup_102028(uint32_t p1, uint32_t p2);
uint32_t guest_fn_103f04_x(uint32_t a, uint32_t b); /* 0x103f04 cdecl, 2 stack arguments */
uint32_t read_ini_103f04(ef_addr32 ini, ef_addr32 filename);
int32_t segment_may_hit_rect_fe730(int32_t by, int32_t bx, int32_t ay, int32_t ax);
int32_t init_sequence_113d10(ef_addr32 seq, ef_addr32 file, int32_t number);
uint32_t guest_callptr3_ret_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c); /* indirect cdecl call with three stack arguments and a result */

void draw_tactical_header_3b58(void);
void draw_aid_filter_banner_3ea8(void); /* 0x3ea8 */
void run_flight_menu_19a80(void); /* 0x19a80 */
void guest_fn_a4342_va(ef_addr32 dest, ef_addr32 format, ...); /* 0xa4342 cdecl, variadic */

void update_view_stages_45574(uint32_t a, uint32_t s, uint32_t b);


void guest_fn_433fc_x(uint32_t a, uint32_t b); /* 0x433fc EAX/EDX */
void guest_fn_4357c_x(uint32_t a, uint32_t b); /* 0x4357c EAX/EDX */
void guest_fn_436dc_x(uint32_t a, uint32_t b); /* 0x436dc EAX/EDX */
void guest_fn_43b14_x(uint32_t a, uint32_t b); /* 0x43b14 EAX/EDX */
void guest_fn_43c84_x(uint32_t a, uint32_t b); /* 0x43c84 EAX/EDX */
void guest_fn_43df4_x(uint32_t a, uint32_t b); /* 0x43df4 EAX/EDX */
void guest_fn_43f48_x(uint32_t a, uint32_t b); /* 0x43f48 EAX/EDX */
void guest_fn_441fc_x(uint32_t a, uint32_t b); /* 0x441fc EAX/EDX */
void guest_fn_443fc_x(uint32_t a, uint32_t b); /* 0x443fc EAX/EDX */
void draw_air_icons_443fc(ef_addr32 view, ef_addr32 list);
void guest_fn_447ec_x(uint32_t a, uint32_t b); /* 0x447ec EAX/EDX */
void guest_fn_4496c_x(uint32_t a, uint32_t b); /* 0x4496c EAX/EDX */
void guest_fn_44aec_x(uint32_t a, uint32_t b); /* 0x44aec EAX/EDX */
void guest_fn_44c68_x(uint32_t a, uint32_t b); /* 0x44c68 EAX/EDX */
void guest_fn_44de8_x(uint32_t a, uint32_t b); /* 0x44de8 EAX/EDX */
void guest_fn_44f68_x(uint32_t a, uint32_t b); /* 0x44f68 EAX/EDX */
void guest_fn_450f4_x(uint32_t a, uint32_t b); /* 0x450f4 EAX/EDX */
void guest_fn_45274_x(uint32_t a, uint32_t b); /* 0x45274 EAX/EDX */
void guest_fn_453f4_x(uint32_t a, uint32_t b); /* 0x453f4 EAX/EDX */

void redraw_item_a5ef8(uint32_t id);
uint8_t guest_fn_e5870_x(uint32_t record); /* 0xe5870 EAX -> AL */
void guest_fn_a5b70_x(uint32_t record); /* 0xa5b70 EAX */
void guest_fn_a5ca4_x(uint32_t record); /* 0xa5ca4 EAX */

void draw_mission_clock_78e1c(void);

void advance_follow_slot_3a148(int32_t a);
uint8_t guest_fn_3a268_x(uint32_t v); /* 0x3a268 EAX -> AL */
void guest_fn_39edc_x(uint32_t a, uint32_t v); /* 0x39edc EAX/EDX */
void update_external_track_3a000(int16_t unit, int16_t node); /* 0x3a000 AX/DX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux update_external_track_3a000 modify [eax edx]
#endif

void add_recent_file_ac2e4(uint32_t name, uint32_t flag);

void tick_broadcast_ring_56318(void);
void guest_fn_a3f74_x(uint32_t a, uint32_t b); /* 0xa3f74 EAX/EDX */

uint8_t find_nearest_target_89698(uint32_t obj);
uint8_t guest_fn_906b4_x(uint32_t v); /* 0x906b4 EAX -> AL */
uint8_t guest_fn_89060_x(uint32_t obj, uint32_t unit); /* 0x89060 EAX/EDX -> AL */

uint32_t open_resource_9ccb8(uint32_t name);
uint32_t guest_fn_ebb58_x(uint32_t name, uint32_t archive); /* 0xebb58 EAX/EDX */
void guest_fn_a7ac8_x(uint32_t handle, uint32_t offset); /* 0xa7ac8 2 stack arguments, callee cleanup */

uint32_t count_typed_nodes_b0b00(uint32_t kind, uint32_t head, uint32_t arg);
uint32_t guest_fn_bfcd8_x(uint32_t node, uint32_t arg); /* 0xbfcd8 EAX/EDX -> EAX */

void skip_to_section_f3a1c(uint32_t name);

void load_object_geometry_a6808(uint32_t rec);

void fill_selection_dialog_4db60(void);

void nudge_view_orientation_91df4(void);
void nudge_camera_plus_1c6e0(void); /* 0x1c6e0 */
void nudge_camera_minus_1c704(void); /* 0x1c704 */
void nudge_scene_plus_1c728(void); /* 0x1c728 */
void nudge_scene_minus_1c74c(void); /* 0x1c74c */
void refresh_mode_button_18d08(void); /* 0x18d08 */

void serial_interrupt_117bfc(uint32_t rec);
void guest_fn_117b18_x(uint32_t rec); /* 0x117b18 EAX */

void format_event_message_57820(uint32_t rec);

void update_camera_position_319ac(void);

void bind_unit_entry_76b80(uint32_t id);

void advance_playlist_a94e4(uint32_t list);



void sort_nodes_by_order_e6848(uint32_t order, uint32_t count, uint32_t head_ptr, uint32_t key);

void draw_table_sprite_cde00(uint32_t y, uint32_t x, uint32_t idx, uint32_t table);

uint32_t assign_unit_object_6abac(uint32_t id, uint32_t k);

void install_render_table_e1570(void);

void run_top_script_f4a88(void);

uint32_t check_position_hit_777f4(uint32_t pos);
void guest_fn_106b0_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0x106b0 EAX/EDX/EBX/ECX + 1 stack, ret 4 */

void latch_control_bits_84788(uint32_t rec);

void draw_map_markers_436dc(uint32_t head, uint32_t list);



void start_sample_d7158(uint32_t chan, uint32_t pan, uint32_t rec, uint32_t vol);

void projectile_ground_test_1df90(uint32_t rec);
void record_ground_result_110ec(int16_t outcome, int16_t damage); /* 0x110ec AX/DX, combat_result.c */
void record_node_result_10a9c(int16_t node_index, int16_t outcome, int16_t damage); /* 0x10a9c AX/DX/BX, combat_result.c */



void draw_map_markers_4357c(uint32_t head, uint32_t list);

void init_event_record_bb324(uint32_t rec, uint32_t kind, uint32_t arg);

uint32_t get_video_mode_fe700(void);
void set_patch_dword_a45e4(uint32_t value);

void reset_marker_1111ca(void);
void check_marker_1111b1(void);
uint32_t largest_free_block_eb2a8(void);
void set_rm_vector_111142(uint32_t num, uint32_t value);
void poll_serial_dff4c(void);
void receive_serial_dfac8(void); /* 0xdfac8, serial_receive.c */

void send_keyboard_byte_cd3c0(uint32_t value);
void set_keyboard_leds_cd414(uint32_t mask);
uint32_t read_console_char_11d63f(void);

uint32_t is_device_handle_1101be(uint32_t handle);
uint32_t delete_file_fe541(uint32_t name);
uint32_t dos_read_10f0e8(uint32_t handle, uint32_t buffer, uint32_t count);
uint32_t set_and_check_video_mode_fe710(uint32_t mode);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux dos_alloc_eb288 parm caller [] value [eax] modify [eax ecx edx]
#endif
uint32_t dos_alloc_eb288(uint32_t paragraphs);
void copy_dta_out_ded1a(uint32_t u0, uint32_t dst);
void copy_dta_in_ded3d(uint32_t u0, uint32_t src);

uint32_t strnlen_far_ed542(uint32_t offset, uint32_t seg, uint32_t max);

void divmod_store_ea49a(int32_t dividend, int32_t divisor, ef_addr32 result);
void put_pixel_fedcc(uint32_t row, uint32_t x, uint32_t colour);

void put_block2_feddc(uint32_t row, uint32_t x, uint32_t colour);
void shift_triples_c59b7(ef_addr32 src, ef_addr32 dst, uint32_t shift);

void divide_table_entries_c5409(uint32_t div, uint32_t index);
void multiply_table_entries_c5441(uint32_t mul, uint32_t index);

uint32_t fetch_scaled_value_c54ef(uint32_t index);

void select_shade_table_c47e0(uint32_t index);

void load_vertices_c48dc(ef_addr32 src, uint32_t count);

/* Renderer stream entry points, all with one original stack argument and
 * RET 4. A future splice shim supplies the actual saved ESP (the word in
 * guest RAM at 0x159064); this remains a draft, not a drop-in guest ABI. */
uint32_t renderer_stream_saved_esp(void);
void guest_fn_c48dc(ef_addr32 src, uint32_t count); /* original 0xc48dc: ESI source, ECX count */
void guest_fn_d2500(ef_addr32 list, uint32_t count); /* original polygon builders: ESI index list, ECX count */
void guest_fn_d2584(ef_addr32 list, uint32_t count);
void guest_fn_d2634(ef_addr32 list, uint32_t count);
void guest_fn_d2704(ef_addr32 list, uint32_t count);
void guest_fn_d2a7c(ef_addr32 list, uint32_t count);
void guest_fn_d2d7c(ef_addr32 list, uint32_t count);
void render_colour_stream_c49c4(ef_addr32 stream);
void render_texture_stream_c4a50(ef_addr32 stream);
void render_texture_stream_c4aeb(ef_addr32 stream);
void render_texture_stream_c4b95(ef_addr32 stream);
void render_texture_stream_c4c30(ef_addr32 stream);
void render_index_stream_c4ccb(ef_addr32 stream);
void render_index_stream_c4d43(ef_addr32 stream);
uint32_t load_scenery_stream_7ab00(ef_addr32 filename);
void layout_window_scrollbars_a5764(ef_addr32 window);
void draw_flight_diagnostics_401ac(int16_t index, int16_t x, int16_t y);
void draw_ewr_coverage_4c120(ef_addr32 groups, ef_addr32 list);
void draw_map_cursor_4161c(uint32_t color, int16_t index, uint8_t label, int16_t next_y,
                          uint32_t next_x);
void draw_map_marker_outline_4110c(uint32_t shape, int16_t marker, int16_t y, int16_t x,
                                 int16_t fallback_count, uint32_t angle);
void draw_scaled_outline_c9a98(uint32_t color, uint32_t first_y, uint32_t first_x,
                              uint32_t second_y, uint32_t second_x);
void draw_centered_outline_c9cac(uint32_t color, uint32_t center_y, uint32_t center_x,
                                uint32_t height, uint32_t width);
void draw_indexed_arc_c9734(uint32_t index, uint32_t y, uint32_t x, uint32_t start,
                           uint32_t end, uint32_t y_radius, uint32_t x_radius);

double box_shape_ratio_11afb4(uint32_t box);

uint32_t project_point_pair_c737c(ef_addr32 p1, ef_addr32 p2, ef_addr32 dst); /* 0xc737c */

void update_counter_widget_4e7b8(uint32_t show);

uint32_t dos_alloc_block_1047e4(uint32_t paragraphs, uint32_t blocks_out, uint32_t segment_out, uint32_t error_out);

void blit_masked_cd82c(uint32_t y, uint32_t x, uint32_t height, uint32_t width,
                       uint32_t src_y, uint32_t src_x, uint32_t src);

uint32_t report_formatted_e8784(ef_addr32 fmt, ...);
void guest_callptr4c_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* indirect cdecl call with four stack arguments, caller cleanup */

void push_message_entry_56268(ef_addr32 src);

void u64_to_digits_10e2f5(ef_addr32 value_ptr, ef_addr32 buf, uint32_t n);

uint32_t bsearch_10d9e3(uint32_t key, uint32_t base, uint32_t n, uint32_t size, uint32_t cmp);
void set_scale_pair_c486c(uint32_t value);
void guest_set_scale_pair_x(uint32_t value); /* 0xc486c, one callee-cleaned stack argument */

void unpack_settings_3519c(ef_addr32 src);



void poll_modem_status_df738(void);
void transmit_serial_df7b4(void); /* 0xdf7b4, serial_transmit.c */

void select_animation_11458c(uint32_t rec, uint32_t key);

void reposition_camera_31774(void);
void serial_status_dfeb8(void);

void send_command_packet_55f54(uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                               uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3,
                               uint32_t s4, uint32_t s5, uint32_t s6);

void draw_count_icon_4d24c(uint32_t x, uint32_t y, uint32_t rec, uint32_t count);

uint32_t reserve_entries_81394(uint32_t unused, uint32_t list, uint32_t sum);

void init_weapon_slots_8ca24(uint32_t rec, uint32_t index);

void open_stream_369fc(uint32_t name, uint32_t mode);



uint32_t print_matching_records_b2758(uint32_t x, uint32_t y, uint32_t max, uint32_t head_ptr, uint32_t out);

void build_render_object_d2584(ef_addr32 list, uint32_t count);

void load_text_file_510d0(void);

void draw_label_entries_150d4(void);

void setup_external_view_95704(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e);

void draw_icon_1e6f0(uint32_t color, uint32_t shadow, uint32_t idx, uint32_t kind, uint32_t x, uint32_t y);
void draw_stores_page_1e7c0(int16_t index); /* 0x1e7c0, stores_page.c */

uint32_t fopen_core_bc287(uint32_t name, uint32_t mode, uint32_t file, uint32_t share);



int32_t find_icon_at_4dee0(uint32_t x, uint32_t y);

int32_t setup_edge_step_1014a4(uint32_t out, uint32_t step, uint32_t p0, uint32_t p1);

void project_vertices_fc8cc(uint32_t count, uint32_t list);

void build_textured_object_d2634(ef_addr32 list, uint32_t count);
ef_addr32 build_atlas_textured_object_d2a7c(ef_addr32 list, uint32_t count);

void add_dirty_rect_e51c4(uint32_t a, uint32_t c, uint32_t b, uint32_t d, uint32_t add);

void find_lowest_rank_a38f8(void);

void assign_table_slot_8fe4(uint32_t index, uint32_t table);

void build_rotation_words_dc43e(uint32_t ebx, uint32_t esi, uint32_t edi);

void format_fixed_ed5ea(uint32_t buf, int32_t value, uint32_t fmt);

double eval_binary_record_10e4dd(uint32_t flags, uint32_t a, uint32_t b);

uint32_t find_nearest_object_2c454(uint32_t pos, uint32_t id, uint32_t side, uint32_t type);

uint8_t open_resource_file_e378c(uint32_t name);

void normalise_angles_6bca8(void);

void build_unit_name_7548c(uint32_t dest, uint32_t index);

uint32_t store_scaled_vectors_7b08c(uint32_t a, uint32_t b);

void update_stock_e6d78(void);

uint32_t apply_default_record_1132b8(uint32_t obj, uint32_t rec);

void scan_nodes_near_unit_18a68(void);

void load_dataset_files_c8e58(void);

void open_named_data_a81e4(uint32_t name, uint32_t src);

void draw_effect_records_80c3c(void);

void prepare_briefing_file_35cfc(void);

void update_proximity_39874(uint32_t x, uint32_t y, uint32_t z);

void draw_nearby_entries_87fe4(void);

void setup_viewport_window_76620(void);

uint32_t register_resource_9dcf8(uint32_t name, uint32_t text);

void append_table_entry_16018a(void);
void guest_fn_c565e_x(uint32_t esi); /* 0xc565e ESI = slot index */
void guest_fn_c552e_x(uint32_t esi); /* 0xc552e ESI = slot index */

double scale_by_table_ebee4(double x, int32_t n);
void compute_turn_rate_6eaf4(double arg);

double estimate_coefficient_6c1f0(double x);

uint32_t strstr_e7d27(uint32_t hay, uint32_t needle);

void fill_span_d4510(void);

uint32_t dos_get_time_f10ca(uint32_t tm);

uint32_t build_ramp_table_e7ea4(int32_t lo, int32_t hi);

uint32_t read_hires_timer_fe560(void);

uint8_t store_inverse_ratio_d6cac(uint32_t out);

void matrix_multiply_d08fc(uint32_t out, uint32_t a, uint32_t b);

void normalise_globals_109a80(void);

void draw_dithered_span_d4430(void);

uint32_t extended_to_float_f0034(uint32_t ptr);

uint32_t double_bits_to_float_118b10(uint32_t lo, uint32_t hi);
void draw_shaded_span_d44b0(void);

uint32_t project_if_outside_c46f8(uint32_t margin, uint32_t rec);

void send_guarded_message_103e0c(uint32_t obj);

uint32_t checksum_bytes_10dc1d(uint32_t p, uint32_t count);
void swap_buffers_ded60(uint32_t a, uint32_t b, uint32_t count);

void build_row_table_fc39c(uint32_t count, uint32_t step);
uint32_t handler_address_117dd8(uint32_t index);

uint32_t project_relative_point_c89cc(uint32_t src, uint32_t out, uint32_t dst);
uint32_t project_offset_point_c89f4(uint32_t src, uint32_t out, uint32_t dst);
uint32_t checksum_bytes_fa2e4(uint32_t p, uint32_t count);

void set_params_and_run_c4654(uint32_t a, uint32_t b, uint32_t c);
void guest_fn_e7a7c_x(void); /* 0xe7a7c */

#if defined(__WATCOMC__)
/* Register-only guest entry: EAX margin, ESI/EDI/EBP coordinates, CF output. */
uint32_t view_volume_half_c473c(void);
#pragma aux view_volume_half_c473c parm [] value [eax] modify exact [eax ebx ecx edx esi edi ebp]
#else
uint32_t view_volume_half_c473c(uint32_t margin, uint32_t x, uint32_t y, uint32_t z);
#endif
void split_words_10e08d(uint32_t src, uint32_t dst, uint32_t count);

void set_object_target_26670(uint32_t index, uint32_t x, uint32_t y, uint32_t z);

uint32_t alloc_zeroed_cc6c0(uint32_t size, uint32_t fmt, ...);

void flush_pending_slots_112808(uint32_t obj);

void read_script_line_f4640(void);

void load_resource_list_d5f0c(uint32_t list);

void setup_camera_955c0(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0);

void load_fixed_files_c8f38(void);

void show_preview_picture_41314(uint32_t name);

void start_timer_service_e28e8(void);

void assign_group_slots_49fd4(uint32_t p);

void insert_midpoint_4e5bc(void);

void advance_position_cef3c(uint32_t v, uint32_t ang, uint32_t scale);
void draw_line_double_step_cf050(int32_t y0, int32_t x0, int32_t y1, int32_t x1, uint8_t color); /* 0xcf050 EAX/EDX/EBX/ECX + 1 stack, ret 4 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux draw_line_double_step_cf050 parm routine [eax] [edx] [ebx] [ecx]
#endif
void hit_unit_with_round_8e940(int16_t index, ef_addr32 round, int32_t y, int32_t z, int32_t x); /* 0x8e940 AX/EDX/EBX/ECX + 1 stack, ret 4, round_damage.c */
#ifdef __WATCOMC__
#pragma aux hit_unit_with_round_8e940 parm routine [eax] [edx] [ebx] [ecx] modify exact [eax ebx ecx edx]
#endif
void resolve_flight_strike_16588(uint32_t flight, uint8_t quiet); /* 0x16588 EAX/DL, flight_strike.c */
void resolve_waypoint_strike_161d4(uint32_t flight, uint8_t quiet); /* 0x161d4 EAX/DL, flight_strike.c */
void resolve_ground_engagement_15b7c(uint32_t flight, uint8_t quiet); /* 0x15b7c EAX/DL, flight_strike.c */
void build_random_route_slots_b7d4c(ef_addr32 mission, ef_addr32 owner, ef_addr32 target, int16_t kind, uint32_t value); /* 0xb7d4c EAX/EDX/EBX/CX + 1 stack, ret 4, route_slots.c */
#ifdef __WATCOMC__
#pragma aux build_random_route_slots_b7d4c parm routine [eax] [edx] [ebx] [ecx] modify exact [eax ebx ecx edx]
#endif
void build_ferry_route_slots_b80ac(ef_addr32 mission, ef_addr32 owner, ef_addr32 target, int16_t kind,
		uint32_t value, ef_addr32 records, ef_addr32 head); /* 0xb80ac, ret 0xc */
#ifdef __WATCOMC__
#pragma aux build_ferry_route_slots_b80ac parm routine [eax] [edx] [ebx] [ecx] modify exact [eax ebx ecx edx]
#endif
void draw_line_cf3a4(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color); /* 0xcf3a4 EAX/EDX/EBX/ECX + 1 stack, ret 4 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux draw_line_cf3a4 parm routine [eax] [edx] [ebx] [ecx]
#endif
void advance_projectile_8de9c(int32_t id);

void draw_displaced_span_ffe78(void);

void build_render_list_d2500(uint32_t list, uint32_t count);
void build_render_list_d2704(uint32_t list, uint32_t count);

void build_render_list_d2c84(uint32_t list, uint32_t count);
void build_render_list_d2d7c(uint32_t list, uint32_t count);

void advance_view_queue_91c98(void);

void queue_message_47764(uint32_t di, uint32_t si, uint32_t ebx, uint32_t ecx, uint32_t s0);

void refresh_list_widget_348e4(void);
void guest_fn_a7588_x(ef_addr32 a, ef_addr32 b); /* 0xa7588 EAX/EDX */

void draw_table_sprite_440f4(uint32_t sel, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t esi_in, uint32_t s0, uint32_t s1);

uint32_t next_list_token_8b6e0(uint32_t mode, uint32_t prefix, uint32_t out);

void redraw_widget_a60a8(uint32_t obj);
uint32_t guest_fn_e588c_ret_x(ef_addr32 record); /* 0xe588c EAX -> EAX */

void draw_heading_marker_5de14(uint32_t x, uint32_t y, uint32_t size, uint32_t obj);



void update_item_dialog_34298(void);

uint32_t find_data_size_c3364(ef_addr32 buf, ef_addr32 name);

void layout_slot_widgets_c768(uint32_t index);

void load_pattern_file_e4010(uint32_t name);
void load_setup_supershape_e3eec(ef_addr32 line);
uint32_t preload_supershapes_e3ef8(ef_addr32 line);
/* GUI definition counting pass (gui_definition_count.c). */
void count_gui_window_f5fb0(void);
void store_gui_routine0_f5ffc(void);
void store_gui_routine1_f6024(void);
void store_gui_routine2_f604c(void);
void count_gui_entry_f6074(void);
void count_gui_title_f607c(void);
void count_gui_text_f60a8(void);
void count_gui_submenu_f60cc(void);
void count_gui_scroll_f60f0(void);
void report_gui_stray_parameter_f60fc(void);
void report_gui_counts_a6a90(void);
/* GUI definition main pass (gui_definition_read.c). */
void report_gui_window_parameter_f614c(void);
void report_gui_late_position_f6174(void);
void reset_gui_icon_defaults_a7754(void);
void prepare_gui_icon_defaults_a7794(void);
void copy_gui_icon_defaults_a786c(ef_addr32 icon);
void reset_gui_icon_template_a6ab4(void);
void resolve_gui_icon_sprites_a6b04(ef_addr32 icon);
ef_addr32 append_gui_icon_a6b28(ef_addr32 window);
void define_gui_window_a61ec(void);
void define_gui_menu_a63a0(void);
void define_gui_icon_a7604(void);
void set_gui_xpos_f61a8(void);
void set_gui_ypos_f61f0(void);
void set_gui_xsize_f623c(void);
void set_gui_ysize_f6324(void);
void set_gui_work_xsize_f62c8(void);
void set_gui_work_ysize_f63b0(void);
void set_gui_background_f640c(void);
void set_gui_selected_background_f653c(void);
void set_gui_box_f6620(void);
void set_gui_selected_box_f6718(void);
void set_gui_line_width_f6804(void);
void set_gui_text_f6868(void);
void set_gui_off_sprite_f68e4(void);
void set_gui_on_sprite_f6904(void);
void size_gui_system_icon_f6dbc(ef_addr32 icon);
void style_gui_system_icon_f6dd0(ef_addr32 icon);
void define_gui_title_f6924(void);
void define_gui_close_f6af4(void);
void define_gui_back_f6bcc(void);
void define_gui_fullsize_f6c68(void);
void define_gui_resize_f6d14(void);
void define_gui_yscroll_f6e34(void);
void define_gui_xscroll_f70a4(void);
void set_gui_offscreen_f7314(void);
void set_gui_no_overlap_f7330(void);
void set_gui_moveable_f734c(void);
void set_gui_open_f7368(void);
void set_gui_3d_f7384(void);
void set_gui_no_jump_f73a0(void);
void set_gui_jump_to_front_f73c0(void);
void set_gui_style_f73f0(void);
void place_gui_in_front_f7424(void);
void merge_gui_select_mask_f74b4(void);
void merge_gui_toggle_mask_f757c(void);
void merge_gui_close_mask_f79f0(void);
void set_gui_routine_f7658(void);
void clear_gui_routine_f7694(void);
void set_gui_redraw_routine_f76b0(void);
void set_gui_update_routine_f76d8(void);
void set_gui_open_routine_f7700(void);
void set_gui_close_routine_f7728(void);
uint32_t find_gui_window_number_a4600(ef_addr32 name);
void set_gui_open_windows_f7750(void);
void set_gui_close_windows_f7864(void);
void set_gui_esg_f7a30(void);
void set_gui_selected_f7a84(void);
void set_gui_disabled_f7aa0(void);
void set_gui_enabled_f7ac4(void);
void set_gui_data_f7b5c(void);
void queue_gui_include_f7cb8(void);
void set_gui_task_f7d14(void);
void set_gui_editable_f7d84(void);
void set_gui_text_length_f7e88(void);
void clear_gui_editable_f7f4c(void);
void clear_gui_text_length_f7f70(void);
void set_gui_text_position_f7f8c(void);
void set_gui_return_value_f8094(void);
void set_gui_see_bits_drawn_f80bc(void);
void set_gui_redraw_every_cycle_f80c4(void);
void set_gui_key_f7bc8(void);
void set_gui_shift_key_f7ca4(void);
void set_gui_help_abd2c(void);
/* GUI picture keys (gui_picture_options.c). */
void set_gui_palette_name_c8e44(void);
void set_gui_flic_fade_in_c909c(void);
void set_gui_flic_fade_out_c90a4(void);
void fade_gui_screen_out_c90ac(void);
void set_gui_picture_fade_in_c90b8(void);
void set_gui_picture_name_c90cc(void);
void fill_button_widgets_4f7d0(void);

void read_selector_ab174(uint32_t handle);

void poll_mouse_ddae0(void);
void log_message_ea50c(uint32_t fmt, ...);

void refresh_button_dialog_4f8a8(void);

void show_splash_picture_f41dc(uint32_t name);

void copy_last_token_abe44(ef_addr32 str);
uint32_t extended_to_int_eff04(ef_addr32 p);

uint32_t compare_extended_efb16(ef_addr32 a, ef_addr32 b);

void offset_vector_by_angles_ceda0(ef_addr32 vec, ef_addr32 ang, uint32_t scale);

void build_mode_label_326d8(void);

void fetch_entry_pair_84e3c(ef_addr32 out, uint32_t unit, uint32_t sub);

void queue_record_entry_9f850(uint32_t index);

void handle_event_record_a348c(uint32_t index);

uint32_t run_choice_prompt_7a194(void);

void send_mouse_requests_de3b4(uint32_t start);

void draw_framed_panel_38be8(uint32_t id, uint32_t y, uint32_t x);

void load_colour_table_107310(void);
void release_locked_ranges_114ad8(void);

void close_widget_a4b80(uint32_t id);

uint32_t pick_roster_slot_7bc0(uint32_t unit, uint32_t group);

void count_side_tallies_9b668(void);

uint32_t find_paired_node_b49b4(ef_addr32 a, ef_addr32 b, uint32_t group, ef_addr32 list);

void uncount_side_tallies_9b780(void);

void claim_idle_nodes_be208(uint32_t owner, uint32_t target, uint32_t value, ef_addr32 rec, ef_addr32 headptr);

void refresh_node_blocks_caea0(ef_addr32 headptr, ef_addr32 table, uint32_t count);

void apply_pending_notices_6563c(void);

void decode_column_sprite_110a08(ef_addr32 src, ef_addr32 dst, uint32_t stride);

void draw_shadow_box_f3904(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);

void draw_arc_fe380(uint32_t colour, uint32_t cy, uint32_t cx, uint32_t lo, uint32_t hi, uint32_t radius);

void fill_dialog_labels_4cff4(void);

void draw_arc_by_length_fe49c(uint32_t colour, uint32_t cy, uint32_t cx, uint32_t lo, uint32_t hi, uint32_t radius);

void update_notice_list_654b8(void);

void refresh_status_widgets_d550(void);

int32_t atan2_fixed_11f368(int32_t a, int32_t b);

uint32_t start_stream_ebb58(uint32_t key, ef_addr32 obj);

void select_mode_byte_9338(uint32_t kind);

uint32_t start_voice_sample_d72b4(uint32_t idx, ef_addr32 obj, uint32_t size);

ef_addr32 create_slot_record_fc0ec(uint32_t a, uint32_t b);

void build_glyph_runs_e17f8(void);

uint32_t find_object_near_90940(ef_addr32 pos);

void refresh_unit_roster_76e2c(uint32_t a, uint32_t b);

void poll_pointer_device_ac854(void);

void draw_outline_5af50(uint32_t n);

ef_addr32 find_group_node_b4aec(ef_addr32 a, ef_addr32 b, uint32_t group, ef_addr32 list);

void open_resource_by_name_ad440(ef_addr32 name, ef_addr32 out);
uint32_t write_page_record_a1d50(void);
void select_page_a1d00(uint32_t id);

uint32_t mktime_f118d(ef_addr32 tm);
uint32_t get_time_seconds_a4574(ef_addr32 out);
void initialize_time_zone_10eda1(void); /* 0x10eda1 */
void guest_fn_10e97f_x(ef_addr32 tm); /* 0x10e97f EAX */
uint32_t guest_fn_f118d_x(ef_addr32 tm); /* 0xf118d EAX -> EAX */



void queue_grid_node_2a8ac(uint32_t s0, ef_addr32 s1);

void rebuild_page_c868(void);
uint32_t gpwRedrawRoute(ef_addr32 widget); /* 0xcccc EAX */
void guest_fn_cccc_x(ef_addr32 w); /* 0xcccc EAX */

void apply_order_record_56890(ef_addr32 rec);
void guest_fn_10a9c_x(int32_t a, int32_t b, int32_t c); /* 0x10a9c EAX/EDX/EBX */

void define_text_slot_e3e50(ef_addr32 text);

void recompute_bounds_31d7c(void);
void guest_fn_324b0_x(ef_addr32 a, ef_addr32 b, ef_addr32 c, ef_addr32 out); /* 0x324b0 EAX/EDX/EBX/ECX */

uint32_t fseek_f2183(ef_addr32 stream, uint32_t offset, uint32_t whence);

void draw_widget_a5b70(ef_addr32 w);

uint32_t expand_placeholders_a80b0(ef_addr32 text);

void send_packets_3617c(uint32_t total, uint32_t flag);

uint32_t init_sound_driver_d6e58(void);

uint32_t get_realmode_vector_111118(uint32_t intno);
void register_locked_ranges_117ace(void);

uint32_t close_handle_fa9a0(uint32_t handle);
void set_timer_divisor_110f0c(uint32_t divisor);

void send_serial_text_e10a0(ef_addr32 text);

void init_serial_port_e0930(void);
ef_addr32 localtime_1100d2(ef_addr32 timep, ef_addr32 tm);
uint32_t guest_fn_10e97f_ret_x(ef_addr32 tm); /* 0x10e97f EAX -> EAX */

void set_serial_divisor_e06ac(void);
void push_ring_record_8fbc8(ef_addr32 src);

void dump_list_b2d04(ef_addr32 list, uint32_t e, uint32_t file, ef_addr32 fmt, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3);
uint16_t guest_fn_bc5d0_x(ef_addr32 obj); /* 0xbc5d0 EAX -> AX */
void dump_mission_node_b2b00(ef_addr32 node, uint32_t pilot_list, uint32_t out); /* 0xb2b00 EAX/EDX/EBX, mission_node_dump.c */

void rescale_dialog_widgets_35de0(double scale);







void finish_trace_c594(void);
void guest_fn_b3084_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6); /* 0xb3084 EAX/EDX/EBX/ECX, ret 0x1c */

void rebuild_angle_record_942cc(void);

void rebuild_angle_record_rev_94370(void);

uint32_t within_range_16b0c(uint32_t a, uint32_t b);



void try_engagement_168d8(uint32_t a, uint32_t b, uint32_t skip);
void guest_fn_16c7c_x(uint32_t record); /* 0x16c7c EAX */
void guest_fn_16e60_x(uint32_t a, uint32_t b); /* 0x16e60 EAX/EDX */
void resolve_flight_duel_16e60(uint32_t a, uint32_t b); /* 0x16e60 EAX/EDX, flight_duel.c */


void guest_fn_16c7c_x(uint32_t record); /* 0x16c7c EAX */
void guest_fn_16e60_x(uint32_t a, uint32_t b); /* 0x16e60 EAX/EDX */

void clear_missile_slots_16c7c(uint32_t a);
void guest_fn_56f0c_x(int32_t unit, uint32_t index); /* 0x56f0c EAX/EDX */

void update_target_2631c(uint32_t flag);
void place_dummy_plane_73084(ef_addr32 source); /* 0x73084 */
void guest_fn_2479c_x(int32_t a, int32_t b, uint32_t c); /* 0x2479c EAX/EDX/EBX */
uint8_t register_view_target_2479c(int32_t source, int32_t target, uint32_t mode); /* 0x2479c AX/DX/BL, AL 0 when an object is missing, target_geometry.c */
double weapon_effective_range_28b80(int16_t unit, int16_t weapon); /* 0x28b80 AX/DX -> ST0, weapon_reach.c */
int32_t query_projected_object_position(int16_t kind, ef_addr32 out, int16_t steps); /* 0x86f7c AX/EDX/BX -> EAX, probe_path.c */
uint8_t project_gun_impact_86968(int32_t range_squared, ef_addr32 out); /* 0x86968 EAX/EDX -> AL, probe_impact.c */
void update_round_impacts_888cc(void); /* 0x888cc, round_impacts.c */
void guest_fn_24f94_x(void); /* 0x24f94 */
double guest_fn_6a5f0_x(int32_t a, int32_t b); /* 0x6a5f0 EAX/EDX -> ST0 */
void guest_fn_2541c_x(int32_t a, uint32_t b); /* 0x2541c EAX/EDX */
void guest_fn_2611c_x(int32_t a); /* 0x2611c EAX */
void guest_fn_24f24_x(void); /* 0x24f24 */
void guest_fn_24c40_x(int32_t a); /* 0x24c40 EAX */

void draw_circle_scaled_c9680(uint32_t colour, uint32_t d, uint32_t b, uint32_t r);

void report_bad_record_d68(ef_addr32 p);
uint32_t guest_fn_d08_x(uint32_t a); /* 0xd08 EAX -> EAX */
void guest_callptr26_x(ef_addr32 fn, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14, uint32_t a15, uint32_t a16, uint32_t a17, uint32_t a18, uint32_t a19, uint32_t a20, uint32_t a21, uint32_t a22, uint32_t a23, uint32_t a24, uint32_t a25); /* indirect cdecl call with 26 stack arguments, caller cleanup */



void parse_path_setting_e3f00(ef_addr32 text);



void pack_settings_record_35c08(void);

void follow_target_6be28(void);
uint8_t guest_fn_6ae30_x(int32_t a); /* 0x6ae30 EAX -> AL */
void update_indexed_projection_globals(int16_t index, ef_addr32 point); /* 0x2461c AX/EDX, object_bearing.c */
uint8_t test_indexed_spatial_overlap(int16_t index, ef_addr32 point, double limit); /* 0x24480 AX/EDX, [ESP+4] double, ret 8, object_bearing.c */

void tick_cycle_list_5414c(void);
void tick_cycle_list_54274(void);
void step_grid_cell_2e740(int32_t cell_index, double rate, uint32_t immediate); /* EAX + stack double and dword, ret 0xc */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux step_grid_cell_2e740 parm routine [eax]
#endif
void guest_fn_2ced4(int32_t cell, double rate); /* 0x2ced4 EAX + stack double, ret 8 */
void guest_fn_2e184(int32_t cell); /* 0x2e184 EAX */
void place_group_members_2e184(int16_t group); /* 0x2e184, group_spawn.c */
void guest_fn_2c778(int32_t cell); /* 0x2c778 EAX */
void update_follower_37eac(int16_t index, double value, uint32_t immediate); /* 0x37eac AX + stack double and dword, ret 0xc */
void advance_follower_37fe4(int16_t index, double value);
void guest_fn_37934(ef_addr32 record); /* 0x37934 EAX, preserves all */

void create_unit_87db8(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5);
ef_addr32 guest_fn_879c4_x(void); /* 0x879c4 -> EAX */
void guest_fn_87a20_x(ef_addr32 obj, uint32_t a, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6); /* 0x87a20 EAX/EDX/EBX/ECX + 7 stack, ret 0x1c */
void init_unit_record_87a20(ef_addr32 unit, uint32_t x, uint32_t y, uint32_t z,
                            uint32_t a0, uint32_t a1, uint32_t a2, uint32_t s,
                            uint32_t kind, ef_addr32 route, ef_addr32 owner); /* 0x87a20 EAX/EDX/EBX/ECX + 7 stack, ret 0x1c */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux init_unit_record_87a20 parm routine [eax] [edx] [ebx] [ecx]
#endif
void spawn_unit_at_object_8af68(ef_addr32 out, int16_t id, int16_t kind,
                                uint32_t unused0, uint32_t unused1); /* 0x8af68 EAX/DX/BX + 2 stack, ret 8 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux spawn_unit_at_object_8af68 parm routine [eax] [edx] [ebx]
#endif
uint16_t guest_fn_80abc_x(void); /* 0x80abc -> AX */
void guest_fn_88100_x(ef_addr32 obj); /* 0x88100 EAX */

void pump_serial_transmit_117b18(ef_addr32 p);

uint32_t fold_list_kinds_c02ec(uint32_t a, uint32_t list, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3);
uint16_t fold_slot_nodes_c03b4(int16_t cur, uint8_t kind, uint8_t j, ef_addr32 list, uint32_t p0, uint32_t p1, ef_addr32 head, uint32_t p3, uint32_t p4, uint32_t p5);

void check_data_files_284ec(void);
uint16_t guest_fn_27d18_x(ef_addr32 req); /* 0x27d18 EAX -> AX */
uint16_t run_choice_menu_27d18(ef_addr32 menu); /* 0x27d18 EAX -> AX */
void draw_flight_model_page_3efa8(void); /* 0x3efa8 */
void draw_flight_coefficients_page_3f370(void); /* 0x3f370 */
int16_t scan_save_slots_28224(uint8_t mode);
uint16_t choose_save_slot_278c0(uint8_t load); /* 0x278c0 AL -> AX */
uint16_t guest_fn_278c0(uint8_t mode); /* 0x278c0 AL -> AX */

void load_directory_list_7a66c(ef_addr32 path);
int32_t EF_CDECL guest_fn_df26f_x(ef_addr32 src, ef_addr32 fmt, ...); /* 0xdf26f cdecl, sscanf-like */

void jitter_offset_322ac(void);

void mirror_record_floats_1debc(ef_addr32 r);

uint32_t clip_segment_ce9a4(ef_addr32 r);
uint32_t guest_callptr4_ret_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* indirect call: EAX/EDX/EBX/ECX register arguments, result in EAX */
ef_addr32 intersect_clip_edge_ce5f8(ef_addr32 plane, ef_addr32 first, ef_addr32 second); /* 0xce5f8 EAX/EDX/EBX -> EAX */
void plot_double_pixel_fedfc(uint32_t colour, int32_t y, int32_t x); /* 0xfedfc, 3 stack, ret 0xc */
void plot_pixel_fee30(uint32_t colour, int32_t y, int32_t x); /* 0xfee30, 3 stack, ret 0xc */
void latch_view_vertex_c461c(uint32_t z, uint32_t y, uint32_t x); /* 0xc461c, 3 stack, ret 0xc */
uint32_t clip_point_pair_cea70(ef_addr32 a, ef_addr32 b); /* 0xcea70 EAX/EDX -> EAX */
uint32_t project_trail_pair_80410(ef_addr32 a, ef_addr32 b); /* 0x80410 EAX/EDX -> EAX */
void draw_trail_segment_80568(ef_addr32 a, ef_addr32 b, int16_t shade); /* 0x80568 EAX/EDX/BX */
void draw_effect_trails_8078c(ef_addr32 page); /* 0x8078c EAX */
void guest_callptr3s_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c); /* indirect call with three callee-cleaned stack arguments */

void draw_scaled_rect_c95ac(uint32_t colour, uint32_t x1, uint32_t y1, uint32_t x2, uint32_t y2);

void update_mode_e9c00(void);
void guest_fn_e9e7c_x(ef_addr32 obj, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5); /* 0xe9e7c EAX + 6 stack, ret 0x18 */
void guest_fn_e9f84_x(void); /* 0xe9f84 */
void guest_fn_e9cd8_x(ef_addr32 obj, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5); /* 0xe9cd8 EAX + 6 stack, ret 0x18 */
void guest_fn_e9dcc_x(void); /* 0xe9dcc */

void spawn_at_selected_872c8(uint32_t a, uint32_t b);
void guest_fn_e9b38_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4); /* 0xe9b38 5 stack, ret 0x14 */



void fill_slots_from_nearest_b686c(ef_addr32 rec, ef_addr32 obj, ef_addr32 listhead, uint32_t mask);

void load_camera_92e30(uint32_t unit);
void guest_fn_95bf4_x(void); /* 0x95bf4 */

uint8_t clip_segment_points_d299c(uint32_t a, uint32_t b, ef_addr32 out);
void guest_fn_d2130_x(ef_addr32 record); /* 0xd2130 EAX */

uint8_t can_reach_target_89060(ef_addr32 rec, uint32_t target);
void guest_fn_88c54_x(ef_addr32 rec, ef_addr32 out); /* 0x88c54 EAX/EDX */
double guest_fn_88ff8_x(ef_addr32 a, ef_addr32 b); /* 0x88ff8 EAX/EDX -> ST0 */

void refresh_map_cursor_5a220(void);
uint8_t guest_fn_5ca88_ret_x(ef_addr32 obj, ef_addr32 out); /* 0x5ca88 EAX/EDX -> AL */
void guest_fn_5d520_x(int32_t a, int32_t b, ef_addr32 obj); /* 0x5d520 EAX/EDX/EBX */
void guest_fn_5dbc8_x(int32_t a, int32_t b); /* 0x5dbc8 EAX/EDX */
void guest_fn_5df08_x(void); /* 0x5df08 */

void select_view_object_24e58(uint32_t id);
void update_pursuit_controls(void); /* 0x6d948 */

void check_target_range_2d9a4(uint32_t id);
double guest_fn_2bae0_x(ef_addr32 p, int32_t aux); /* 0x2bae0 EAX (EDX left over from the caller) -> ST0 */
void guest_fn_2b1f4_x(int32_t id, uint32_t mode); /* 0x2b1f4 EAX/EDX */

void draw_arc_scaled_c98f8(uint32_t colour, uint32_t d, uint32_t b, uint32_t lo, uint32_t hi, uint32_t r);

double axis_offset_6a760(uint32_t a, uint32_t b);

void maybe_fire_message_7308(ef_addr32 a, ef_addr32 b);

uint32_t release_pending_item_172b4(uint32_t id);
void guest_fn_2b0b4_x(int32_t id, uint32_t mode); /* 0x2b0b4 EAX/EDX */

uint32_t page_point_distance_cfa9c(uint32_t id, uint32_t xa, uint32_t ya, uint32_t xb, uint32_t yb);

void lock_on_target_899d8(ef_addr32 rec);
uint8_t guest_fn_8c09c_x(ef_addr32 unit); /* 0x8c09c EAX -> AL */
void guest_fn_8be54_x(ef_addr32 unit, ef_addr32 rec); /* 0x8be54 EAX/EDX */

uint32_t load_group_records_fecc(ef_addr32 countp, uint32_t arg, ef_addr32 name);
void guest_fn_e7dc_x(void); /* 0xe7dc */
void guest_fn_bc570_x(ef_addr32 obj, uint32_t arg, ef_addr32 state); /* 0xbc570 EAX/EDX/EBX */

void fill_scaled_rect_c99ac(uint32_t colour, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1);

uint32_t pick_weapon_slot_293b0(uint32_t unit);

uint32_t position_clear_2dee4(uint32_t id);

void next_target_65d24(void);
ef_addr32 guest_fn_907f0_x(ef_addr32 cur); /* 0x907f0 EAX -> EAX: next node in the ring */
uint8_t guest_fn_2e910_x(uint32_t a, uint32_t b); /* 0x2e910 EAX/EDX -> AL */



void refresh_weapon_readout_597d8(void);
double guest_fn_8a6d4_x(void); /* 0x8a6d4 -> ST0 */
double player_weapon_range_8a6d4(void); /* 0x8a6d4 -> ST0, weapon_reach.c */
void guest_fn_58d04_x(void); /* 0x58d04 */
void guest_fn_58d24_x(void); /* 0x58d24 */
void guest_fn_58d44_x(void); /* 0x58d44 */

void hail_next_unit_73c38(uint32_t unit);

void maybe_radio_call_6f48(ef_addr32 a, ef_addr32 b);
double guest_fn_2bab0_x(ef_addr32 p, int32_t aux); /* 0x2bab0 EAX/EDX -> ST0 */

uint32_t run_unit_setup_7e670(void);
void guest_fn_545b8_x(int32_t unit, uint32_t mode); /* 0x545b8 EAX/EDX */

void update_sound_mode_98198(void);
void guest_fn_d5fa8_x(ef_addr32 out_a, ef_addr32 out_b); /* 0xd5fa8 EAX/EDX */

uint32_t fold_list_kinds_c0534(uint32_t a, uint32_t list, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3);
uint16_t guest_fn_c0624_x(int32_t cur, uint32_t kind, uint32_t j, uint32_t list, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5); /* 0xc0624 EAX/EDX/EBX/ECX + 6 stack, ret 0x18, -> AX */

void build_rotation_matrix_e9cd8(ef_addr32 out, double a1, double a2, double a3);

void set_record_state_2b0b4(uint32_t id, uint32_t mode);
void guest_fn_2afcc_x(int32_t id, uint32_t mode); /* 0x2afcc EAX/EDX */
void guest_fn_2b95c_x(int32_t id); /* 0x2b95c EAX */

void check_player_altitude_711f0(void);
void guest_fn_6e8d8_x(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double arg); /* 0x6e8d8 stack double, ret 8 */

void pick_nearest_unit_65c1c(void);
uint8_t guest_fn_6acc_x(ef_addr32 unit); /* 0x6acc EAX -> AL */

uint32_t any_nearby_flagged_2c358(void);
uint8_t guest_fn_2c224_x(int32_t index); /* 0x2c224 EAX -> AL */

uint32_t pick_response_bc0dc(uint32_t a, uint32_t b);

void draw_roster_list_7eda4(void);



void integrate_drift_5375c(void); /* 0x5375c */
void integrate_drift_538e4(void);

double angle_between_88ff8(ef_addr32 a, ef_addr32 b);
double guest_fn_e7df4_x(double x); /* 0xe7df4 ST0 -> ST0: arccosine */

void project_aim_vector_89f50(void);

uint32_t sum_scores_8bde8(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s);
uint8_t guest_fn_8ecdc_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0x8ecdc EAX/EDX/EBX/ECX + 1 stack, ret 4, -> AL */
uint32_t guest_fn_90438_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0); /* 0x90438 EAX/EDX/EBX/ECX + 1 stack, ret 4 -> EAX */

void refresh_map_label_5c7dc(void);

void integrate_drift_539e0(void);

void assign_task_71fc(ef_addr32 a, ef_addr32 b);
void guest_fn_2b634_x(int32_t id); /* 0x2b634 EAX */
ef_addr32 advance_clock_ticks_407c4(ef_addr32 clock, int32_t delta); /* EAX preserved, EDX scratch */

uint8_t wander_view_point_843b0(void);

void init_runtime_globals_9d834(void);
void guest_fn_9da80_x(void); /* 0x9da80 */

uint32_t camera_distance_sq_7f6d8(ef_addr32 rec);

void load_table_3c5b8(void);

void draw_overlay_polys_f3378(void);
void draw_overlay_pages_f3214(void); /* 0xf3214 */





int32_t hit_test_markers_45a54(uint32_t x, uint32_t y);

void queue_effect_event_1d5f4(ef_addr32 vec, uint32_t type);
ef_addr32 guest_fn_7bb00_x(ef_addr32 vec); /* 0x7bb00 EAX -> EAX, preserves EDX */

void check_contact_254e4(void);



uint8_t read_axis_d6b80(ef_addr32 out);



void step_approach_897c4(ef_addr32 u);

uint32_t in_kind_range_b04e8(ef_addr32 a, ef_addr32 b);
void show_scaled_value_5c2d8(void);

void draw_cockpit_moving_map(int16_t index); /* 0x1f0fc, AX */
void label_box_5fc80(uint32_t entry);

void to_camera_space_83200(ef_addr32 out, int32_t x, int32_t y, int32_t z);

uint8_t still_aligned_89b58(ef_addr32 u);

void update_drag_terms_6c2a4(void);

uint8_t offset_in_unit_frame_6e0b0(ef_addr32 out, int32_t a_id, int32_t b_id, uint32_t index, uint32_t sel);

void move_unit_72390(uint32_t id);

void refresh_view_cursor_848e0(ef_addr32 src, ef_addr32 rec);
void guest_fn_83a40_x(void); /* 0x83a40 */

uint8_t hit_map_entry_910f4(uint32_t u0, int32_t x, uint32_t u2, int32_t y, uint32_t s0);

uint8_t parse_script_text_e93dc(ef_addr32 text, uint32_t flag);
uint8_t parse_config_line_e882c(void); /* 0xe882c -> AL, settings line at 0x464384 */
void handle_mission_command(int32_t count, ef_addr32 args); /* 0x3ea0c */
void mission_loop_3dd30(void); /* 0x3dd30 */
void draw_unit_debug_page_3f7fc(void); /* 0x3f7fc */

void setup_disk_request_ddd48(void);
uint32_t guest_fn_604_x(uint32_t addr); /* 0x604 EAX -> EAX, linear address to segment:offset */



uint8_t point_in_window_10f70(ef_addr32 base, uint32_t index);

uint32_t cell_distance_at_7b16c(uint32_t mode, int32_t x, int32_t y);
void ground_point_7a338(ef_addr32 dst, ef_addr32 src);
void terrain_normal_7a2b0(int32_t x, int32_t z); /* 0x7a2b0 EAX,EDX */
void project_position_e7f60(uint32_t z, uint32_t x); /* 0xe7f60 stdcall, ret 8 */

void update_view_target_817a8(void);
uint32_t append_projected_global_record(void); /* 0x15be10, call block 0x15bddc.., projected_sprite.c */
void guest_fn_81680_x(void); /* 0x81680 */
void spawn_zone_burst_2a4c8(void); /* 0x2a4c8 */

void update_follower_381a0(uint32_t index);

void classify_view_axis_83a40(void);
void guest_fn_83734_x(ef_addr32 out, int32_t x, int32_t z, int32_t y); /* 0x83734 EAX/EDX/EBX/ECX */

void start_mission_step_1b70(void);
void guest_fn_2e04_x(void); /* 0x2e04 */
void select_aid_message_20ec(void); /* 0x20ec */

void init_slot_table_76cc4(void);

ef_addr32 spell_number_45dd4(int32_t value);

void play_queued_effects_1d474(void);

void detach_parts_27348(ef_addr32 u);

void build_unit_from_record_55928(ef_addr32 r, uint32_t type);

void destroy_unit_74718(uint32_t id);

void update_ground_sound_9021c(ef_addr32 u);
uint32_t guest_fn_7b7d8_x(void); /* 0x7b7d8 -> EAX */

uint32_t build_scenery_map_7a844(void);

void select_language_tables_45bfc(uint32_t language);

ef_addr32 parse_table_line_3c994(ef_addr32 line);

void outline_box_c9360(uint32_t color, uint32_t style);



void draw_map_cursor_5a2d0(void);
uint8_t guest_fn_5cb1c_x(uint32_t arg, int32_t x, int32_t y, int32_t z); /* 0x5cb1c EAX/EDX/EBX/ECX -> AL */

void derive_view_angles_e9dcc(void);

void derive_view_angles_e9f84(void);
double guest_fn_deb1a_x(double x); /* 0xdeb1a ST0 -> ST0, arcsine */

void draw_status_overlay_59334(void);

void track_closest_link_88574(ef_addr32 rec);

uint32_t land_object_9775c(ef_addr32 u);
double guest_fn_ea884_x(ef_addr32 vec); /* 0xea884 EAX -> ST0, length of the integer vector */

void click_panel_slot_4e0d0(uint32_t x, uint32_t y);

void integrate_drift_53aec(void);



void measure_view_range_67d4(void);

void refresh_node_progress_1e28c(void);

void unit_damage_tick_29dd0(uint32_t ax);
void unit_attack_tick_29b14(int32_t index); /* original x87 body, EAX signed AX */
void update_unit_engagement_29f54(int16_t index);

void clear_state_block_9a348(void);

void transform_by_attitude_74228(ef_addr32 rec);

void draw_node_markers_44aec(uint32_t group, ef_addr32 head_addr);



void read_button_selection_7cf64(void);

void pack_key_state_bits_1c16c(void);

void populate_slots_2aa34(uint32_t ax, uint32_t dl, uint32_t bl, ef_addr32 recs, ef_addr32 table);
void guest_fn_8c49c_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1); /* 0x8c49c EAX/EDX/EBX/ECX + 2 stack */
void create_unit_8c49c(int16_t type, ef_addr32 name, uint8_t flag, uint32_t unused, uint16_t order);
#ifdef __WATCOMC__
#pragma aux create_unit_8c49c parm routine [eax] [edx] [ebx] modify [eax ebx ecx edx]
#endif

uint32_t run_frame_step_ac5f8(uint32_t al);
void guest_fn_acbe4_x(uint32_t a); /* 0xacbe4 EAX */
void guest_fn_acfb8_x(uint32_t a); /* 0xacfb8 EAX */
void update_pointer_acfb8(ef_addr32 pt); /* 0xacfb8, pointer_state.c */
uint32_t guest_fn_f18a4_x(uint32_t a); /* 0xf18a4 EAX -> EAX */
ef_addr32 dispatch_view_entry_transition_f18a4(ef_addr32 transition);
ef_addr32 dispatch_view_shortcut_f1a70(void);
void dispatch_extended_view_entry_e1958(ef_addr32 entry); /* 0xe1958 EAX */
uint32_t guest_fn_f1a70_x(void); /* 0xf1a70 -> EAX */
void guest_fn_ac780_x(void); /* 0xac780 */

void show_text_ac408(ef_addr32 text);
void guest_fn_c8f38_x(void); /* 0xc8f38 */
void guest_fn_c90e0_x(void); /* 0xc90e0 */
void guest_fn_c8e58_x(void); /* 0xc8e58 */
void guest_fn_c9ecc_x(void); /* 0xc9ecc */
void guest_fn_ac9e8_x(void); /* 0xac9e8 */
void guest_fn_abc98_x(void); /* 0xabc98 */
uint16_t guest_fn_ce064_x(void); /* 0xce064 -> AX */

uint32_t parse_record_f260(ef_addr32 rec);

uint32_t parse_record_fcf4(ef_addr32 rec);
uint32_t load_campaign_variables_1001c(uint32_t *target_count, ef_addr32 areas,
                                      uint32_t *mobile_count, ef_addr32 mobiles,
                                      ef_addr32 mobile_tail, ef_addr32 sides,
                                      ef_addr32 side_tail, uint8_t *territory,
                                      ef_addr32 filename, uint32_t load_profile);

uint32_t parse_component_record_f314(ef_addr32 rec, uint32_t parent);



uint32_t load_data_file_f6a8(ef_addr32 count_a, ef_addr32 owner_a, ef_addr32 count_b, ef_addr32 owner_b,
	ef_addr32 dst0, ef_addr32 dst1, ef_addr32 dst2, ef_addr32 dst3, ef_addr32 name);



void process_packets_3527c(void);

void step_connection_367f0(void);

void step_setup_screen_36f84(void);
void guest_fn_36438_x(void); /* 0x36438 */
void guest_fn_36d30_x(void); /* 0x36d30 */

void step_menu_screen_35590(void);
void guest_fn_36ad8_x(void); /* 0x36ad8 */

void step_transfer_36ad8(void);

void step_lobby_36d30(void);

void step_host_transfer_36438(void);

uint32_t find_session_entry_a312c(uint32_t packet);

uint32_t discover_session_a2f70(void);

void write_settings_file_a2bdc(void);
void guest_fn_a2a90_x(uint32_t name, uint32_t value, uint32_t table, uint32_t type); /* 0xa2a90 EAX/EDX/EBX/ECX: write one settings entry */



void report_fatal_text_a9aa8(ef_addr32 text);

void format_hex_padded_ed589(int32_t value, ef_addr32 buf, uint32_t width);

void select_first_entry_487c(void);
uint16_t guest_fn_433c_x(uint32_t name); /* 0x433c EAX -> AX */
void guest_fn_40dc_x(uint32_t a); /* 0x40dc EAX */
void guest_fn_42a4_x(void); /* 0x42a4 */



void load_saved_state_a99c0(uint32_t number);
void load_flow_stream_aaa50(uint32_t handle);

uint32_t load_named_state_aad7c(ef_addr32 name);
void guest_fn_aa5c4_x(uint32_t handle); /* 0xaa5c4 EAX */
void guest_fn_aa3dc_x(void); /* 0xaa3dc */
void guest_fn_aa4d4_x(void); /* 0xaa4d4 */
void guest_fn_aa350_x(void); /* 0xaa350 */

void load_page_palette_f2660(ef_addr32 name);

void rebuild_tactical_screen_69fac(void);
void guest_fn_68fe0_x(uint32_t a, uint32_t b); /* 0x68fe0 EAX/EBX */
void guest_fn_69094_x(uint32_t name); /* 0x69094 EAX */
void load_pylon_config_69094(ef_addr32 name); /* 0x69094, pylon_config.c */

void latch_box_69540(ef_addr32 first, ef_addr32 second);
uint16_t guest_fn_cd24c_x(void); /* 0xcd24c -> AX */

uint32_t advance_to_nearby_object_6aa70(uint32_t ax);

uint32_t pick_nearest_candidate_6a8fc(uint32_t ax);

void apply_selection_69374(ef_addr32 first, ef_addr32 second);
void guest_fn_68a60_x(int32_t a, int32_t b); /* 0x68a60 EAX/EDX */

void update_cursor_window_69740(void);
void guest_fn_c4167_x(void); /* 0xc4167 */



void refresh_slot_list_69d10(void);
uint32_t gpwRedrawPlaneWindow(void); /* 0x69f1c */
uint32_t onopenCurrentMission(ef_addr32 root); /* 0x7cad4 */
void gpwTurnXPlane(ef_addr32 widget); /* 0x7cb70 */
void RedrawEnemyView(ef_addr32 widget); /* 0x7d138 */
void AcceptCustom(void); /* 0x7d1f0, gpw_windows.c */
void simSyncSlots(ef_addr32 widget); /* 0x7de5c */
void InitArcade(void); /* 0x4c50 */
void gpwAcceptHiscore(ef_addr32 widget); /* 0x4d4c */
void kotsClickBase(ef_addr32 widget); /* 0x5110 */
void gpwRedrawTargetWindow(ef_addr32 name); /* 0xb5d0 */
void mpFlyMission(ef_addr32 widget); /* 0x4f994 */
void GenGUIHelp(ef_addr32 widget); /* 0x4595c */
void gpwCampAccepted(ef_addr32 widget); /* 0xa5d8 */
void gpwRedrawCurrentWeaponWindow(ef_addr32 widget); /* 0x69bdc */
void gpwClosePilots(void); /* 0x43020 */
void gpwFlyMission(ef_addr32 widget); /* 0xa6fc */
void gpwOnOpenTargetWindow(ef_addr32 widget); /* 0x431a4 */
void mpTargetListSelected(ef_addr32 widget); /* 0x4bcd4 */
void gpwMissionSelected(ef_addr32 widget); /* 0x7c328 */
void gpwMissionAccepted(ef_addr32 widget); /* 0x7c574 */
void simNextFlight(ef_addr32 widget); /* 0x7e0a4 */
void kotsAccept(ef_addr32 widget); /* 0x522c */
void gpwUpdateMap(ef_addr32 widget); /* 0x426a4 */
void guiUpdateMemoryUse(ef_addr32 widget); /* 0xab95c */
void env_sun_flare_db4d4(void); /* 0xdb4d4 */
void env_lightning_point_dad4c(void); /* 0xdad4c */
void env_set_nb_craters_dae40(void); /* 0xdae40 */
void env_tmsun_flare_db654(void); /* 0xdb654 */
void env_cloud_fade_db730(void); /* 0xdb730 */
void env_load_flak_db808(void); /* 0xdb808 */
void env_load_horizon_db8bc(void); /* 0xdb8bc */
void env_load_cock_pal_da748(void); /* 0xda748 */
void env_load_missile_pal_da8c4(void); /* 0xda8c4 */
void env_heavenly_body_db28c(void); /* 0xdb28c */
void env_coltab_dbff8(void); /* 0xdbff8 */
void env_init3d_file_dc094(void); /* 0xdc094 */
void env_east_west_palettes_dc124(void); /* 0xdc124 */
void env_game_type_da5cc(void); /* 0xda5cc */
void env_load_pal_da644(void); /* 0xda644 */
void env_ref_point_dac2c(void); /* 0xdac2c */
void env_load_craters_daef4(void); /* 0xdaef4 */
ef_addr32 reallocate_heap_e8651(ef_addr32 block, uint32_t size); /* 0xe8651 EAX/EDX -> EAX */
ef_addr32 resize_heap_block_10d1fd(ef_addr32 block, uint32_t size); /* 0x10d1fd */
uint32_t resize_heap_extent_10d235(uint32_t selector, ef_addr32 block,
                                 uint32_t size, uint32_t *extra); /* 0x10d235 */
ef_addr32 resize_heap_backing_10d4c4(ef_addr32 header, uint32_t size); /* 0x10d4c4 */
int32_t find_env_entry_f44b6(ef_addr32 assignment, int32_t remove); /* 0xf44b6 */
int32_t putenv_f4347(ef_addr32 assignment); /* 0xf4347 */
void gui_cursor_step_f3d54(ef_addr32 x_out, ef_addr32 y_out, ef_addr32 button_out); /* 0xf3d54 */
void opengamesell_34218(ef_addr32 widget); /* 0x34218 */
uint8_t load_archive_entry_eba64(ef_addr32 name, ef_addr32 dest, ef_addr32 context); /* 0xeba64 */
uint32_t guest_fn_eba64_x(ef_addr32 a, ef_addr32 b, ef_addr32 c); /* 0xeba64 EAX/EDX/EBX */
void draw_map_row_41b98(int16_t row);
void guest_fn_4110c(int32_t color, int32_t symbol, int32_t x, int32_t y, uint32_t flags); /* 0x4110c EAX/EDX/EBX/ECX + 1 stack, callee cleanup */
void draw_map_unit_41998(int16_t unit);
void guest_fn_c9cac(int32_t color, int32_t x, int32_t y, int32_t w, uint32_t h); /* 0xc9cac EAX/EDX/EBX/ECX + 1 stack, callee cleanup */
void draw_map_event_markers_42004(void); /* 0x42004 */
void fill_mission_overview_9820(void); /* 0x9820, campaign_briefing.c */
void draw_target_zoom_b69c(void); /* 0xb69c, campaign_briefing.c */
void fill_mission_brief_9ea0(void); /* 0x9ea0, campaign_briefing.c */
void mpSamCoverage(ef_addr32 widget); /* 0x4d920 */
uint32_t set_widget_bit6_r(ef_addr32 widget, uint8_t value); /* 0xa739c EAX/DL, EAX result, EDX clobbered */
uint32_t show_widget_a7588_r(ef_addr32 widget, ef_addr32 text); /* 0xa7588 EAX/EDX, EAX result */
uint32_t mpMission2Click(ef_addr32 widget); /* 0x4f3e0 */
void mpNextAssign(void); /* 0x4d2fc */
void mpClickWPHeight(void); /* 0x4e80c */
void mpSetWindows(void); /* 0x4b1f0 */
void fill_target_list_4d668(void); /* 0x4d668 */
void fill_atc_list_4fa64(void); /* 0x4fa64 */
void mpUpdateMap(ef_addr32 widget); /* 0x4b6a0 */
void spawn_record_flights_4aa4c(ef_addr32 record); /* 0x4aa4c */
uint32_t guest_fn_37498(int32_t x, int32_t y, int32_t z, uint32_t ecx, int32_t slot, uint32_t planned,
	uint32_t side, uint32_t kind, uint32_t type, uint32_t shape, uint32_t data, uint32_t flight,
	int32_t owner); /* 0x37498, callee pops nine dwords */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_37498 modify [eax ebx ecx edx]
#endif
uint32_t make_group_37498(int32_t x, int32_t y, int32_t z, uint32_t heading, int32_t slot, uint32_t formation,
	uint32_t side, uint32_t kind, uint32_t count, uint32_t site, uint32_t data, uint32_t flight,
	int32_t owner); /* 0x37498, make_group.c */
void apply_unit_status_packet_5674c(ef_addr32 packet); /* 0x5674c */
uint32_t step_scene_script_975f0(ef_addr32 record); /* 0x975f0 */
void set_pylon_shapes_8f07c(ef_addr32 unit); /* 0x8f07c */
void detect_cpu_f2819(void); /* 0xf2819, ebx/ecx/ebp preserved */
uint32_t unpack_ra_10da50(ef_addr32 packed, ef_addr32 out); /* 0x10da50, callee pops both */
void fill_colour_record_ba13c(ef_addr32 rec, uint8_t key); /* 0xba13c */
struct ef_tactical_ring_offset;
void draw_tactical_range_line(uint16_t color, int32_t x0, int32_t y0,
                              int32_t x1, int32_t y1);
void draw_tactical_range_rings(const struct ef_tactical_ring_offset *ring,
                               int32_t x, int32_t y, uint16_t color,
                               int thick, int radial_ticks);
void draw_tactical_contact_display_3a3a8(int16_t widget);
void draw_radar_display_646d4(int16_t index);
void draw_map_marker_640b8(int16_t x, int16_t y, uint16_t kind, uint8_t label); /* 0x640b8 */
uint32_t roll_code_chance_bbf1c(uint8_t code); /* 0xbbf1c */
uint32_t record_class_code_bb7c0(ef_addr32 rec); /* 0xbb7c0 */
uint32_t build_group_record_c1438(ef_addr32 list, ef_addr32 tail, ef_addr32 collect_list, ef_addr32 nearest_list, uint32_t mask, uint32_t id); /* 0xc1438 EAX/EDX/EBX/ECX + 2 stack, ret 8 */
void update_chase_camera_9357c(void); /* 0x9357c */
uint16_t move_side_record_c0b04(ef_addr32 head_a, ef_addr32 head_b, ef_addr32 list, ef_addr32 nodes, uint32_t context, ef_addr32 box, uint32_t unused); /* 0xc0b04 */
void get_net_data_581b0(void); /* 0x581b0 */
uint8_t message_received_by_all_56d94(void); /* 0x56d94 */
void send_map_message_56dc8(void); /* 0x56dc8 */
void net_packet_0b_55144(ef_addr32 data, uint32_t slot); /* 0x55144 EAX/EDX; packet type 0x0b */
void update_object_orientation_73ee0(int16_t index); /* 0x73ee0 AX */
void net_packet_14_554b0(ef_addr32 data); /* 0x554b0 EAX; packet type 0x14 */
void net_packet_29_56084(ef_addr32 data); /* 0x56084 EAX; packet type 0x29 */
void net_packet_42_55bf8(ef_addr32 data); /* 0x55bf8 EAX; packet type 0x42 */
void report_contact_73820(int16_t index, int16_t other); /* 0x73820 AX/DX */
void steer_onto_line_70914(ef_addr32 point, double heading); /* 0x70914 EAX, [ESP+4] double; ret 8 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_packet_0b_55144 modify [eax edx]
#pragma aux update_object_orientation_73ee0 modify [eax]
#pragma aux net_packet_14_554b0 modify [eax]
#pragma aux net_packet_29_56084 modify [eax]
#pragma aux net_packet_42_55bf8 modify [eax]
#pragma aux report_contact_73820 modify [eax edx]
#pragma aux steer_onto_line_70914 parm routine [eax] modify [eax]
#endif
uint8_t step_view_transition_913dc(uint8_t slot, uint8_t action); /* 0x913dc AL/DL -> AL */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux unpack_ra_10da50 parm routine [] modify [eax ecx edx]
#endif
void guest_fn_3122c(void); /* 0x3122c, preserves all but EAX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_3122c parm [] modify [eax]
#endif
void start_selected_scene_transition(void);
void load_object_view_92c28(ef_addr32 object); /* 0x92c28 */
void update_follow_camera_93170(void); /* 0x93170 */
void guest_fn_94d08(void); /* 0x94d08 */
void update_flyby_view_95020(void); /* 0x95020 */
void scene_view_dispatch_95e58(void); /* 0x95e58 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux start_selected_scene_transition parm [] modify [eax ebx]
#pragma aux update_follow_camera_93170 parm [] modify [eax]
#pragma aux guest_fn_94d08 parm [] modify [eax esi]
#pragma aux shift_triples_to_1590c0_c4680 parm routine [] modify [eax ebx ecx edx] /* 0xc4680, ret 4 */
#pragma aux shift_triples_c59b7 parm [esi] [edi] [ecx] modify [eax ebx ecx edx esi edi] /* 0xc59b7 */
#endif
uint32_t mpMission3Click(ef_addr32 widget); /* 0x4f494 */
uint32_t mpMission4Click(ef_addr32 widget); /* 0x4f548 */
uint32_t mpClickATC(ef_addr32 widget); /* 0x4f608 */
uint8_t tfx2_weapon_type_8ac64(int32_t type); /* 0x8ac64 EAX -> AL */
void guest_fn_b3168_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4); /* 0xb3168 EAX/EDX/EBX/ECX + 5 stack, callee cleanup */

void assign_slot_68a60(int32_t slot, int32_t value);

void copy_view_state_6b620(uint32_t ax);
void sync_selected_view_state_6b608(void); /* 0x6b608 */
void update_player_unit_72944(void); /* 0x72944 */
void guest_fn_74fb4(int32_t slot); /* 0x74fb4 */
void step_player_unit_6c488(void); /* 0x6c488 */
void update_player_departure_712e8(void); /* 0x712e8 */
void fly_runway_approach_7156c(void); /* 0x7156c */
void steer_taxi_route_70a58(void); /* 0x70a58 */
void update_chase_grid_view_6e59c(void); /* 0x6e59c */
void update_target_view_6f15c(void); /* 0x6f15c */
void guest_fn_239ac(void); /* 0x239ac */
void guest_fn_294ec(int16_t unit); /* 0x294ec AX */
void fire_unit_weapons_294ec(int16_t index); /* 0x294ec AX */
void guest_fn_24f08(void); /* 0x24f08 */
void guest_fn_257d0(uint8_t flag); /* 0x257d0 AL */
void guest_fn_25c98(uint8_t flag); /* 0x25c98 AL */
void update_linked_unit_slots_770d4(int16_t slot); /* 0x770d4 */
void update_current_object_engagement_6c710(void);

void age_effect_nodes_288c8(void);

void propagate_target_record_242b8(uint32_t ax, uint32_t dx);

void compact_slot_list_2b708(uint32_t ax);
uint8_t row_needs_attention_2c224(uint32_t ax);

uint8_t row_has_active_unit_2bfcc(uint32_t ax);
void update_threat_value_24074(uint32_t ax, uint32_t dx);
void update_indexed_object_relation(int16_t index); /* 0x243ac AX, object_target_share.c */

void dump_state_block_a_9ac84(ef_addr32 stream);
void dump_state_block_b_9ae44(ef_addr32 stream);
void dump_state_block_c_9b04c(ef_addr32 stream);

void resize_widget_a520c(ef_addr32 obj, uint32_t dx, uint32_t bx, uint32_t cl);
uint32_t median_of_three_ded86(uint32_t a, uint32_t b, uint32_t c, uint32_t cmp);

void draw_cell_grid_42568(void);

void scan_ui_record_files_8b7e8(void);

void draw_bearing_marker_5d080(ef_addr32 ptr);

void draw_selected_unit_label_59998(void);

void draw_target_readout_5acf0(void);

void draw_group_icons_433fc(uint32_t a, ef_addr32 head);

void draw_unit_icons_44f68(uint32_t a, ef_addr32 head);

void update_effect_entries_90f50(void);

void handle_unit_state_packet_564f4(ef_addr32 rec);

void load_placement_list_3c790(uint32_t ax);

void apply_total_adjustment_4430(uint32_t sel, uint32_t id, uint32_t level, uint32_t mode);

uint32_t next_weapon_slot_85d00(uint32_t tag);

void reset_list_entries_ca874(ef_addr32 head1, ef_addr32 head2);

void setup_renderer_tables_c4412(uint32_t value);

void update_frame_time_53270(void);

int32_t find_slot_at_point_4dfb4(uint32_t x, uint32_t y);

void advance_object_position_724a8(uint32_t index, uint32_t obj);

void damp_heading_89478(void);

void integrate_camera_motion_53618(void);

double unit_bearing_6a3e4(uint32_t a, uint32_t b);
void guest_fn_6a538_x(ef_addr32 in, ef_addr32 out, int32_t b); /* 0x6a538 EAX/EDX/EBX */

void update_atmosphere_e6c54(void);



void aim_chase_camera_6f2bc(void);
void aim_camera_fixed_6f3e0(void);
void guest_fn_6ebe0_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9); /* 0x6ebe0 ten stack dwords, callee cleanup (ret 0x28); s0 is the last pushed */

void check_row_target_85604(uint32_t id, double scale);
#ifdef __WATCOMC__
#pragma aux check_row_target_85604 parm routine [eax]
#endif
void refresh_row_target_857bc(int16_t row); /* 0x857bc AX */
void load_level_text_d9e50(ef_addr32 name);
int16_t load_mission_init_52164(void); /* 0x52164 -> AX */
void reset_view_97064(void); /* 0x97064 */
void spawn_selected_mission_events_ab74(void);
void spawn_route_events_e490(void); /* 0xe490 */

void load_flight_model_89c64(ef_addr32 rec);

void select_list_entry_at_cursor_4ce4c(uint32_t a, ef_addr32 head);

void select_list_entry_by_kind_4c78c(uint32_t a, ef_addr32 head);

uint8_t row_wins_over_neighbour_2bcb8(uint32_t ax);
void guest_fn_8516c_x(int32_t id); /* 0x8516c EAX */
void advance_grid_clock_point_8516c(int16_t row); /* 0x8516c AX */
#ifdef __WATCOMC__
#pragma aux advance_grid_clock_point_8516c parm [eax] modify exact [eax]
#endif

void update_gun_mount_70278(void);

void apply_impulse_74d98(uint32_t ax, ef_addr32 va, ef_addr32 vb);

void update_chase_camera_6e3e0(double grow_out, double grow_in);
#ifdef __WATCOMC__
#pragma aux update_chase_camera_6e3e0 parm routine [] modify [eax] /* 0x6e3e0, ret 0x10 */
#endif
void update_camera_pitch_6ebe0(double damp_rate, double turn_rate, double bank_bias, double pitch_bias, double range);
#ifdef __WATCOMC__
#pragma aux update_camera_pitch_6ebe0 parm routine [] modify [eax] /* 0x6ebe0, ret 0x28 */
#endif
void update_chase_bank_6ef74(double pitch, double damp_rate, double turn_rate);
#ifdef __WATCOMC__
#pragma aux update_chase_bank_6ef74 parm routine [] modify [eax] /* 0x6ef74, ret 0x18 */
#endif
void damp_chase_bank_6e8d8(double damp_rate);
#ifdef __WATCOMC__
#pragma aux damp_chase_bank_6e8d8 parm routine [] modify exact [eax] /* 0x6e8d8, ret 8 */
#endif

void focus_camera_on_unit_24c40(uint32_t ax);

void focus_camera_side_2611c(uint32_t ax);

void update_record_speed_26960(ef_addr32 rec);



void camera_follow_target_255f0(void);



void steer_record_26744(ef_addr32 rec);

void classify_radio_target_8883c(ef_addr32 rec, ef_addr32 out1, ef_addr32 out2);

void update_widget_extent_a558c(ef_addr32 obj);

void load_placement_script_3cb2c(ef_addr32 text);

void store_fixed_point_state_73d50(int32_t unit);

void build_rotation_matrix_e95c0(uint32_t a, uint32_t b, uint32_t c);

void build_rotation_matrix_e977c(uint32_t a, uint32_t b, uint32_t c);

uint64_t append_renderer_rotation_c5261(ef_addr32 cursor, ef_addr32 decode_word,
                                        ef_addr32 continuation); /* 0xc5261 */
#ifdef __WATCOMC__
#pragma aux append_renderer_rotation_c5261 parm [ebx] [edi] [edx] \
    value [edx eax] modify exact [eax ebx ecx edx]
#endif
void build_rotation_matrix_e7a7c(uint32_t ebx, uint32_t esi, uint32_t edi);

void mix_word_block_d7cb8(void);

void build_rotation_matrix_fcd20(uint32_t ebx, uint32_t esi, uint32_t edi);

void euler_to_matrix_e9e7c(ef_addr32 out, double x, double y, double z);

void predict_unit_position_72f68(int32_t unit, double dt, ef_addr32 out);

void slew_aim_angles_1db08(ef_addr32 ctx);



void parse_command_line_a9724(ef_addr32 text);

void destroy_unit_8cf10(int32_t unit);
void update_view_sound_7ef14(void); /* 0x7ef14 */

void classify_scene_object_8935c(ef_addr32 obj);

void fire_object_effects_882b0(ef_addr32 obj, int32_t arg);



void init_record_slot_9fea8(uint32_t a, int32_t b, uint32_t c);

void report_nearest_object_39edc(uint32_t a, uint32_t b);



uint8_t row_within_reach_85420(int32_t unit);
double guest_fn_2ccf0_x(int32_t unit, double a, double b); /* 0x2ccf0 AX, two stack doubles (ret 0x10) -> ST0 */

void update_random_effect_81680(void);

ef_addr32 terrain_slope_at_7bb00(ef_addr32 pos);
uint8_t load_file_unpacked_b3c04(ef_addr32 name, ef_addr32 dest);
ef_addr32 collision_surface_cfc68(int16_t shape, int32_t origin_x, int32_t origin_z, int32_t x, int32_t z); /* 0xcfc68 AX,EDX,EBX,ECX + 1 stack, callee cleanup */
uint32_t guest_fn_fa02c_x(uint32_t handle, uint32_t dest); /* 0xfa02c 2 stack, callee cleanup; AL nonzero on success */

uint32_t read_device_angles_d9cb4(ef_addr32 out1, ef_addr32 out2, ef_addr32 out3);

void enter_hiscore_screen_4e14(void);
void guest_fn_41fc_x(void); /* 0x41fc */

void present_status_frame_f34cc(void);
uint32_t guest_fn_eac48_x(uint32_t a, ef_addr32 b); /* 0xeac48 EAX/EDX */

void claim_list_nodes_f8c98(uint32_t key, uint32_t owner, uint32_t slot_value, ef_addr32 request, ef_addr32 list);

void clip_polygon_ce830(ef_addr32 obj, ef_addr32 ctx);

void scan_nearest_record_5eaa4(void);
void rebuild_tactical_feature_segments_5ebb8(void); /* 0x5ebb8 */

ef_addr32 queue_effect_slot_d35b0(ef_addr32 p);

void build_record_be480(ef_addr32 dst, ef_addr32 src1, ef_addr32 src2, ef_addr32 src3, uint32_t s0);
uint8_t fill_matches_bdeec(ef_addr32 source, ef_addr32 dest, ef_addr32 list_head, uint8_t fallback); /* 0xbdeec EAX/EDX/EBX/CL -> AL */

void register_update_message_80b14(ef_addr32 p);

void rebuild_word_map_49e00(void);

void compute_view_window_abb00(ef_addr32 p);



uint32_t alloc_object_entry_d36c4(uint32_t s0);

void build_shade_tables_d6478(void);

void forward_record_cf788(ef_addr32 record);
uint32_t save_flags_disable_interrupts_1111e1(void);
void load_ds_from_120cd4_222(void);
void forward_record_cf788(ef_addr32 record);
uint32_t save_flags_disable_interrupts_1111e1(void);
void load_ds_from_120cd4_222(void);

void restore_flags_1111e5(uint32_t flags);



uint16_t bitstream_read_word_fa31b(uint32_t *esi, int32_t *edx);
uint8_t bitstream_read_bits_fa2ce(uint8_t count, uint8_t *buf, uint32_t *esi, int32_t *edx);
uint16_t bitstream_read_word_fa31b(uint32_t *esi, int32_t *edx);
uint8_t bitstream_read_bits_fa2ce(uint8_t count, uint8_t *buf, uint32_t *esi, int32_t *edx);

void shift_triples_to_1590c0_c4680(ef_addr32 src);
void open_devices_e0b6c(void);
void shift_triples_to_1590c0_c4680(ef_addr32 src);
void open_devices_e0b6c(void);

uint32_t debugger_hook_1204b6(void);
uint32_t debugger_hook_1204b6(void);

uint32_t wcsnlen_far_ed566(uint32_t offset, uint32_t seg, uint32_t max);
uint32_t wcsnlen_far_ed566(uint32_t offset, uint32_t seg, uint32_t max);

uint8_t bitstream_decode_symbol_10db58(uint8_t *buf, uint32_t *esi, uint32_t ebp);
uint8_t bitstream_decode_symbol_10db58(uint8_t *buf, uint32_t *esi, uint32_t ebp);

void set_dos_vector_11d614(uint32_t vector, uint32_t offset, uint32_t selector);
void set_dos_vector_11d614(uint32_t vector, uint32_t offset, uint32_t selector);

uint8_t bitstream_read_bits_10dc0d(uint8_t count, uint8_t *buf, uint32_t *esi);
void shift_left16_three_c474c(uint32_t *eax, uint32_t *ebx, uint32_t *ecx);
void rotate_camera_vector(int32_t x, int32_t y, int32_t z, int32_t *out);
#ifdef __WATCOMC__
uint64_t rotate_camera_relative(uint32_t x, uint32_t y, uint32_t z);
#pragma aux rotate_camera_relative parm [eax] [ebx] [ecx] value [edx eax] \
    modify exact [eax edx esi edi ebp]
#endif

uint8_t bitstream_read_bits_10dc0d(uint8_t count, uint8_t *buf, uint32_t *esi);
void shift_left16_three_c474c(uint32_t *eax, uint32_t *ebx, uint32_t *ecx);

void draw_patterned_line_10d040(uint32_t pattern, uint8_t color, ef_addr32 rect);
void draw_patterned_line_10d188(ef_addr32 esi);
void draw_patterned_line_10d040(uint32_t pattern, uint8_t color, ef_addr32 rect);
void draw_patterned_line_10d188(ef_addr32 esi);

void call_hook_159158_c6800(uint32_t eax, uint32_t edx, uint32_t ebx);
void call_hook_159158_c6800(uint32_t eax, uint32_t edx, uint32_t ebx);

uint8_t shade_lookup_c6428(uint32_t *esi);
uint8_t shade_lookup_store_c64d0(uint32_t *esi);
uint8_t shade_lookup_c6428(uint32_t *esi);
uint8_t shade_lookup_store_c64d0(uint32_t *esi);

void run_exit_handlers_9bdbb(uint32_t eax, uint32_t edx);
void fatal_exit_1e9(ef_addr32 message, uint32_t code);
void report_error_11d258(ef_addr32 message, uint32_t code);
void run_exit_handlers_9bdbb(uint32_t eax, uint32_t edx);
void fatal_exit_1e9(ef_addr32 message, uint32_t code);
void report_error_11d258(ef_addr32 message, uint32_t code);
void stack_overflow_11d695(void);

void show_status_ac780(void);
void show_status_ac780(void);


int32_t translate_key_if_1101e3(uint32_t code, uint32_t flag);
int32_t translate_key_if_1101e3(uint32_t code, uint32_t flag);

void load_origin_and_run_c46bc(void);
void draw_fixed_text_list_275a4(void);
void load_origin_and_run_c46bc(void);
void draw_fixed_text_list_275a4(void);

void render_vertex_list_c8c78(ef_addr32 src, uint32_t count);
void render_vertex_list_c8c78(ef_addr32 src, uint32_t count);

ef_addr32 strdup_fc354(ef_addr32 s);
ef_addr32 strdup_fc354(ef_addr32 s);

uint32_t project_point_15c071(uint32_t depth, int32_t x, int32_t y, ef_addr32 outp);
uint32_t rotate_project_15c0ea(uint32_t a, uint32_t b, uint32_t c, ef_addr32 outp);
uint32_t project_point_15c071(uint32_t depth, int32_t x, int32_t y, ef_addr32 outp);
uint32_t rotate_project_15c0ea(uint32_t a, uint32_t b, uint32_t c, ef_addr32 outp);

ef_addr32 lookup_named_widget_pair_a46f0(ef_addr32 dst, ef_addr32 name, ef_addr32 key);
ef_addr32 lookup_named_widget_pair_a46f0(ef_addr32 dst, ef_addr32 name, ef_addr32 key);

int32_t rotate_view_test_160122(uint32_t margin, uint32_t z, uint32_t y, uint32_t x, ef_addr32 out);
int32_t rotate_view_test_160156(uint32_t margin, uint32_t z, uint32_t y, uint32_t x, ef_addr32 out);
int32_t rotate_view_test_160122(uint32_t margin, uint32_t z, uint32_t y, uint32_t x, ef_addr32 out);
int32_t rotate_view_test_160156(uint32_t margin, uint32_t z, uint32_t y, uint32_t x, ef_addr32 out);

void draw_disc_fdf60(uint32_t r, uint32_t y, uint32_t x);
void draw_disc_fdf60(uint32_t r, uint32_t y, uint32_t x);

void patch_view_shift_dc34e(uint32_t al_in, uint32_t bl_in);
void patch_view_shift_dc34e(uint32_t al_in, uint32_t bl_in); /* 0xdc34e */

double ratio_formula_11b134(uint32_t obj, double arg, double unused);
double scaled_pow_formula_11b9ec(uint32_t ref, uint32_t obj);
double ratio_formula_11b134(uint32_t obj, double arg, double unused); /* 0x11b134 */
double scaled_pow_formula_11b9ec(uint32_t ref, uint32_t obj); /* 0x11b9ec */

void fill_free_slots_fd3ce(void);
void fill_free_slots_fd3ce(void); /* 0xfd3ce */

double ratio_scaled_11ba4c(uint32_t ref, uint32_t obj, double arg, double unused);
double ratio_offset_11bab4(uint32_t ref, uint32_t obj, double a, double b);
double ratio_scaled_11ba4c(uint32_t ref, uint32_t obj, double arg, double unused); /* 0x11ba4c */
double ratio_offset_11bab4(uint32_t ref, uint32_t obj, double a, double b); /* 0x11bab4 */

uint32_t project_three_vertices_c7408(void);
uint32_t project_three_vertices_c7408(void); /* 0xc7408 */

void hook_interrupt_120bc0(void);
void hook_interrupt_120c06(void);
void hook_interrupt_120bc0(void); /* 0x120bc0 */
void hook_interrupt_120c06(void); /* 0x120c06 */

uint32_t extender_call_252b_9c220(uint32_t offset, uint32_t selector, uint32_t edx_arg);
uint32_t extender_call_3502_9c27c(uint32_t arg0, uint32_t selector);
uint32_t extender_call_3504_9c2bb(uint32_t addend, uint32_t selector);
uint32_t extender_call_252b_9c220(uint32_t offset, uint32_t selector, uint32_t edx_arg); /* 0x9c220 */
uint32_t extender_call_3502_9c27c(uint32_t arg0, uint32_t selector); /* 0x9c27c */
uint32_t extender_call_3504_9c2bb(uint32_t addend, uint32_t selector); /* 0x9c2bb */

double ratio_sum_11ba7c(uint32_t ref, uint32_t obj, uint32_t obj2, double arg, double unused);
double ratio_sum_11ba7c(uint32_t ref, uint32_t obj, uint32_t obj2, double arg, double unused); /* 0x11ba7c */

uint32_t extender_range_9c2d3(uint32_t base, uint32_t length);
uint32_t extender_range_9c2d3(uint32_t base, uint32_t length); /* 0x9c2d3 */

double math_error_edb2d(double x, uint32_t code);
double math_error_edb2d(double x, uint32_t code); /* 0xedb2d */

uint8_t sqrt_checked_domain_a4470(void); /* 0xa4470 */
uint8_t sqrt_checked_a4472(uint32_t code); /* 0xa4472 */
uint8_t evaluate_x87_exp_dcb96(void); /* 0xdcb96 */
void x87_math_error_entry(void); /* 0xedb2d */
#ifdef __WATCOMC__
#pragma aux sqrt_checked_domain_a4470 parm [] value [al] modify exact [eax]
#pragma aux sqrt_checked_a4472 parm [eax] value [al] modify exact [eax]
#pragma aux evaluate_x87_exp_dcb96 value [al] modify exact [eax]
#endif

double acos_neg_e7df4(double x);
double one_minus_pow_11b4bc(double arg);
double clamped_sin_acos_11b4e0(double arg);
double acos_neg_e7df4(double x); /* 0xe7df4 */
double one_minus_pow_11b4bc(double arg); /* 0x11b4bc */
double clamped_sin_acos_11b4e0(double arg); /* 0x11b4e0 */

/* The original entry clobbers EBX and ECX. */
double guest_fn_11b5a8_x(ef_addr32 record, ef_addr32 profile, ef_addr32 segment,
                        ef_addr32 offset, double angle, double scale); /* 0x11b5a8, ret 16 */
double profile_term_11b5a8(uint32_t a, uint32_t d, uint32_t b, uint32_t c, double p, double q);
double profile_term_ratio_11b9ac(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t e, double p, double q);
double profile_term_11b5a8(uint32_t a, uint32_t d, uint32_t b, uint32_t c, double p, double q); /* 0x11b5a8 */
double profile_term_ratio_11b9ac(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t e, double p, double q); /* 0x11b9ac */

double ln_checked_fa362(double x);
double ln_checked_fa362(double x); /* 0xfa362 */

double asin_deb1a(double x);
double asin_deb1a(double x); /* 0xdeb1a */

void plane_from_points_ce0e8(uint32_t dst, float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3);
void view_plane_ce268(uint32_t dst, float p1, float p2, float p3, float p4);
void rebuild_clip_planes_ce354(void);
void set_view_shift_dc334(uint32_t a, uint32_t b);
void plane_from_points_ce0e8(uint32_t dst, float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3); /* 0xce0e8 */
void view_plane_ce268(uint32_t dst, float p1, float p2, float p3, float p4); /* 0xce268 */
void rebuild_clip_planes_ce354(void); /* 0xce354 */
void set_view_shift_dc334(uint32_t a, uint32_t b); /* 0xdc334 */

void patch_span_dc71b(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e);
void patch_span_dc71b(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); /* 0xdc71b */

void install_trap_handlers_9c8b4(uint32_t value);
void install_trap_handlers_9c8b4(uint32_t value); /* 0x9c8b4 */

double profile_ratio_11bf78(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s, double p, double q);
double profile_ratio_11b644(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s, double p, double q);
double profile_ratio_11bf78(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s, double p, double q); /* 0x11bf78 */
double profile_ratio_11b644(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s, double p, double q); /* 0x11b644 */

double profile_term_11b73c(uint32_t a, double p1, double p2);
double profile_diff_11b8d8(uint32_t a, uint32_t d, double x, double y);
double profile_diff_clamped_11b950(uint32_t a, uint32_t d, double x, double y);
double profile_term_11b73c(uint32_t a, double p1, double p2); /* 0x11b73c */
double profile_diff_11b8d8(uint32_t a, uint32_t d, double x, double y); /* 0x11b8d8 */
double profile_diff_clamped_11b950(uint32_t a, uint32_t d, double x, double y); /* 0x11b950 */

double profile_sum_11b6bc(uint32_t a, uint32_t d);
double profile_mix_11b3c8(uint32_t a, uint32_t d, double x, double y);
double profile_sum_11b6bc(uint32_t a, uint32_t d); /* 0x11b6bc */
double profile_mix_11b3c8(uint32_t a, uint32_t d, double x, double y); /* 0x11b3c8 */

double ratio_inverse_11bb80(uint32_t a, double x, double y);
void update_flight_coefficients_10a220(void);
double ratio_rotated_11baf8(uint32_t a, uint32_t d, uint32_t b, double p, double q, double r);
double ratio_inverse_11bb80(uint32_t a, double x, double y); /* 0x11bb80 */
double ratio_rotated_11baf8(uint32_t a, uint32_t d, uint32_t b, double p, double q, double r); /* 0x11baf8 */

double falloff_scaled_11bc40(uint32_t a, uint32_t d, double x);
double ratio_combo_11be48(uint32_t a, uint32_t d, uint32_t b, double p, double q);
double ratio_combo_sum_11bf28(uint32_t a, uint32_t d, uint32_t b, double p, double q, uint32_t v, double a0, double a1);
double falloff_scaled_11bc40(uint32_t a, uint32_t d, double x); /* 0x11bc40 */
double ratio_combo_11be48(uint32_t a, uint32_t d, uint32_t b, double p, double q); /* 0x11be48 */
double ratio_combo_sum_11bf28(uint32_t a, uint32_t d, uint32_t b, double p, double q, uint32_t v, double a0, double a1); /* 0x11bf28 */

void int_to_extended_eff6e(int32_t value, uint32_t out);
int32_t extended_to_int_efeff(uint32_t rec);
void combine_records_negated_ef942(uint32_t a, uint32_t b, uint32_t out);
uint32_t run_handler_stack_c425a(void);
uint32_t store_selector_fe610(void);
uint32_t dispatch_word_c5e56(uint32_t *esi);
#ifdef __WATCOMC__
void run_renderer_substream_c5f1c(ef_addr32 cursor);
#pragma aux run_renderer_substream_c5f1c parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void guest_fn_c5f08_x(void);
void render_transformed_substream_c6b80(ef_addr32 cursor);
void finish_renderer_stream(void); /* 0xc5e65 */
#ifdef __WATCOMC__
#pragma aux finish_renderer_stream parm [] modify exact []
#endif

#pragma aux render_transformed_substream_c6b80 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

void render_translated_object_c7f0c(ef_addr32 cursor);
#pragma aux render_translated_object_c7f0c parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
uint32_t render_global_shape_opcode_c74bc(uint32_t operand);
#pragma aux render_global_shape_opcode_c74bc parm [eax] value [eax] \
    modify exact [eax ebx ecx edx esi edi ebp]
uint32_t render_global_shape_c5d8f(uint32_t incoming_eax, uint32_t object_index);
#pragma aux render_global_shape_c5d8f parm routine [eax] value [eax] \
    modify exact [eax ebx ecx edx esi edi ebp]
ef_addr32 guest_fn_dead0_x(uint32_t key);
#pragma aux guest_fn_dead0_x parm routine [] value [eax] modify exact [eax ebx ecx edx]
void render_object_stream_a_c5551(uint32_t index);
#pragma aux render_object_stream_a_c5551 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void render_object_stream_b_c5681(uint32_t index);
#pragma aux render_object_stream_b_c5681 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void guest_fn_c54ef_x(void);
void prepare_renderer_line_c6370(ef_addr32 cursor);
#pragma aux prepare_renderer_line_c6370 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void guest_fn_c6428_x(void);
void guest_fn_d299c_x(void);
void guest_fn_fd518_x(void);
void draw_renderer_curve_c75d4(ef_addr32 cursor);
#pragma aux draw_renderer_curve_c75d4 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void guest_fn_c89cc_x(void);
void guest_fn_c89f4_x(void);
void draw_renderer_offset_quad_curves_c8820(ef_addr32 cursor);
#pragma aux draw_renderer_offset_quad_curves_c8820 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void guest_fn_c737c_x(void);
void guest_fn_c73b0_x(void);
void guest_fn_c8c78_x(void);
void draw_renderer_quad_curves_c71dc(ef_addr32 cursor);
#pragma aux draw_renderer_quad_curves_c71dc parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
void guest_fn_c7408_x(void);
void guest_fn_fd164_x(void);
void select_renderer_detail_c5e02(ef_addr32 cursor);
#pragma aux select_renderer_detail_c5e02 parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
#endif
uint32_t dispatch_relative_c5f08(uint32_t *esi);
uint32_t poll_device_ready_a42c4(void);
uint32_t dos_result_1084c0(uint32_t value, uint32_t carry);
void int_to_extended_eff6e(int32_t value, uint32_t out); /* 0xeff6e */
int32_t extended_to_int_efeff(uint32_t rec); /* 0xefeff */
void combine_records_negated_ef942(uint32_t a, uint32_t b, uint32_t out); /* 0xef942 */
uint32_t run_handler_stack_c425a(void); /* 0xc425a */
ef_addr32 drain_renderer_handler_stack_c4281(ef_addr32 cursor); /* 0xc4281 */
uint32_t store_selector_fe610(void); /* 0xfe610 */
uint32_t dispatch_word_c5e56(uint32_t *esi); /* 0xc5e56 */
uint32_t dispatch_relative_c5f08(uint32_t *esi); /* 0xc5f08 */
uint32_t poll_device_ready_a42c4(void); /* 0xa42c4 */
uint32_t dos_result_1084c0(uint32_t value, uint32_t carry); /* 0x1084c0 */


void int_to_extended_eff6e(int32_t value, uint32_t out); /* 0xeff6e */
int32_t extended_to_int_efeff(uint32_t rec); /* 0xefeff */
void combine_records_negated_ef942(uint32_t a, uint32_t b, uint32_t out); /* 0xef942 */
uint32_t run_handler_stack_c425a(void); /* 0xc425a */
uint32_t poll_device_ready_a42c4(void); /* 0xa42c4 */

uint32_t install_timer_vector_235(uint32_t value);
uint32_t find_next_decfb(uint32_t dta);
uint32_t find_first_decde(uint32_t name, uint32_t attr, uint32_t dta);
uint32_t swap_word_c5372(uint32_t *ebx);
void scale_entry_c552e(uint32_t index);
void scale_entry_c565e(uint32_t index);
uint32_t install_timer_vector_235(uint32_t value); /* 0x235 */
uint32_t find_next_decfb(uint32_t dta); /* 0xdecfb */
uint32_t find_first_decde(uint32_t name, uint32_t attr, uint32_t dta); /* 0xdecde */
uint32_t swap_word_c5372(uint32_t *ebx); /* 0xc5372 */
void scale_entry_c552e(uint32_t index); /* 0xc552e */
void scale_entry_c565e(uint32_t index); /* 0xc565e */
void load_parameters_scale_entry_c5518(uint32_t index); /* 0xc5518 ESI */
void load_parameters_scale_entry_c5648(uint32_t index); /* 0xc5648 ESI */
void load_parameters_scale_entry_c5764(uint32_t index); /* 0xc5764 ESI */
void render_object_stream_c_c579d(uint32_t index); /* 0xc579d ESI, native */

uint32_t set_timer_vector_23b(uint32_t handler, uint32_t skip, uint32_t *carry);
#ifdef __WATCOMC__
void dispatch_swapped_c4e3b(ef_addr32 record);
#pragma aux dispatch_swapped_c4e3b parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
#endif
uint32_t set_timer_vector_23b(uint32_t handler, uint32_t skip, uint32_t *carry); /* 0x23b */

void draw_object_disc_c680b(uint32_t *esi);
uint32_t add_patched_offsets_c8c34(uint32_t *edi);
void draw_object_disc_c680b(uint32_t *esi); /* 0xc680b */
uint32_t add_patched_offsets_c8c34(uint32_t *edi); /* 0xc8c34 */

uint32_t set_view_shift_pair_c8720(uint32_t *esi);
uint32_t set_view_shift_pair_c8720(uint32_t *esi); /* 0xc8720 */

uint64_t probe_vectors_9c243(uint32_t value); /* 0x9c243 */

uint32_t project_four_vertices_c73b0(void);
uint32_t project_four_vertices_c73b0(void); /* 0xc73b0 */

void set_record_flags_ee420(uint32_t eax, uint32_t ebp);
void install_int35_eddfe(void);
void init_record_ef41f(uint32_t ebp);
void set_record_flags_ee420(uint32_t eax, uint32_t ebp); /* 0xee420 */
void install_int35_eddfe(void); /* 0xeddfe */
void restore_x87_emulator_eddc3(void); /* 0xeddc3 */
void init_record_ef41f(uint32_t ebp); /* 0xef41f */

uint32_t decode_distance_10db7e(uint32_t *esi, uint32_t *eax, uint32_t ebp, uint32_t ecx);
uint32_t alloc_picture_c3670(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t size);
uint32_t decode_distance_10db7e(uint32_t *esi, uint32_t *eax, uint32_t ebp, uint32_t ecx); /* 0x10db7e */
uint32_t alloc_picture_c3670(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t size); /* 0xc3670 */

void mix_samples_1177ad(uint32_t *esi, uint32_t *ecx, uint32_t edx, uint32_t *edi);
void mix_samples_1177ad(uint32_t *esi, uint32_t *ecx, uint32_t edx, uint32_t *edi); /* 0x1177ad */

void vector_length_1600c4(uint32_t *esi, uint32_t edi, uint32_t *ebp);
void decode_pair_table_10dbc1(uint32_t *esi, uint32_t *eax, uint32_t *edx, uint32_t *edi, uint32_t ebp);
void vector_length_1600c4(uint32_t *esi, uint32_t edi, uint32_t *ebp); /* 0x1600c4 */
void decode_pair_table_10dbc1(uint32_t *esi, uint32_t *eax, uint32_t *edx, uint32_t *edi, uint32_t ebp); /* 0x10dbc1 */

uint32_t decode_symbol_10db10(uint32_t *esi, uint32_t *eax, uint32_t ebp);
uint32_t decode_symbol_10db10(uint32_t *esi, uint32_t *eax, uint32_t ebp); /* 0x10db10 */

void normalize_double_ebe17(uint32_t *eax, uint32_t *edx, uint32_t *esi, uint32_t *edi);
void normalize_double_ebe17(uint32_t *eax, uint32_t *edx, uint32_t *esi, uint32_t *edi); /* 0xebe17 */


void restore_timer_vector_1110c5(void);
void restore_timer_vector_1110c5(void); /* 0x1110c5 */

uint32_t remap_handler_c4310(uint32_t eax);
void remap_frame_fcc01(uint32_t ebp);
void remap_iret_frame_fcc6f(uint32_t ebp);
uint32_t remap_handler_c4310(uint32_t eax); /* 0xc4310 */
void remap_frame_fcc01(uint32_t ebp); /* 0xfcc01 */
void remap_iret_frame_fcc6f(uint32_t ebp); /* 0xfcc6f */

void scanf_store_count_108976(uint32_t eax, uint32_t edx, uint32_t ebx);
uint32_t scanf_char_108802(uint32_t eax, uint32_t edx);
uint32_t scanf_string_108888(uint32_t eax, uint32_t edx);
uint32_t scanf_set_108a17(uint32_t eax, uint32_t edx, uint32_t ebx);
void scanf_store_count_108976(uint32_t eax, uint32_t edx, uint32_t ebx); /* 0x108976 */
uint32_t scanf_char_108802(uint32_t eax, uint32_t edx); /* 0x108802 */
uint32_t scanf_string_108888(uint32_t eax, uint32_t edx); /* 0x108888 */
uint32_t scanf_set_108a17(uint32_t eax, uint32_t edx, uint32_t ebx); /* 0x108a17 */

int32_t scanf_integer_108ddb(ef_addr32 stream, ef_addr32 arguments,
                            int32_t base, uint32_t allow_sign); /* 0x108ddb */

int32_t scanf_float_108afd(uint32_t eax, uint32_t edx);
int32_t scanf_float_108afd(uint32_t eax, uint32_t edx); /* 0x108afd */

int32_t scanf_core_1084d3(uint32_t eax, uint32_t edx, uint32_t ebx);
int32_t scanf_core_1084d3(uint32_t eax, uint32_t edx, uint32_t ebx); /* 0x1084d3 */

int32_t sscanf_core_df248(uint32_t eax, uint32_t edx, uint32_t ebx);
int32_t sscanf_df26f(ef_addr32 str, ef_addr32 fmt, ...);
int32_t sscanf_core_df248(uint32_t eax, uint32_t edx, uint32_t ebx); /* 0xdf248 */
int32_t sscanf_df26f(ef_addr32 str, ef_addr32 fmt, ...); /* 0xdf26f */

void dos_commit_f44(void);
double signed_constant_120a07(double st0, uint32_t ebx);
double load_extended_120a2d(uint32_t esi, uint32_t ebx);
double reduce_angle_b45b6(double st0, uint32_t c2);
void dos_commit_f44(void); /* 0xf44 */
double signed_constant_120a07(double st0, uint32_t ebx); /* 0x120a07 */
double load_extended_120a2d(uint32_t esi, uint32_t ebx); /* 0x120a2d */
double reduce_angle_b45b6(double st0, uint32_t c2); /* 0xb45b6 */

void interp_blend_10a164(uint32_t eax, uint32_t edx, uint32_t ebx);
void interp_blend_10a164(uint32_t eax, uint32_t edx, uint32_t ebx); /* 0x10a164 */

void timer_reprogram_110f6f(void);
void timer_reprogram_110f6f(void); /* 0x110f6f */

void combine_globals_119a54(void);
void combine_globals_119a54(void); /* 0x119a54 */

uint32_t lookup_pair_113af0(ef_addr32 a0);
uint32_t claim_slot_113c7c(ef_addr32 obj);
uint32_t lookup_pair_113af0(ef_addr32 a0); /* 0x113af0 */
uint32_t claim_slot_113c7c(ef_addr32 obj); /* 0x113c7c */

uint32_t send_303_104504(ef_addr32 obj);
uint32_t send_303_104504(ef_addr32 obj); /* 0x104504 */

void accum_cross_119f10(uint32_t eax, uint32_t edx);
void accum_cross_119f10(uint32_t eax, uint32_t edx); /* 0x119f10 */

uint32_t lookup_pair_106514(ef_addr32 a0);
uint32_t lookup_pair_106514(ef_addr32 a0); /* 0x106514 */

void combine_globals_1199c8(void);
void combine_globals_1199c8(void); /* 0x1199c8 */

void age_record_chain_a00e8(void);
void age_record_chain_a00e8(void); /* 0xa00e8 */

void patch_rotation_immediates_dc519(uint32_t a0, uint32_t a1);
void rotate_matrix_c5cd3(ef_addr32 a0);
void patch_rotation_immediates_dc519(uint32_t a0, uint32_t a1); /* 0xdc519 */
void rotate_matrix_c5cd3(ef_addr32 a0); /* 0xc5cd3 */

void combine_globals_119938(void);
void combine_globals_119938(void); /* 0x119938 */

uint32_t poll_device_106d34(ef_addr32 obj, uint32_t duration);
uint32_t poll_device_106d34(ef_addr32 obj, uint32_t duration); /* 0x106d34 */

void build_matrix_11c4ec(ef_addr32 out, ef_addr32 rec);
void build_matrix_11c4ec(ef_addr32 out, ef_addr32 rec); /* 0x11c4ec */

uint32_t heap_alloc_110410(uint32_t size, uint32_t seg, ef_addr32 heap);
uint32_t heap_alloc_110410(uint32_t size, uint32_t seg, ef_addr32 heap); /* 0x110410 */

void combine_globals_119844(void);
void combine_globals_119844(void); /* 0x119844 */

void rotate_add_patch_c5c24(ef_addr32 a0);
void rotate_add_patch_c5c24(ef_addr32 a0); /* 0xc5c24 */

double box_measure_11b040(ef_addr32 obj, double limit);
double box_measure_11b040(ef_addr32 obj, double limit); /* 0x11b040 */

uint32_t setup_rotation_c4565(uint32_t *esi);
uint32_t setup_rotation_c4565(uint32_t *esi); /* 0xc4565 */

void decode_planes_10dfec(ef_addr32 dst, ef_addr32 src);
void decode_planes_10dfec(ef_addr32 dst, ef_addr32 src); /* 0x10dfec */

double frexp_120a60(double x, ef_addr32 exp_out);
double frexp_120a60(double x, ef_addr32 exp_out); /* 0x120a60 */

void setup_rotation_args_16000c(uint32_t a8, uint32_t ac, uint32_t a10, uint32_t a14,
	uint32_t a18, uint32_t a1c, uint32_t a20, uint32_t a24);
void setup_rotation_args_16000c(uint32_t a8, uint32_t ac, uint32_t a10, uint32_t a14, uint32_t a18, uint32_t a1c, uint32_t a20, uint32_t a24); /* 0x16000c */

void heap_free_1104b8(uint32_t ptr, uint32_t seg, uint32_t heap);
void heap_free_1104b8(uint32_t ptr, uint32_t seg, uint32_t heap); /* 0x1104b8 */

void heap_free_find_fa9d2(uint32_t ptr);
void heap_free_find_fa9d2(uint32_t ptr); /* 0xfa9d2 */

void divide_soft_mantissa_with_remainder(uint32_t *words);
void mantissa_div_f064b(uint32_t *r);
void mantissa_div_f064b(uint32_t *r); /* 0xf064b */

uint32_t ext_div_f05e5(ef_addr32 a, ef_addr32 b);
uint32_t ext_div_f05e5(ef_addr32 a, ef_addr32 b); /* 0xf05e5 */

void box_record_fill_10a0d4(ef_addr32 dst, ef_addr32 src);
void box_record_fill_10a0d4(ef_addr32 dst, ef_addr32 src); /* 0x10a0d4 */

void rotate_add_words_e9b38(ef_addr32 words, uint32_t ang_edi, uint32_t ang_esi, uint32_t ang_ebx, ef_addr32 vec);
void rotate_add_words_e9b38(ef_addr32 words, uint32_t ang_edi, uint32_t ang_esi, uint32_t ang_ebx, ef_addr32 vec); /* 0xe9b38 */

void build_curve_tables_d6340(uint32_t k0_bits, uint32_t k1_bits, uint32_t k2_bits);
void build_curve_tables_d6340(uint32_t k0_bits, uint32_t k1_bits, uint32_t k2_bits); /* 0xd6340 */

void unit_rotation_matrix_7215c(int32_t unit);
void unit_rotation_matrix_7215c(int32_t unit); /* 0x7215c */

void rotation_matrix_88e98(double a, double b, double c, ef_addr32 out);
void rotation_matrix_88e98(double a, double b, double c, ef_addr32 out); /* 0x88e98 */

void init_pattern_display_e4188(void);
void init_pattern_display_e4188(void); /* 0xe4188 */

int32_t calendar_day_index_10e872(ef_addr32 p, int32_t year);
int32_t calendar_day_index_10e872(ef_addr32 p, int32_t year); /* 0x10e872 */

void rotate_view_pair_119acc(void);
void rotate_view_pair_119acc(void); /* 0x119acc */

void angles_from_vector_118770(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, ef_addr32 out1, ef_addr32 out2, ef_addr32 out3);
void angles_from_vector_118770(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, ef_addr32 out1, ef_addr32 out2, ef_addr32 out3); /* 0x118770 */

ef_addr32 parse_time_string_10edda(ef_addr32 str, ef_addr32 buf, ef_addr32 out);
ef_addr32 parse_time_string_10edda(ef_addr32 str, ef_addr32 buf, ef_addr32 out); /* 0x10edda */

uint32_t shutdown_serial_port_e0a90(void);
uint32_t shutdown_serial_port_e0a90(void); /* 0xe0a90 */

uint32_t dpmi_present_11cda5(void);
uint32_t dos_write_110393(uint32_t handle, uint32_t buffer, uint32_t count);
uint32_t dpmi_present_11cda5(void); /* 0x11cda5 */
uint32_t dos_write_110393(uint32_t handle, uint32_t buffer, uint32_t count); /* 0x110393 */

void dosx_int21_2502_3f8(uint32_t a, uint32_t b, uint32_t c);
void dosx_int21_2506_484(uint32_t a, uint32_t b, uint32_t c, uint32_t selector);
void dosx_int21_2502_3f8(uint32_t a, uint32_t b, uint32_t c); /* 0x3f8 */
void dosx_int21_2506_484(uint32_t a, uint32_t b, uint32_t c,
                         uint32_t selector); /* 0x484 */

void draw_textured_span_ff3bc(void);
void draw_textured_span_ff3bc(void); /* 0xff3bc */

uint32_t process_name_table_7a738(void);
uint32_t process_name_table_7a738(void); /* 0x7a738 */

uint32_t dos_read_115871(uint32_t handle, uint32_t buffer, uint32_t count);
uint32_t dos_read_115871(uint32_t handle, uint32_t buffer, uint32_t count); /* 0x115871 */

uint8_t serial_read_packet_107070(ef_addr32 rec, uint32_t timeout);
uint8_t serial_read_packet_107070(ef_addr32 rec, uint32_t timeout); /* 0x107070 */

void accum_depth_force_11a5c0(ef_addr32 obj);
void accum_depth_force_11a5c0(ef_addr32 obj); /* 0x11a5c0 */

double record_term_2ccf0(uint32_t sel, uint32_t idx, double a, double b);
double record_term_2ccf0(uint32_t sel, uint32_t idx, double a, double b); /* 0x2ccf0 */

uint32_t apply_defaults_105c94(ef_addr32 state, ef_addr32 params); /* 0x105c94 */

void load_named_resource_e3cac(ef_addr32 p);
void load_named_resource_e3cac(ef_addr32 p); /* 0xe3cac */

uint32_t load_file_105070(ef_addr32 name, ef_addr32 buffer);
uint32_t load_file_105070(ef_addr32 name, ef_addr32 buffer); /* 0x105070 */

void restore_int23_11ce30(void);
void divide_x87_stack_11f6d8(void); /* 0x11f6d8 */
void dispatch_x87_divide(uint32_t opcode); /* 0x11f7ef */
#ifdef __WATCOMC__
#pragma aux dispatch_x87_divide parm [eax] modify exact [eax]
#endif

#ifdef __WATCOMC__
#pragma aux divide_x87_stack_11f6d8 parm [] modify exact [eax]
#endif
void restore_int1b_11cfe4(void); /* 0x11cfe4 */
#ifdef __WATCOMC__
#pragma aux restore_int1b_11cfe4 parm [] modify exact [eax]
#endif
void install_int23_11d01c(void); /* 0x11d01c */
void install_int1b_11d135(void); /* 0x11d135 */
#ifdef __WATCOMC__
#pragma aux install_int23_11d01c parm [] modify exact [eax]
#pragma aux install_int1b_11d135 parm [] modify exact [eax]
#endif
void restore_int23_11ce30(void); /* 0x11ce30 */

void midpoint_offset_a2500(ef_addr32 p);
void midpoint_offset_a2500(ef_addr32 p); /* 0xa2500 */

void offset_project_86e44(ef_addr32 outp);
void offset_project_86e44(ef_addr32 outp); /* 0x86e44 */

uint32_t start_positional_sound_7fcdc(uint32_t eax, ef_addr32 edx);
uint32_t start_positional_sound_7fcdc(uint32_t eax, ef_addr32 edx); /* 0x7fcdc */

void update_best_direction_8a1dc(ef_addr32 obj);
void update_best_direction_8a1dc(ef_addr32 obj); /* 0x8a1dc */

void apply_rotated_offset_95bf4(void);
void apply_rotated_offset_95bf4(void); /* 0x95bf4 */

void reset_unit_slot_775f0(uint32_t eax, uint32_t edx);
void reset_unit_slot_775f0(uint32_t eax, uint32_t edx); /* 0x775f0 */

void update_control_scaling_10944c(void);
void update_control_scaling_10944c(void); /* 0x10944c */

void advance_object_89e08(ef_addr32 obj);
void advance_object_89e08(ef_addr32 obj); /* 0x89e08 */


void guest_fn_8b8(uint32_t code, ef_addr32 block); /* 0x8b8 */

void update_unit_vector_75344(int16_t unit);
void update_unit_vector_75344(int16_t unit); /* 0x75344 */

void write_config_entry_a2a90(ef_addr32 name, ef_addr32 data, ef_addr32 table, uint8_t type);
void write_config_entry_a2a90(ef_addr32 name, ef_addr32 data, ef_addr32 table, uint8_t type); /* 0xa2a90 */

uint32_t guest_fn_f8624(ef_addr32 object, ef_addr32 list,
                        ef_addr32 claim_context, int32_t packed_index); /* 0x000f8624 */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_f8624 parm [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx ecx edx]
uint32_t assign_flight_types_f8624(ef_addr32 squadron, ef_addr32 request, ef_addr32 list,
                                   int16_t owner); /* 0xf8624, flight_types.c */
#endif

/* views_sequences.c: recovered prefix of Views.c ReadGenSeqs at 0x30214. */
void init_gen_sequence_slots_30214(void);
void read_gen_sequences_prefix_30214(ef_addr32 frame);
void guest_tactcom_view_name_guard_30407(ef_addr32 stream);
void guest_tactcom_view_string_guard_3053d(ef_addr32 stream, uint32_t capacity);
void guest_tactcom_view_string_guard_30577(ef_addr32 stream, uint32_t capacity);
double guest_tactcom_view_decimal_9d55d(ef_addr32 stream);
void guest_tactcom_view_unknown_option_boundary_310d8(ef_addr32 stream);
void guest_tactcom_view_count_boundary_31116(ef_addr32 stream);
void guest_tactcom_view_release_stream_9d088(ef_addr32 stream);
void guest_tactcom_view_close_handle_9ce84(uint32_t handle);
void guest_tactcom_view_invalid_index_boundary_3120b(ef_addr32 stream);
void init_sequence_list_slots_2ff44(void);
void read_sequence_lists_prefix_2ff44(ef_addr32 frame);
void read_sequence_lists_2ff44(void);
void guest_tactcom_sequence_missing_camera_300e6(ef_addr32 stream);
void guest_tactcom_sequence_entry_boundary_3010e(ef_addr32 stream);
void guest_tactcom_sequence_string_guard_3001d(ef_addr32 stream,
                                                uint32_t capacity, uint32_t site);

/* Callback helper clobbers must be visible to separately compiled callers.
 * Their indirect-call shim uses ECX to hold the callback address. */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_callptr_eax_ret_x parm [eax] [edx] modify [eax ecx edx]
#pragma aux reallocate_heap_e8651 parm [eax] [edx] value [eax] modify [eax edx]
#pragma aux guest_callptr_eaxedx_ret_x parm [eax] [edx] [ebx] modify [eax ecx edx]
#pragma aux guest_callptr_eax_x parm [eax] [edx] modify [eax ecx edx]
#endif

/* Original callers clean the stack (plain `ret`); keep Watcom register
 * arguments in EAX/EDX/EBX/ECX but let the caller pop the rest. Found by the
 * static ret-immediate check (tools/abi_check.py). */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux reset_loop_state_1d318 parm caller [eax] [edx] [ebx] [ecx] /* 0x1d318 */
#pragma aux draw_linked_pages_2c600 parm caller [eax] [edx] [ebx] [ecx] /* 0x2c600 */
#pragma aux draw_hotspots_453f4 parm caller [eax] [edx] [ebx] [ecx] /* 0x453f4 */
#pragma aux convert_scene_scalar parm caller [eax] [edx] [ebx] [ecx] /* 0x88d84 */
#pragma aux finish_record_range_d710c parm caller [] modify [eax ebx ecx edx] /* 0xd710c */
#pragma aux restore_rect_list_e516c parm caller [eax] [edx] [ebx] [ecx] /* 0xe516c */
#pragma aux copy_rows_to_screen_eb0b0 parm caller [] modify [eax ebx ecx edx] /* 0xeb0b0 */
#pragma aux run_section_two_f4d0c parm caller [eax] [edx] [ebx] [ecx] /* 0xf4d0c */
#pragma aux trace_call_101e80 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x101e80 */
#pragma aux trace_call_101f08 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x101f08 */
#pragma aux report_bad_record_d68 parm caller [] modify [eax ebx ecx edx] /* 0xd68 */
#pragma aux far_to_linear_9c024 parm caller [] value [eax] modify [eax ecx edx] /* 0x9c024 */
#pragma aux high_word_9c1a1 parm caller [] value [eax] modify [eax ecx] /* 0x9c1a1 */
#pragma aux identity_9c1b1 parm caller [] value [eax] modify [eax ecx] /* 0x9c1b1 */
#pragma aux trace_call_101ed4 parm caller [] modify [eax ebx ecx edx] /* 0x101ed4 */
#pragma aux trace_call_102488 parm caller [] modify [eax ebx ecx edx] /* 0x102488 */
#pragma aux trace_call_1027cc parm caller [] modify [eax ebx ecx edx] /* 0x1027cc */
#pragma aux load_file_105070 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x105070 */
#pragma aux set_range_106718 parm caller [] modify [eax edx] /* 0x106718 */
#pragma aux resume_object_106894 parm caller [] modify [eax ebx ecx edx] /* 0x106894 */
#pragma aux set_timer_divisor_110f0c parm caller [] modify [eax] /* 0x110f0c */
#pragma aux scale_110f3c parm caller [] value [eax] modify [eax ecx edx] /* 0x110f3c */
#pragma aux get_realmode_vector_111118 parm caller [] value [eax] modify [eax ecx edx] /* 0x111118 */
#pragma aux set_rm_vector_111142 parm caller [] modify [eax ecx edx] /* 0x111142 */
#pragma aux restore_flags_1111e5 parm caller [] modify [eax] /* 0x1111e5 */
#pragma aux guest_fn_1111ca parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_106894 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_111142 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_110f0c parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_1027cc parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_111118_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_1111b1_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_106718_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux forward_to_1111e5_101f78 parm caller [] modify [eax ebx ecx edx] /* 0x101f78 */
#pragma aux trace_call_101f88 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x101f88 */
#pragma aux trace_call_1023d8 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1023d8 */
#pragma aux trace_call_10242c parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x10242c */
#pragma aux trace_call_1024b4 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1024b4 */
#pragma aux trace_call_102508 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x102508 */
#pragma aux trace_call_102590 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x102590 */
#pragma aux trace_call_1026fc parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1026fc */
#pragma aux trace_call_102738 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x102738 */
#pragma aux trace_call_1028f4 parm caller [] modify [eax ecx edx] /* 0x1028f4 */
#pragma aux trace_call_102f60 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x102f60 */
#pragma aux trace_call_102fb4 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x102fb4 */
#pragma aux trace_call_10303c parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x10303c */
#pragma aux trace_call_1030bc parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1030bc */
#pragma aux trace_call_1031cc parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1031cc */
#pragma aux trace_call_1034b0 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1034b0 */
#pragma aux trace_call_103778 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x103778 */
#pragma aux trace_call_103b08 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x103b08 */
#pragma aux trace_call_103c28 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x103c28 */
#pragma aux destroy_record_104464 parm caller [] modify [eax ebx ecx edx] /* 0x104464 */
#pragma aux file_size_by_name_105024 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x105024 */
#pragma aux send_record_size_message_1052f0 parm caller [] modify [eax ebx ecx edx] /* 0x1052f0 */
#pragma aux destroy_sound_object_105da0 parm caller [] modify [eax ebx ecx edx] /* 0x105da0 */
#pragma aux load_resource_106464 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x106464 */
#pragma aux find_open_entry_1065c8 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1065c8 */
#pragma aux deactivate_record_1068b8 parm caller [] modify [eax ebx ecx edx] /* 0x1068b8 */
#pragma aux dword_shr8_1115f0 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x1115f0 */
#pragma aux teardown_record_1115fc parm caller [] modify [eax ebx ecx edx] /* 0x1115fc */
#pragma aux send_pending_count_message_111df0 parm caller [] modify [eax ebx ecx edx] /* 0x111df0 */
#pragma aux append_midi_event_111e40 parm caller [] modify [eax ebx ecx edx] /* 0x111e40 */
#pragma aux append_midi_block_111ed4 parm caller [] modify [eax ebx ecx edx] /* 0x111ed4 */
#pragma aux read_varlen_111f20 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x111f20 */
#pragma aux find_chunk_111f84 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x111f84 */
#pragma aux get_channel_value_112048 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x112048 */
#pragma aux release_matching_slots_11288c parm caller [] modify [eax ebx ecx edx] /* 0x11288c */
#pragma aux reset_table_record_112b1c parm caller [] modify [eax ebx ecx edx] /* 0x112b1c */
#pragma aux reset_table_record_and_link_112bbc parm caller [] modify [eax ebx ecx edx] /* 0x112bbc */
#pragma aux send_channel_volumes_112bd8 parm caller [] modify [eax ebx ecx edx] /* 0x112bd8 */
#pragma aux release_record_array_113398 parm caller [] modify [eax ebx ecx edx] /* 0x113398 */
#pragma aux load_resource_113a40 parm caller [] value [eax] modify [eax ebx ecx edx] /* 0x113a40 */
#pragma aux trace_and_mark_113cf4 parm caller [] modify [eax ebx ecx edx] /* 0x113cf4 */
#pragma aux start_record_11402c parm caller [] modify [eax ebx ecx edx] /* 0x11402c */
#pragma aux reset_controllers_114058 parm caller [] modify [eax ebx ecx edx] /* 0x114058 */
#pragma aux activate_record_114170 parm caller [] modify [eax ebx ecx edx] /* 0x114170 */
#pragma aux set_record_field_1141a0 parm caller [] modify [eax ebx ecx edx] /* 0x1141a0 */
#pragma aux start_value_ramp_1141b0 parm caller [] modify [eax ebx ecx edx] /* 0x1141b0 */
#pragma aux refresh_player_channels_1142cc parm caller [] modify [eax ebx ecx edx] /* 0x1142cc */
#pragma aux dispatch_midi_event_1149e0 parm caller [] modify [eax ebx ecx edx] /* 0x1149e0 */
#pragma aux clear_buffer_117aa2 parm caller [] modify [eax ebx ecx edx] /* 0x117aa2 */
#endif
/* Original callee pops stack arguments (`ret N`); the registers named in the
 * signature stay register arguments. Found by tools/abi_check.py. */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_set_scale_pair_x parm routine [] modify [eax ebx ecx edx]
#pragma aux select_page_e3c6c parm routine [] /* 0xe3c6c, ret 4 */
#pragma aux reset_clip_bounds_c58cc parm routine [] modify exact [] /* 0xc58cc, ret 8 */
#pragma aux nop_9d774 parm routine [] /* 0x9d774, ret 8 */
#pragma aux set_owner_pair_2d894 parm routine [eax] modify exact [] /* 0x2d894, AX + 2 stack, ret 8 */
#pragma aux pack_runtime_position parm routine [eax] [edx] [ecx] /* 0x106b0, ret 4 */
#pragma aux send_packet_41 parm routine [edx] [ebx] [ecx] /* 0x55b44, ret 4 */
/* Original returns with a plain ret: stack arguments are caller-cleaned (abi_check.py, 2026-11-11). */
#pragma aux extender_call_252b_9c220 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux probe_vectors_9c243 parm caller [] value [edx eax] modify [eax ebx ecx edx]
#pragma aux extender_call_3502_9c27c parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux extender_call_3504_9c2bb parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux extender_range_9c2d3 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux install_trap_handlers_9c8b4 parm caller [] modify [eax ebx ecx edx]
#pragma aux unpack_planes_c38cc parm caller [] modify [eax ebx ecx edx]
#pragma aux copy_rows_eb174 parm caller [] modify [eax ebx ecx edx]
#pragma aux traced_lookup_102028 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux send_guarded_message_103e0c parm caller [] modify [eax ebx ecx edx]
#pragma aux parse_number_103e5c parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux send_303_104504 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux dos_alloc_block_1047e4 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux dos_range_104840 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux dos_range_1048b4 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux lookup_pair_106514 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux reset_stream_block_106644 parm caller [] modify [eax ebx ecx edx]
#pragma aux flush_pending_slots_112808 parm caller [] modify [eax ebx ecx edx]
#pragma aux lookup_pair_113af0 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux classify_record_113b78 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux claim_slot_113c7c parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux advance_text_cursor_11451c parm caller [] modify [eax ebx ecx edx]
#pragma aux select_animation_11458c parm caller [] modify [eax ebx ecx edx]
/* Stack-cleaning originals preserve every register but the result; hybrid_link adds no
 * register-saving trampoline for them (abi_check.py --stack-clobbers). */
#pragma aux read_four_words_105a4 parm routine [eax] [edx] [ebx] [ecx] value [eax] modify [eax edx]
#pragma aux store_params_10710 parm routine [eax] [edx] [ebx] [ecx] modify [eax]
#pragma aux enter_mode_1a358 parm routine [] modify [eax edx esi ebp]
#pragma aux queue_grid_node_2a8ac parm routine [] modify [eax ebx ecx edx]
#pragma aux record_term_2ccf0 parm routine [eax] [edx] value [8087] modify [eax edx]
#pragma aux plot_double_pixel_fedfc parm routine [] modify exact []
#pragma aux plot_pixel_fee30 parm routine [] modify exact []
#pragma aux latch_view_vertex_c461c parm routine [] modify exact []
#pragma aux clip_point_pair_cea70 parm [eax] [edx] value [eax] modify exact [eax]
#pragma aux project_trail_pair_80410 parm [eax] [edx] value [eax] modify exact [eax edx]
#pragma aux draw_trail_segment_80568 parm [eax] [edx] [ebx] modify exact [eax ebx edx]
#pragma aux draw_effect_trails_8078c parm [eax] modify exact [eax]
#pragma aux rescale_dialog_widgets_35de0 parm routine [] modify [eax]
#pragma aux queue_request_36100 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx]
#pragma aux add_float_time_4fdf4 parm routine [eax] [edx] modify [eax]
#pragma aux scale_float_52eb0 parm routine [] value [8087] modify [eax]
#pragma aux send_command_packet_55f54 parm routine [eax] [edx] [ebx] [ecx] modify [eax ecx edx]
#pragma aux activate_node_65410 parm routine [eax] [edx] [ebx] [ecx] modify [eax edx]
#pragma aux estimate_coefficient_6c1f0 parm routine [] value [8087] modify [eax]
#pragma aux compute_turn_rate_6eaf4 parm routine [] modify [eax]
#pragma aux append_entry_7ff0c parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#pragma aux make_record_17_82000 parm routine [eax] [edx] [ebx] [ecx] value [eax] modify exact [eax edx]
#pragma aux fill_unit_entry_84ff0 parm routine [eax] [edx] modify [eax edx]
#pragma aux store_scaled_angles_88ddc parm routine [eax] modify [eax]
#pragma aux build_flight_direction_88fb4 parm routine [eax] modify [eax]
#pragma aux write_flight_angles_88ddc parm routine [eax] modify [eax]
#pragma aux build_flight_rotation_88e98 parm routine [] modify [eax]
#pragma aux rotation_matrix_88e98 parm routine [] modify [eax]
#pragma aux direction_vector_88fb4 parm routine [eax] modify [eax]
#pragma aux setup_camera_955c0 parm routine [eax] [edx] [ebx] [ecx] modify [eax ecx edx]
#pragma aux setup_external_view_95704 parm routine [eax] [edx] [ebx] [ecx] modify [eax ecx edx]
#pragma aux read_camera_record_97ca8 parm routine [eax] [edx] [ebx] [ecx] modify [eax ecx edx]
#pragma aux run_with_hook_9e094 parm routine [eax] [edx] [ebx] [ecx] value [al] modify [eax ebx ecx edx]
#pragma aux set_patch_dword_a45e4 parm routine [] modify [eax]
#pragma aux set_widget_params_a5b1c parm routine [eax] [edx] [ebx] [ecx] modify [eax edx]
#pragma aux file_size_a7b3c parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux pow_b3fec parm routine [] value [8087] modify [eax]
#pragma aux abs_double_b427c parm routine [] value [8087] modify [eax]
#pragma aux sign_double_b42b0 parm routine [] value [8087] modify [eax]
#pragma aux wrap_angle_b42f0 parm routine [] value [8087] modify [eax]
#pragma aux nth_match_exists_bd8c8 parm routine [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx edx]
#pragma aux set_params_and_run_c4654 parm routine [] modify [eax ebx ecx edx]
#pragma aux rotate_add_patch_c5c24 parm routine [] modify [eax]
#pragma aux rotate_matrix_c5cd3 parm routine [] modify [eax]
#pragma aux draw_arc_scaled_c98f8 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#pragma aux set_record_links_ca1c8 parm routine [eax] [edx] [ebx] [ecx] modify [eax edx]
#pragma aux guest_fn_d6340_x parm routine [] modify [eax ebx ecx edx]
#pragma aux build_curve_tables_d6340 parm routine [] modify [eax ebx edx]
#pragma aux set_view_shift_dc334 parm routine [] modify [eax ecx edx]
#pragma aux patch_rotation_immediates_dc519 parm routine [] modify exact [eax ebx ecx edx]
#pragma aux patch_span_dc71b parm routine [] modify [eax]
#pragma aux find_table_entry_dead0 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux store_args_and_shutdown_e474c parm routine [] modify [eax ebx ecx edx edi]
#pragma aux set_settings_e6120 parm routine [eax] [edx] [ebx] [ecx] modify [eax]
#pragma aux floor_e86f7 parm routine [] value [8087] modify [eax]
#pragma aux rotate_add_words_e9b38 parm routine [] modify [eax ebx ecx edx esi edi]
#pragma aux scale_vector3_ea8cc parm routine [eax] modify [eax]
#pragma aux parse_decimal_9d55d parm [eax] [edx] value [8087] modify exact [eax edx]
#pragma aux guest_fn_ebee4 parm routine [] value [8087] modify exact []
#pragma aux guest_fn_cd12e parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_e9e7c_x parm routine [eax] modify [eax]
#pragma aux guest_fn_e9cd8_x parm routine [eax] modify [eax]
#pragma aux guest_fn_dc1e9 parm [8087] [8087] value [8087] modify [eax ebx edi]
#pragma aux atan2_dc1e9 parm [8087] [8087] value [8087] modify [eax ebx edi]
#pragma aux atan_dc1d4 parm [8087] value [8087] modify [eax ebx edi]
#pragma aux tan_b45fa parm [8087] value [8087] modify [eax]
#pragma aux asin_deb1a parm [8087] value [8087] modify [eax ebx edi]
#pragma aux guest_fn_103778 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_104464 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_106634 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_106644 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_1068b8 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_10677c parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_10682c parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_9c2d3 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_1027a0 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_104504_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_106514_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_106464_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_1065c8_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_106708_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_113af0_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_113a40_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_113c7c_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_113d10_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_1141b0_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_113b78_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_11451c_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_1149e0_t parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux scale_to_angle_45fc4 parm routine [] value [eax] modify [eax]
#pragma aux scale_to_byte_4600c parm routine [] value [al] modify [eax]
#pragma aux set_record_scale_a56b0 parm routine [eax] modify [eax]
#pragma aux scale_view_x_ce0b0 parm routine [] value [8087] modify [eax]
#pragma aux scale_view_y_ce0cc parm routine [] value [8087] modify [eax]
#pragma aux forward_to_11b134_11b1b0 parm routine [eax] value [8087] modify [eax]
#pragma aux build_rotation_matrix_e9cd8 parm routine [eax] modify [eax]
#pragma aux euler_to_matrix_e9e7c parm routine [eax] modify [eax]
#pragma aux predict_unit_position_72f68 parm routine [eax] modify [eax]
#pragma aux ratio_scaled_11ba4c parm routine [eax] [edx] value [8087] modify [eax]
#pragma aux profile_term_11b73c parm routine [eax] value [8087] modify [eax]
#pragma aux profile_diff_11b8d8 parm routine [eax] [edx] value [8087] modify [eax]
#pragma aux profile_diff_clamped_11b950 parm routine [eax] [edx] value [8087] modify [eax]
#pragma aux profile_mix_11b3c8 parm routine [eax] [edx] value [8087] modify [eax edx]
#pragma aux ratio_inverse_11bb80 parm routine [eax] value [8087] modify [eax]
#pragma aux falloff_scaled_11bc40 parm routine [eax] [edx] value [8087] modify [eax]
#pragma aux box_measure_11b040 parm routine [eax] value [8087] modify [eax]
#pragma aux scale_by_table_ebee4 parm routine [] value [8087] modify [eax]
#pragma aux dispatch_menu_state_a9e70 modify [eax edi ebp]
#pragma aux latch_and_forward_b33ac modify [eax ebp]
#pragma aux guest_fn_f9ecd modify [eax ebp]
#pragma aux forward_record_d2110 modify [eax edi]
#pragma aux set_field_10679c parm caller [] modify [eax ebx ecx edx]
#pragma aux set_pair_106740 parm caller [] modify [eax ebx ecx edx]
#pragma aux stop_selected_10683c parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_1027f8 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_10288c parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_102644 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_102670 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_102774 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_1021f4 modify [eax ebx ecx edx]
#pragma aux guest_fn_10683c parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_10679c parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_1067cc parm caller [] modify [eax ebx ecx edx]
#pragma aux set_field_1067cc parm caller [] modify [eax ebx ecx edx]
#pragma aux init_entries_90a70 modify [eax ebx ecx]
#pragma aux guest_fn_33630 modify [eax ebx ecx]
#pragma aux guest_fn_cec00 modify [eax ebx ecx edx esi edi]
#pragma aux return_zero_10d9e0 modify [eax ebx]
#pragma aux guest_fn_1027f8 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_9c220 modify [eax ebx ecx edx]
#pragma aux guest_fn_b4620 modify [eax ebx]
#pragma aux guest_fn_5c9d4_x modify [eax edx edi]
#pragma aux dispatch_code_table_a_dcc98 modify [eax ebx ecx edx edi]
#pragma aux dispatch_code_table_b_dd164 modify [eax ebx ecx edx edi]
#pragma aux draw_glyph_dcf28 modify [eax ebx ecx edx edi]
#pragma aux highlight_widget_22e98 modify [eax edi]
#pragma aux show_title_sequence_97dcc modify [eax ebp]
#pragma aux guest_alloc_fmt_cc6c0 modify [eax ebx ecx]
#pragma aux guest_fn_106740_t parm caller [] modify [eax ebx ecx edx]
#pragma aux formatted_width_48d5c modify [eax ecx]
#pragma aux formatted_width_48da0 modify [eax ecx]
#pragma aux guest_fn_97dcc_x modify [eax ebp]
#pragma aux draw_text_large_dd4c4 modify [eax ebx ecx edx esi edi ebp]
#pragma aux draw_text_medium_dd5bc modify [eax ebx ecx edx esi edi ebp]
#pragma aux draw_text_small_dd6a0 modify [eax ebx ecx edx esi edi ebp]
#pragma aux fill_rect_clipped_cec00 modify [eax ebx ecx edx esi edi]
#pragma aux draw_text_font0_dd788 modify [eax ebx ecx edx esi edi ebp]
#pragma aux draw_cursor_ticks_5c9d4 modify [eax edx edi]
#pragma aux put_block2_feddc modify [eax ebx ecx esi]
#pragma aux select_shade_table_c47e0 modify [eax ebx ecx]
#pragma aux load_vertices_c48dc modify [eax ecx esi edi]
#pragma aux bsearch_10d9e3 modify [eax ebx ecx edx esi]
#pragma aux build_render_object_d2584 modify [eax ecx esi]
#pragma aux build_textured_object_d2634 modify [eax ecx esi]
#pragma aux project_if_outside_c46f8 modify [eax ebx ecx edx esi edi]
#pragma aux guest_fn_e7a7c_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux split_words_10e08d modify [eax ecx esi edi]
#pragma aux build_render_list_d2500 modify [eax ecx esi]
#pragma aux build_render_list_d2704 modify [eax ecx esi]
#pragma aux build_render_list_d2c84 modify [eax ecx esi]
#pragma aux build_render_list_d2d7c modify [eax ecx esi]
#pragma aux guest_fn_88ff8_x modify [eax edx edi]
#pragma aux angle_between_88ff8 modify [eax edx edi]
#pragma aux set_dos_vector_11d614 modify [eax ebx ecx]
#pragma aux bitstream_read_bits_10dc0d modify [eax ecx esi]
#pragma aux render_vertex_list_c8c78 modify [eax ebx ecx edx esi edi]
#pragma aux patch_view_shift_dc34e modify [eax ebx]
#pragma aux project_three_vertices_c7408 modify [eax ebx ecx edx esi edi ebp]
#pragma aux combine_records_negated_ef942 modify [eax esi]
#pragma aux dispatch_word_c5e56 modify [eax esi]
#pragma aux guest_fn_c5f08_x modify [eax esi]
#pragma aux guest_fn_c54ef_x modify [eax ecx edx]
#pragma aux guest_fn_c6428_x modify [eax ebx esi]
#pragma aux guest_fn_c89cc_x modify [eax ecx edx edi]
#pragma aux guest_fn_c89f4_x modify [eax ecx edx edi]
#pragma aux guest_fn_c73b0_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_c8c78_x modify [eax ebx ecx edx esi edi]
#pragma aux guest_fn_c7408_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux dispatch_relative_c5f08 modify [eax esi]
#pragma aux draw_object_disc_c680b modify [eax ebx ecx edx esi edi]
#pragma aux project_four_vertices_c73b0 modify [eax ebx ecx edx esi edi ebp]
#pragma aux setup_rotation_c4565 modify [eax ebx ecx edx edi ebp]
#pragma aux mantissa_div_f064b modify [eax ebx edx esi edi]
#pragma aux menu_op_a9bec modify [eax ebp]
#pragma aux heap_grow_10d80b modify [eax edi]
#pragma aux make_record_16_82024 parm routine [eax] [edx] value [eax] modify [eax edx]
#pragma aux close_handle_a7990 parm routine [] modify [eax ecx edx]
#pragma aux read_handle_a79d4 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux write_handle_a7a1c parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux seek_start_a7ab4 parm routine [] value [eax] modify [eax ebx edx]
#pragma aux seek_current_a7ac8 parm routine [] value [eax] modify [eax ebx edx]
#pragma aux seek_end_a7ae0 parm routine [] value [eax] modify [eax ebx edx]
#pragma aux discard_three_1105d0 parm routine [] modify [eax]
#pragma aux discard_two_1105d4 parm routine [] modify [eax]
#pragma aux record_word_16010e parm routine [] value [eax] modify [eax]
#pragma aux open_slot_a7900 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux open_slot_a7948 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux compare_remapped_palette_d660c parm routine [] value [eax] modify [eax ebx edx]
#pragma aux point_in_view_volume_ceb40 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux blit_transparent_cd957 parm routine [] modify [eax ebx ecx edx]
#pragma aux draw_table_sprite_cde00 parm routine [] modify [eax ebx ecx edx]
#pragma aux blit_masked_cd82c parm routine [] modify [eax ebx ecx edx]
#pragma aux set_scale_pair_c486c parm routine [] modify [eax ebx ecx edx]
#pragma aux draw_disc_fdf60 parm routine [] modify [eax ebx ecx edx]
#pragma aux load_named_resource_e3cac parm routine [] modify [eax ebx ecx edx]
#pragma aux clock_rate_difference_40870 parm routine [eax] [edx] [ebx] value [8087] modify [eax edx]
#pragma aux float_vector_length_53330 parm routine [] value [8087] modify [eax]
#pragma aux double_to_scaled_b4250 parm routine [] value [eax] modify [eax]
#pragma aux atan2_b4620 parm routine [] value [8087] modify [eax ebx]
#pragma aux square_double_b3fd0 parm routine [] value [8087] modify [eax]
#pragma aux cube_double_b3fdc parm routine [] value [8087] modify [eax]
#pragma aux level_below_11b694 parm routine [eax] value [8087] modify [eax]
#pragma aux level_above_11b6a8 parm routine [eax] value [8087] modify [eax]
#pragma aux sqrt_branch_11af14 parm routine [] value [8087] modify [eax]
#pragma aux queue_effect_slot_d35b0 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux alloc_object_entry_d36c4 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux ratio_sum_11ba7c parm routine [eax] [edx] [ebx] value [8087] modify [eax edx]
#pragma aux profile_term_ratio_11b9ac parm routine [eax] [edx] [ebx] [ecx] value [8087] modify [eax ebx ecx edx]
#pragma aux plane_from_points_ce0e8 parm routine [eax] modify [eax]
#pragma aux view_plane_ce268 parm routine [eax] modify [eax]
#pragma aux profile_ratio_11bf78 parm routine [eax] [edx] [ebx] [ecx] value [8087] modify [eax ebx ecx edx]
#pragma aux profile_ratio_11b644 parm routine [eax] [edx] [ebx] [ecx] value [8087] modify [eax ebx ecx edx]
#pragma aux ratio_rotated_11baf8 parm routine [eax] [edx] [ebx] value [8087] modify [eax ebx]
#pragma aux ratio_combo_11be48 parm routine [eax] [edx] [ebx] value [8087] modify [eax ebx]
#pragma aux ratio_combo_sum_11bf28 parm routine [eax] [edx] [ebx] value [8087] modify [eax ebx edx]
#pragma aux math_error_edb2d parm routine [] value [8087] modify [eax]
#pragma aux combine_record_value_ef97a parm routine [eax] [edx] [ebx] [ecx] modify [eax edx]
#pragma aux sin_scaled_f8278 parm routine [] value [8087] modify [eax]
#pragma aux cos_scaled_f8298 parm routine [] value [8087] modify [eax]
#pragma aux degrees_to_radians_f8250 parm routine [] value [8087] modify exact []
#pragma aux test_indexed_spatial_overlap parm routine [eax] [edx] modify [eax edx]
#pragma aux update_route_point_times_b52bc parm [eax] [edx] modify exact [eax ebx edx]
#pragma aux divide_by_scaled_word_f8314 parm routine [eax] value [8087] modify [eax]
#pragma aux fill_record_f8da8 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx edx]
#pragma aux build_row_table_fc39c parm routine [] modify exact [eax ecx]
#pragma aux guest_fn_fc39c parm routine [] modify exact [eax ecx]
#pragma aux project_vertices_fc8cc parm routine [] modify [eax ecx edx esi edi]
#pragma aux set_and_check_video_mode_fe710 parm routine [] value [eax] modify [eax ecx edx]
#pragma aux modf_10d9c6 parm routine [] value [8087] modify [eax]
#pragma aux decode_planes_10dfec parm routine [] modify [eax ecx]
#pragma aux classify_double_110130 parm routine [] modify [eax]
#pragma aux blend_angle_11aff4 parm routine [eax] value [8087] modify [eax ebx edi]
#pragma aux ratio_formula_11b134 parm routine [eax] value [8087] modify [eax]
#pragma aux one_minus_pow_11b4bc parm routine [] value [8087] modify [eax]
#pragma aux clamped_sin_acos_11b4e0 parm routine [] value [8087] modify [eax edi]
#pragma aux scaled_call_11b540 parm routine [] value [8087] modify [eax]
#pragma aux scaled_call_11b588 parm routine [] value [8087] modify [eax]
#pragma aux guest_fn_11b5a8_x parm routine [eax] [edx] [ebx] [ecx] value [8087] modify exact [eax ebx ecx]
#pragma aux profile_term_11b5a8 parm routine [eax] [edx] [ebx] [ecx] value [8087] modify [eax ebx ecx]
#pragma aux ratio_offset_11bab4 parm routine [eax] [edx] value [8087] modify [eax]
#pragma aux falloff_11bbdc parm routine [] value [8087] modify [eax]
#pragma aux combine_11bf00 parm routine [eax] value [8087] modify [eax]
#pragma aux scaled_ratio_11bfc8 parm routine [eax] value [8087] modify [eax]
#pragma aux frexp_120a60 parm routine [] value [8087] modify [eax]
#pragma aux setup_rotation_args_16000c parm routine [] modify [eax ebx ecx edx]
#pragma aux rotate_project_15c0ea parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux draw_table_sprite_440f4 parm routine [eax] [edx] [ebx] [ecx] [esi] modify [eax ebx ecx edx]
/* ST0-argument x87 helpers: Watcom would otherwise pass the double on the stack
 * (found by the cockpit bisect: 0xb41bc, 0xb427c). */
#pragma aux guest_fn_a4470 parm [8087] value [8087] modify [eax]
#pragma aux truncate_9d72c parm [8087] value [8087] modify exact []
#pragma aux smooth_camera_view_angles_32068 parm [] modify exact [eax]
#pragma aux smooth_camera_view_position_31e2c parm [] modify exact [eax]
#pragma aux poll_gameport_d66c2 parm [] value [eax] modify exact [eax ecx edx]
#pragma aux poll_gameport_cursor_d6960 parm [] modify exact [eax]
#pragma aux dispatch_view_entry_transition_f18a4 parm [eax] value [eax] modify exact [eax]
#pragma aux dispatch_view_shortcut_f1a70 parm [] value [eax] modify exact [eax]
#pragma aux dispatch_extended_view_entry_e1958 parm [eax] modify exact [eax]
#pragma aux reset_with_saved_byte_109070 parm [eax] [edx] [ebx] [ecx] value [eax] modify exact [eax]
#pragma aux edit_buffer_key_e6144 parm [eax] value [eax] modify exact [eax]
#pragma aux update_key_view_3122c parm [] modify exact [eax]
#pragma aux guest_fn_9d72c_x parm [8087] value [8087] modify [eax]
#pragma aux guest_fn_b45fa parm [8087] value [8087] modify [eax]
#pragma aux guest_fn_b45ac parm [8087] value [8087] modify [eax]
#pragma aux guest_fn_b45a2 parm [8087] value [8087] modify [eax]
#pragma aux guest_fn_b427c_x modify exact []
#pragma aux guest_fn_74fb4 modify [eax]
#pragma aux update_player_departure_712e8 modify exact [eax]
#pragma aux fly_runway_approach_7156c modify [eax]
#pragma aux steer_taxi_route_70a58 modify [eax]
#pragma aux update_chase_grid_view_6e59c modify exact [eax]
#pragma aux update_target_view_6f15c modify [eax]
#pragma aux guest_fn_239ac modify [eax]
#pragma aux guest_fn_294ec modify [eax]
#pragma aux guest_fn_24f08 modify [eax]
#pragma aux guest_fn_257d0 modify [eax]
#pragma aux guest_fn_25c98 modify [eax]
#pragma aux update_linked_unit_slots_770d4 parm [eax] modify exact [eax]
#pragma aux update_current_object_engagement_6c710 parm [] modify exact [eax]
#pragma aux refresh_scene_formation_37934 parm [eax] modify exact [eax]
#pragma aux scan_unit_contact_links_73500 parm [eax] modify exact [eax]
#pragma aux check_unit_link_candidate_73210 parm routine [eax] [edx] value [al] modify exact [eax edx]
#pragma aux guest_fn_2479c_x modify [eax ebx edx]
#pragma aux register_view_target_2479c parm [eax] [edx] [ebx] modify exact [eax ebx edx]
#pragma aux weapon_effective_range_28b80 parm [eax] [edx] modify exact [eax edx]
#pragma aux query_projected_object_position parm [eax] [edx] [ebx] value [eax] modify exact [eax ebx edx]
#pragma aux project_gun_impact_86968 parm [eax] [edx] value [al] modify exact [eax edx]
#pragma aux update_round_impacts_888cc modify exact [eax]
#pragma aux guest_fn_e86f7_x modify exact [ecx]
#pragma aux guest_fn_b42b0_x modify exact []
/* Fixed-point matrix products take a in ESI, b in EBX, out in EDI and clobber
 * EAX/ECX/EDX/EBP like the original (found by the cockpit bisect: 0xfcffb). */
#pragma aux matrix_mul_fcffb parm [esi] [ebx] [edi] modify exact [eax ecx edx ebp]
#pragma aux matrix_mul_transposed_fceb4 parm [esi] [ebx] [edi] modify exact [eax ecx edx ebp]
/* Indirect call through the runtime clock pointer at 0x15b620. */
#pragma aux guest_read_runtime_tick = "call dword ptr ds:[0x15b620]" value [eax] modify [eax ebx ecx edx esi edi]
/* Value-only register-convention fragments (abi_check --inputs). */
#pragma aux build_rotation_words_dc43e parm [ebx] [esi] [edi] modify exact [ebx ecx edi edx esi]
#pragma aux build_rotation_matrix_e7a7c parm [ebx] [esi] [edi] modify exact [eax ebx ecx edx esi edi ebp]
#pragma aux build_rotation_matrix_fcd20 parm [ebx] [esi] [edi] modify exact [eax ebx ecx edx esi edi ebp]
#pragma aux draw_patterned_line_10d188 parm [esi] modify exact [eax esi]
#pragma aux fetch_scaled_value_c54ef parm [edi] modify exact [eax ecx edx esi edi]
#pragma aux scale_entry_c552e parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
#pragma aux scale_entry_c565e parm [esi] modify exact [eax ebx ecx edx esi edi ebp]
#endif

uint16_t guest_fn_bf444(int32_t value, ef_addr32 list, uint32_t arg_b, uint32_t arg_c, uint32_t s1, uint32_t s2, uint32_t s3); /* 0xbf444, ret 0xc, result AX */
uint16_t plan_request_pairs_bf444(uint16_t value, ef_addr32 list, uint32_t arg_b, uint32_t arg_c, uint32_t s1, uint32_t s2, uint32_t s3);
void guest_fn_7ee8(int32_t index, uint32_t value); /* 0x7ee8 AX/DL */
void guest_fn_913dc(uint32_t mode, uint32_t value); /* 0x913dc AL/DL */
void restart_object_8d11c(int16_t index); /* 0x8d11c AX */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
/* Pure stack-argument guest functions: the default register convention would pass the first four arguments in registers. */
#pragma aux draw_mono_glyph_cf7c4 parm routine [] modify [eax ebx ecx edx]
#pragma aux guest_fn_1123a4_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_cc6c0_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_cc6c0_z parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux build_cap_route_b5fe8 parm [eax] [edx] [ebx] modify exact [eax ebx edx]
#pragma aux build_mission_route_slots_b8510 parm routine [eax] [edx] [ebx] [ecx] modify exact [eax ebx ecx edx]
#pragma aux guest_fn_b7d4c modify [eax ebx ecx edx]
#pragma aux guest_fn_b80ac modify [eax ebx ecx edx]
#pragma aux guest_fn_b59a8 modify [eax ebx ecx edx]
#pragma aux plan_orbit_route_b59a8 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx] /* ret 0x24 */
#pragma aux guest_fn_bf444 modify [eax ebx ecx edx]
#pragma aux guest_fn_7ee8 modify [eax ebx ecx edx]
#pragma aux guest_fn_913dc modify [eax ebx ecx edx]
#pragma aux build_waypoint_route_b5d8c modify [eax ebx ecx edx]
#pragma aux guest_fn_112808_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux write_handle_10f26a parm [eax] [edx] [ebx] value [eax] modify [eax ebx edx]
#pragma aux open_shared_fa4a9 parm caller [] value [eax] modify [eax]
#pragma aux guest_fn_fa4a9_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_dc71b_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_48d5c_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_e7a34_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_cde00_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_15c0ea_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_1111e5_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_105070_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_105e38_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_1133f8_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_35de0_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux project_fixedpoint_pair_from_stack parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_d86e0_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_d68c_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_ca620_e value [ecx] modify [eax ebx edx]
#pragma aux guest_fn_440f4_e value [ecx] modify [eax ebx edx]
#pragma aux guest_fn_dc519_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_c8ccc_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_92668 modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_5f588 modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_59420_w modify [eax ebx ecx edx esi edi ebp]
#pragma aux show_next_arcade_mission modify exact [eax ecx]
#pragma aux arcEndgameAccept modify exact [eax ecx]
#pragma aux update_follower_37eac parm routine [eax] /* AX + 12 stack bytes, ret 0xc */
#pragma aux advance_follower_37fe4 parm routine [eax] /* AX + 8 stack bytes, ret 8 */
#pragma aux guest_fn_37934 parm [eax] modify [eax]
#pragma aux guest_fn_dc21c_s parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_dc334_s parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_d86e0_w modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_7ac74_w modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_cc6c0_q parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_b8cf8_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_b52bc_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_b914c_x modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_48da0 parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_48bb0 parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_f9ee0_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_10dfec_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_103f04_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux read_ini_103f04 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux segment_may_hit_rect_fe730 parm routine [] value [eax] modify [ebx ecx edx]
#pragma aux init_sequence_113d10 parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_callptr3_ret_x parm [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_a7ac8_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_df26f_x parm caller [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_e9b38_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_6ebe0_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_fa02c_x parm routine [] modify [eax ebx ecx edx esi edi ebp]
/* x87 ST0-argument guest functions: Watcom would push the double on the stack. */
#pragma aux ln_checked_fa362 parm [8087] value [8087] modify [eax ebx ecx edx]
#pragma aux guest_fn_fa362_x parm [8087] value [8087] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_dcb96_x parm [8087] value [8087] modify [eax ebx ecx edx esi edi ebp]
/* Original arccos entry consumes and returns ST0, including named C callers. */
#pragma aux acos_neg_e7df4 parm [8087] value [8087] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_e7df4_x parm [8087] value [8087] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_deb1a_x parm [8087] value [8087] modify [eax ebx ecx edx esi edi ebp]
/* Pure stack-argument functions (original ends in ret 4*nargs) lacking a pragma. */
#pragma aux draw_tactical_line parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux configure_scene_angles parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_mode_36_hook parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a7a1c parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a79d4 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_fc8cc parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a7b3c parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_c4a50 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a7900 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a79d4_ret parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a7a1c_ret parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_a7948 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_10da50 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_c4654 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_c5d8f parm routine [] modify [eax]
#pragma aux guest_fn_a7ae0 parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_e6120_s parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_fe710_w parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux guest_fn_fc39c_s parm routine [] modify [eax ebx ecx edx esi edi ebp]
#pragma aux renderer_normalize_scene_c4db4 parm routine [] modify [eax ebx ecx edx]
#pragma aux guest_fn_e3cac parm routine [] modify [eax ebx ecx edx]
#pragma aux draw_iff_to_buffer_c36b4 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#pragma aux guest_fn_c3584 modify [eax ebx ecx edx]
#pragma aux decode_iff_body_c3584 parm routine [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#pragma aux planes_to_pixels_c1ee8 modify [eax ebx edx]
#pragma aux copy_screen_row_c2f14 modify [eax edx]
#pragma aux scale_row_c2f3c modify [eax edx]
#pragma aux guest_callptr_esi_carry_x parm [eax] [esi] value [al] modify [eax ebx ecx edx esi edi]
#pragma aux guest_callptr_esi_x parm [eax] [esi] modify [eax ebx ecx edx esi edi]
#pragma aux guest_callptr_esi_frame_x parm [eax] [esi] [edx] modify [eax ebx ecx edx esi edi]
#pragma aux guest_callptr_ebp_x parm [eax] [edx] [ebx] modify [eax ebx ecx edx esi edi]
#pragma aux format_nonfinite_double parm routine [] modify [eax]
#pragma aux convert_double_digits_120560 parm routine [] modify [eax]
#pragma aux double_to_extended_effb4 frame parm [eax] [edx] [ebx] modify [eax edx]
#pragma aux renderer_viewport_five_c8ccc parm routine [] modify [eax ebx ecx edx]
#pragma aux pair_word_dc5a9 parm routine [] modify [eax ecx edx]
#pragma aux project_point_pair_c737c parm [esi] [ebx] [edi] value [edi] modify exact [eax ecx edx edi]
#pragma aux renderer_viewport_six_e7a34 parm routine [] modify [eax ebx ecx edx]
#pragma aux guest_fn_c3364 modify [eax ebx ecx edx]
#pragma aux setup_renderer_tables_c4412 parm routine [] modify [eax]
#pragma aux renderer_toggle_opcode_a_c547f parm [esi] modify [eax ebx ecx edx esi edi]
#pragma aux renderer_reset_opcode_a_c549e parm [esi] modify [eax ebx ecx edx esi edi]
#pragma aux renderer_toggle_opcode_b_c54b7 parm [esi] modify [eax ebx ecx edx esi edi]
#pragma aux renderer_reset_opcode_b_c54d6 parm [esi] modify [eax ebx ecx edx esi edi]
#pragma aux forward_word_cd81c parm routine []
#pragma aux set_view_origin_dc21c parm routine []
#pragma aux render_colour_stream_c49c4 parm routine [] frame modify [eax ebx ecx edx]
#pragma aux render_texture_stream_c4a50 parm routine [] frame modify [eax ebx ecx edx]
#pragma aux render_texture_stream_c4aeb parm routine [] frame modify [eax ebx ecx edx]
#pragma aux render_texture_stream_c4b95 parm routine [] frame modify [eax ebx ecx edx]
#pragma aux render_texture_stream_c4c30 parm routine [] frame modify [eax ebx ecx edx]
#pragma aux render_index_stream_c4ccb parm routine [] frame modify [eax ebx ecx edx]
#pragma aux render_index_stream_c4d43 parm routine [] frame modify [eax ebx ecx edx]
#pragma aux load_scenery_stream_7ab00 parm [eax] value [eax] modify exact [eax]
#pragma aux layout_window_scrollbars_a5764 parm [eax] modify exact [eax]
#pragma aux draw_flight_diagnostics_401ac parm [eax] [edx] [ebx] modify exact [eax ebx edx]
#pragma aux read_stream_elements_f1d90 parm [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx ecx edx]
#pragma aux write_stream_elements_f1f5a parm [eax] [edx] [ebx] [ecx] value [eax] modify [eax ebx ecx edx]
#pragma aux draw_ewr_coverage_4c120 parm [eax] [edx] modify exact [eax edx]
#pragma aux draw_map_cursor_4161c parm routine [eax] [edx] [ebx] [ecx] [] modify [eax ebx ecx edx]
#pragma aux draw_map_marker_outline_4110c parm routine [eax] [edx] [ebx] [ecx] [edi] [] modify exact [eax ebx ecx edx]
#pragma aux draw_scaled_outline_c9a98 parm routine [eax] [edx] [ebx] [ecx] [] modify [eax ebx ecx edx]
#pragma aux draw_centered_outline_c9cac parm routine [eax] [edx] [ebx] [ecx] [] modify [eax ebx ecx edx]
#pragma aux draw_indexed_arc_c9734 parm routine [eax] [edx] [ebx] [ecx] [] modify [eax ebx ecx edx]
#pragma aux guest_fn_c48dc parm [esi] [ecx] modify [eax ecx esi edi]
#pragma aux guest_fn_d2500 parm [esi] [ecx] modify [ecx esi]
#pragma aux guest_fn_d2584 parm [esi] [ecx] modify [ecx esi]
#pragma aux guest_fn_d2634 parm [esi] [ecx] modify [ecx esi]
#pragma aux guest_fn_d2704 parm [esi] [ecx] modify [ecx esi]
#pragma aux guest_fn_d2a7c parm [esi] [ecx] modify [ecx esi]
#pragma aux guest_fn_d2d7c parm [esi] [ecx] modify [ecx esi]
#pragma aux rotate_view_test_160122 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux rotate_view_test_160156 parm routine [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_10d63b parm routine [] value [eax] modify [eax ebx ecx edx esi edi ebp]
#endif

/* Confirmed direct call sites in dispatcher 0xa9e70. */
void menu_call_b3f48(void); /* 0xb3f48 */
void menu_call_dc250(void); /* 0xdc250 */
void menu_call_dcc10(void); /* 0xdcc10 */
void menu_call_dcc54(void); /* 0xdcc54 */
void menu_call_a9d48(void); /* 0xa9d48 */
void menu_call_a9cd0(void); /* 0xa9cd0 */
void menu_call_a992c(void); /* 0xa992c */
void menu_call_28744(void); /* 0x28744 */
void menu_call_a9990(void); /* 0xa9990 */
void menu_call_b3f50(void); /* 0xb3f50 */
void menu_call_a9900(void); /* 0xa9900 */
void menu_op_a8bd4(ef_addr32 argument); /* 0xa8bd4 */
void menu_op_a8a38(ef_addr32 argument); /* 0xa8a38 */
void menu_op_a8958(ef_addr32 argument); /* 0xa8958 */
void menu_op_a9130(ef_addr32 argument); /* 0xa9130 */
void menu_op_a944c(void); /* 0xa944c */
void menu_op_a9724(ef_addr32 argument); /* 0xa9724 */
void menu_op_a9878(ef_addr32 argument); /* 0xa9878 */
void menu_op_a9bd0(void); /* 0xa9bd0 */
void menu_op_a9bec(ef_addr32 argument); /* 0xa9bec */
void menu_op_a983c(ef_addr32 argument); /* 0xa983c */
void menu_op_a905c(ef_addr32 argument); /* 0xa905c */
void menu_op_a9bbc(void); /* 0xa9bbc */
void menu_op_a99c0(ef_addr32 argument); /* 0xa99c0 */
void menu_op_a9694(ef_addr32 argument); /* 0xa9694 */
void menu_op_a9aa8(ef_addr32 argument); /* 0xa9aa8 */
ef_addr32 menu_select_a9d0c(void); /* 0xa9d0c */
void menu_seed_a45e4(uint32_t seed); /* 0xa45e4 */
#ifdef __WATCOMC__
#pragma aux menu_seed_a45e4 parm routine [] modify [eax]
#endif
ef_addr32 menu_allocate_a7b98(uint32_t size); /* 0xa7b98 EAX */
void load_menu_stream_aa5c4(uint32_t handle); /* 0xaa5c4 EAX */
ef_addr32 allocate_heap_fc795(uint32_t size); /* 0xfc795 EAX */
uint32_t heap_grow_10d80b(uint32_t size); /* 0x10d80b EAX */
uint32_t heap_grow_alternate_10d75c(uint32_t size); /* 0x10d75c EAX */
void prepare_scrolling_text_a82f0(ef_addr32 record); /* 0xa82f0 EAX */
void draw_scrolling_text_a8718(void); /* 0xa8718 no register inputs */
void show_menu_picture_a8a38(ef_addr32 record); /* 0xa8a38 EAX */
uint32_t initialize_data_playback_eac48(int32_t count, ef_addr32 arguments); /* 0xeac48 EAX/EDX */
void show_menu_animation_a8bd4(ef_addr32 source); /* 0xa8bd4 EAX */
void execute_script_branch_a9130(ef_addr32 record); /* 0xa9130 EAX */
void clear_registered_callbacks(void); /* 0xabec4 no inputs */
void restore_parser_state_ab47c(uint32_t handle); /* 0xab47c EAX */
void start_positioned_page_record_a04b4(uint32_t record_index, uint32_t point_index); /* 0xa04b4 AX/DX */
void start_rotated_page_record_a08c8(uint32_t record_index); /* 0xa08c8 AX */
void guest_fn_160329_x(void); /* 0x160329 no register inputs */
#ifdef __WATCOMC__
#pragma aux guest_fn_160329_x parm caller [] modify [eax ebx ecx edx]
#endif
#ifdef __WATCOMC__
#pragma aux guest_callptr_eaxedx_x parm [eax] [edx] [ebx] modify [eax ecx edx]
#pragma aux guest_callptr4_x parm [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx]
#endif
void start_offset_page_record_a0704(uint32_t record_index, uint32_t point_index); /* 0xa0704 AX/DX */
void step_page_value_script_a0c04(uint32_t record_index, uint32_t channel_index); /* 0xa0c04 AX/DX */
void start_coordinate_page_record_a2728(uint32_t record_index, uint32_t point_x,
    uint32_t point_y, uint32_t point_z);
void submit_page_point_a1590(uint32_t point_index, uint32_t channel_index,
    ef_addr32 angles, uint32_t spread_word);
void start_chain_page_record_a0228(uint32_t record_index, uint32_t point_index);
void append_rotated_script_entry_160329(void);
void guest_fn_c41b0_x(uint32_t key); /* original enqueue, AX key */
#ifdef __WATCOMC__
#pragma aux guest_fn_c41b0_x parm [eax] modify [eax ebx ecx edx]
#endif
void load_page_name_table_9da80(void);
void dispatch_offset_page_record_9f940(uint32_t record_index, uint32_t point_index);
void guest_fn_16018a_x(void); /* original global-input dispatcher */
#ifdef __WATCOMC__
#pragma aux guest_fn_16018a_x parm caller [] modify [eax ebx ecx edx]
#endif
void start_biased_page_record_9fc00(uint32_t record_index, uint32_t point_index);
uint8_t render_page_9e0c4(uint32_t page_id, uint32_t x, uint32_t y, uint32_t z);
void pump_device_events_a410c(void);
uint8_t initialize_comms_a3c18(void);
uint16_t load_page_9de08(ef_addr32 filename, uint32_t mode);
void update_page_history_a0f84(uint32_t source_index, uint32_t point_index, uint32_t channel);
void draw_widget_frame_a5ca4(ef_addr32 widget);
#endif

#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux count_event_9aa78 parm [edx] modify [eax]
#endif

void shutdown_menu_session_34d94(void);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux shutdown_menu_session_34d94 modify [eax]
#endif

void accept_network_mission_name_34844(ef_addr32 widget);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux accept_network_mission_name_34844 parm [eax] modify [eax ecx]
#endif

void show_serial_settings_337ec(ef_addr32 root);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux show_serial_settings_337ec parm [eax] modify [eax]
#endif

void show_modem_settings_33888(ef_addr32 root);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux show_modem_settings_33888 parm [eax] modify [eax]
#endif

void show_network_service_list_340a4(ef_addr32 root);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux show_network_service_list_340a4 parm [eax] modify [eax]
#endif

void open_network_service_34140(ef_addr32 selection);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux open_network_service_34140 parm [eax] modify [eax ecx esi edi ebp]
#endif

/* Call sites pass the selected provider in EAX. The German executable's
 * unsupported-provider stub ignores it; keep it in-register, not on stack. */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_fn_e1744 parm [eax] value [al] modify [eax ecx edx]
#endif

void change_network_socket_33ee8(ef_addr32 widget);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux change_network_socket_33ee8 parm [eax] modify [eax]
#endif

/* 0x117b0c replaces EDX with the port; it does not preserve the value argument. */
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux outp_117b0c parm [eax] [edx] modify [eax edx]
#pragma aux guest_fn_117b0c parm [eax] [edx] modify [eax edx]
#endif
#endif

void change_network_channel_344bc(ef_addr32 widget);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux change_network_channel_344bc parm [eax] modify [eax]
#endif
#endif

void refresh_serial_status_33b5c(ef_addr32 root);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux refresh_serial_status_33b5c parm [eax] modify [eax]
#endif
#endif

void initialize_network_dialog_34bcc(void);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux initialize_network_dialog_34bcc modify [eax ebp]
#endif
#endif

void initialize_players_window_33c64(ef_addr32 root);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux initialize_players_window_33c64 parm [eax] modify [eax]
#endif
#endif

void change_network_loop_345e8(ef_addr32 widget);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux change_network_loop_345e8 parm [eax] modify [eax]
#endif
#endif

void initialize_network_service_window_3396c(ef_addr32 root);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux initialize_network_service_window_3396c parm [eax] modify [eax]
#endif
#endif

void load_credits_window_371b0(ef_addr32 widget);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux load_credits_window_371b0 parm [eax] modify [eax]
#endif
#endif

void refresh_network_controls_33630(void);
#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux refresh_network_controls_33630 parm [] modify [eax ebx ecx]
#endif
#endif

/* Modem text callbacks preserve all six non-EAX general registers. */
#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_number_33720 parm [eax] modify [eax]
#pragma aux net_new_pt_33738 parm [eax] modify [eax]
#pragma aux net_open_modem_status_337ac parm [eax] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_fifo_len_336c0 parm [] modify [eax]
#pragma aux net_open_ipx_settings_336f0 parm [] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_init_string_33760 parm [eax] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_parity_3361c parm [] modify [eax]
#pragma aux net_new_port_337c4 parm [] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_baud_335c0 parm [eax] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_start_arcade_34480 parm [] modify [eax]
#pragma aux net_new_channel_344a0 parm [] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_open_loops_form_33ad8 parm [eax] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_directplay_game_selected_341d8 parm [eax] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_type_35eb8 parm [eax] modify [eax]
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_open_rx_status_35e68 parm [eax] modify [eax]
#pragma aux net_set_nonentry_flag_35e90 parm [eax] modify [eax]
#endif
#endif

#ifdef __WATCOMC__
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_new_end_string_345d4 parm [] modify [eax];
#pragma aux net_open_loops_347ac parm [eax] modify [eax];
#endif
#endif

#if defined(__WATCOMC__) && defined(__386__)
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux net_main_loop_349ec parm [eax] modify [eax]
#pragma aux net_open_initialise_35128 parm [] modify [eax]
#endif

#endif

/* Mission-file commands (mission_commands.c, mission_if.c). */
void store_way_51180(void);
void over_way_511b8(void);
void way_511f8(void);
void sprite_num_51218(void);
void store_world_51230(void);
void over_world_51268(void);
void world_512a8(void);
void add_shape_51364(void);
void add_exact_shape_51440(void);
void store_type_51514(void);
void over_type_5154c(void);
void type_5158c(void);
void start_515ac(void);
void over_start_51628(void);
void plane_516fc(void);
void weapons_51740(void);
ef_addr32 read_text_51758(void);
void complete_517b0(void);
void store_last_position_51958(void);
void angles_519f0(void);
void speed_51a30(void);
void set_id_number_51a48(void);
void set_mobile_id_51a60(void);
void countdown_51a78(void);
void target_51aa0(void);
void store_start_51c48(void);
void store_angles_51c88(void);
void restore_start_51cc8(void);
void restore_angles_51cf0(void);
void timer_51d18(void);
void set_bob_semaphore_51d30(void);
void set_global_semaphore_51e6c(void);
void world_exit_51f58(void);
void default_weapons_51f60(void);
void flak_51f68(void);
void message_5202c(void);
void set_time_520b0(void);
void set_cruise_52160(void);
void set_start_speed_53248(int16_t speed);
uint8_t line_contains_char_50de8(uint8_t c);
uint8_t line_contains_50e20(ef_addr32 text);
uint32_t next_script_line_50ecc(void);
uint32_t peek_script_line_50eec(void);
uint32_t word_is_number_51090(void);
int16_t if_target_id_523c8(void);
uint8_t if_alive_52418(void);
uint8_t if_dead_52454(void);
uint8_t if_exit_pixel_52490(void);
int32_t script_value_524f0(void);
uint8_t if_compare_525e8(void);
void misplaced_else_52694(void);
uint8_t skip_block_526ac(uint8_t depth);
void skip_else_blocks_52730(void);
void run_block_5273c(void);
void if_527c4(void);
void set_parameter_529dc(void);
void return_52a70(void);

void store_page_text_a0b5c(uint32_t kind, ef_addr32 pc);

#ifdef EF_DECOMP_NATIVE
#include <stdarg.h>
uint32_t ef_native_vsprintf(ef_addr32 buf, ef_addr32 fmt, va_list ap);
#endif
#ifdef EF_DECOMP_NATIVE
/* Shape byte-swap pass (scene_swap.c); the Watcom build keeps 0xc4e3b. */
void normalize_scene_record_c4e3b(ef_addr32 record, ef_addr32 scene);
#endif

/* Flight key handlers (key_handlers.c), dispatched from the key binding tables. */
void key_ignore_175a0(void);
void key_bump_counter_175a4(void);
void key_cycle_highlight_175ac(void);
void key_refresh_slots_175d4(void);
void key_pan_view_left_17604(void);
void key_pan_view_right_17668(void);
void key_toggle_unit_marker_176cc(void);
void key_cockpit_mode6_17724(void);
void key_digit0_1795c(void);
void key_digit1_179a0(void);
void key_digit2_179e0(void);
void key_digit3_17a20(void);
void key_digit4_17a74(void);
void key_digit5_17ac8(void);
void key_digit6_17b1c(void);
void key_digit7_17b70(void);
void key_digit8_17bc4(void);
void key_digit9_17c18(void);
void key_toggle_left_engine_17cc4(void);
void key_toggle_right_engine_17d68(void);
void key_toggle_brakes_17e0c(void);
void key_tactical_map_17e4c(void);
void key_map_page_17eb4(void);
void key_next_aam_17f38(void);
void key_select_gun_18030(void);
void key_cockpit_mode2_180e8(void);
void key_next_agm_181b4(void);
void key_afterburner_on_18258(void);
void key_afterburner_off_182f0(void);
void key_afterburner_toggle_18358(void);
void key_eject_183a0(void);
void key_drag_chute_183fc(void);
void key_toggle_hold_18480(void);
void key_toggle_map_grid_1857c(void);
void key_decline_message_1858c(void);
void key_accept_message_1859c(void);
void key_toggle_map_labels_185ac(void);
void key_cycle_marker_185bc(void);
void key_release_ground_stores_185e8(void);
void key_release_cell_stores_1872c(void);
void send_aid_clock_packet_57110(void);
void key_toggle_slow_clock_1897c(void);
void key_screenshot_189ec(void);
void key_aid_next_member_18b48(void);
void key_aid_previous_member_18b90(void);
void key_nearest_target_18bc4(void);
void key_next_target_18d08(void);
void key_refresh_targets_18d44(void);
void key_attack_tick_18d80(void);
void key_damage_tick_18db4(void);
void key_toggle_tactical_display_18de8(void);
void key_start_timer_18e1c(void);
void key_toggle_autothrottle_18e48(void);
void key_page12_18f48(void);
void key_page13_18f8c(void);
void key_page4_18fc4(void);
void key_page1_19574(void);
void key_page1_off_195ac(void);
void key_next_waypoint_18ffc(void);
void key_previous_waypoint_19028(void);
void key_toggle_scene_overlay_19054(void);
void key_camera_dir1_1908c(void);
void key_camera_dir2_1912c(void);
void key_camera_dir4_191cc(void);
void key_camera_dir8_1926c(void);
void key_camera_dir10_1930c(void);
void key_camera_dir20_193ac(void);
void key_cycle_detail_1944c(void);
void key_camera_centre_194f0(void);
void key_weapon_camera_195e0(void);
void key_target_camera_19734(void);
void key_wingman_camera_197bc(void);
void key_toggle_view_label_19844(void);
void key_pause_1987c(void);
void key_skip_time_198f4(void);
void key_camera_zoom_199e0(void);
void key_flyby_camera_19a10(void);
void key_toggle_197257_19bb8(void);
void key_toggle_197256_1a168(void);
void key_toggle_1a6d1d_1a1a0(void);
void key_map_message_all_19bf0(void);
void key_map_message_team_19c2c(void);
void key_toggle_map_overlay_19c7c(void);
void key_layout_page_19cb4(void);
void key_page2_off_19d00(void);
void key_page3_off_19d34(void);
void key_page2_19e44(void);
void key_page3_19e78(void);
void key_rotate_pages_19d68(void);
void key_swap_pages_19de0(void);
void key_follow_camera_19eb0(void);
void key_chase_camera_19f48(void);
void key_toggle_control_mode_19fb8(void);
void key_cycle_sound_19fd8(void);
void key_music_1a02c(void);
void key_music_1a034(void);
void key_music_1a03c(void);
void key_rearm_1a044(void);
void key_toggle_invulnerable_1a0a0(void);
void key_attitude_freeze_1a0e4(void);
void key_repeat_message_1a0fc(void);
void key_scene_event30_1a1d8(void);
void key_scene_event46_1a1e4(void);
void key_scene_event47_1a1f0(void);
void key_brighter_1a1fc(void);
void key_darker_1a2b8(void);
void key_weapon_view_1ac80(void);
void key_orbit_view_1ad78(void);
void key_tracking_view_1ae6c(void);
void key_cockpit_view_1aef4(void);
void key_look_back_1b004(void);
void key_wingman_view_1b088(void);
void key_drop_camera_1b22c(void);
void key_follow_selection_1b480(void);
void key_scene_transition_1b49c(void);
void target_view_1b6b0(void);
void key_external_view_1bb8c(void);
void key_flight_view_1bbf8(void);
void key_launched_weapon_view_1bdf4(void);
void key_weapon_flight_view_1be6c(void);
void key_rescale_clock_1c570(void);
void key_none_1a028(void);
void key_aid_group_mode_3e54(void);
void key_aid_group_hold_4010(void);
void key_radio_menu_47efc(void);
uint8_t radio_command_available(int16_t code);
void build_radio_menu(void);
void open_radio_menu(void);
void select_radio_command(void);
void order_wingman_break(int16_t sender, int16_t wingman);
void handle_radio_digit(void);
/* Flight key actions (flight_key_actions.c, radio_reply.c, cd_track_table.c). */
void select_next_reference_record(void); /* 0x1e168 */
void select_shift_f6_view(void); /* 0x32bdc */
void accept_radio_message(void); /* 0x47868 */
void decline_radio_message(void); /* 0x47a60 */
void open_tactical_text_entry(ef_addr32 destination, ef_addr32 prompt, ef_addr32 submit, int16_t x, uint32_t y, uint32_t channel); /* 0x49094, ret 8 */
void send_time_skip_request(void); /* 0x56fcc */
void view_previous_unit(void); /* 0x66af0 */
void save_joystick_factor(void); /* 0x83024 */
void play_next_cd_track(void); /* 0x98350 */
void play_previous_cd_track(void); /* 0x983f8 */
void refresh_cd_track_starts(void); /* 0x98498 */
void clear_key_queue_cd5e8(void); /* 0xcd5e8 */
void toggle_attitude_freeze(void); /* 0xd6080 */
void capture_rudder_center(void); /* 0xd6c8c */
void fill_cd_track_starts(void); /* 0xddcf4 */
uint32_t cd_media_check(void); /* 0xde1bc */
/* In-flight map page (world_map_page.c). */
void build_map_circle(void); /* 0x2e950 */
void draw_map_player(uint8_t colour, int32_t x, int32_t y); /* 0x2e9c8 */
void draw_map_magnifier(void); /* 0x2eac4 */
void draw_map_view_from_above(void); /* 0x2ebdc */
void draw_map_groups(void); /* 0x2ede8 */
void draw_map_sites(uint8_t with_routes); /* 0x2eed8 */
void run_world_map_page(void); /* 0x2f040 */
/* Cockpit pages that look through a camera (mfd_camera_pages.c). */
void slew_designator_by_keys(void); /* 0x1c0e8 */
void slew_angles_by_keys(ef_addr32 pitch, ef_addr32 yaw); /* 0x1c12c */
void draw_designator_page(int16_t page); /* 0x1ece0 */
void apply_thermal_camera(int16_t x, int16_t y, int16_t width, int16_t height, ef_addr32 picture); /* 0x1ef34 */
void draw_seeker_page(int16_t page); /* 0x222d0 */
/* Symbols over the laser designator picture (designator_symbols.c). */
void draw_corner_top_left(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x83758 */
void draw_corner_top_right(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x83794 */
void draw_corner_bottom_left(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x837d0 */
void draw_corner_bottom_right(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x83810 */
void draw_symbol_top_left(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x8384c */
void draw_symbol_top_right(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x8388c */
void draw_symbol_bottom_left(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x838cc */
void draw_symbol_bottom_right(int16_t colour, int16_t x, int16_t y, int16_t length); /* 0x8390c */
void draw_symbol_dashes(int16_t colour, int16_t pattern, int16_t x0, int16_t y0, int16_t x1, int16_t y1); /* 0x8394c */
void draw_symbol_line(int16_t colour, int16_t x0, int16_t y0, int16_t x1, int16_t y1); /* 0x839d0 */
void restore_designator_zoom(void); /* 0x83b38 */
void draw_designator_frame(void); /* 0x83b9c */
void draw_cue_triangle(int16_t x, int16_t y, int16_t direction); /* 0x83c10 */
int32_t guided_bomb_reach(void); /* 0x83c8c */
void draw_release_cue(void); /* 0x83d58 */
void draw_designator_box(void); /* 0x83f3c */
void draw_designator_pointer(void); /* 0x84020 */
void draw_designator_cross(void); /* 0x8413c */
void draw_designator_symbols(int16_t x, int16_t y); /* 0x841a0 */
void draw_designator_labels(void); /* 0x841cc */
void drop_preview_weapon(int16_t kind, ef_addr32 point); /* 0x87554 */
/* Target of the missile seeker (seeker_targets.c). */
void update_seeker_target(int16_t page); /* 0x66130 */
ef_addr32 next_seeker_object(ef_addr32 object); /* 0x8be6c */
/* Pages placed in the world (placed_pages.c). */
void drop_oldest_placed_page(void); /* 0x80df8 */
void draw_placed_pages(void); /* 0x80ec4 */
/* Floating-point text conversion (float_text_hooks.c). */
void install_float_text_hooks(void); /* 0xedba8 */
void store_parsed_double(ef_addr32 text, ef_addr32 result); /* 0x10e6dd */
/* Settings, sound lists and COMMS.CFG (setting_handlers.c). */
uint32_t stick_is_near(int16_t value, int16_t tolerance); /* 0x1c548 */
void allocate_effect_samples(void); /* 0x7ff60 */
void add_effect_sample(void); /* 0x7ffc0 */
void allocate_speech_samples(void); /* 0x81170 */
void add_speech_sample(void); /* 0x811d0 */
void apply_speech_setting(void); /* 0x826f0 */
void apply_control_setting(void); /* 0x82710 */
void apply_model_setting(void); /* 0x8280c */
void apply_effects_setting(void); /* 0x82814 */
void apply_music_setting(void); /* 0x8289c */
void apply_joystick_setting(void); /* 0x828f8 */
void apply_realism_setting(void); /* 0x82aa0 */
void apply_joyscale_setting(void); /* 0x82bbc */
void apply_vrhelmet_setting(void); /* 0x82c34 */
void apply_serial_port_setting(void); /* 0xe0a48 */
void add_network_segment(void); /* 0xec120 */
/* Campaign clock (campaign_clock_step.c). */
void prepare_campaign_minute(void); /* 0x42b88 */
void finish_campaign_minute(void); /* 0x42c9c */
void move_campaign_units(void); /* 0x42d08 */
/* GUI definition lines (gui_definition_handlers.c). */
void define_gui_sprite(void); /* 0xca46c */
void set_gui_font(void); /* 0xf80cc */
void open_role_page(void); /* 0x5083c */
/* Ejection (pilot_ejection.c). */
int16_t claim_camera_chain_record(void); /* 0x972d4 */
void unlink_camera_chain_record(int16_t index); /* 0x9731c */
void launch_camera_chain_record(ef_addr32 position, ef_addr32 velocity, ef_addr32 angles, ef_addr32 angle_rates); /* 0x973a8 */
void eject_watched_pilot(void); /* 0x97b60 */
/* In-flight options page (options_page.c). */
void run_options_page_66e30(void); /* 0x66e30 */
uint8_t options_pending_action_670f0(void); /* 0x670f0 */
uint8_t options_keyboard_67154(void); /* 0x67154 */
void draw_options_pointer_6718c(int16_t x, int16_t y, int16_t old_x, int16_t old_y); /* 0x6718c */
void clear_options_flashes_67294(void); /* 0x67294 */
uint8_t options_press_67304(int16_t x, int16_t y); /* 0x67304 */
void draw_options_widgets_67730(void); /* 0x67730 */
void options_load_state_678fc(void); /* 0x678fc */
void options_slider_state_67990(void); /* 0x67990 */
void options_control_state_679f8(ef_addr32 joystick, ef_addr32 keyboard); /* 0x679f8 */
void options_music_state_67a10(ef_addr32 off, ef_addr32 cd, ef_addr32 midi); /* 0x67a10 */
void options_sfx_state_67a64(ef_addr32 on, ef_addr32 off); /* 0x67a64 */
void options_cd_state_67aa0(void); /* 0x67aa0 */
void options_speech_state_67ad8(ef_addr32 on, ef_addr32 off); /* 0x67ad8 */
void options_detail_state_67b14(ef_addr32 high, ef_addr32 medium, ef_addr32 low); /* 0x67b14 */
void options_g_effects_state_67b48(ef_addr32 on, ef_addr32 off); /* 0x67b48 */
void options_gear_damage_state_67b60(ef_addr32 on, ef_addr32 off); /* 0x67b60 */
void options_pilot_aids_state_67b78(ef_addr32 on, ef_addr32 off); /* 0x67b78 */
void options_cd_next_67b90(int16_t widget, int16_t button); /* 0x67b90 */
void options_cd_prev_67bbc(int16_t widget, int16_t button); /* 0x67bbc */
void options_music_67be8(int16_t button); /* 0x67be8 */
void options_control_67c84(int16_t button); /* 0x67c84 */
void options_sfx_67c98(int16_t button); /* 0x67c98 */
void options_speech_67ccc(int16_t button); /* 0x67ccc */
void drag_joystick_slider_67cec(void); /* 0x67cec */
void drag_sfx_slider_67db8(void); /* 0x67db8 */
void drag_midi_slider_67e68(void); /* 0x67e68 */
void options_world_detail_67f18(int16_t button); /* 0x67f18 */
void options_g_effects_67fa4(int16_t button); /* 0x67fa4 */
void options_gear_damage_67fc8(int16_t button); /* 0x67fc8 */
void options_pilot_aids_67fdc(int16_t button); /* 0x67fdc */
void options_end_mission_67ff0(int16_t widget, int16_t button); /* 0x67ff0 */
void options_quit_68024(int16_t widget, int16_t button); /* 0x68024 */
void options_load_picture_68058(void); /* 0x68058 */
void options_build_widgets_68098(void); /* 0x68098 */
void read_options_mouse_d68a0(void); /* 0xd68a0 */
uint32_t sfx_volume_80354(void); /* 0x80354 */
void set_sfx_volume_80364(int32_t volume); /* 0x80364 */
void set_music_volume_98134(uint32_t volume); /* 0x98134 */
uint32_t music_volume_98144(void); /* 0x98144 */
uint32_t sfx_volume_d73f0(void); /* 0xd73f0 */
void set_sfx_volume_d7418(int32_t volume); /* 0xd7418 */
uint32_t music_volume_d5ffc(void); /* 0xd5ffc */
uint32_t trace_call_102acc(uint32_t driver); /* 0x102acc cdecl */
uint32_t trace_call_1033fc(uint32_t driver); /* 0x1033fc cdecl */
uint32_t guest_fn_1069c8(uint32_t driver); /* 0x1069c8 cdecl */
uint32_t guest_fn_114318(uint32_t driver); /* 0x114318 cdecl */
#ifdef __WATCOMC__
#pragma aux trace_call_102acc parm caller [] modify [eax ecx edx]
#pragma aux trace_call_1033fc parm caller [] modify [eax ecx edx]
#pragma aux guest_fn_1069c8 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_114318 parm caller [] modify [eax ebx ecx edx]
#pragma aux trace_call_102a98 parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_106988 parm caller [] modify [eax ebx ecx edx]
#pragma aux set_and_notify_106988 parm caller [] modify [eax ebx ecx edx]
#endif
/* Scene display hooks and their helpers (cockpit_panels.c). */
void draw_sprite_text_15910(int16_t x, int16_t y, ef_addr32 text); /* 0x15910 */
void draw_message_ticker_151f4(void); /* 0x151f4 */
void draw_panel_image_639e8(int16_t panel, int32_t x, int32_t y, int32_t half_w, int32_t half_h); /* 0x639e8 */
void draw_tactical_displays_6392c(void); /* 0x6392c */
void select_world_remap_c6dac(void); /* 0xc6dac */
void select_panel_remap_c6dd0(void); /* 0xc6dd0 */
void clamp_panel_scroll_7687c(void); /* 0x7687c */
void scroll_scene_panel_76908(void); /* 0x76908 */
void draw_panel_tab_76a20(void); /* 0x76a20 */
void draw_tactical_panel_58f1c(void); /* 0x58f1c */
void draw_record_panel_58f40(void); /* 0x58f40 */
void draw_full_tactical_map_58f50(void); /* 0x58f50 */
void draw_translucent_span_ff1cc(void); /* 0xff1cc */
void draw_shade_ramp_span_ff214(void); /* 0xff214 */
void draw_ripple_span_ff28c(void); /* 0xff28c */
void draw_probe_span_fef9c(void); /* 0xfef9c */
void count_probe_span_feff4(void); /* 0xfeff4 */
void draw_stipple_span_ff054(void); /* 0xff054 */
void draw_xor_span_ff0ac(void); /* 0xff0ac */
void draw_and_span_ff0f4(void); /* 0xff0f4 */
void draw_or_span_ff13c(void); /* 0xff13c */
void draw_shadow_span_ff184(void); /* 0xff184 */
