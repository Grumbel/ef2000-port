/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_GLOBALS_H
#define EF_NATIVE_GLOBALS_H

/* Native build only: map named scalar globals from ef_globals.h onto
 * bounded guest RAM, where the hybrid build binds them by link address.
 * Included at the end of ef_globals.h, after every extern declaration.
 * Keep each definition textually identical to any other ef_native_*.h
 * definition of the same name. Files that declare their own externs
 * map those locally. */

#include "ef_mem.h"

#define g_gui_error_hook EF_U32(0x00132a74u)
#define g_resource_size_hook EF_U32(0x00132ab4u)
#define g_resource_load_hook EF_U32(0x00132ab8u)
#define g_page_point_request_hook EF_U32(0x00132ad4u)
#define g_positioned_record_hook EF_U32(0x00132ad8u)
#define g_page_point_transform_hook EF_U32(0x00132af0u)
#define g_quoted_string_table EF_U32(0x00132b08u)
#define g_quoted_string_storage EF_U32(0x00132b0cu)
#define g_ui_state_byte_13725c EF_U8(0x0013725cu)
#define g_ui_state_byte_13725d EF_U8(0x0013725du)
#define g_video_width EF_U32(0x0015b744u)
#define g_video_height EF_U32(0x0015b748u)
#define g_view_latched_width EF_U32(0x0015b76cu)
#define g_view_latched_height EF_U32(0x0015b770u)
#define g_view_clip_left EF_U32(0x0015bdc0u)
#define g_view_clip_right EF_U32(0x0015bdc4u)
#define g_view_clip_top EF_U32(0x0015bdc8u)
#define g_view_clip_bottom EF_U32(0x0015bdccu)
#define g_texture_atlas_page_index EF_U32(0x00160000u)
#define g_page_load_remaining EF_U32(0x00417160u)
#define g_ui_style_bitmap_source EF_U32(0x0041eea8u)
#define g_ui_reset_state EF_U32(0x0041eeacu)
#define g_ui_state_word_41eed8 EF_U16(0x0041eed8u)
#define g_named_entry_enabled EF_U16(0x0041eedau)
#define g_ui_state_byte_41f2de EF_U8(0x0041f2deu)
#define g_ui_state_byte_41f2e4 EF_U8(0x0041f2e4u)
#define g_ui_state_byte_41f2e5 EF_U8(0x0041f2e5u)
#define g_ui_state_flag_41f2e6 EF_U8(0x0041f2e6u)
#define g_ui_reset_flag EF_U8(0x0041f2e7u)
#define g_frontend_pending_latch EF_U8(0x0041f2e8u)
#define g_key_scancode EF_U8(0x0041f833u)

#define g_default_entry_override EF_U16(0x0041eedeu)
#define g_registered_callback_count EF_U16(0x0041eeccu)
#define g_ui_pointer_device_enabled EF_U8(0x0041f2e1u)

#define g_blit_dst_row EF_U32(0x0015b73cu)
#define g_blit_src_row EF_U32(0x0015b738u)
#define g_clip_vertex_cursor EF_U32(0x004208acu)
/* Only its address is used, as the clip vertex cursor's reset value. */
#define g_clip_vertices ((ef_clip_vertex *)ef_guest_memory_ptr(0x00420508u))
#define g_current_render_object_clip_mask EF_U32(0x0042099cu)
#define g_current_render_object_flags EF_U32(0x00420974u)
#define g_current_render_object_prepare EF_U32(0x00420990u)
#define g_current_render_object_span EF_U32(0x00420994u)
#define g_current_render_object_vertex_list EF_U32(0x004209bcu)
#define g_current_render_vertex_count EF_U32(0x004209d0u)
#define g_element_rect_x EF_S16(0x0041ec00u)
#define g_element_rect_y EF_S16(0x0041ec02u)
#define g_element_rect_w EF_S16(0x0041ec04u)
#define g_element_rect_h EF_S16(0x0041ec06u)
#define g_element_clip_x EF_S16(0x0041ec08u)
#define g_element_clip_y EF_S16(0x0041ec0au)
#define g_element_clip_w EF_S16(0x0041ec0cu)
#define g_element_clip_h EF_S16(0x0041ec0eu)
#define g_parser_group_count EF_U16(0x004194c2u)
#define g_parser_group_head EF_U32(0x00419200u)
#define g_raster_framebuffer EF_U32(0x0015b754u)
#define g_renderer_fixed_texture_mode EF_U32(0x00158f0cu)
#define g_renderer_vertex_base EF_U32(0x0017bf70u)

#define g_ui_state_dword_41ec18 EF_U32(0x0041ec18u)
#define g_widget_pointer_table ((ef_addr32 *)ef_guest_memory_ptr(0x0041edfcu))
#define g_widget_display_order ((uint16_t *)ef_guest_memory_ptr(0x0041eda8u))

/* Only its address is used, as a diagnostic format. */
#define g_clip_parallel_message ((const char *)ef_guest_memory_ptr(0x0018f670u))
#define g_keyboard_held_keys ((uint8_t *)ef_guest_memory_ptr(0x0041f790u))

#define _curbrk EF_U32(0x00132a30u)

#define g_active_page_identifier EF_S16(0x0041722au)
#define g_active_page_point_data EF_U32(0x0041717cu)
#define g_active_page_record_data EF_U32(0x00417174u)
#define g_page_point_setup_hook EF_U32(0x00132af4u)
#define g_page_record_rotation_bias EF_U16(0x00417222u)
#define g_page_scene_distance EF_U16(0x00132abcu)
#define g_page_value_updates_enabled EF_U8(0x00137a00u)
#define g_script_queue_slot EF_U16(0x00146e52u)
#define g_script_record_identifier EF_S32(0x001600a8u)
#define g_script_record_lookup_hook EF_U32(0x00132b14u)
#define g_script_record_lookup_result EF_U32(0x001600c0u)
#define g_script_record_page EF_U32(0x001600bcu)
#define g_script_record_parameters EF_U32(0x001600acu)
#define g_script_record_repeat EF_U32(0x001600b8u)
#define g_script_record_rotation EF_U32(0x001600b4u)
#define g_script_record_world_position EF_U32(0x001600b0u)
#define g_shape_count EF_S16(0x0015eea0u)
#define g_shape_dir_ready EF_U8(0x0015eea2u)
#define g_shape_names EF_U32(0x00428860u)
#define g_view_minimum_plane_distance EF_S32(0x004208a8u)
#define g_shape_dir ((uint8_t *)ef_guest_memory_ptr(0x00428864u))
#define g_shape_drive ((uint8_t *)ef_guest_memory_ptr(0x004288e6u))
#define g_shape_hashes ((uint32_t *)ef_guest_memory_ptr(0x00426150u))
#define g_shape_ids ((uint16_t *)ef_guest_memory_ptr(0x00428090u))
#define g_renderer_rotation_matrix ((int32_t (*)[3])ef_guest_memory_ptr(0x001590c0u))
#define g_scene_input_triplet (*(ef_scene_triplet_packed *)ef_guest_memory_ptr(0x000c4756u))

#define g_affine_texture_end EF_U32(0x00486010u)
#define g_affine_texture_index_mask EF_U32(0x00158f20u)
#define g_affine_texture_u EF_U32(0x00486000u)
#define g_affine_texture_u_step EF_U32(0x0048600cu)
#define g_affine_texture_v EF_U32(0x00486004u)
#define g_affine_texture_v_step EF_U32(0x00486008u)
#define g_atlas_span_color EF_U32(0x0015b944u)
#define g_atlas_span_count EF_U32(0x0015b924u)
#define g_atlas_span_destination EF_U32(0x0015b948u)
#define g_atlas_span_du EF_U32(0x0015b938u)
#define g_atlas_span_duv EF_U32(0x0015b940u)
#define g_atlas_span_dv EF_U32(0x0015b93cu)
#define g_atlas_span_next_u EF_U32(0x0015b930u)
#define g_atlas_span_next_v EF_U32(0x0015b934u)
#define g_atlas_span_parity EF_U32(0x0015b954u)
#define g_atlas_span_remaining EF_U32(0x0015b950u)
#define g_atlas_span_u EF_U32(0x0015b928u)
#define g_atlas_span_v EF_U32(0x0015b92cu)
#define g_masked_left_depth EF_S32(0x00486d38u)
#define g_masked_left_inverse_depth (*(float *)ef_guest_memory_ptr(0x00486d20u))
#define g_masked_right_depth EF_S32(0x00486d34u)
#define g_masked_right_inverse_depth (*(float *)ef_guest_memory_ptr(0x00486d24u))
#define g_masked_texture_u_mask EF_U32(0x00158f18u)
#define g_masked_texture_v_mask EF_U32(0x00158f1cu)
#define g_polygon_left_x EF_U32(0x00485fe8u)
#define g_polygon_left_y EF_S32(0x00485fecu)
#define g_polygon_right_x EF_U32(0x00485fd0u)
#define g_raster_row_offsets ((int32_t *)ef_guest_memory_ptr(0x00163200u))
#define g_texture_atlas_page EF_U32(0x0015b95cu)
#define g_texture_block_step_u EF_U32(0x0015b8fcu)
#define g_texture_block_step_v EF_U32(0x0015b900u)
#define g_texture_left_depth_fixed EF_S32(0x00485ffcu)
#define g_texture_left_u EF_U32(0x00485ff0u)
#define g_texture_left_v EF_U32(0x00485ff4u)
#define g_texture_left_x EF_S16(0x00485feau)
#define g_texture_right_depth_fixed EF_S32(0x00485fe4u)
#define g_texture_right_u EF_U32(0x00485fd8u)
#define g_texture_right_v EF_U32(0x00485fdcu)
#define g_texture_right_x EF_S16(0x00485fd2u)
#define g_texture_shade_page EF_U32(0x00159084u)
#define g_texture_span_y EF_S16(0x00485feeu)
#define g_mode_output_a EF_U8(0x0012b070u)
#define g_ui_control_limit EF_S32(0x0012b0b4u)
#define g_ui_control_table EF_U32(0x001f9078u)
#define g_dos_extender_mode EF_U8(0x00132a5eu)
#define g_heap_list_head EF_U32(0x0016464cu)
#define g_heap_resize_latch EF_U8(0x004dd8a0u)
#define g_x32_dpmi_submode EF_U8(0x00132a5fu)
#define g_difficulty_row_pool EF_U32(0x00121e40u)
#define g_difficulty_word EF_U16(0x00121e44u)
#define g_arcade_mission EF_S16(0x00121e46u)
#define g_quit_confirmation_name ((const char *)ef_guest_memory_ptr(0x00189b78u))
#define g_quit_notice_text ((const char *)ef_guest_memory_ptr(0x00189b5cu))
#define g_mode_input_enabled_a EF_U8(0x0015bac6u)
#define g_ui_status_flag_a EF_U8(0x00420e10u)
#define g_ui_status_flag_b EF_U8(0x00420a71u)
#define g_ui_status_flag_c EF_U8(0x00420a72u)
#define g_ui_status_scalar (*(float *)ef_guest_memory_ptr(0x0015babcu))
#define g_tactical_action_enabled EF_U8(0x00125847u)
#define g_score_file_name ((uint8_t *)ef_guest_memory_ptr(0x001f8fc8u))
#define g_default_hiscores ((ef_hiscore_entry *)ef_guest_memory_ptr(0x00121198u))
#define g_hiscore_name_pool ((char (*)[20])ef_guest_memory_ptr(0x00121292u))
#define g_hiscore_current EF_S32(0x001970a0u)
#define g_hiscore_table (*(ef_hiscore_entry (*)[10])ef_guest_memory_ptr(0x001970a4u))

/* Menu, mission parameter and OPTIONS display state. */
#define g_config_file_name ((char *)ef_guest_memory_ptr(0x00125828u))
#define g_ground_effects_enabled EF_U8(0x0012854bu)
#define g_mission_difficulty EF_U8(0x0015b7e4u)
#define g_mission_option_word EF_U16(0x0012b058u)
#define g_socket_pending_ready EF_U8(0x00125935u)
#define g_training_mission_flag EF_S16(0x001f8fdeu)
#define g_training_row_pool EF_U32(0x001f8f74u)
#define g_training_selection EF_S16(0x0012b026u)
#define g_parser_state_1371ed EF_U8(0x001371edu)
#define g_script_condition_automatic EF_U8(0x001371f9u)
#define g_menu_animation_effect_buffer EF_U32(0x00417260u)
#define g_menu_animation_interval_buffer EF_U32(0x00417258u)
#define g_menu_picture_path_buffer EF_U32(0x00417254u)
#define g_cursor_repeat_x EF_S32(0x00161e24u)
#define g_cursor_repeat_y EF_S32(0x00161e28u)
#define g_frontend_connection_mode EF_U8(0x00125846u)
#define g_input_poll_hook EF_U32(0x0015bab8u)
#define g_menu_cursor_x EF_S16(0x00425fc8u)
#define g_menu_cursor_y EF_S16(0x00425fc6u)
#define g_mouse_button_down EF_U8(0x0015ba2cu)
#define g_mouse_motion_x EF_S32(0x00420dc4u)
#define g_mouse_motion_y EF_S32(0x00420dc8u)
#define g_tactical_display_mode EF_U8(0x0012b369u)
#define g_float_output_conversion EF_U32(0x0017d498u)

#define g_campaign_ended EF_U8(0x00132ac2u)

#define g_environment_view_flags EF_U16(0x00425bc4u)

#define g_flight_exited_early EF_U8(0x001a5c0cu)

#define g_key_binding_reset_word EF_U16(0x00214578u)

#define g_linked_session EF_U8(0x00127da8u)

#define g_mission_recording_open EF_U16(0x001a35f2u)

#define g_mission_success EF_U16(0x001a35f6u)

#define g_quick_mission_flag EF_S32(0x0012afc8u)

#define g_watched_unit EF_S16(0x001f71cau)

#define g_active_sound_slot EF_U8(0x0012dd0du)

#define g_aid_camera_object EF_U32(0x0019e551u)

#define g_aid_group_interval EF_U32(0x0019708bu)

#define g_aid_group_ticks EF_U16(0x00196feeu)

#define g_aid_group_timer_hold EF_U8(0x00196ff1u)

#define g_aid_object EF_U32(0x00196ff7u)

#define g_aid_object_kind EF_U8(0x0019707eu)

#define g_aid_player EF_U32(0x00197061u)

#define g_aid_reference_override EF_U16(0x00126516u)

#define g_aid_reset_pending EF_U8(0x00196ff0u)

#define g_aid_selection_changes EF_U8(0x00121194u)

#define g_aid_selector_interval EF_U16(0x00197089u)

#define g_aid_selector_ticks EF_U16(0x00196fecu)

#define g_aid_slow_clock EF_U8(0x001a3649u)

#define g_aid_subject EF_U32(0x00196ff3u)

#define g_aid_subject_kind EF_U8(0x0019707du)

#define g_aid_target EF_U32(0x00197069u)

#define g_aid_target_switch_blocked EF_U8(0x00120d30u)

#define g_aid_weapon EF_U32(0x00197065u)

#define g_burst_zone_count EF_S16(0x001a5a8eu)

#define g_clock_callback EF_U32(0x0015b620u)

#define g_cloud_level_count EF_S32(0x00425b8cu)

#define g_excluded_object_index EF_S16(0x001f71d0u)

#define g_external_grid_count EF_U8(0x0012583au)

#define g_external_grid_marked_count EF_U8(0x00127da4u)

#define g_filtered_object_lookup_calls EF_U32(0x001a3580u)

#define g_grid_adjacency_base EF_U32(0x001fcb40u)

#define g_grid_node_head EF_U32(0x0019bb3cu)

#define g_grid_reference_position ((double *)ef_guest_memory_ptr(0x001a3020u))

#define g_grid_secondary_selector EF_U32(0x001f71c8u)

#define g_indexed_object_count EF_S16(0x002119f4u)

#define g_indexed_object_table ((ef_addr32 *)ef_guest_memory_ptr(0x0020f550u))

#define g_match_group_count EF_S16(0x001a53c0u)

#define g_mission_file_block EF_U32(0x001a58b0u)

#define g_mission_sections EF_U8(0x001a5a9au)

#define g_mission_start_x EF_S32(0x001a58f4u)

#define g_mission_start_y EF_S32(0x001a58f0u)

#define g_mode_limit_first EF_S16(0x001a6ce2u)

#define g_mode_limit_second EF_S16(0x001a6ce8u)

#define g_mode_output_b EF_U8(0x0012b104u)

#define g_mode_output_c EF_U8(0x0012b105u)

#define g_object_link_record_base EF_U32(0x001f8918u)

#define g_parser_active_buffer EF_U32(0x001379c4u)

#define g_parser_error_context EF_U32(0x00121eacu)

#define g_player_x EF_S32(0x001a5becu)

#define g_player_y EF_S32(0x001a5be8u)

#define g_reference_clock ((uint8_t *)ef_guest_memory_ptr(0x0012583cu))

#define g_reference_copy_mode EF_U8(0x00125849u)

#define g_renderer_frame_callback EF_U32(0x000fc8a8u)

#define g_runtime_control_word EF_U32(0x001a35bcu)

#define g_runtime_phase_word EF_S16(0x001a35ecu)

#define g_scene_control_code EF_U8(0x0012db9eu)

#define g_scene_gate_enabled EF_S16(0x00425bc8u)

#define g_scene_gate_limit EF_S32(0x00214448u)

#define g_scene_gate_target_packed EF_S32(0x00425bceu)

#define g_scene_latch_b EF_U16(0x00127daeu)

#define g_scene_refresh_pending EF_U8(0x0012dbc4u)

#define g_secondary_parser_text EF_U32(0x001a5904u)

#define g_simulation_tick_step EF_U16(0x00127d92u)

#define g_sound_slot_mode EF_U8(0x00420a70u)

#define g_sound_slot_selected EF_U8(0x0012dd0cu)

#define g_tactical_lookup_count EF_S16(0x001357b0u)

#define g_ui_control_initialized EF_U8(0x001f9095u)

#define g_view_origin_x EF_U32(0x0015bdb8u)

#define g_view_origin_y EF_U32(0x0015bdbcu)

#define g_waypoint_extension ((uint8_t *)ef_guest_memory_ptr(0x001a5a1cu))

#define g_world_grid_base EF_U32(0x0019bb58u)

#define g_world_grid_marker EF_U8(0x001a666bu)

#define g_world_grid_mode EF_U8(0x00127da9u)

#define g_active_coordinate_source EF_U32(0x001a6b08u)

#define g_active_grid_index EF_S16(0x0019bb5eu)

#define g_active_plane_aux EF_U32(0x001f8ea4u)

#define g_active_plane_high EF_U32(0x001f8eb4u)

#define g_active_plane_low EF_U32(0x001f8eb8u)

#define g_aid_grid_reference_point ((uint32_t *)ef_guest_memory_ptr(0x00196fb4u))

#define g_aid_group_companion EF_U32(0x00197079u)

#define g_aid_group_index EF_S16(0x00197081u)

#define g_aid_player_index EF_S16(0x0019705fu)

#define g_aid_priority_target EF_U32(0x00197071u)

#define g_aid_reference_index EF_S16(0x00197083u)

#define g_aid_reference_target EF_U32(0x0019706du)

#define g_aid_threat EF_U32(0x00197075u)

#define g_allocation_callback EF_U32(0x0012dd9cu)

#define g_base_contact EF_U8(0x001972f0u)

#define g_base_contact_blocked EF_U8(0x001972efu)

#define g_base_contact_latched EF_U8(0x001972f1u)

#define g_buffer_pointer_copy EF_U32(0x001f8e9cu)

#define g_buffer_pointer_source EF_U32(0x0012afc4u)

#define g_burst_angle EF_S16(0x0012525eu)

#define g_burst_cooldown EF_U16(0x0012525au)

#define g_burst_origin_x EF_S32(0x00125250u)

#define g_burst_origin_y EF_S32(0x00125254u)

#define g_burst_seed EF_U16(0x0012525cu)

#define g_camera_chain_head EF_S16(0x0012dc74u)

#define g_camera_chain_records ((ef_camera_chain_record *)ef_guest_memory_ptr(0x00212270u))

#define g_cloud_levels ((ef_cloud_level *)ef_guest_memory_ptr(0x00425b64u))

#define g_comms_initialize_flag_2 EF_U8(0x0013581eu)

#define g_external_grid_base EF_U32(0x001a14f8u)

#define g_follower_clock EF_S32(0x001a14f0u)

#define g_grid_category_types ((ef_grid_category_type *)ef_guest_memory_ptr(0x0012bc94u))

#define g_grid_external_probes ((ef_grid_external_probe *)ef_guest_memory_ptr(0x001a5c2eu))

#define g_grid_node_free EF_U32(0x0019bb40u)

#define g_grid_node_tail EF_U32(0x0019bb38u)

#define g_horizon_band_flag EF_U8(0x00420eb0u)

#define g_horizon_clip_distance EF_S16(0x0015bb3cu)

#define g_horizon_clip_quad EF_U32(0x0015bb38u)

#define g_horizon_draw_last_quad EF_U32(0x0015bb34u)

#define g_horizon_draw_quad EF_U32(0x0015bb30u)

#define g_horizon_far_point ((int16_t *)ef_guest_memory_ptr(0x00420e78u))

#define g_horizon_height EF_S16(0x00159098u)

#define g_horizon_near_point ((int16_t *)ef_guest_memory_ptr(0x00420e7cu))

#define g_horizon_overlay EF_U32(0x0015bb44u)

#define g_horizon_project_corners EF_U32(0x00420e74u)

#define g_horizon_rescale_corners EF_U32(0x00420e70u)

#define g_horizon_slope_cosine EF_S16(0x00420eacu)

#define g_horizon_slope_sine EF_S16(0x00420eaau)

#define g_kots_base_side_mirror ((uint8_t *)ef_guest_memory_ptr(0x0012584cu))

#define g_kots_lock EF_U8(0x0012584bu)

#define g_packet_2b_byte EF_U8(0x00197c2eu)

#define g_packet_2b_word EF_U16(0x00197c28u)

#define g_palette_count EF_S16(0x00425bcau)

#define g_palette_index_x EF_S16(0x00127d3cu)

#define g_palette_index_y EF_S16(0x00127d40u)

#define g_palette_values ((int32_t *)ef_guest_memory_ptr(0x00424e60u))

#define g_plane_selected_mode EF_S32(0x0012afc0u)

#define g_plane_source_table ((ef_plane_source *)ef_guest_memory_ptr(0x001f8e00u))

#define g_player_height EF_S32(0x001a5bf0u)

#define g_player_pause_timer ((uint8_t *)ef_guest_memory_ptr(0x001a63a8u))

#define g_position_bin_packed EF_U32(0x001a823au)

#define g_projectile_new_x EF_S32(0x00420910u)

#define g_projectile_new_y EF_S32(0x00420904u)

#define g_projectile_new_z EF_S32(0x00420918u)

#define g_projectile_old_x EF_S32(0x00420914u)

#define g_projectile_old_y EF_S32(0x00420908u)

#define g_projectile_old_z EF_S32(0x0042091cu)

#define g_render_feature_enabled EF_S16(0x00198444u)

#define g_render_feature_index EF_S16(0x00198442u)

#define g_render_feature_limit EF_S16(0x0019842eu)

#define g_reset_accumulator_a ((uint32_t *)ef_guest_memory_ptr(0x00433861u))

#define g_reset_accumulator_b ((uint32_t *)ef_guest_memory_ptr(0x0043328bu))

#define g_reset_accumulator_c ((uint32_t *)ef_guest_memory_ptr(0x00433919u))

#define g_reset_flag_a EF_U8(0x004338d9u)

#define g_reset_flag_b EF_U8(0x00433281u)

#define g_reset_flag_c EF_U8(0x004338dau)

#define g_reset_flag_d EF_U8(0x0043328au)

#define g_runtime_coordinate_latch EF_U8(0x00121ec6u)

#define g_scene_angle_saved_first EF_U16(0x002144b6u)

#define g_scene_angle_saved_second EF_U16(0x002144b4u)

#define g_scene_angle_saved_third EF_U16(0x002144b0u)

#define g_scene_camera_matrix ((int32_t *)ef_guest_memory_ptr(0x00214378u))

#define g_scene_camera_position ((int32_t *)ef_guest_memory_ptr(0x0021446cu))

#define g_scene_change_pending EF_U16(0x0021449cu)

#define g_scene_event_armed EF_S16(0x00214492u)

#define g_scene_follow_angles ((uint16_t *)ef_guest_memory_ptr(0x00214464u))

#define g_scene_follow_object EF_U32(0x00214338u)

#define g_scene_head EF_U32(0x00211ad4u)

#define g_scene_intro_timer EF_S16(0x0012dc88u)

#define g_scene_kind_child_counts ((uint8_t *)ef_guest_memory_ptr(0x00123819u))

#define g_scene_node_count EF_S16(0x00211ae0u)

#define g_scene_node_table EF_U32(0x00211ad0u)

#define g_scene_query_pair ((ef_addr32 *)ef_guest_memory_ptr(0x0021444cu))

#define g_scene_start_position ((int32_t *)ef_guest_memory_ptr(0x00214320u))

#define g_scene_subject EF_U32(0x00214458u)

#define g_scene_transition_flags EF_U8(0x00122c53u)

#define g_scene_transition_ticks EF_U16(0x00122c54u)

#define g_scene_update_latch EF_U16(0x0012dba0u)

#define g_scene_view_matrix ((int32_t *)ef_guest_memory_ptr(0x0012dbecu))

#define g_scoreboard_bonus ((int16_t *)ef_guest_memory_ptr(0x001a6398u))

#define g_scoreboard_caption ((char *)ef_guest_memory_ptr(0x001a5d20u))

#define g_scoreboard_cooldown EF_S16(0x001a6632u)

#define g_scoreboard_kills ((int16_t *)ef_guest_memory_ptr(0x001a6388u))

#define g_scoreboard_losses ((int16_t *)ef_guest_memory_ptr(0x001a6378u))

#define g_scoreboard_red_caption EF_U8(0x001a6667u)

#define g_scoreboard_team_points ((uint16_t *)ef_guest_memory_ptr(0x001a6638u))

#define g_scoreboard_timer EF_S16(0x00127dacu)

#define g_scoreboard_y EF_S16(0x001a662cu)

#define g_sine_table ((int16_t *)ef_guest_memory_ptr(0x00141e08u))

#define g_tactical_cosine_table ((int16_t *)ef_guest_memory_ptr(0x00142e08u))

#define g_tactical_indicator_latch EF_U8(0x00127d9du)

#define g_tactical_indicator_source EF_U8(0x001a5c0bu)

#define g_tactical_text_caret EF_U32(0x00127b20u)

#define g_tactical_text_caret_ticks EF_S16(0x00127b28u)

#define g_tactical_text_insert_mode EF_U32(0x00127b24u)

#define g_tactical_text_shadow EF_U8(0x00127b1au)

#define g_terrain_current_quad_index EF_U16(0x0015baeeu)

#define g_terrain_previous_quad_index EF_U16(0x00420eaeu)

#define g_terrain_reverse_quad_shades EF_U8(0x00420eb1u)

#define g_terrain_use_quad_shades EF_U8(0x0015bb48u)

#define g_ui_button_code_table ((uint8_t *)ef_guest_memory_ptr(0x001f9088u))

#define g_ui_linked_list_head EF_U32(0x0020f160u)

#define g_ui_linked_list_sentinel EF_U32(0x0020f164u)

#define g_ui_record_pool_count EF_U16(0x002119f4u)

#define g_ui_record_pool_pointer EF_U32(0x002119e8u)

#define g_unit_count EF_S16(0x0019bb5cu)

#define g_view_data_word EF_U16(0x0021448au)

#define g_view_motion ((int32_t *)ef_guest_memory_ptr(0x0012dba8u))

#define g_view_offset ((int16_t *)ef_guest_memory_ptr(0x0012dba2u))

#define g_vision_fade ((int16_t *)ef_guest_memory_ptr(0x001f88eeu))

#define g_vision_tint_changed EF_U8(0x00128548u)

#define g_active_record_pool EF_U32(0x001379bcu)

#define g_alternate_key_handlers ((ef_addr32 *)ef_guest_memory_ptr(0x00198000u))

#define g_buffer_cursor EF_U32(0x001f8e94u)

#define g_buffer_start EF_U32(0x001f8e90u)

#define g_campaign_day EF_S16(0x0013799eu)

#define g_campaign_difficulty EF_U8(0x0012584au)

#define g_campaign_hour EF_S16(0x001379a0u)

#define g_campaign_minute EF_S16(0x001379a2u)

#define g_campaign_mobile_index EF_U16(0x00121ea6u)

#define g_campaign_orientation_heading EF_S16(0x0041f32cu)

#define g_campaign_orientation_kind EF_S16(0x0041f32eu)

#define g_campaign_orientation_spread EF_S16(0x0041f32au)

#define g_campaign_variable_handle EF_U32(0x00197ab0u)

#define g_cockpit_mode EF_U8(0x0012814cu)

#define g_cockpit_view_target_mode EF_U8(0x001a363cu)

#define g_combat_skill_level EF_U8(0x001264e2u)

#define g_comms_initial_clock_dx EF_U16(0x001357d6u)

#define g_completion_entries EF_U32(0x001379c0u)

#define g_completion_entry_count EF_U32(0x001379b4u)

#define g_completion_entry_limit EF_S32(0x001379acu)

#define g_contact_player_cell EF_S16(0x00197264u)

#define g_contact_reply_odds EF_U8(0x00197269u)

#define g_control_damping EF_U8(0x001a3647u)

#define g_cursor_ray_from_x EF_U32(0x001fcc14u)

#define g_cursor_ray_from_z EF_U32(0x001fcc1cu)

#define g_cursor_ray_to_x EF_U32(0x001fcc2cu)

#define g_cursor_ray_to_y EF_U32(0x001fcc30u)

#define g_cursor_ray_to_z EF_U32(0x001fcc34u)

#define g_debrief_player_group EF_U16(0x00197698u)

#define g_debrief_role11_completed ((uint8_t *)ef_guest_memory_ptr(0x00197678u))

#define g_debrief_role1_completed ((uint8_t *)ef_guest_memory_ptr(0x0019767eu))

#define g_debrief_role35_completed ((uint8_t *)ef_guest_memory_ptr(0x00197684u))

#define g_debrief_roles ((uint16_t *)ef_guest_memory_ptr(0x00197320u))

#define g_default_key_handlers ((ef_addr32 *)ef_guest_memory_ptr(0x00198200u))

#define g_flight_finished EF_U16(0x00126518u)

#define g_grid_event_pending EF_S16(0x00127dc4u)

#define g_key_bindings_ready EF_U8(0x00128162u)

#define g_key_view_preset_cursor EF_S16(0x0019e543u)

#define g_key_view_presets ((ef_key_view_preset *)ef_guest_memory_ptr(0x0019bf80u))

#define g_key_view_track_cursor EF_S16(0x0019e549u)

#define g_key_view_tracks ((ef_key_view_track *)ef_guest_memory_ptr(0x0019cbb0u))

#define g_key_view_track_selected ((uint8_t *)ef_guest_memory_ptr(0x0019e5e1u))

#define g_link_pointer_table ((ef_addr32 *)ef_guest_memory_ptr(0x0019f5b0u))

#define g_map_row_count EF_S16(0x001a1506u)

#define g_match_group_sizes ((uint16_t *)ef_guest_memory_ptr(0x001a53b0u))

#define g_menu_ring_count EF_U16(0x001a6cd2u)

#define g_menu_ring_cursor EF_U16(0x001a6cd0u)

#define g_menu_ring_inner ((int16_t *)ef_guest_memory_ptr(0x001a6788u))

#define g_menu_ring_outer ((int16_t *)ef_guest_memory_ptr(0x001a68a0u))

#define g_menu_ring_points ((int16_t *)ef_guest_memory_ptr(0x001a6670u))

#define g_menu_ring_shown EF_U16(0x001a6cd4u)

#define g_menu_ring_style EF_U16(0x001a6cc8u)

#define g_message_filter EF_U8(0x001f9010u)

#define g_modifier_f1_handler EF_U32(0x0019840cu)

#define g_modifier_f5_handler EF_U32(0x00198410u)

#define g_modifier_key_handlers ((ef_addr32 *)ef_guest_memory_ptr(0x00197e00u))

#define g_panel_sequence_cursor EF_U16(0x001fc96cu)

#define g_parser_text_allocator EF_U32(0x00121ebcu)

#define g_parser_token_text ((char *)ef_guest_memory_ptr(0x00197abeu))

#define g_pending_view_entry_count EF_U16(0x00122c7au)

#define g_pending_view_entry_timer EF_U16(0x00122c7cu)

#define g_performance_display EF_U8(0x001a364cu)

#define g_performance_value EF_U8(0x001a364bu)

#define g_projectile_segment ((int16_t *)ef_guest_memory_ptr(0x00420930u))

#define g_radio_active_row_speech ((uint16_t *)ef_guest_memory_ptr(0x001267e4u))

#define g_radio_aircraft_names ((ef_addr32 *)ef_guest_memory_ptr(0x00132dd0u))

#define g_radio_altitude_speech EF_U32(0x001a5210u)

#define g_radio_business ((char *)ef_guest_memory_ptr(0x00130d78u))

#define g_radio_business_speech EF_U32(0x001a5200u)

#define g_radio_callsign_separator ((char *)ef_guest_memory_ptr(0x00187adcu))

#define g_radio_clock_high ((char *)ef_guest_memory_ptr(0x0012f45bu))

#define g_radio_clock_low ((char *)ef_guest_memory_ptr(0x0012f461u))

#define g_radio_clock_number_format ((char *)ef_guest_memory_ptr(0x00187aecu))

#define g_radio_clock_speech EF_U32(0x001a51f8u)

#define g_radio_clock_suffix ((char *)ef_guest_memory_ptr(0x00130d40u))

#define g_radio_code_speech EF_U32(0x001a5218u)

#define g_radio_degrees_format ((char *)ef_guest_memory_ptr(0x00130d45u))

#define g_radio_degrees_speech EF_U32(0x001a51fcu)

#define g_radio_distance_format ((char *)ef_guest_memory_ptr(0x00187af0u))

#define g_radio_distance_speech ((uint16_t *)ef_guest_memory_ptr(0x0012b164u))

#define g_radio_exclamation ((char *)ef_guest_memory_ptr(0x00187b0cu))

#define g_radio_grid_tens ((ef_addr32 *)ef_guest_memory_ptr(0x00126898u))

#define g_radio_grid_units ((ef_addr32 *)ef_guest_memory_ptr(0x00126848u))

#define g_radio_ground_names ((ef_addr32 *)ef_guest_memory_ptr(0x001334f4u))

#define g_radio_ground_names_extended ((ef_addr32 *)ef_guest_memory_ptr(0x001333d4u))

#define g_radio_group_at ((char *)ef_guest_memory_ptr(0x0012f5d6u))

#define g_radio_language EF_U32(0x0012aeb0u)

#define g_radio_message_part ((char *)ef_guest_memory_ptr(0x0012ae60u))

#define g_radio_message_text ((char *)ef_guest_memory_ptr(0x0012adfcu))

#define g_radio_no_callsign ((char *)ef_guest_memory_ptr(0x00187ad8u))

#define g_radio_number_format ((char *)ef_guest_memory_ptr(0x00187af8u))

#define g_radio_previous_sequence EF_U32(0x0012adf8u)

#define g_radio_previous_text ((char *)ef_guest_memory_ptr(0x0012ad94u))

#define g_radio_range_altitude_format ((char *)ef_guest_memory_ptr(0x00130d68u))

#define g_radio_score_format ((char *)ef_guest_memory_ptr(0x00130b9du))

#define g_radio_space ((char *)ef_guest_memory_ptr(0x00187b08u))

#define g_radio_speed_format ((char *)ef_guest_memory_ptr(0x00187ae0u))

#define g_radio_speed_speech EF_U32(0x001a5214u)

#define g_radio_three_values_format ((char *)ef_guest_memory_ptr(0x00187afcu))

#define g_radio_tower_speech ((uint16_t *)ef_guest_memory_ptr(0x0012b11cu))

#define g_radio_tower_text ((char *)ef_guest_memory_ptr(0x0012f5ceu))

#define g_radio_unit_row_speech ((uint16_t *)ef_guest_memory_ptr(0x0012679cu))

#define g_record_pool_active_count EF_U32(0x001379b0u)

#define g_route_roster EF_U32(0x001972e0u)

#define g_runtime_current_tick EF_U32(0x00197c14u)

#define g_runtime_input_byte_c EF_U8(0x00121e8cu)

#define g_runtime_slot_generation EF_U16(0x0012288au)

#define g_scancode_ascii ((uint8_t *)ef_guest_memory_ptr(0x0015b62cu))

#define g_scene_combined_matrix ((int32_t *)ef_guest_memory_ptr(0x00214404u))

#define g_scene_direction_changed EF_U8(0x001a6d1fu)

#define g_scene_direction_words ((uint16_t *)ef_guest_memory_ptr(0x002143e4u))

#define g_scene_distance_packed EF_S32(0x0012dba4u)

#define g_scene_event_history ((int16_t *)ef_guest_memory_ptr(0x00214428u))

#define g_scene_eye_position ((int32_t *)ef_guest_memory_ptr(0x0021436cu))

#define g_scene_focus_position ((int32_t *)ef_guest_memory_ptr(0x0021432cu))

#define g_scene_last_angles ((int16_t *)ef_guest_memory_ptr(0x002144a4u))

#define g_scene_metric_ref_packed EF_S32(0x001a35f8u)

#define g_scene_offset_x EF_S32(0x00214460u)

#define g_scene_offset_y EF_S32(0x002143fcu)

#define g_scene_offset_z EF_S32(0x0021445cu)

#define g_scene_runtime_triplet ((int32_t *)ef_guest_memory_ptr(0x002143ecu))

#define g_scene_subject_matrix ((int32_t *)ef_guest_memory_ptr(0x002143c0u))

#define g_scene_target EF_U32(0x00214454u)

#define g_slot_pointer_table EF_U32(0x001a1860u)

#define g_tactical_angles_locked EF_U8(0x00214549u)

#define g_tactical_coordinate_offset_x EF_S16(0x001a6cfcu)

#define g_tactical_coordinate_offset_y EF_S16(0x001a6cfau)

#define g_tactical_cursor_lock EF_U32(0x001a8210u)

#define g_tactical_cursor_lock_timer EF_U16(0x001281f8u)

#define g_tactical_cursor_offscreen EF_U8(0x001a6d1au)

#define g_tactical_cursor_visible EF_U8(0x001a6d19u)

#define g_tactical_entry_retains_lock EF_U8(0x0012b4c4u)

#define g_tactical_feature_source EF_U32(0x001a6b04u)

#define g_tactical_max_x EF_S16(0x001a6cf8u)

#define g_tactical_max_y EF_S16(0x001a6cf6u)

#define g_tactical_min_x EF_S16(0x001a6cf2u)

#define g_tactical_min_y EF_S16(0x001a6cf0u)

#define g_tactical_panel_mode EF_U8(0x001282c5u)

#define g_tactical_projected_cursor ((int16_t *)ef_guest_memory_ptr(0x001a6b0cu))

#define g_tactical_ring ((ef_tactical_ring_entry *)ef_guest_memory_ptr(0x001a4a0cu))

#define g_tactical_ring_cursor EF_S16(0x001a4b9au)

#define g_tactical_selected_object EF_U32(0x001a821cu)

#define g_tactical_target_cursor_x EF_S16(0x001a6cd8u)

#define g_tactical_target_cursor_y EF_S16(0x001a6cd6u)

#define g_tactical_view_origin ((int32_t *)ef_guest_memory_ptr(0x002117b0u))

#define g_tactical_view_yaw EF_S16(0x00127d3eu)

#define g_text_line_buffer ((uint8_t *)ef_guest_memory_ptr(0x001a5986u))

#define g_text_line_column EF_U16(0x00127ce2u)

#define g_text_line_count EF_U8(0x00127ce4u)

#define g_text_scan_cursor EF_U32(0x001a58acu)

#define g_ui_component_enabled EF_U16(0x0012b4a6u)

#define g_ui_component_latch EF_U8(0x001fcc43u)

#define g_ui_panel_defaults ((uint16_t *)ef_guest_memory_ptr(0x0020f182u))

#define g_ui_panel_zero_a ((uint16_t *)ef_guest_memory_ptr(0x0020f18eu))

#define g_ui_panel_zero_b ((uint16_t *)ef_guest_memory_ptr(0x0020f19au))

#define g_ui_record_anchor EF_U32(0x0020f160u)

#define g_ui_record_cursor EF_U32(0x0020f168u)

#define g_ui_record_end EF_U32(0x0020f164u)

#define g_ui_record_head EF_U32(0x0020f158u)

#define g_unit_counter EF_S16(0x0012814eu)

#define g_view_data_page EF_S16(0x0021448cu)

#define g_view_scene_camera EF_S16(0x0012dc76u)

#define g_view_shake_ticks EF_S16(0x0012dbc6u)

#define g_view_update_mode EF_U32(0x0012dc7cu)

#define g_vision_fade_mode EF_U8(0x001f88fbu)

#define g_war_event_count EF_S16(0x0012654eu)

#define g_war_events EF_U32(0x001a4a98u)

#define g_war_hour EF_S16(0x001a4ba2u)

#define g_war_minute EF_S16(0x001a4ba0u)

#define g_war_track ((ef_war_track_point *)ef_guest_memory_ptr(0x001a3650u))

#define g_watched_unit_alert EF_U8(0x001f9011u)

#define g_comms_device_ready EF_U8(0x00135798u)

#define g_comms_initial_tick EF_U32(0x00136dd4u)

#define g_current_scene_node EF_U32(0x0020f430u)

#define g_device_event_count_pointer EF_U32(0x00136b88u)

#define g_device_event_ids EF_U32(0x00136b84u)

#define g_device_event_scan_enabled EF_U8(0x0013583cu)

#define g_grid_type_records ((ef_grid_type_record *)ef_guest_memory_ptr(0x001285d5u))

#define g_info_altitude EF_S32(0x00197238u)

#define g_info_cockpit_mode EF_U8(0x001a6d1eu)

#define g_info_heading EF_S16(0x0019724au)

#define g_info_percent EF_S16(0x0019724eu)

#define g_info_radar_altitude EF_U8(0x00197255u)

#define g_info_target_id EF_U16(0x00197250u)

#define g_info_waypoint_num EF_U16(0x0019724cu)

#define g_info_waypoint_value EF_U32(0x00197230u)

#define g_input_button_was_held EF_U8(0x00198464u)

#define g_key_view_eye ((int32_t *)ef_guest_memory_ptr(0x0019e5b5u))

#define g_key_view_focus ((int32_t *)ef_guest_memory_ptr(0x0019e560u))

#define g_key_view_stepped_in_scene_8 EF_U32(0x00198408u)

#define g_left_engine_running EF_U8(0x001a363fu)

#define g_object_type_flags ((uint8_t *)ef_guest_memory_ptr(0x00128636u))

#define g_projectile_cell_event EF_S16(0x00425be0u)

#define g_projectile_ground_event EF_S16(0x00425bdcu)

#define g_right_engine_running EF_U8(0x001a3638u)

#define g_round_robin_count EF_S16(0x001a81b0u)

#define g_round_robin_cursor EF_U16(0x001282acu)

#define g_round_robin_ids ((uint16_t *)ef_guest_memory_ptr(0x001a78e0u))

#define g_rudder_hold_mode EF_U8(0x0012b258u)

#define g_sam_coverage_range EF_S32(0x0019e597u)

#define g_sam_coverage_width EF_S16(0x0019e5a5u)

#define g_tactical_feature_count EF_S16(0x001a6ccau)

#define g_tactical_feature_segments ((ef_tactical_feature_segment *)ef_guest_memory_ptr(0x001a6b20u))

#define g_active_unit_record_count EF_U16(0x001a81c2u)

#define g_active_unit_records ((ef_unit_scan_record *)ef_guest_memory_ptr(0x001a7d33u))

#define g_approach_aircraft_position ((double *)ef_guest_memory_ptr(0x00432320u))

#define g_approach_control_enabled EF_U8(0x00433979u)

#define g_approach_mode EF_U8(0x00433976u)

#define g_approach_target_position ((double *)ef_guest_memory_ptr(0x004321b0u))

#define g_brakes_forced EF_U8(0x001a362eu)

#define g_cancel_pitch_requested EF_U8(0x00433978u)

#define g_cancel_roll_requested EF_U8(0x00433975u)

#define g_contact_body_origin ((double *)ef_guest_memory_ptr(0x00433070u))

#define g_contact_linear_velocity ((double *)ef_guest_memory_ptr(0x004322c8u))

#define g_control_attitude_held EF_U8(0x00433983u)

#define g_control_below_height_limit EF_U8(0x0043398au)

#define g_control_dynamic_mode EF_U8(0x0043397fu)

#define g_control_failure_kick EF_U8(0x0012b25au)

#define g_control_height_limit_enabled EF_U8(0x0043397cu)

#define g_control_lift_enabled EF_U8(0x00433981u)

#define g_control_previous_dynamic_mode EF_U8(0x0043397eu)

#define g_control_sink_check EF_U8(0x0043397du)

#define g_flight_control_mode EF_U8(0x001fcb30u)

#define g_key_afterburner_decrease EF_U16(0x00198436u)

#define g_key_afterburner_increase EF_U16(0x00198440u)

#define g_key_left_brake EF_U16(0x0019843au)

#define g_key_pitch_down EF_U16(0x00198452u)

#define g_key_pitch_up EF_U16(0x0019845au)

#define g_key_right_brake EF_U16(0x0019843eu)

#define g_key_roll_left EF_U16(0x0019845cu)

#define g_key_roll_right EF_U16(0x00198458u)

#define g_key_rudder_left EF_U16(0x0019842cu)

#define g_key_rudder_right EF_U16(0x0019842au)

#define g_key_throttle_decrease EF_U16(0x00198456u)

#define g_key_throttle_increase EF_U16(0x00198454u)

#define g_key_view_from_preset EF_U8(0x0019e5e4u)

#define g_key_view_hold EF_S16(0x0019e547u)

#define g_key_view_step EF_S16(0x0019e545u)

#define g_landing_gear_down EF_U8(0x00126528u)

#define g_tactical_cross_visible EF_U8(0x001a3627u)

#define g_throttle_keys_inhibited EF_U8(0x0012b259u)

#define g_current_object EF_U32(0x001f71bcu)

#define g_view_state_sync_enabled EF_U8(0x00122c50u)

#define g_network_driver_mode EF_U8(0x0013579au)

#define g_player_class_pitch_filter ((uint8_t *)ef_guest_memory_ptr(0x001285a1u))

#define g_default_inertia_factors ((double *)ef_guest_memory_ptr(0x00195130u))

#define g_model3_contact_reference ((double *)ef_guest_memory_ptr(0x001950e8u))

#define g_model4_inertia_factors ((double *)ef_guest_memory_ptr(0x001950f8u))

#define g_model_aero_seed ((uint32_t *)ef_guest_memory_ptr(0x00432a70u))

#define g_model_contact_count EF_U8(0x004ddee4u)

#define g_model_contacts EF_U32(0x004ddee0u)

#define g_model_control_seed ((uint32_t *)ef_guest_memory_ptr(0x00432430u))

#define g_model_curve_seed ((uint32_t *)ef_guest_memory_ptr(0x00432060u))

#define g_model_initial_reference ((uint32_t *)ef_guest_memory_ptr(0x004333b2u))

#define g_model_mode_flags ((uint8_t *)ef_guest_memory_ptr(0x0043397du))

#define g_model_motion_seed ((uint32_t *)ef_guest_memory_ptr(0x00432188u))

#define g_model_power_seed ((uint32_t *)ef_guest_memory_ptr(0x00432760u))

#define g_model_primary_source_box ((uint32_t *)ef_guest_memory_ptr(0x00433768u))

#define g_model_profile_seed ((uint32_t *)ef_guest_memory_ptr(0x00432f48u))

#define g_model_reference_seed ((uint32_t *)ef_guest_memory_ptr(0x00433040u))

#define g_model_secondary_source_box ((uint32_t *)ef_guest_memory_ptr(0x004334e0u))

#define g_model_tail_profile_seed ((uint32_t *)ef_guest_memory_ptr(0x00432ff8u))

#define g_model_tail_source_box ((uint32_t *)ef_guest_memory_ptr(0x00433408u))

#define g_model_trim_geometry ((uint32_t *)ef_guest_memory_ptr(0x00433361u))

#define g_model_trim_seed ((uint32_t *)ef_guest_memory_ptr(0x00433310u))

#define g_object_kind_modes ((uint8_t *)ef_guest_memory_ptr(0x00128568u))

#define g_object_link_profiles ((ef_object_link_profile *)ef_guest_memory_ptr(0x0012a6ccu))

#define g_taxi_manoeuvre_error ((char *)ef_guest_memory_ptr(0x00186854u))

#define g_chase_pitch_profiles ((ef_chase_pitch_profile *)ef_guest_memory_ptr(0x00128599u))

#define g_aid_map_entries ((ef_map_entry *)ef_guest_memory_ptr(0x00211af0u))
#define g_aid_priority_target_threshold (*(double *)ef_guest_memory_ptr(0x0017f617u))
#define g_aid_reference_scale (*(double *)ef_guest_memory_ptr(0x0017f5cdu))
#define g_approach_altitude_angle (*(double *)ef_guest_memory_ptr(0x00432228u))
#define g_approach_altitude_range (*(const double *)ef_guest_memory_ptr(0x00195a00u))
#define g_approach_angle_limit (*(const double *)ef_guest_memory_ptr(0x00195634u))
#define g_approach_bank_error (*(double *)ef_guest_memory_ptr(0x00432160u))
#define g_approach_bank_scale (*(const double *)ef_guest_memory_ptr(0x00195a38u))
#define g_approach_bearing (*(double *)ef_guest_memory_ptr(0x004321a8u))
#define g_approach_distance (*(double *)ef_guest_memory_ptr(0x00432040u))
#define g_approach_distance_scale (*(const double *)ef_guest_memory_ptr(0x001959f8u))
#define g_approach_flight_path_angle (*(double *)ef_guest_memory_ptr(0x00432168u))
#define g_approach_gain (*(const double *)ef_guest_memory_ptr(0x00195a40u))
#define g_approach_gravity (*(const double *)ef_guest_memory_ptr(0x00195a30u))
#define g_approach_heading (*(double *)ef_guest_memory_ptr(0x00432248u))
#define g_approach_horizontal_range (*(double *)ef_guest_memory_ptr(0x004330b8u))
#define g_approach_minimum_angle (*(const double *)ef_guest_memory_ptr(0x0019564cu))
#define g_approach_minimum_command (*(const double *)ef_guest_memory_ptr(0x0019562cu))
#define g_approach_minimum_pitch (*(double *)ef_guest_memory_ptr(0x00432180u))
#define g_approach_minimum_ratio (*(const double *)ef_guest_memory_ptr(0x00195a20u))
#define g_approach_pitch_lower_bound (*(const double *)ef_guest_memory_ptr(0x00195a18u))
#define g_approach_pitch_output (*(double *)ef_guest_memory_ptr(0x00432048u))
#define g_approach_pitch_range (*(const double *)ef_guest_memory_ptr(0x00195a08u))
#define g_approach_pitch_upper_bound (*(const double *)ef_guest_memory_ptr(0x00195a10u))
#define g_approach_reference_height (*(double *)ef_guest_memory_ptr(0x004321d8u))
#define g_approach_release_height (*(const double *)ef_guest_memory_ptr(0x00195a68u))
#define g_approach_release_pitch_rate (*(const double *)ef_guest_memory_ptr(0x00195a80u))
#define g_approach_release_rate (*(const double *)ef_guest_memory_ptr(0x00195a78u))
#define g_approach_release_roll (*(const double *)ef_guest_memory_ptr(0x00195a70u))
#define g_approach_roll_large_gain (*(const double *)ef_guest_memory_ptr(0x00195a58u))
#define g_approach_roll_offset (*(const double *)ef_guest_memory_ptr(0x00195a60u))
#define g_approach_roll_output (*(double *)ef_guest_memory_ptr(0x00432058u))
#define g_approach_roll_small_gain (*(const double *)ef_guest_memory_ptr(0x00195a50u))
#define g_approach_roll_unit (*(const double *)ef_guest_memory_ptr(0x00195a48u))
#define g_approach_vertical_speed (*(double *)ef_guest_memory_ptr(0x004322b8u))
#define g_approach_weight_scale (*(const double *)ef_guest_memory_ptr(0x00195a28u))
#define g_camera_chain_clock (*(float *)ef_guest_memory_ptr(0x0012dc78u))
#define g_camera_chain_step (*(float *)ef_guest_memory_ptr(0x00132b20u))
#define g_camera_chain_wrap (*(double *)ef_guest_memory_ptr(0x0018ac52u))
#define g_camera_view_angles (*(ef_camera_view_angles *)ef_guest_memory_ptr(0x0019e5cdu))
#define g_camera_view_keep_target_yaw (*(uint8_t *)ef_guest_memory_ptr(0x0019e5dfu))
#define g_camera_view_subject (*(ef_addr32 *)ef_guest_memory_ptr(0x0019e54du))
#define g_campaign_groups (*(ef_campaign_node_list *)ef_guest_memory_ptr(0x00137960u))
#define g_campaign_sides (*(ef_campaign_node_list *)ef_guest_memory_ptr(0x00137980u))
#define g_campaign_targets (*(ef_campaign_node_list *)ef_guest_memory_ptr(0x00137988u))
#define g_chase_air_density (*(double *)ef_guest_memory_ptr(0x0012849cu))
#define g_chase_area_scale (*(double *)ef_guest_memory_ptr(0x001f7158u))
#define g_chase_attitude_bias (*(double *)ef_guest_memory_ptr(0x001284ccu))
#define g_chase_bank_angle (*(double *)ef_guest_memory_ptr(0x001f70e0u))
#define g_chase_bank_limit (*(double *)ef_guest_memory_ptr(0x001f7098u))
#define g_chase_bank_target (*(double *)ef_guest_memory_ptr(0x001f7110u))
#define g_chase_distance (*(double *)ef_guest_memory_ptr(0x001f7100u))
#define g_chase_forward_speed (*(double *)ef_guest_memory_ptr(0x001f71b0u))
#define g_chase_grid_distance (*(double *)ef_guest_memory_ptr(0x001f70d0u))
#define g_chase_heading (*(double *)ef_guest_memory_ptr(0x001f70f8u))
#define g_chase_heading_delta (*(double *)ef_guest_memory_ptr(0x001f70f0u))
#define g_chase_heading_reference (*(double *)ef_guest_memory_ptr(0x001f7130u))
#define g_chase_lift (*(double *)ef_guest_memory_ptr(0x001f71a0u))
#define g_chase_mass_scale (*(double *)ef_guest_memory_ptr(0x001f7160u))
#define g_chase_pitch (*(double *)ef_guest_memory_ptr(0x001f70b0u))
#define g_chase_shake (*(double *)ef_guest_memory_ptr(0x001f7050u))
#define g_chase_speed_pitch_integral (*(double *)ef_guest_memory_ptr(0x001f6f68u))
#define g_chase_turn_limit (*(double *)ef_guest_memory_ptr(0x001f7138u))
#define g_child_target_category_one_extent_scale (*(double *)ef_guest_memory_ptr(0x00182049u))
#define g_child_target_extent_scale (*(double *)ef_guest_memory_ptr(0x00182041u))
#define g_child_target_grid_scale (*(double *)ef_guest_memory_ptr(0x00182039u))
#define g_child_target_trace_height_offset (*(double *)ef_guest_memory_ptr(0x00182059u))
#define g_child_target_trace_scale (*(double *)ef_guest_memory_ptr(0x00182051u))
#define g_cloud_marker_ticks (*(int16_t *)ef_guest_memory_ptr(0x001f88ecu))
#define g_cockpit_alternate_geometry (*(uint8_t *)ef_guest_memory_ptr(0x001a81e2u))
#define g_cockpit_alternate_range_table ((int32_t *)ef_guest_memory_ptr(0x00128254u))
#define g_cockpit_angle_scale_a (*(double *)ef_guest_memory_ptr(0x00186085u))
#define g_cockpit_angle_scale_b (*(double *)ef_guest_memory_ptr(0x0018608du))
#define g_cockpit_angle_x (*(double *)ef_guest_memory_ptr(0x00128224u))
#define g_cockpit_angle_y (*(double *)ef_guest_memory_ptr(0x0012822cu))
#define g_cockpit_aperture_table ((int32_t *)ef_guest_memory_ptr(0x00128264u))
#define g_cockpit_aperture_x (*(int16_t *)ef_guest_memory_ptr(0x00128214u))
#define g_cockpit_aperture_y (*(int16_t *)ef_guest_memory_ptr(0x00128216u))
#define g_cockpit_extent_left (*(int32_t *)ef_guest_memory_ptr(0x001a7d20u))
#define g_cockpit_extent_right (*(int32_t *)ef_guest_memory_ptr(0x001a7d1cu))
#define g_cockpit_geometry (*(ef_cockpit_geometry *)ef_guest_memory_ptr(0x001a81aeu))
#define g_cockpit_mode_initialized (*(uint8_t *)ef_guest_memory_ptr(0x00197252u))
#define g_cockpit_range (*(uint32_t *)ef_guest_memory_ptr(0x001a7d24u))
#define g_cockpit_range_index (*(int8_t *)ef_guest_memory_ptr(0x0012821eu))
#define g_cockpit_range_squared (*(uint32_t *)ef_guest_memory_ptr(0x001a7d10u))
#define g_cockpit_range_table ((int32_t *)ef_guest_memory_ptr(0x00128240u))
#define g_cockpit_tilt_index (*(uint8_t *)ef_guest_memory_ptr(0x0012823fu))
#define g_cockpit_tilt_table ((int32_t *)ef_guest_memory_ptr(0x00128278u))
#define g_cockpit_track_delta_x (*(double *)ef_guest_memory_ptr(0x001971a8u))
#define g_cockpit_track_delta_z (*(double *)ef_guest_memory_ptr(0x001971a0u))
#define g_cockpit_tracked_unit (*(int16_t *)ef_guest_memory_ptr(0x001a8242u))
#define g_cockpit_tracking_active (*(uint8_t *)ef_guest_memory_ptr(0x001a3637u))
#define g_cockpit_tracking_range (*(double *)ef_guest_memory_ptr(0x001a3130u))
#define g_cockpit_update_view_target (*(uint8_t *)ef_guest_memory_ptr(0x001a363bu))
#define g_cockpit_view_scale (*(double *)ef_guest_memory_ptr(0x001802d8u))
#define g_cockpit_view_target_x (*(double *)ef_guest_memory_ptr(0x001a30e0u))
#define g_cockpit_view_target_y (*(double *)ef_guest_memory_ptr(0x001a30e8u))
#define g_cockpit_view_target_z (*(double *)ef_guest_memory_ptr(0x001a30f0u))
#define g_combined_speech_sample (*(ef_addr32 *)ef_guest_memory_ptr(0x0012b24cu))
#define g_completion_height_divisor (*(double *)ef_guest_memory_ptr(0x00180b70u))
#define g_contact_density_scale (*(double *)ef_guest_memory_ptr(0x001959d4u))
#define g_contact_profile_mix (*(double *)ef_guest_memory_ptr(0x00432c80u))
#define g_control_air_density (*(double *)ef_guest_memory_ptr(0x00432278u))
#define g_control_cancel_speed (*(double *)ef_guest_memory_ptr(0x00432170u))
#define g_control_cancel_speed_limit (*(const double *)ef_guest_memory_ptr(0x00195654u))
#define g_control_coupling (*(double *)ef_guest_memory_ptr(0x00432c48u))
#define g_control_cross_feedback (*(double *)ef_guest_memory_ptr(0x00432be0u))
#define g_control_cross_gain (*(double *)ef_guest_memory_ptr(0x00432ae8u))
#define g_control_directional_demand (*(double *)ef_guest_memory_ptr(0x00432998u))
#define g_control_directional_derivative (*(double *)ef_guest_memory_ptr(0x00432b30u))
#define g_control_directional_gain (*(double *)ef_guest_memory_ptr(0x00432ab0u))
#define g_control_directional_response (*(double *)ef_guest_memory_ptr(0x004328e0u))
#define g_control_directional_trim (*(double *)ef_guest_memory_ptr(0x00432af0u))
#define g_control_dynamic_pressure (*(double *)ef_guest_memory_ptr(0x00432da0u))
#define g_control_elapsed (*(double *)ef_guest_memory_ptr(0x001a5c10u))
#define g_control_filtered_lift (*(double *)ef_guest_memory_ptr(0x00432828u))
#define g_control_filtered_warning (*(double *)ef_guest_memory_ptr(0x004328b8u))
#define g_control_fixed_pitch (*(double *)ef_guest_memory_ptr(0x004322e0u))
#define g_control_fixed_pitch_bias (*(double *)ef_guest_memory_ptr(0x00432970u))
#define g_control_force_reference (*(double *)ef_guest_memory_ptr(0x00432cc0u))
#define g_control_height_lift_scale (*(const double *)ef_guest_memory_ptr(0x00195684u))
#define g_control_height_limit (*(double *)ef_guest_memory_ptr(0x00432468u))
#define g_control_lateral_base (*(double *)ef_guest_memory_ptr(0x00432b20u))
#define g_control_lateral_demand (*(double *)ef_guest_memory_ptr(0x00432948u))
#define g_control_lateral_derivative (*(double *)ef_guest_memory_ptr(0x00432b40u))
#define g_control_lateral_gain (*(double *)ef_guest_memory_ptr(0x00432b28u))
#define g_control_lateral_reference (*(double *)ef_guest_memory_ptr(0x00432a40u))
#define g_control_lateral_response (*(double *)ef_guest_memory_ptr(0x00432908u))
#define g_control_lateral_trim (*(double *)ef_guest_memory_ptr(0x00432ac0u))
#define g_control_lift_command (*(double *)ef_guest_memory_ptr(0x004323b0u))
#define g_control_lift_feedback (*(double *)ef_guest_memory_ptr(0x00432c28u))
#define g_control_lift_gain (*(double *)ef_guest_memory_ptr(0x00432c10u))
#define g_control_lift_gain_scale (*(double *)ef_guest_memory_ptr(0x00432818u))
#define g_control_lift_offset (*(double *)ef_guest_memory_ptr(0x00432ca0u))
#define g_control_lift_response (*(double *)ef_guest_memory_ptr(0x00432c38u))
#define g_control_load_scale (*(const double *)ef_guest_memory_ptr(0x00195644u))
#define g_control_lower_bound (*(double *)ef_guest_memory_ptr(0x00432ca8u))
#define g_control_lower_force (*(double *)ef_guest_memory_ptr(0x00432858u))
#define g_control_lower_pitch_limit (*(double *)ef_guest_memory_ptr(0x00432838u))
#define g_control_lower_position (*(double *)ef_guest_memory_ptr(0x00432880u))
#define g_control_lower_position_error (*(double *)ef_guest_memory_ptr(0x00432848u))
#define g_control_measured_command (*(double *)ef_guest_memory_ptr(0x004644c0u))
#define g_control_measured_lift (*(double *)ef_guest_memory_ptr(0x00432cb0u))
#define g_control_minimum_demand (*(const double *)ef_guest_memory_ptr(0x0019568cu))
#define g_control_minimum_speed (*(const double *)ef_guest_memory_ptr(0x0019567cu))
#define g_control_neutral_band (*(const double *)ef_guest_memory_ptr(0x0019565cu))
#define g_control_pitch_angle (*(double *)ef_guest_memory_ptr(0x00432298u))
#define g_control_pitch_arm (*(double *)ef_guest_memory_ptr(0x00433068u))
#define g_control_pitch_bias (*(double *)ef_guest_memory_ptr(0x00432c00u))
#define g_control_pitch_bias_copy (*(double *)ef_guest_memory_ptr(0x00432b48u))
#define g_control_pitch_capture_limit (*(const double *)ef_guest_memory_ptr(0x00195664u))
#define g_control_pitch_command (*(double *)ef_guest_memory_ptr(0x00432940u))
#define g_control_pitch_coupling (*(double *)ef_guest_memory_ptr(0x004329c8u))
#define g_control_pitch_demand (*(double *)ef_guest_memory_ptr(0x00432990u))
#define g_control_pitch_derivative (*(double *)ef_guest_memory_ptr(0x00432b80u))
#define g_control_pitch_feedback (*(double *)ef_guest_memory_ptr(0x00432b78u))
#define g_control_pitch_moment (*(double *)ef_guest_memory_ptr(0x00432980u))
#define g_control_pitch_offset (*(double *)ef_guest_memory_ptr(0x00432938u))
#define g_control_pitch_rate (*(double *)ef_guest_memory_ptr(0x00432340u))
#define g_control_reference_area (*(double *)ef_guest_memory_ptr(0x00433058u))
#define g_control_roll_angle (*(double *)ef_guest_memory_ptr(0x004321f8u))
#define g_control_roll_capture_limit (*(const double *)ef_guest_memory_ptr(0x0019566cu))
#define g_control_roll_command (*(double *)ef_guest_memory_ptr(0x00432890u))
#define g_control_roll_rate (*(double *)ef_guest_memory_ptr(0x00432338u))
#define g_control_roll_reference (*(double *)ef_guest_memory_ptr(0x00432878u))
#define g_control_roll_response (*(double *)ef_guest_memory_ptr(0x00432830u))
#define g_control_roll_scale (*(const double *)ef_guest_memory_ptr(0x00195674u))
#define g_control_roll_scale_input (*(double *)ef_guest_memory_ptr(0x00432318u))
#define g_control_sample_angle (*(double *)ef_guest_memory_ptr(0x004644b8u))
#define g_control_saved_directional_demand (*(double *)ef_guest_memory_ptr(0x004328e8u))
#define g_control_saved_lateral_demand (*(double *)ef_guest_memory_ptr(0x004328f8u))
#define g_control_saved_pitch_demand (*(double *)ef_guest_memory_ptr(0x004328f0u))
#define g_control_sink_angle (*(double *)ef_guest_memory_ptr(0x00432358u))
#define g_control_sink_angle_limit (*(double *)ef_guest_memory_ptr(0x00432ad8u))
#define g_control_sink_height_scale (*(const double *)ef_guest_memory_ptr(0x00195694u))
#define g_control_sink_scale (*(double *)ef_guest_memory_ptr(0x00432d98u))
#define g_control_speed (*(double *)ef_guest_memory_ptr(0x00432200u))
#define g_control_speed_scale (*(const double *)ef_guest_memory_ptr(0x0019563cu))
#define g_control_target_lift (*(double *)ef_guest_memory_ptr(0x00432c68u))
#define g_control_trim_feedback (*(double *)ef_guest_memory_ptr(0x00432ba8u))
#define g_control_trim_gain (*(double *)ef_guest_memory_ptr(0x00432c08u))
#define g_control_trim_response (*(double *)ef_guest_memory_ptr(0x00432968u))
#define g_control_upper_bound (*(double *)ef_guest_memory_ptr(0x00432c40u))
#define g_control_upper_force (*(double *)ef_guest_memory_ptr(0x004328c8u))
#define g_control_upper_offset (*(double *)ef_guest_memory_ptr(0x00432c30u))
#define g_control_upper_pitch_limit (*(double *)ef_guest_memory_ptr(0x00432888u))
#define g_control_upper_position (*(double *)ef_guest_memory_ptr(0x00432840u))
#define g_control_upper_position_error (*(double *)ef_guest_memory_ptr(0x004328c0u))
#define g_control_yaw_arm (*(double *)ef_guest_memory_ptr(0x00433040u))
#define g_control_yaw_input (*(double *)ef_guest_memory_ptr(0x004322c0u))
#define g_control_yaw_rate (*(double *)ef_guest_memory_ptr(0x00432348u))
#define g_control_yaw_response (*(double *)ef_guest_memory_ptr(0x00432820u))
#define g_current_object_target (*(ef_addr32 *)ef_guest_memory_ptr(0x001f71c0u))
#define g_custom_player_names ((char (*)[17])ef_guest_memory_ptr(0x001a62f0u))
#define g_dig_pan_curve ((uint8_t *)ef_guest_memory_ptr(0x0017d2dcu))
#define g_engagement_default_threshold (*(const double *)ef_guest_memory_ptr(0x0018648cu))
#define g_engagement_eligible_grid_threshold (*(const double *)ef_guest_memory_ptr(0x00186494u))
#define g_engagement_notice_threshold (*(const double *)ef_guest_memory_ptr(0x00186484u))
#define g_escort_report_distance_scale (*(double *)ef_guest_memory_ptr(0x001803a4u))
#define g_external_grid_scale (*(double *)ef_guest_memory_ptr(0x00182512u))
#define g_flash_world_x (*(int16_t *)ef_guest_memory_ptr(0x001fcae0u))
#define g_flash_world_z (*(int16_t *)ef_guest_memory_ptr(0x001fcae4u))
#define g_flight_control_time_step (*(double *)ef_guest_memory_ptr(0x004330d0u))
#define g_flight_debug_fuel_format ((const char *)ef_guest_memory_ptr(0x00184228u))
#define g_flight_debug_intercept_format ((const char *)ef_guest_memory_ptr(0x0018424cu))
#define g_flight_debug_mode_format ((const char *)ef_guest_memory_ptr(0x001841e8u))
#define g_flight_debug_position_format ((const char *)ef_guest_memory_ptr(0x001841dcu))
#define g_flight_debug_status_format ((const char *)ef_guest_memory_ptr(0x001841d0u))
#define g_flight_debug_waypoint_format ((const char *)ef_guest_memory_ptr(0x001841f8u))
#define g_frame_overlay_hook (*(ef_addr32 *)ef_guest_memory_ptr(0x00128558u))
#define g_frame_palette (*(uint8_t (*)[0x300])ef_guest_memory_ptr(0x001f74e0u))
#define g_gameport_axis_four_first_sample (*(uint32_t *)ef_guest_memory_ptr(0x0015ba90u))
#define g_gauge_fraction (*(double *)ef_guest_memory_ptr(0x001a30d0u))
#define g_grid_cell_step_rate (*(double *)ef_guest_memory_ptr(0x001a3140u))
#define g_grid_displayed_slot_height (*(double *)ef_guest_memory_ptr(0x001a3108u))
#define g_grid_distance_scale (*(double *)ef_guest_memory_ptr(0x0018251au))
#define g_grid_limit_scale (*(double *)ef_guest_memory_ptr(0x00182605u))
#define g_grid_remembered_slot_height (*(double *)ef_guest_memory_ptr(0x0012379cu))
#define g_g_stress (*(float *)ef_guest_memory_ptr(0x00128550u))
#define g_keyboard_pitch_gain (*(double *)ef_guest_memory_ptr(0x001fcb08u))
#define g_keyboard_roll_gain (*(double *)ef_guest_memory_ptr(0x001fcb00u))
#define g_keyboard_rudder_gain (*(double *)ef_guest_memory_ptr(0x001fcb10u))
#define g_key_view_coverage_offset (*(int16_t *)ef_guest_memory_ptr(0x0019e5a7u))
#define g_key_view_elapsed (*(uint16_t *)ef_guest_memory_ptr(0x0019e4d8u))
#define g_key_view_focus_angles ((int16_t *)ef_guest_memory_ptr(0x0019e56cu))
#define g_key_view_orbit_mode (*(uint8_t *)ef_guest_memory_ptr(0x0019e557u))
#define g_key_view_position_mode (*(uint8_t *)ef_guest_memory_ptr(0x0019e558u))
#define g_key_view_save_requested (*(uint8_t *)ef_guest_memory_ptr(0x0019e5e3u))
#define g_linked_unit_limit_factor (*(double *)ef_guest_memory_ptr(0x00186d6cu))
#define g_linked_unit_transition_gauge (*(double *)ef_guest_memory_ptr(0x00186d74u))
#define g_link_range_scale (*(double *)ef_guest_memory_ptr(0x001a5b30u))
#define g_load_factor (*(double *)ef_guest_memory_ptr(0x001a3040u))
#define g_low_value_warning_latched (*(uint8_t *)ef_guest_memory_ptr(0x001f9099u))
#define g_master_warning_delay (*(int16_t *)ef_guest_memory_ptr(0x00128138u))
#define g_match_group_ids ((int16_t *)ef_guest_memory_ptr(0x001a5280u))
#define g_model_body_axis_bias (*(double *)ef_guest_memory_ptr(0x00432008u))
#define g_model_primary_inertia (*(double *)ef_guest_memory_ptr(0x00432f28u))
#define g_model_secondary_inertia (*(double *)ef_guest_memory_ptr(0x00432cd8u))
#define g_model_tertiary_inertia (*(double *)ef_guest_memory_ptr(0x00432d38u))
#define g_navigation_record (*(ef_navigation_record *)ef_guest_memory_ptr(0x001f8d00u))
#define g_navigation_vector_scale_a (*(double *)ef_guest_memory_ptr(0x0018aa0bu))
#define g_navigation_vector_scale_b (*(double *)ef_guest_memory_ptr(0x0018aa13u))
#define g_palette_banks ((uint8_t (*)[0x300])ef_guest_memory_ptr(0x00422760u))
#define g_palette_flash_level (*(uint8_t *)ef_guest_memory_ptr(0x001f88fau))
#define g_palette_flash_request (*(uint8_t *)ef_guest_memory_ptr(0x00128549u))
#define g_palette_in_cloud (*(uint16_t *)ef_guest_memory_ptr(0x001f88e8u))
#define g_palette_last_position (*(int32_t *)ef_guest_memory_ptr(0x001f88e0u))
#define g_palette_selected_bank (*(uint32_t *)ef_guest_memory_ptr(0x001f88e4u))
#define g_player_acceleration_scale (*(double *)ef_guest_memory_ptr(0x00186504u))
#define g_player_afterburner (*(double *)ef_guest_memory_ptr(0x001a3100u))
#define g_player_base_speed_drag (*(double *)ef_guest_memory_ptr(0x00186514u))
#define g_player_current_limit_response_scale (*(double *)ef_guest_memory_ptr(0x0018655cu))
#define g_player_current_limit_step (*(double *)ef_guest_memory_ptr(0x001864fcu))
#define g_player_damaged_speed_response_factor (*(double *)ef_guest_memory_ptr(0x00186554u))
#define g_player_departure_accelerated_demand_scale (*(double *)ef_guest_memory_ptr(0x00186921u))
#define g_player_departure_clearance (*(double *)ef_guest_memory_ptr(0x0012847cu))
#define g_player_departure_initial_demand_scale (*(double *)ef_guest_memory_ptr(0x00186919u))
#define g_player_departure_pitch_bias_degrees (*(double *)ef_guest_memory_ptr(0x001868f9u))
#define g_player_departure_pitch_half_turn_scale (*(double *)ef_guest_memory_ptr(0x00186909u))
#define g_player_departure_pitch_height_factor (*(double *)ef_guest_memory_ptr(0x001868e9u))
#define g_player_departure_pitch_height_gain (*(double *)ef_guest_memory_ptr(0x001868f1u))
#define g_player_departure_pitch_pi (*(double *)ef_guest_memory_ptr(0x00186901u))
#define g_player_departure_reference_height (*(double *)ef_guest_memory_ptr(0x001284fcu))
#define g_player_departure_release_height_scale (*(double *)ef_guest_memory_ptr(0x00186929u))
#define g_player_departure_transition_height (*(double *)ef_guest_memory_ptr(0x00186911u))
#define g_player_drag_flag_clear_speed (*(double *)ef_guest_memory_ptr(0x0018657cu))
#define g_player_drag_flag_demand_offset (*(double *)ef_guest_memory_ptr(0x0018658cu))
#define g_player_drag_flag_set_speed (*(double *)ef_guest_memory_ptr(0x00186584u))
#define g_player_forward_speed_limit (*(double *)ef_guest_memory_ptr(0x0018651cu))
#define g_player_frame_seconds (*(double *)ef_guest_memory_ptr(0x001f7188u))
#define g_player_height_response_scale (*(double *)ef_guest_memory_ptr(0x001864ccu))
#define g_player_left_brake (*(double *)ef_guest_memory_ptr(0x001a2fd0u))
#define g_player_minimum_ground_speed_demand (*(double *)ef_guest_memory_ptr(0x001f7010u))
#define g_player_pitch_input (*(double *)ef_guest_memory_ptr(0x001fcb20u))
#define g_player_pitch_response_damping (*(double *)ef_guest_memory_ptr(0x0018650cu))
#define g_player_response_limited (*(double *)ef_guest_memory_ptr(0x001f6f50u))
#define g_player_right_brake (*(double *)ef_guest_memory_ptr(0x001a2fa8u))
#define g_player_roll_input (*(double *)ef_guest_memory_ptr(0x001fcb18u))
#define g_player_rudder (*(double *)ef_guest_memory_ptr(0x001fcb28u))
#define g_player_speed_bias (*(double *)ef_guest_memory_ptr(0x0012848cu))
#define g_player_speed_bias_density_scale (*(double *)ef_guest_memory_ptr(0x001864dcu))
#define g_player_speed_bias_gain (*(double *)ef_guest_memory_ptr(0x001864e4u))
#define g_player_speed_bias_threshold (*(double *)ef_guest_memory_ptr(0x001864d4u))
#define g_player_speed_damping (*(double *)ef_guest_memory_ptr(0x001864f4u))
#define g_player_speed_drag (*(double *)ef_guest_memory_ptr(0x001f6fa0u))
#define g_player_speed_response (*(double *)ef_guest_memory_ptr(0x0012850cu))
#define g_player_speed_response_gain (*(double *)ef_guest_memory_ptr(0x001864ecu))
#define g_player_speed_response_limit (*(double *)ef_guest_memory_ptr(0x00128514u))
#define g_player_speed_response_reserve (*(double *)ef_guest_memory_ptr(0x0012851cu))
#define g_player_standard_acceleration_scale (*(double *)ef_guest_memory_ptr(0x00186564u))
#define g_player_standard_base_speed_drag (*(double *)ef_guest_memory_ptr(0x00186574u))
#define g_player_standard_height_response_scale (*(double *)ef_guest_memory_ptr(0x00186524u))
#define g_player_standard_pitch_response_damping (*(double *)ef_guest_memory_ptr(0x0018656cu))
#define g_player_standard_speed_bias_density_scale (*(double *)ef_guest_memory_ptr(0x00186534u))
#define g_player_standard_speed_bias_gain (*(double *)ef_guest_memory_ptr(0x0018653cu))
#define g_player_standard_speed_bias_threshold (*(double *)ef_guest_memory_ptr(0x0018652cu))
#define g_player_standard_speed_damping (*(double *)ef_guest_memory_ptr(0x0018654cu))
#define g_player_standard_speed_response_gain (*(double *)ef_guest_memory_ptr(0x00186544u))
#define g_player_throttle (*(double *)ef_guest_memory_ptr(0x001a2fe0u))
#define g_player_trim_state (*(double *)ef_guest_memory_ptr(0x001a3110u))
#define g_pursuit_bias_scale (*(double *)ef_guest_memory_ptr(0x00186634u))
#define g_pursuit_deep_margin (*(double *)ef_guest_memory_ptr(0x0018665cu))
#define g_pursuit_demand_angle (*(double *)ef_guest_memory_ptr(0x00186624u))
#define g_pursuit_demand_scale (*(double *)ef_guest_memory_ptr(0x0018662cu))
#define g_pursuit_eligible_bank_scale (*(double *)ef_guest_memory_ptr(0x00186604u))
#define g_pursuit_flight_state (*(double *)ef_guest_memory_ptr(0x001f6fe8u))
#define g_pursuit_gravity (*(double *)ef_guest_memory_ptr(0x001865f4u))
#define g_pursuit_ground_height (*(double *)ef_guest_memory_ptr(0x001284d4u))
#define g_pursuit_ground_margin (*(double *)ef_guest_memory_ptr(0x00186654u))
#define g_pursuit_half_heading (*(double *)ef_guest_memory_ptr(0x001865fcu))
#define g_pursuit_heading_limit (*(double *)ef_guest_memory_ptr(0x0018661cu))
#define g_pursuit_lift_scale (*(double *)ef_guest_memory_ptr(0x001865ecu))
#define g_pursuit_maneuver_pitch_limit (*(double *)ef_guest_memory_ptr(0x00186614u))
#define g_pursuit_maneuver_state (*(double *)ef_guest_memory_ptr(0x001865dcu))
#define g_pursuit_match_roll_limit (*(double *)ef_guest_memory_ptr(0x0018663cu))
#define g_pursuit_minimum_density (*(double *)ef_guest_memory_ptr(0x001865e4u))
#define g_pursuit_negative_bank_scale (*(double *)ef_guest_memory_ptr(0x00186644u))
#define g_pursuit_other_bank_scale (*(double *)ef_guest_memory_ptr(0x0018660cu))
#define g_pursuit_prediction_divisor (*(double *)ef_guest_memory_ptr(0x001f6f88u))
#define g_pursuit_prediction_scale (*(double *)ef_guest_memory_ptr(0x0018664cu))
#define g_pursuit_relative_turn (*(double *)ef_guest_memory_ptr(0x001f6ff8u))
#define g_pursuit_shallow_margin (*(double *)ef_guest_memory_ptr(0x00186664u))
#define g_pursuit_skill_weight (*(double *)ef_guest_memory_ptr(0x001f7068u))
#define g_pursuit_target_x (*(double *)ef_guest_memory_ptr(0x001f7020u))
#define g_pursuit_target_y (*(double *)ef_guest_memory_ptr(0x001f7028u))
#define g_pursuit_vertical_angle (*(double *)ef_guest_memory_ptr(0x001f7008u))
#define g_radio_message (*(radio_message *)ef_guest_memory_ptr(0x00126690u))
#define g_radio_phrases ((radio_phrase *)ef_guest_memory_ptr(0x00126a5cu))
#define g_renderer_handler_count (*(uint16_t *)ef_guest_memory_ptr(0x00146e50u))
#define g_renderer_handler_stack (*(uint16_t *)ef_guest_memory_ptr(0x00147e56u))
#define g_renderer_handler_table (*(ef_addr32 *)ef_guest_memory_ptr(0x000c3f88u))
#define g_route_along_track (*(double *)ef_guest_memory_ptr(0x001f70a0u))
#define g_route_coordinate_scale (*(double *)ef_guest_memory_ptr(0x0018682au))
#define g_route_cross_track (*(double *)ef_guest_memory_ptr(0x001f6f98u))
#define g_route_feature_offsets ((double (*)[2])ef_guest_memory_ptr(0x00197270u))
#define g_route_search_offset_scale (*(double *)ef_guest_memory_ptr(0x001803ccu))
#define g_runtime_input_word_a (*(uint16_t *)ef_guest_memory_ptr(0x00197696u))
#define g_saved_player_rudder (*(double *)ef_guest_memory_ptr(0x001a2f98u))
#define g_scene_alternate_target (*(int16_t *)ef_guest_memory_ptr(0x001a8236u))
#define g_scene_display_entries ((ef_scene_display_entry *)ef_guest_memory_ptr(0x00125ad0u))
#define g_scene_event_counters (*(ef_scene_event_counter *)ef_guest_memory_ptr(0x002144aau))
#define g_scene_formation_slots ((ef_scene_formation_slot (*)[EF_SCENE_FORMATION_MEMBERS])ef_guest_memory_ptr(0x00125990u))
#define g_scene_formation_type_error ((const char *)ef_guest_memory_ptr(0x00183374u))
#define g_scene_input_high (*(ef_scene_triplet_high *)ef_guest_memory_ptr(0x00159094u))
#define g_scene_requested_mode (*(uint16_t *)ef_guest_memory_ptr(0x00122c9cu))
#define g_scenery_empty_component ((const char *)ef_guest_memory_ptr(0x00187be8u))
#define g_scenery_high_extension ((const char *)ef_guest_memory_ptr(0x00187c2cu))
#define g_scenery_high_load_error ((const char *)ef_guest_memory_ptr(0x00187c30u))
#define g_scenery_initialized (*(uint32_t *)ef_guest_memory_ptr(0x0012afd0u))
#define g_scenery_low_extension ((const char *)ef_guest_memory_ptr(0x00187c0cu))
#define g_scenery_low_load_error ((const char *)ef_guest_memory_ptr(0x00187c10u))
#define g_scenery_name_count (*(int32_t *)ef_guest_memory_ptr(0x001a2e74u))
#define g_scenery_name_slot (*(uint32_t *)ef_guest_memory_ptr(0x001f8e98u))
#define g_scenery_name_table (*(ef_addr32 *)ef_guest_memory_ptr(0x001a2e78u))
#define g_scenery_save_extension ((const char *)ef_guest_memory_ptr(0x00187c04u))
#define g_scenery_save_path ((char *)ef_guest_memory_ptr(0x001f8db0u))
#define g_scenery_source_path ((char *)ef_guest_memory_ptr(0x001f8d60u))
#define g_scenery_stream_slot (*(uint32_t *)ef_guest_memory_ptr(0x001f8ea0u))
#define g_scenery_trigger_extension ((const char *)ef_guest_memory_ptr(0x00187c4cu))
#define g_scene_scalar_scale (*(double *)ef_guest_memory_ptr(0x0018a498u))
#define g_scene_selection_inhibited (*(uint8_t *)ef_guest_memory_ptr(0x00127d43u))
#define g_scene_vector_scale_a (*(double *)ef_guest_memory_ptr(0x0018a468u))
#define g_scene_vector_scale_b (*(double *)ef_guest_memory_ptr(0x0018a470u))
#define g_script_queue_kind (*(uint8_t *)ef_guest_memory_ptr(0x00148e58u))
#define g_shifted_scancode_ascii ((uint8_t *)ef_guest_memory_ptr(0x0015b6adu))
#define g_short_to_float_scale (*(float *)ef_guest_memory_ptr(0x00185b50u))
#define g_sink_drive_a (*(double *)ef_guest_memory_ptr(0x00432800u))
#define g_sink_drive_b (*(double *)ef_guest_memory_ptr(0x00432810u))
#define g_sink_factor (*(double *)ef_guest_memory_ptr(0x004327c0u))
#define g_sink_factor_base (*(double *)ef_guest_memory_ptr(0x00432a90u))
#define g_sink_factor_load (*(double *)ef_guest_memory_ptr(0x00433050u))
#define g_sink_factor_minimum (*(const double *)ef_guest_memory_ptr(0x00195058u))
#define g_sink_height_before (*(double *)ef_guest_memory_ptr(0x00432218u))
#define g_sink_height_factor_scale (*(const double *)ef_guest_memory_ptr(0x00195048u))
#define g_sink_height_now (*(double *)ef_guest_memory_ptr(0x00432198u))
#define g_sink_hold_counter (*(double *)ef_guest_memory_ptr(0x004327f8u))
#define g_sink_hold_step (*(const double *)ef_guest_memory_ptr(0x00195068u))
#define g_sink_hold_threshold (*(const double *)ef_guest_memory_ptr(0x00195060u))
#define g_sink_load_scale (*(const double *)ef_guest_memory_ptr(0x00195050u))
#define g_sink_minimum_height_multiplier (*(const double *)ef_guest_memory_ptr(0x00195040u))
#define g_sink_warning_active (*(uint8_t *)ef_guest_memory_ptr(0x00433991u))
#define g_speech_buffer_remaining (*(uint32_t *)ef_guest_memory_ptr(0x0012b118u))
#define g_speech_sample_queue ((int16_t *)ef_guest_memory_ptr(0x001fc980u))
#define g_speech_sample_table (*(ef_addr32 *)ef_guest_memory_ptr(0x001fca00u))
#define g_tactical_feature_distance_scale (*(double *)ef_guest_memory_ptr(0x00185ff2u))
#define g_tactical_feature_half_scale (*(double *)ef_guest_memory_ptr(0x00185ffau))
#define g_tactical_feature_heading_scale (*(double *)ef_guest_memory_ptr(0x00185feau))
#define g_tactical_gear_height (*(double *)ef_guest_memory_ptr(0x001a3030u))
#define g_tactical_position_factor (*(double *)ef_guest_memory_ptr(0x00185fbau))
#define g_tactical_position_scale (*(double *)ef_guest_memory_ptr(0x00185fb2u))
#define g_tactical_target_alt_angle_limit (*(double *)ef_guest_memory_ptr(0x00185fcau))
#define g_tactical_target_angle (*(double *)ef_guest_memory_ptr(0x001f7018u))
#define g_tactical_target_angle_limit (*(double *)ef_guest_memory_ptr(0x00185fc2u))
#define g_tactical_text_entry (*(ef_tactical_text_entry *)ef_guest_memory_ptr(0x001a5240u))
#define g_target_route_course_bias (*(double *)ef_guest_memory_ptr(0x001f6fa8u))
#define g_target_route_height (*(double *)ef_guest_memory_ptr(0x001f7088u))
#define g_target_route_range (*(double *)ef_guest_memory_ptr(0x001f7000u))
#define g_taxi_along_track_limit (*(double *)ef_guest_memory_ptr(0x001868b1u))
#define g_taxi_coordinate_scale (*(double *)ef_guest_memory_ptr(0x00186891u))
#define g_taxi_cross_track_limit (*(double *)ef_guest_memory_ptr(0x001868a1u))
#define g_taxi_entry_radius (*(double *)ef_guest_memory_ptr(0x00186899u))
#define g_taxi_half_length_scale (*(double *)ef_guest_memory_ptr(0x00186889u))
#define g_taxi_heading_limit (*(double *)ef_guest_memory_ptr(0x001868a9u))
#define g_taxi_reverse_angle (*(double *)ef_guest_memory_ptr(0x00186881u))
#define g_text_edit_state (*(ef_text_edit_state *)ef_guest_memory_ptr(0x00433ed0u))
#define g_too_many_completion_events ((char *)ef_guest_memory_ptr(0x00180b54u))
#define g_scene_scatter_pi (*(double *)ef_guest_memory_ptr(0x0018a4e8u))
#define g_scene_scatter_heading_scale (*(double *)ef_guest_memory_ptr(0x0018a4f0u))
#define g_scene_scatter_horizontal_bias (*(double *)ef_guest_memory_ptr(0x0018a4f8u))
#define g_transform_scale_a (*(double *)ef_guest_memory_ptr(0x0018a478u))
#define g_transform_scale_b (*(double *)ef_guest_memory_ptr(0x0018a480u))
#define g_transform_scale_c (*(double *)ef_guest_memory_ptr(0x0018a488u))
#define g_transform_scale_d (*(double *)ef_guest_memory_ptr(0x0018a490u))
#define g_unit_event_cooldown_active (*(uint8_t *)ef_guest_memory_ptr(0x001a5228u))
#define g_unit_event_entry_delay (*(uint16_t *)ef_guest_memory_ptr(0x0012665au))
#define g_unit_event_grid_link_distance (*(double *)ef_guest_memory_ptr(0x001846e6u))
#define g_unit_event_message_distance_scale (*(double *)ef_guest_memory_ptr(0x001846feu))
#define g_unit_event_minimum_height (*(double *)ef_guest_memory_ptr(0x001846f6u))
#define g_unit_event_node_distance (*(double *)ef_guest_memory_ptr(0x001846eeu))
#define g_unit_event_roster_distance (*(double *)ef_guest_memory_ptr(0x001846deu))
#define g_unit_link_axis_tolerance (*(double *)ef_guest_memory_ptr(0x00186b1cu))
#define g_unit_link_notice_enabled (*(uint8_t *)ef_guest_memory_ptr(0x001f71d4u))
#define g_unit_link_ranges ((ef_unit_link_range *)ef_guest_memory_ptr(0x00128637u))
#define g_unit_warning_latched (*(uint8_t *)ef_guest_memory_ptr(0x001f909au))
#define g_view_marker_enabled (*(uint8_t *)ef_guest_memory_ptr(0x0015bb5fu))
#define g_warning_lamps ((ef_warning_lamp *)ef_guest_memory_ptr(0x00127dc8u))
#define g_warning_lamp_sounds ((ef_warning_lamp_sounds *)ef_guest_memory_ptr(0x00127f88u))
#define g_warning_value (*(double *)ef_guest_memory_ptr(0x001a30a0u))
#define g_warning_value_minimum (*(double *)ef_guest_memory_ptr(0x00185e22u))
#define g_watched_unit_matches_grid (*(uint8_t *)ef_guest_memory_ptr(0x00197253u))
#define g_weapon_scan_floor (*(double *)ef_guest_memory_ptr(0x0018ab18u))
#define g_weapon_scan_scale (*(double *)ef_guest_memory_ptr(0x0018ab08u))
#define g_weapon_scan_shift_floor (*(double *)ef_guest_memory_ptr(0x0018ab20u))
#define g_weapon_scan_step (*(double *)ef_guest_memory_ptr(0x0018ab10u))

#define g_match_group_member_ids ((uint16_t (*)[8])ef_guest_memory_ptr(0x001a52b0u))

#define g_match_group_object_slots ((int16_t (*)[8])ef_guest_memory_ptr(0x001a5330u))

#define g_unit_event_cooldowns ((uint16_t (*)[200])ef_guest_memory_ptr(0x001a4bb0u))

#define g_camera_view_blend_percent (*(uint8_t *)ef_guest_memory_ptr(0x0019e55au))

#define g_camera_view_mode (*(uint8_t *)ef_guest_memory_ptr(0x0019e55fu))

#define g_camera_view_percent_scale (*(const float *)ef_guest_memory_ptr(0x00182a2du))

#define g_camera_view_position_percent (*(uint8_t *)ef_guest_memory_ptr(0x0019e559u))

#define g_camera_view_position_scale (*(const double *)ef_guest_memory_ptr(0x00182a25u))

#define g_camera_view_previous_subject (*(ef_addr32 *)ef_guest_memory_ptr(0x0019e5e8u))

#define g_camera_view_response_scale (*(const float *)ef_guest_memory_ptr(0x00182a21u))

#define g_camera_view_response_weight (*(const float *)ef_guest_memory_ptr(0x00182a1du))

#define g_camera_view_smoothing (*(ef_camera_view_smoothing *)ef_guest_memory_ptr(0x001258bcu))

#define g_camera_view_target ((int32_t *)ef_guest_memory_ptr(0x0019e5c1u))

#define g_camera_view_tick_weight (*(const float *)ef_guest_memory_ptr(0x00182a19u))

#define g_character_class_table ((uint8_t *)ef_guest_memory_ptr(0x00195af0u))

#define g_coltab_name ((char *)ef_guest_memory_ptr(0x0017d368u))

#define g_crater_count (*(int32_t *)ef_guest_memory_ptr(0x00425ae0u))

#define g_crater_records (*(ef_addr32 *)ef_guest_memory_ptr(0x00425af4u))

#define g_crater_ring (*(ef_addr32 *)ef_guest_memory_ptr(0x00425b88u))

#define g_crater_slot_count (*(int32_t *)ef_guest_memory_ptr(0x00425ae8u))

#define g_crater_slot_ring (*(ef_addr32 *)ef_guest_memory_ptr(0x00425b24u))

#define g_crater_slots (*(ef_addr32 *)ef_guest_memory_ptr(0x00425aecu))

#define g_crater_type_count (*(int32_t *)ef_guest_memory_ptr(0x00425ae4u))

#define g_current_palette (*(uint8_t (*)[0x300])ef_guest_memory_ptr(0x00464060u))

#define g_east_west_palettes_loaded (*(uint8_t *)ef_guest_memory_ptr(0x0015bb74u))

#define g_env_script_cursor (*(ef_addr32 *)ef_guest_memory_ptr(0x00425af8u))

#define g_first_palette_value (*(int32_t *)ef_guest_memory_ptr(0x00425b98u))

#define g_flak_type_count (*(int32_t *)ef_guest_memory_ptr(0x00425afcu))

#define g_game_type_keywords ((ef_env_keyword *)ef_guest_memory_ptr(0x0015bd40u))

#define g_heavenly_bodies ((ef_heavenly_body *)ef_guest_memory_ptr(0x00422398u))

#define g_heavenly_shape (*(int16_t *)ef_guest_memory_ptr(0x00425bb8u))

#define g_heavenly_size_squared (*(int16_t *)ef_guest_memory_ptr(0x00425ba2u))

#define g_heavenly_value2 (*(int16_t *)ef_guest_memory_ptr(0x00425bb4u))

#define g_heavenly_value3 (*(int16_t *)ef_guest_memory_ptr(0x00425bb0u))

#define g_heavenly_value5 (*(int16_t *)ef_guest_memory_ptr(0x00425ba4u))

#define g_horizon_fixed (*(uint8_t *)ef_guest_memory_ptr(0x00425c86u))

#define g_init3d_name ((char *)ef_guest_memory_ptr(0x0015bb64u))

#define g_lightning_area_count (*(int16_t *)ef_guest_memory_ptr(0x00425bbcu))

#define g_lightning_areas ((ef_lightning_area *)ef_guest_memory_ptr(0x004218e0u))

#define g_ref_point_count (*(uint8_t *)ef_guest_memory_ptr(0x00425c87u))

#define g_ref_points ((ef_ref_point *)ef_guest_memory_ptr(0x00421a48u))

#define g_shade_tables ((uint8_t (*)[0x4004])ef_guest_memory_ptr(0x00433f30u))

#define g_sun_flares (*(ef_addr32 *)ef_guest_memory_ptr(0x00425b20u))

#define g_sun_texture_count (*(int32_t *)ef_guest_memory_ptr(0x0015bb60u))

#define g_gameport_axes ((ef_gameport_axis *)ef_guest_memory_ptr(0x0015ba30u))

#define g_gameport_cursor_calibration (*(ef_gameport_cursor_calibration *)ef_guest_memory_ptr(0x00420d96u))

#define g_gameport_cursor_primary_button (*(uint8_t *)ef_guest_memory_ptr(0x00425fccu))

#define g_gameport_cursor_secondary_button (*(uint8_t *)ef_guest_memory_ptr(0x00425fcau))

#define g_gameport_extra_buttons ((uint8_t *)ef_guest_memory_ptr(0x0015ba2du))

#define g_active_entry_block (*(ef_addr32 *)ef_guest_memory_ptr(0x000831a0u))

#define g_autopilot_adjust_axis (*(uint8_t *)ef_guest_memory_ptr(0x0019b119u))

#define g_autopilot_heading (*(double *)ef_guest_memory_ptr(0x001a3138u))

#define g_autopilot_mode0_speed (*(double *)ef_guest_memory_ptr(0x001237a4u))

#define g_autopilot_mode1_altitude (*(double *)ef_guest_memory_ptr(0x001237bcu))

#define g_autopilot_mode1_heading (*(double *)ef_guest_memory_ptr(0x001237b4u))

#define g_autopilot_mode1_speed (*(double *)ef_guest_memory_ptr(0x001237c4u))

#define g_autopilot_mode2_speed (*(double *)ef_guest_memory_ptr(0x001237ccu))

#define g_autopilot_mode3_speed (*(double *)ef_guest_memory_ptr(0x001237d4u))

#define g_autopilot_repeat_ticks (*(int16_t *)ef_guest_memory_ptr(0x00121eceu))

#define g_autopilot_speed (*(double *)ef_guest_memory_ptr(0x001a30f8u))

#define g_cockpit_alert_enabled (*(uint8_t *)ef_guest_memory_ptr(0x00122886u))

#define g_cockpit_map_centered (*(uint8_t *)ef_guest_memory_ptr(0x00122884u))

#define g_cockpit_map_panel (*(uint8_t *)ef_guest_memory_ptr(0x00123793u))

#define g_cockpit_map_scale_option (*(uint8_t *)ef_guest_memory_ptr(0x0019b11bu))

#define g_cockpit_radar_page_enabled (*(uint8_t *)ef_guest_memory_ptr(0x00122885u))

#define g_cockpit_radar_panel (*(uint8_t *)ef_guest_memory_ptr(0x00123795u))

#define g_cockpit_range_toggle_enabled (*(uint8_t *)ef_guest_memory_ptr(0x001a81e6u))

#define g_cockpit_route_option_a (*(uint8_t *)ef_guest_memory_ptr(0x0019b118u))

#define g_cockpit_route_option_b (*(uint8_t *)ef_guest_memory_ptr(0x0019b11au))

#define g_cockpit_stores_panel (*(uint8_t *)ef_guest_memory_ptr(0x00123791u))

#define g_ecm_enabled (*(uint8_t *)ef_guest_memory_ptr(0x001a81e5u))

#define g_entry_lock_mode (*(uint8_t *)ef_guest_memory_ptr(0x00122894u))

#define g_mfd2_enabled (*(uint8_t *)ef_guest_memory_ptr(0x00123792u))

#define g_mfd3_enabled (*(uint8_t *)ef_guest_memory_ptr(0x00123794u))

#define g_mfd_attitude_ball ((uint8_t *)ef_guest_memory_ptr(0x001a81d8u))

#define g_radar_priority_mode (*(uint8_t *)ef_guest_memory_ptr(0x001a81e4u))

#define g_radar_range_index (*(uint8_t *)ef_guest_memory_ptr(0x001a81e7u))

#define g_radar_scan_mode (*(uint8_t *)ef_guest_memory_ptr(0x0012823eu))

#define g_radar_zoom (*(uint8_t *)ef_guest_memory_ptr(0x0019b117u))

#define g_runtime_active_slot_index (*(uint16_t *)ef_guest_memory_ptr(0x00122880u))

#define g_runtime_reinitializing_slots (*(uint8_t *)ef_guest_memory_ptr(0x00122882u))

#define g_runtime_slot_groups ((int16_t *)ef_guest_memory_ptr(0x00121f7cu))

#define g_runtime_slot_records ((uint8_t (*)[29])ef_guest_memory_ptr(0x00121fb4u))

#define g_scroll_default_text ((uint8_t *)ef_guest_memory_ptr(0x00130e46u))

#define g_scroll_last_text (*(ef_addr32 *)ef_guest_memory_ptr(0x001237f4u))

#define g_scroll_text_column (*(uint16_t *)ef_guest_memory_ptr(0x001237ecu))

#define g_scroll_text_cursor (*(ef_addr32 *)ef_guest_memory_ptr(0x001237f0u))

#define g_scroll_text_queue_count (*(uint16_t *)ef_guest_memory_ptr(0x0019b114u))

#define g_scroll_text_row (*(uint16_t *)ef_guest_memory_ptr(0x001237eeu))

#define g_tactical_airspeed (*(double *)ef_guest_memory_ptr(0x001a3078u))

#define g_tactical_compact_display (*(uint8_t *)ef_guest_memory_ptr(0x00122888u))

#define g_tactical_range_index (*(uint8_t *)ef_guest_memory_ptr(0x001a1900u))

#define g_tactical_show_air_contacts (*(uint8_t *)ef_guest_memory_ptr(0x0012635du))

#define g_tactical_show_ground_contacts (*(uint8_t *)ef_guest_memory_ptr(0x0012635cu))

#define g_tiald_fov_codes ((uint8_t *)ef_guest_memory_ptr(0x00122890u))

#define g_tiald_fov_index (*(uint8_t *)ef_guest_memory_ptr(0x00122893u))

#define g_tactical_climb_rate (*(double *)ef_guest_memory_ptr(0x001a30c8u))

#define g_cockpit_map_height_factor (*(double *)ef_guest_memory_ptr(0x00181ac8u))

#define g_cockpit_map_scale (*(int32_t *)ef_guest_memory_ptr(0x001237e8u))

#define g_cockpit_map_texture (*(ef_addr32 *)ef_guest_memory_ptr(0x001237e4u))

#define g_cockpit_position_format ((char *)ef_guest_memory_ptr(0x00181abcu))

#define g_cockpit_tick_scale_factor (*(double *)ef_guest_memory_ptr(0x00181ad8u))

#define g_cockpit_tick_speed_factor (*(double *)ef_guest_memory_ptr(0x00181ad0u))

#define g_contact_range_ring ((ef_tactical_ring_offset *)ef_guest_memory_ptr(0x001a1870u))

#define g_contact_range_ring_ready (*(uint8_t *)ef_guest_memory_ptr(0x0012635eu))

#define g_map_display_boxes ((map_display_box *)ef_guest_memory_ptr(0x00127a98u))

#define g_map_marker_alternate (*(uint8_t *)ef_guest_memory_ptr(0x0012dd0eu))

#define g_map_scale_choices ((int16_t *)ef_guest_memory_ptr(0x001237e0u))

#define g_player_horizontal_speed (*(double *)ef_guest_memory_ptr(0x001a3048u))

#define g_radar_altitude_filter (*(int16_t *)ef_guest_memory_ptr(0x001a81beu))

#define g_radar_range_label ((char *)ef_guest_memory_ptr(0x001860acu))

#define g_radar_ranges ((int32_t *)ef_guest_memory_ptr(0x0012829cu))

#define g_radar_ring ((ef_tactical_ring_offset *)ef_guest_memory_ptr(0x001a7850u))

#define g_radar_ring_ready (*(uint8_t *)ef_guest_memory_ptr(0x001282b0u))

#define g_renderer_texture_source (*(ef_addr32 *)ef_guest_memory_ptr(0x00159080u))

#define g_spatial_label_mode (*(uint8_t *)ef_guest_memory_ptr(0x0019b378u))

#define g_tactical_air_coverage_override (*(uint8_t *)ef_guest_memory_ptr(0x00127da8u))

#define g_tactical_awacs_by_side ((uint8_t *)ef_guest_memory_ptr(0x001fcc63u))

#define g_tactical_awacs_label ((char *)ef_guest_memory_ptr(0x0018356cu))

#define g_tactical_contact_heading_scale (*(double *)ef_guest_memory_ptr(0x0018359bu))

#define g_tactical_contact_range_label ((char *)ef_guest_memory_ptr(0x0018357cu))

#define g_tactical_contact_style (*(uint8_t *)ef_guest_memory_ptr(0x0012635fu))

#define g_tactical_full_picture (*(int16_t *)ef_guest_memory_ptr(0x00198438u))

#define g_tactical_grid_to_world (*(double *)ef_guest_memory_ptr(0x00183583u))

#define g_tactical_highlight_unresolved (*(uint8_t *)ef_guest_memory_ptr(0x00122c52u))

#define g_tactical_jstars_by_side ((uint8_t *)ef_guest_memory_ptr(0x001fcc66u))

#define g_tactical_jstars_label ((char *)ef_guest_memory_ptr(0x00183574u))

#define g_tactical_marker_code (*(uint8_t *)ef_guest_memory_ptr(0x00128148u))

#define g_tactical_pending_line (*(ef_tactical_line *)ef_guest_memory_ptr(0x004208e4u))

#define g_tactical_range_divisors ((int16_t *)ef_guest_memory_ptr(0x00126360u))

#define g_tactical_range_nm ((int16_t *)ef_guest_memory_ptr(0x0012636eu))

#define g_tactical_range_to_world (*(double *)ef_guest_memory_ptr(0x0018358bu))

#define g_tactical_world_to_grid (*(double *)ef_guest_memory_ptr(0x00183593u))

#define g_draw_clip_bottom (*(int32_t *)ef_guest_memory_ptr(0x0017cfa8u))

#define g_draw_clip_left (*(int32_t *)ef_guest_memory_ptr(0x0017cf9cu))

#define g_draw_clip_right (*(int32_t *)ef_guest_memory_ptr(0x0017cfa0u))

#define g_draw_clip_top (*(int32_t *)ef_guest_memory_ptr(0x0017cfa4u))

#define g_spatial_slot_count (*(int16_t *)ef_guest_memory_ptr(0x0019b376u))

#define g_spatial_slots ((ef_spatial_slot *)ef_guest_memory_ptr(0x0019b2e0u))

#define g_spatial_slot_tags ((uint8_t *)ef_guest_memory_ptr(0x0019b358u))

#define g_preview_approach_phase (*(uint8_t *)ef_guest_memory_ptr(0x0020f22fu))

#define g_preview_fallback_owner (*(ef_addr32 *)ef_guest_memory_ptr(0x001f71c4u))

#define g_preview_initializing (*(uint16_t *)ef_guest_memory_ptr(0x0020f194u))

#define g_preview_record (*(ef_preview_record *)ef_guest_memory_ptr(0x0020f1a0u))

#define g_tactical_airspeed_format ((char *)ef_guest_memory_ptr(0x00185f34u))

#define g_tactical_airspeed_scale (*(double *)ef_guest_memory_ptr(0x00185f5au))

#define g_tactical_altitude_ring ((ef_tactical_ring_offset *)ef_guest_memory_ptr(0x001a69b8u))

#define g_tactical_altitude_ring_ready (*(uint8_t *)ef_guest_memory_ptr(0x001281f4u))

#define g_tactical_barometric_altitude_format ((char *)ef_guest_memory_ptr(0x00185f30u))

#define g_tactical_bearing_vertices ((int16_t (*)[2])ef_guest_memory_ptr(0x001281fau))

#define g_tactical_bingo_limit (*(double *)ef_guest_memory_ptr(0x00185f62u))

#define g_tactical_bingo_text ((char *)ef_guest_memory_ptr(0x00185f54u))

#define g_tactical_climb_bottom_text ((char *)ef_guest_memory_ptr(0x00185f0cu))

#define g_tactical_climb_ft_per_meter (*(double *)ef_guest_memory_ptr(0x00185f10u))

#define g_tactical_climb_middle_text ((char *)ef_guest_memory_ptr(0x00185f08u))

#define g_tactical_climb_scale (*(double *)ef_guest_memory_ptr(0x00185f18u))

#define g_tactical_climb_step (*(double *)ef_guest_memory_ptr(0x00185f20u))

#define g_tactical_climb_top_text ((char *)ef_guest_memory_ptr(0x00185f04u))

#define g_tactical_cross_radius (*(uint16_t *)ef_guest_memory_ptr(0x001a6ce2u))

#define g_tactical_feet_per_meter (*(double *)ef_guest_memory_ptr(0x00185f82u))

#define g_tactical_fuel_low_text ((char *)ef_guest_memory_ptr(0x00185f48u))

#define g_tactical_gear_deployed_text ((char *)ef_guest_memory_ptr(0x00185f74u))

#define g_tactical_gear_level (*(int16_t *)ef_guest_memory_ptr(0x001281f6u))

#define g_tactical_gear_retracting_text ((char *)ef_guest_memory_ptr(0x00185f7cu))

#define g_tactical_gear_transition_text ((char *)ef_guest_memory_ptr(0x00185f6cu))

#define g_tactical_layout_index (*(uint8_t *)ef_guest_memory_ptr(0x001a6d1bu))

#define g_tactical_layouts ((ef_tactical_layout *)ef_guest_memory_ptr(0x00128170u))

#define g_tactical_mach (*(double *)ef_guest_memory_ptr(0x001a30a8u))

#define g_tactical_mach_format ((char *)ef_guest_memory_ptr(0x00185f3cu))

#define g_tactical_mach_prefix ((char *)ef_guest_memory_ptr(0x00185f44u))

#define g_tactical_radar_altitude_format ((char *)ef_guest_memory_ptr(0x00185f28u))

#define g_tactical_warning_phase (*(int16_t *)ef_guest_memory_ptr(0x0012814au))

#define g_flight_acceleration (*(double *)ef_guest_memory_ptr(0x001fcca8u))

#define g_flight_bank (*(double *)ef_guest_memory_ptr(0x001fd090u))

#define g_flight_bank_axis ((double *)ef_guest_memory_ptr(0x001fd008u))

#define g_flight_climb_pitch_threshold (*(double *)ef_guest_memory_ptr(0x0018a5f8u))

#define g_flight_climb_speed_adjustment (*(double *)ef_guest_memory_ptr(0x0018a610u))

#define g_flight_climb_speed_threshold (*(double *)ef_guest_memory_ptr(0x0018a608u))

#define g_flight_density (*(double *)ef_guest_memory_ptr(0x001fcc90u))

#define g_flight_drag_coefficient (*(double *)ef_guest_memory_ptr(0x001fcc80u))

#define g_flight_drag_scale (*(double *)ef_guest_memory_ptr(0x0018a600u))

#define g_flight_forward_direction ((double *)ef_guest_memory_ptr(0x001fcfd8u))

#define g_flight_frame_time (*(double *)ef_guest_memory_ptr(0x001fcca0u))

#define g_flight_gravity (*(double *)ef_guest_memory_ptr(0x001fcf10u))

#define g_flight_heading (*(double *)ef_guest_memory_ptr(0x001fcfd0u))

#define g_flight_load_limit (*(double *)ef_guest_memory_ptr(0x001fcf08u))

#define g_flight_local_target_delta ((double *)ef_guest_memory_ptr(0x001fd028u))

#define g_flight_local_velocity ((double *)ef_guest_memory_ptr(0x001fcf18u))

#define g_flight_mass (*(double *)ef_guest_memory_ptr(0x001fcf50u))

#define g_flight_min_pitch_ratio (*(double *)ef_guest_memory_ptr(0x0018a620u))

#define g_flight_min_steering_angle (*(double *)ef_guest_memory_ptr(0x0018a618u))

#define g_flight_model_rows ((uint8_t *)ef_guest_memory_ptr(0x0012bc94u))

#define g_flight_pitch (*(double *)ef_guest_memory_ptr(0x001fd020u))

#define g_flight_speed (*(double *)ef_guest_memory_ptr(0x001fcf48u))

#define g_flight_target_delta ((double *)ef_guest_memory_ptr(0x001fcfa0u))

#define g_flight_target_direction ((double *)ef_guest_memory_ptr(0x001fcf30u))

#define g_flight_target_position ((double *)ef_guest_memory_ptr(0x001fcf88u))

#define g_flight_thrust (*(double *)ef_guest_memory_ptr(0x001fcef8u))

#define g_flight_turn_axis ((double *)ef_guest_memory_ptr(0x001fcf70u))

#define g_flight_turn_coefficient (*(double *)ef_guest_memory_ptr(0x001fcc88u))

#define g_flight_turn_cross ((double *)ef_guest_memory_ptr(0x001fcfb8u))

#define g_flight_turn_limit (*(double *)ef_guest_memory_ptr(0x001fcc98u))

#define g_flight_turn_matrix ((double *)ef_guest_memory_ptr(0x001fd040u))

#define g_flight_turn_rate (*(double *)ef_guest_memory_ptr(0x001fcef0u))

#define g_flight_turn_scale (*(double *)ef_guest_memory_ptr(0x0018a5f0u))

#define g_flight_turn_step (*(double *)ef_guest_memory_ptr(0x001fcf00u))

#define g_flight_world_position ((double *)ef_guest_memory_ptr(0x001fcf58u))

#define g_flight_world_velocity ((double *)ef_guest_memory_ptr(0x001fcff0u))

#define g_last_transform_child (*(ef_addr32 *)ef_guest_memory_ptr(0x0020f148u))

#define g_tactical_cursor_x (*(int16_t *)ef_guest_memory_ptr(0x001a6cdcu))

#define g_tactical_cursor_y (*(int16_t *)ef_guest_memory_ptr(0x001a6cdau))

#define g_tactical_target (*(ef_addr32 *)ef_guest_memory_ptr(0x001a820cu))

#define g_tactical_tracked (*(ef_addr32 *)ef_guest_memory_ptr(0x001a8224u))

#define g_ui_active_record_scan_latch (*(uint8_t *)ef_guest_memory_ptr(0x0012d7b3u))

#define g_campaign_render_flags (*(uint8_t *)ef_guest_memory_ptr(0x00159130u))

/* Shared by several modules; some ef_native_*.h repeat them. */
#define g_ail_irq_depth EF_U32(0x0017d7b6u)
#define g_ail_saved_irq_offset EF_U32(0x0017d7a4u)
#define g_ail_saved_irq_selector EF_U16(0x0017d7a8u)
#define g_ail_saved_realmode_irq EF_U32(0x0017d7aau)
#define g_ail_timer_divisor EF_U32(0x0017d7c0u)
#define g_ail_timer_lock_depth EF_U32(0x0017d7bau)
#define g_ail_timer_minimum EF_U32(0x0017d7b2u)
#define g_cfg_current_language EF_U8(0x00464439u)
#define g_cfg_file_name EF_U32(0x00464390u)
#define g_cfg_routine EF_U32(0x00464388u)
#define g_cfg_text_length EF_U16(0x00464394u)
#define g_cfg_value EF_U32(0x0046438cu)
#define g_conventional_free_list EF_U32(0x00132a70u)
#define g_data_playback_file_context EF_U32(0x00160644u)
#define g_iff_buffer EF_U32(0x0041f3bcu)
#define g_iff_cursor EF_U32(0x0041f3a0u)
#define g_iff_end EF_U32(0x0041f3c0u)
#define g_menu_pool_base EF_U32(0x00146e18u)
#define g_menu_presentation_disabled EF_U8(0x001371eeu)
#define g_mission_ended EF_U8(0x001a364du)
#define g_mode_input_enabled_b EF_U8(0x0015bac7u)
#define g_optional_word_callback EF_U32(0x0041ed80u)
#define g_parser_state_1371fb EF_U8(0x001371fbu)
#define g_parser_state_1371ff EF_U8(0x001371ffu)
#define g_parser_state_137200 EF_U8(0x00137200u)
#define g_runtime_segment_base EF_U32(0x00120cc6u)
#define g_saved_x87_vector_selector EF_U16(0x0017ee34u)
#define g_scrolling_text_record EF_U32(0x004191d0u)
#define g_selected_title_bitmap EF_U32(0x0041ec1cu)
#define g_selected_title_height EF_S16(0x0041eebeu)
#define g_selected_title_width EF_S16(0x0041eeb4u)
#define g_small_glyph_stride EF_U32(0x001631f4u)
#define g_stack_pool_capacity EF_U32(0x00146e14u)
#define g_stack_pool_handle_limit EF_S32(0x00146e10u)
#define g_stack_pool_handle_table EF_U32(0x0041f370u)
#define g_state_pool_base EF_U32(0x00146e1cu)
#define g_tactcom_error_path EF_U32(0x00132a78u)
#define g_tactcom_hardware_mode EF_U16(0x00464472u)
#define g_title_initialized EF_U8(0x00137254u)
#define g_title_redraw_pending EF_U8(0x0013727du)
#define g_title_selection_flag EF_U8(0x0041f2e3u)
#define g_title_state_flag EF_U8(0x00137255u)
#define g_title_theme EF_U8(0x0041f2dfu)
#define g_unselected_title_bitmap EF_U32(0x0041ec24u)
#define g_unselected_title_height EF_S16(0x0041eebcu)
#define g_unselected_title_width EF_S16(0x0041eeb8u)
#define g_vesa_mode_info EF_U32(0x00164610u)
#define g_video_copy_callback EF_U32(0x0041f3d0u)
#define g_video_direct_render EF_U8(0x00146e4au)
#define g_video_frame_buffer EF_U32(0x0015b758u)
#define g_video_frame_bytes EF_U32(0x00164600u)
#define g_video_frame_target EF_U32(0x00146e4cu)
#define g_video_prepare_callback EF_U32(0x0015b750u)
#define g_video_present_callback EF_U32(0x0015b74cu)
#define g_video_use_alternate_copy EF_U8(0x00146e49u)

#include "ef_native_globals_gen.h"

#endif
