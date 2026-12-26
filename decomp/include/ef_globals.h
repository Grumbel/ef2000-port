/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_GLOBALS_H
#define EF_GLOBALS_H

#include "ef_types.h"
#include "ef_structs/clump.h"
#include "ef_structs/title.h"
#include "ef_structs/options_page.h"
#include "ef_structs/gui.h"

extern int32_t g_pool_handle_config; /* 0x001264dc */
extern uint32_t g_pool_size_config; /* 0x001264d8 */
extern ef_addr32 g_pool_allocation; /* 0x00146e0c */
extern uint32_t g_stack_pool_capacity; /* 0x00146e14 */
extern ef_addr32 g_menu_pool_base; /* 0x00146e18 */
extern ef_addr32 g_state_pool_base; /* 0x00146e1c */
extern uint8_t g_pool_initialized; /* 0x001631ec */
extern int32_t g_stack_pool_handle_limit; /* 0x00146e10 */
extern ef_addr32 g_stack_pool_base; /* 0x00146e28 */
extern ef_addr32 g_stack_pool_handle_table; /* 0x0041f370 */


extern ef_title_slot g_title_slots[8];
extern char g_title_words[336];
extern uint16_t g_title_word_count;
extern ef_addr32 g_title_lookup_hook;
extern uint32_t g_title_bitmap_bytes;
extern uint8_t g_title_theme;
extern uint8_t g_title_initialized;
extern uint8_t g_title_state_flag;
extern uint8_t g_title_redraw_pending;
extern uint8_t g_help_window_open;
extern uint32_t g_title_frame_state;
extern int16_t g_selected_title_width;
extern int16_t g_selected_title_height;
extern int16_t g_unselected_title_width;
extern int16_t g_unselected_title_height;

extern ef_addr32 g_optional_word_callback;
extern ef_addr32 g_selected_title_bitmap;
extern ef_addr32 g_unselected_title_bitmap;

extern ef_clump g_shape_clump; /* 0x001603f4 */
extern ef_clump g_sprite_clump; /* 0x0016040c */

extern uint16_t g_x87_initial_control_word; /* 0x0017d500 */
extern uint8_t g_character_class_table[256]; /* 0x195af0, byte-wrapped c+1 */
extern uint8_t g_input_button_was_held; /* 0x198464 */
extern char g_network_session_title[]; /* 0x19f566, only minimum extent known */
#include "ef_structs/flight_records.h"
#include "ef_structs/hiscore.h"
#include "ef_structs/spatial.h"
#include "ef_structs/flights.h"
#include "ef_structs/ground_sites.h"
#include "ef_structs/mission_flights.h"
#include "ef_structs/object_helpers.h"
#include "ef_structs/units.h"
#include "ef_structs/packets.h"
#include "ef_structs/scene_state.h"
#include "ef_structs/object_links.h"
#include "ef_structs/buffer_state.h"
#include "ef_structs/tactical_records.h"
#include "ef_structs/tactical_text_entry.h"
#include "ef_structs/clip_geometry.h"

extern ef_clip_vertex g_clip_vertices[]; /* 0x420508 */
extern ef_addr32 g_clip_vertex_cursor; /* 0x4208ac */
extern char g_clip_parallel_message[]; /* 0x18f670 */

/* These describe guest addresses, not linked host storage. The patch linker
 * must resolve each symbol to its original address (symbols/globals.tsv).
 * An unresolved struct layout is deliberately represented as raw bytes. */
#include "ef_structs/projectiles.h"

extern int32_t g_projectile_position[3]; /* 0x0020f16c */
extern ef_addr32 g_last_projectile; /* 0x001fd9f8 */
extern ef_projectile g_projectiles[500]; /* 0x001fd9fc */
extern uint16_t g_pylon_shape; /* 0x0020f192 */
extern char g_pylon_shape_name[8]; /* 0x0018a420 */
extern char g_weapon_progress_text[20]; /* 0x00132958 */
extern uint16_t g_round_state_20f198; /* 0x0020f198 */
extern char g_bad_missile_handle_text[38]; /* 0x0018a428 */
extern double g_missile_eye_offset; /* 0x0018a44e */
extern uint32_t g_projectile_aim_point[3]; /* 0x001fccb0 */
extern uint16_t g_override_weapon_stages; /* 0x0012d7a8 */
extern ef_projectile_stage g_alternate_weapon_stages[2]; /* 0x0012d804 */
extern uint8_t g_alternate_ballistics; /* 0x0020f230 */
extern double g_seeker_angle_limit; /* 0x001fcee8 */
extern uint8_t g_projectile_approach_mode; /* 0x0012d7b2 */
extern int16_t g_terrain_plane; /* 0x001a35fa */
extern int16_t g_carrier_deck_height; /* 0x00425bd0 */
extern ef_addr32 g_network_slots[][8]; /* 0x00135878 */
extern ef_projectile g_preview_record;      /* 0x20f1a0 */
extern uint16_t g_preview_initializing;         /* 0x20f194 */
extern uint8_t g_preview_approach_phase;        /* 0x20f22f */
extern ef_addr32 g_player_object;      /* 0x1f71c4 */

extern double g_ai_takeoff_clearance; /* 0x0012847c */
extern double g_ai_gear_height; /* 0x001284fc */
extern double g_ai_takeoff_pitch_height_factor; /* 0x001868e9 */
extern double g_ai_takeoff_pitch_height_gain; /* 0x001868f1 */
extern double g_ai_takeoff_pitch_degrees; /* 0x001868f9 */
extern double g_ai_takeoff_pi; /* 0x00186901 */
extern double g_ai_takeoff_half_turn_scale; /* 0x00186909 */
extern double g_ai_takeoff_transition_height; /* 0x00186911 */
extern double g_ai_takeoff_roll_speed_scale; /* 0x00186919 */
extern double g_ai_takeoff_climb_speed_scale; /* 0x00186921 */
extern double g_ai_takeoff_release_scale; /* 0x00186929 */

extern double g_scene_scatter_pi; /* 0x0018a4e8 */
extern double g_scene_scatter_heading_scale; /* 0x0018a4f0 */
extern double g_scene_scatter_horizontal_bias; /* 0x0018a4f8 */

extern double g_ai_pitch_target; /* 0x001f70b0 */
extern double g_ai_bank_limit; /* 0x001f7098 */
extern double g_ai_bank_target; /* 0x001f7110 */
extern double g_ai_pitch_rate_limit; /* 0x001f7138 */
extern double g_ai_heading_error; /* 0x001f70f0 */
extern double g_ai_heading_target; /* 0x001f70f8 */
extern double g_ai_heading; /* 0x001f7130 */
extern double g_ai_speed; /* 0x001f71b0 */
extern double g_ai_mass; /* 0x001f71a0 */
extern double g_ai_wing_area; /* 0x001f7160 */
extern double g_ai_max_lift_coefficient; /* 0x001f7158 */
extern double g_ai_turn_gain; /* 0x001f7050 */
extern double g_ai_air_density; /* 0x0012849c */
typedef struct EF_PACKED ef_ai_type_speeds {
    double maximum_speed;
    uint8_t hovers;
    uint8_t reserved[0xdc];
} ef_ai_type_speeds;
EF_STATIC_ASSERT(ai_type_speeds_stride, sizeof(ef_ai_type_speeds) == 0xe5);
EF_STATIC_ASSERT(chase_profile_hovers_off, offsetof(ef_ai_type_speeds, hovers) == 8);
extern ef_ai_type_speeds g_ai_type_speeds[]; /* 0x128599 */
extern double g_ai_cruise_speed; /* 0x1f70d0 */
extern double g_ai_pitch_rate_demand; /* 0x1f70e0 */
extern double g_ai_climb_rate_demand; /* 0x1f6f68 */
extern double g_body_rate_q; /* 0x1284cc */
extern double g_speed_demand; /* 0x1f7100 */
extern uint8_t g_difficulty;          /* 0x00121e44 */
extern ef_addr32 g_tactcom_error_path; /* 0x00132a78 */
extern uint16_t g_tactcom_hardware_mode; /* 0x00464472 */
extern ef_addr32 g_gui_error_hook;   /* 0x00132a74, indirect error callback */
extern uint32_t __x32_stack_size;     /* 0x00132a28 */
extern uint32_t _dynend;              /* 0x00132a2c */
extern uint32_t _curbrk;              /* 0x00132a30 */
extern ef_addr32 _LpCmdLine;          /* 0x00132a34 */
extern ef_addr32 _LpPgmName;          /* 0x00132a38 */
extern int16_t g_texture_left_x; /* 0x00485fea */
extern int16_t g_texture_right_x; /* 0x00485fd2 */
extern int16_t g_texture_span_y; /* 0x00485fee */
extern ef_addr32 g_texture_atlas_page; /* 0x0015b95c */
extern uint32_t g_texture_block_step_u; /* 0x0015b8fc */
extern uint32_t g_texture_block_step_v; /* 0x0015b900 */
extern uint32_t g_atlas_span_count; /* 0x0015b924 */
extern uint32_t g_atlas_span_u; /* 0x0015b928 */
extern uint32_t g_atlas_span_v; /* 0x0015b92c */
extern uint32_t g_atlas_span_next_u; /* 0x0015b930 */
extern uint32_t g_atlas_span_next_v; /* 0x0015b934 */
extern uint32_t g_atlas_span_du; /* 0x0015b938 */
extern uint32_t g_atlas_span_dv; /* 0x0015b93c */
extern uint32_t g_atlas_span_duv; /* 0x0015b940 */
extern uint32_t g_atlas_span_color; /* 0x0015b944 */
extern ef_addr32 g_atlas_span_destination; /* 0x0015b948 */
extern uint32_t g_atlas_span_remaining; /* 0x0015b950 */
extern uint32_t g_atlas_span_parity; /* 0x0015b954 */
extern volatile uint8_t g_keyboard_held_keys[];
#ifdef __WATCOMC__
#define _psp ef_game_psp /* avoid clash with <stdlib.h> _psp */
/* Exactly typed scalar globals. */
extern uint32_t g_parser_error_context; /* 0x00121eac */
extern uint8_t g_runtime_input_byte_c; /* 0x00121e8c */
extern uint32_t g_runtime_current_tick; /* 0x00197c14 */
extern uint8_t g_hit_on_mapped_object; /* 0x00121ec6 */
extern uint16_t g_runtime_slot_generation; /* 0x0012288a */
extern uint8_t g_marker_selection_value; /* 0x0012583b */
extern uint16_t g_player_loss_lockout; /* 0x00127dae */
extern uint32_t g_texture_right_u; /* 0x00485fd8 */
extern uint32_t g_texture_right_v; /* 0x00485fdc */
extern uint32_t g_texture_left_u; /* 0x00485ff0 */
extern uint32_t g_texture_left_v; /* 0x00485ff4 */
extern uint32_t g_renderer_fixed_texture_mode; /* 0x00158f0c */
extern uint32_t g_texture_atlas_page_index; /* 0x00160000 */
extern uint32_t g_current_render_object_flags; /* 0x00420974 */
extern uint32_t g_current_render_object_clip_mask; /* 0x0042099c */
extern uint32_t g_current_render_vertex_count; /* 0x004209d0 */
extern uint8_t g_menu_presentation_disabled; /* 0x001371ee */
extern uint32_t g_data_playback_file_context; /* 0x00160644 */
extern uint32_t g_data_playback_rewind_position; /* 0x00484150 */
extern uint32_t g_data_playback_last_tick; /* 0x00484154 */
extern uint16_t g_data_playback_tick_interval; /* 0x00484466 */
extern uint16_t g_data_playback_pass; /* 0x00484468 */
extern uint8_t g_menu_animation_sounds_open; /* 0x0012b0f4 */
extern uint8_t g_script_condition_automatic; /* 0x001371f9 */
extern uint16_t g_registered_callback_count; /* 0x0041eecc */
extern uint32_t g_script_record_repeat; /* 0x001600b8 */
extern uint32_t g_script_record_lookup_result; /* 0x001600c0 */
extern uint16_t g_page_record_rotation_bias; /* 0x00417222 */
extern uint16_t g_render_queue_count; /* 0x00146e52 */
extern uint8_t g_animation_step_due; /* 0x00137a00 */
extern uint8_t g_network_host; /* 0x001357c8 */
extern uint8_t g_device_event_scan_enabled; /* 0x0013583c */
extern uint8_t g_comms_initialized; /* 0x0013578c */
extern uint8_t g_comms_initialize_status; /* 0x0013578e */
extern uint16_t g_comms_initial_clock_dx; /* 0x001357d6 */
extern uint32_t g_comms_initial_tick; /* 0x00136dd4 */
extern uint8_t g_comms_initialize_flag_2; /* 0x0013581e */
extern uint32_t g_page_load_remaining; /* 0x00417160 */
extern uint8_t g_parser_state_1371fb; /* 0x001371fb */
extern uint8_t g_parser_state_1371ed; /* 0x001371ed */
extern uint8_t g_parser_state_1371ff; /* 0x001371ff */
extern uint8_t g_parser_state_137200; /* 0x00137200 */
extern uint32_t g_raster_pitch; /* 0x001631f4 */
extern uint16_t g_default_entry_override; /* 0x0041eede */
extern uint32_t g_gui_background_bitmap; /* 0x0041eeac */
extern uint8_t g_ui_reset_flag; /* 0x0041f2e7 */
extern uint8_t g_key_scancode; /* 0x0041f833 */
extern uint8_t g_gui_key; /* 0x0041f2e6 */
extern uint16_t g_gui_windows_counted; /* 0x0041eed8 */
extern ef_addr32 g_gui_modal_window;
extern ef_addr32 g_gui_windows[];
extern uint16_t g_gui_window_order[];
extern uint8_t g_ui_pointer_device_enabled; /* 0x0041f2e1 */
extern uint8_t g_ui_state_byte_13725d; /* 0x0013725d */
extern uint8_t g_gui_direct_draw; /* 0x0013725c */
extern uint8_t g_gui_in_window_routine; /* 0x0041f2e5 */
extern uint8_t g_ui_state_byte_41f2e4; /* 0x0041f2e4 */
extern uint8_t g_gui_modal; /* 0x0041f2de */
extern uint16_t g_named_entry_enabled; /* 0x0041eeda */
extern uint8_t g_music_mode; /* 0x00420a70 */
extern uint8_t g_active_tune; /* 0x0012dd0d */
extern uint8_t g_tune_selected; /* 0x0012dd0c */
extern uint8_t g_comms_device_ready; /* 0x00135798 */
extern uint16_t g_parser_group_count; /* 0x004194c2 */
extern uint32_t g_default_file_translation_mode; /* 0x0016062d */
extern uint32_t g_combat_result_count; /* 0x001379b0 */
extern uint8_t g_frontend_connection_mode; /* 0x00125846 */
extern uint8_t g_campaign_step_state; /* 0x00126576 */
extern uint8_t g_frontend_pending_latch; /* 0x0041f2e8 */
extern uint8_t g_assignment_entry_count; /* 0x001a5531 */
extern uint32_t g_file_creation_permission_mask; /* 0x0017d5bc */
extern uint8_t g_session_activity_flag; /* 0x0019f5ae */
extern uint8_t g_session_first_handle_owned; /* 0x0019f59e */
extern uint8_t g_session_second_handle_owned; /* 0x0019f5a3 */
extern uint8_t g_session_state_byte; /* 0x0019f59b */
extern uint32_t g_session_first_handle; /* 0x0019f35c */
extern uint32_t g_session_second_handle; /* 0x0019f360 */
extern uint8_t g_serial_port_index; /* 0x0015f07f */
extern uint8_t g_serial_command_pending; /* 0x0015f694 */
extern uint8_t g_network_driver_mode; /* 0x0013579a */
extern uint8_t g_network_service_clear_gate; /* 0x00125902 */
extern ef_addr32 g_difficulty_row_pool; /* 0x00121e40 */
extern ef_addr32 g_allocation_callback; /* 0x0012dd9c */
extern ef_addr32 g_resource_size_hook; /* 0x00132ab4 */
extern ef_addr32 g_resource_load_hook; /* 0x00132ab8 */
extern ef_addr32 g_page_point_request_hook; /* 0x00132ad4 */
extern ef_addr32 g_positioned_record_hook; /* 0x00132ad8 */
extern ef_addr32 g_page_point_transform_hook; /* 0x00132af0 */
extern ef_addr32 g_page_point_setup_hook; /* 0x00132af4 */
extern ef_addr32 g_quoted_string_table; /* 0x00132b08 */
extern ef_addr32 g_quoted_string_storage; /* 0x00132b0c */
extern ef_addr32 g_script_record_lookup_hook; /* 0x00132b14 */
extern ef_addr32 g_comms_status_message; /* 0x00135790 */
extern ef_addr32 g_device_event_ids; /* 0x00136b84 */
extern ef_addr32 g_device_event_count_pointer; /* 0x00136b88 */
extern ef_addr32 g_combat_results; /* 0x001379bc */
extern ef_addr32 g_mission_goals; /* 0x001379c4 */
extern ef_addr32 g_texture_shade_page; /* 0x00159084 */
extern ef_addr32 g_clock_callback; /* 0x0015b620 */
extern ef_addr32 g_video_present_callback; /* 0x0015b74c */
extern ef_addr32 g_video_prepare_callback; /* 0x0015b750 */
extern ef_addr32 g_raster_framebuffer; /* 0x0015b754 */
extern ef_addr32 g_serial_command_text; /* 0x0015f690 */
extern ef_addr32 g_script_record_parameters; /* 0x001600ac */
extern ef_addr32 g_script_record_world_position; /* 0x001600b0 */
extern ef_addr32 g_script_record_rotation; /* 0x001600b4 */
extern ef_addr32 g_renderer_vertex_base; /* 0x0017bf70 */
extern ef_addr32 g_slot_pointer_table; /* 0x001a1860 */
extern ef_addr32 g_secondary_parser_text; /* 0x001a5904 */
extern ef_addr32 g_active_page_record_data; /* 0x00417174 */
extern ef_addr32 g_active_page_point_data; /* 0x0041717c */
extern ef_addr32 g_menu_picture_path_buffer; /* 0x00417254 */
extern ef_addr32 g_menu_animation_interval_buffer; /* 0x00417258 */
extern ef_addr32 g_menu_animation_effect_buffer; /* 0x00417260 */
extern ef_addr32 g_scrolling_text_record; /* 0x004191d0 */
extern ef_addr32 g_parser_group_head; /* 0x00419200 */
extern ef_addr32 g_ui_style_bitmap_source; /* 0x0041eea8 */
extern ef_addr32 g_current_render_object_prepare; /* 0x00420990 */
extern ef_addr32 g_current_render_object_span; /* 0x00420994 */
extern ef_addr32 g_current_render_object_vertex_list; /* 0x004209bc */
extern ef_addr32 g_data_playback_screen_buffer; /* 0x0048415c */

#endif
extern uint16_t _psp;                 /* 0x00132a3c */
extern uint8_t _Envptr[6];           /* 0x00132a61, overlaps _Envseg */
extern uint16_t _Envseg;              /* 0x00132a65 */
extern int32_t g_hiscore_current;     /* 0x001970a0 */
extern ef_hiscore_entry g_hiscore_table[10]; /* 0x001970a4, 10 packed records */
extern ef_hiscore_entry g_default_hiscores[10]; /* 0x121198, only the scores are used */
extern char g_hiscore_name_pool[48][20]; /* 0x121292, names for generated defaults */
/* Provisional names; original DS locations established from code reads/writes. */
extern ef_spatial_slot g_spatial_slots[29]; /* 0x0019b2e0 */
extern uint8_t g_spatial_slot_tags[29]; /* 0x0019b358..0x0019b374 */
extern int16_t g_spatial_slot_count; /* 0x0019b376, high word of 0x0019b374 */
extern uint8_t g_spatial_label_mode; /* 0x0019b378 */
extern ef_addr32 g_indexed_object_table[]; /* 0x0020f550, 4-byte guest pointers */
extern int16_t g_indexed_object_count; /* 0x002119f4, signed 16-bit bound */
extern ef_addr32 g_renderer_frame_callback; /* 0x000fc8a8, indirect frame callback */
extern uint32_t g_filtered_object_lookup_calls; /* 0x001a3580 */
extern int16_t g_excluded_object_index; /* 0x001f71d0 */
extern uint8_t g_object_type_flags[]; /* 0x00128636, 0xe5-byte stride */
extern double g_flight_step_rate; /* 0x1a3140, seconds of the current 0x2e740 step */
extern ef_addr32 g_flights; /* 0x0019bb58, pointer to the ef_flight_group records */
extern ef_addr32 g_current_object; /* 0x001f71bc, pointer to active object */
extern ef_addr32 g_current_object_target;
#include "ef_structs/unit_link_scan.h"
extern ef_unit_link_range g_unit_link_ranges[];
extern double g_unit_link_axis_tolerance; /* 0x186b1c */
extern uint8_t g_ai_link_mode;
extern const double g_engagement_notice_threshold;
extern const double g_engagement_default_threshold;
extern const double g_engagement_eligible_threshold;
extern uint16_t g_simulation_tick_step; /* 0x00127d92 */
extern uint8_t g_combat_skill_level; /* 0x001264e2 */
extern uint32_t g_video_width; /* 0x0015b744 */
extern ef_addr32 g_blit_src_row; /* 0x0015b738, packed blit source row */
extern ef_addr32 g_blit_dst_row; /* 0x0015b73c, packed blit destination row */
extern ef_addr32 g_iff_cursor; /* 0x0041f3a0 */
extern ef_addr32 g_iff_buffer; /* 0x0041f3bc */
extern ef_addr32 g_iff_end; /* 0x0041f3c0 */
extern uint8_t g_iff_bitmap_header[20]; /* 0x0041f3a8 */
extern uint32_t g_iff_file_size; /* 0x0041f3c8 */
extern uint8_t g_iff_plane_count; /* 0x00146e34, ILBM bitplanes in the current picture */
extern uint32_t g_iff_plane_bytes; /* 0x00146e38, bytes per ILBM bitplane row */
extern uint16_t g_page_scene_distance; /* 0x00132abc, set by measure_page_point_a0aa0 */
extern int16_t g_active_page_identifier; /* 0x0041722a */
extern uint16_t g_cfg_line_number; /* 0x0016007c */
extern ef_addr32 g_cfg_descriptors; /* 0x00464380, 0x12-byte setting descriptors */
extern ef_addr32 g_cfg_cursor; /* 0x00464384 */
extern ef_addr32 g_cfg_routine; /* 0x00464388 */
extern uint32_t g_cfg_value; /* 0x0046438c */
extern ef_addr32 g_cfg_file_name; /* 0x00464390 */
extern uint16_t g_cfg_text_length; /* 0x00464394 */
extern uint8_t g_cfg_key[33]; /* 0x00464396 */
extern uint8_t g_cfg_text[129]; /* 0x004643b7 */
extern uint8_t g_cfg_language; /* 0x00464438 */
extern uint8_t g_cfg_current_language; /* 0x00464439 */
extern uint32_t g_video_height; /* 0x0015b748 */
extern uint32_t g_view_origin_x; /* 0x15bdb8, word stored by 0xdc21c, read as a dword */
extern uint32_t g_view_origin_y; /* 0x15bdbc */
extern uint32_t g_view_clip_left; /* 0x0015bdc0, inclusive bounds */
extern uint32_t g_view_clip_right; /* 0x0015bdc4 */
extern uint32_t g_view_clip_top; /* 0x0015bdc8 */
extern uint32_t g_view_clip_bottom; /* 0x0015bdcc */
extern uint32_t g_view_latched_width; /* 0x0015b76c */
extern uint32_t g_view_latched_height; /* 0x0015b770 */
extern uint8_t g_network_game; /* 0x00127da9, gates alternate grid lookup */
extern uint8_t g_local_player; /* 0x001a666b, compares neighboring rows */
#include "ef_structs/scene_formation.h"
extern ef_scene_formation_slot g_scene_formation_slots[][EF_SITE_UNITS];
extern const char g_scene_formation_type_error[];
extern int16_t g_menu_ring_points[0x8c]; /* 0x1a6670, x/y pairs at the ring radius */
extern int16_t g_menu_ring_inner[0x8c]; /* 0x1a6788, x/y pairs at radius - width */
extern int16_t g_menu_ring_outer[0x8c]; /* 0x1a68a0, x/y pairs at radius + width */
extern uint16_t g_menu_ring_style; /* 0x1a6cc8 */
extern uint16_t g_menu_ring_cursor; /* 0x1a6cd0 */
extern uint16_t g_menu_ring_count; /* 0x1a6cd2 */
extern uint16_t g_menu_ring_shown; /* 0x1a6cd4 */
extern uint8_t g_network_player_count; /* 0x0012583a, number of external rows */
extern int16_t g_active_group; /* 0x0019bb5e, current selected grid row */
extern double g_autopilot_waypoint_height; /* 0x12379c */
extern double g_autopilot_height; /* 0x1a3108 */
extern uint8_t g_autopilot_mode; /* 0x1a363c */
extern double g_child_target_map_scale; /* 0x00182039 */
extern double g_child_target_extent_scale; /* 0x00182041 */
extern double g_child_target_category_one_extent_scale; /* 0x00182049 */
extern double g_child_target_trace_scale; /* 0x00182051 */
extern double g_child_target_trace_height_offset; /* 0x00182059 */
extern ef_addr32 g_ground_sites; /* 0x001a14f8, pointer to 0x45-byte nodes */
extern int32_t g_site_clock; /* 0x001a14f0, reference time in seconds */
extern int32_t g_ground_site_limit; /* 0x001a14f4, records in g_ground_sites */
extern int16_t g_site_route_count; /* 0x001a1504, routes in g_site_routes, 2000 at most */
extern int16_t g_player_link_checked; /* 0x00127dc4, set when 0x73210 succeeds, cleared by the grid unit passes */
extern double g_site_position_scale; /* 0x00182512, integer-to-world conversion */
extern ef_fuel_capacity g_fuel_capacities[]; /* 0x001285d5, stride 0xe5 */
extern double g_wing_tank_count; /* 0x00182605, number of wing tanks */
extern ef_addr32 g_flak_burst_tail; /* 0x0019bb38, newest burst */
extern ef_addr32 g_flak_burst_head; /* 0x0019bb3c, oldest burst */
extern ef_addr32 g_flak_burst_free; /* 0x0019bb40, free bursts */
extern int16_t g_contact_player_flight; /* 0x00197264 */
extern uint8_t g_contact_reply_odds; /* 0x00197269 */
extern double g_escort_report_distance_scale; /* 0x001803a4 */
extern ef_addr32 g_mission_groups; /* 0x001fcb40, pointer to the ef_mission_group records */
extern int16_t g_current_unit_index; /* 0x001f71c8, unit index of g_current_object; g_watched_unit follows */
extern ef_weapon_type g_weapon_type_records[]; /* 0x0012bc64, stride 0x91 */
extern ef_network_player g_network_players[]; /* 0x001a5c30, stride 0x1b */
extern int16_t g_aid_player_index; /* 0x0019705f */
extern int16_t g_aid_group_index; /* 0x00197081 */
extern int16_t g_aid_reference_index; /* 0x00197083 */
extern ef_addr32 g_aid_reference_target; /* 0x0019706d */
extern ef_addr32 g_aid_priority_target; /* 0x00197071 */
extern ef_addr32 g_aid_threat; /* 0x00197075 */
extern ef_addr32 g_aid_group_companion; /* 0x00197079 */
extern uint32_t g_aid_reference_point[3]; /* 0x00196fb4 */
extern double g_aid_priority_target_threshold; /* 0x0017f617 */
extern uint16_t g_player_lost; /* 0x00126516 */
extern ef_addr32 g_aid_player; /* 0x00197061 */
extern double g_aid_reference_scale; /* 0x0017f5cd */
extern ef_addr32 g_aid_camera_object; /* 0x0019e551 */
extern ef_addr32 g_aid_subject; /* 0x00196ff3 */
extern ef_addr32 g_aid_object; /* 0x00196ff7 */
extern uint16_t g_aid_selector_ticks; /* 0x00196fec */
extern uint16_t g_aid_group_ticks; /* 0x00196fee */
extern uint8_t g_aid_reset_pending; /* 0x00196ff0 */
extern uint8_t g_aid_group_timer_hold; /* 0x00196ff1 */
extern uint8_t g_time_acceleration_on; /* 0x001a3649 */
extern ef_addr32 g_aid_weapon; /* 0x00197065 */
extern ef_addr32 g_aid_target; /* 0x00197069 */
extern uint8_t g_aid_target_switch_blocked; /* 0x00120d30 */
extern uint8_t g_aid_subject_kind; /* 0x0019707d */
extern uint8_t g_aid_object_kind; /* 0x0019707e */
extern uint16_t g_aid_selector_interval; /* 0x00197089 */
extern uint32_t g_aid_group_interval; /* 0x0019708b */
extern uint8_t g_aid_selection_changes; /* 0x00121194 */
extern double g_flight_activation_distance; /* 0x001252a4 */
extern double g_flight_distance_scale; /* 0x0018251a, 2D distance conversion */
extern uint8_t g_object_kind_modes[]; /* 0x00128568, stride 0xe5 */
extern uint8_t g_reference_clock[8]; /* 0x0012583c, hours/minutes/seconds/ticks */
extern ef_addr32 g_scene_head; /* 0x00211ad4, singly linked scene nodes */
extern uint8_t g_scene_kind_child_counts[]; /* 0x00123819, stride 0xa4 */
extern ef_addr32 g_camera_ground_position[2]; /* 0x0021444c, 0x214450 */
extern int32_t g_scene_metric_ref_packed; /* 0x001a35f8 */
extern ef_scene_triplet_packed g_scene_input_triplet; /* 0x000c4756 */
extern ef_scene_triplet_high g_scene_input_high; /* 0x00159094 */
extern int32_t g_scene_runtime_triplet[3]; /* 0x002143ec, Z/Y/X order */
extern int16_t g_scene_last_angles[3]; /* 0x002144a4, AX/DX/BX */
extern ef_scene_event_counter g_scene_event_counters; /* 0x002144aa */
extern int16_t g_scene_event_history[]; /* 0x00214428 */
extern int16_t g_view_snap_frames; /* 0x00214492 */
extern uint8_t g_view_mode; /* 0x0012db9e */
extern ef_addr32 g_scene_node_table; /* 0x00211ad0, index table pointer */
extern int16_t g_scene_node_count; /* 0x00211ae0, signed count */
extern float g_g_stress; /* 0x00128550, G-load vision stress */
extern int16_t g_vision_fade[2]; /* 0x001f88ee black-out, 0x1f88f0 red-out */
extern ef_object_link_profile g_object_link_profiles[]; /* 0x0012a6cc */
extern double g_linked_unit_limit_factor; /* 0x00186d6c */
extern double g_linked_unit_transition_gauge; /* 0x00186d74 */
extern ef_addr32 g_object_link_record_base; /* 0x001f8918, 25-byte rows */
extern ef_navigation_record g_navigation_record; /* 0x001f8d00 */
extern ef_object_pair_mark g_object_pair_marks[]; /* 0x001f6ef4, 3-byte rows */
extern int16_t g_object_paired_index_words[]; /* 0x001282e2, high word of 32-bit at 2*index */
extern int32_t g_object_pair_root_packed; /* 0x001282da */
extern ef_addr32 g_buffer_start; /* 0x001f8e90 */
extern ef_addr32 g_buffer_cursor; /* 0x001f8e94 */
extern int32_t g_plane_selected_mode; /* 0x0012afc0 */
extern ef_plane_source g_plane_source_table[]; /* 0x001f8e00, stride 12 */
extern ef_addr32 g_active_plane_high; /* 0x001f8eb4 */
extern ef_addr32 g_active_plane_low; /* 0x001f8eb8 */
extern ef_addr32 g_active_plane_aux; /* 0x001f8ea4 */
extern uint8_t g_scene_refresh_pending; /* 0x0012dbc4 */
extern int16_t g_takeover_object; /* 0x00198442 */
extern int16_t g_takeover_timeout; /* 0x0019842e */
extern int16_t g_takeover_pending; /* 0x00198444 */
extern int16_t g_cloud_layer_enabled; /* 0x00425bc8 */
extern int32_t g_cloud_layer_height_packed; /* 0x00425bce, signed high word */
extern int32_t g_camera_height; /* 0x00214448 */
extern uint16_t g_scene_angle_saved_first; /* 0x002144b6 */
extern uint16_t g_scene_angle_saved_second; /* 0x002144b4 */
extern uint16_t g_scene_angle_saved_third; /* 0x002144b0 */
extern double g_scene_vector_scale_a; /* 0x0018a468 */
extern double g_scene_vector_scale_b; /* 0x0018a470 */
extern double g_scene_scalar_scale; /* 0x0018a498 */
extern double g_navigation_vector_scale_a; /* 0x0018aa0b, unaligned */
extern double g_navigation_vector_scale_b; /* 0x0018aa13, unaligned */

/* 0x3856c/0x38658 link resolution and short state-control cluster. */
extern uint32_t g_runtime_segment_base; /* 0x00120cc6 */
extern ef_addr32 g_site_routes[]; /* 0x0019f5b0, raw 4-byte slots */
extern uint32_t g_runtime_control_word; /* 0x001a35bc */
extern int16_t g_control_delay; /* 0x001a35ec */
extern int16_t g_mode_limit_first; /* 0x001a6ce2 */
extern int16_t g_mode_limit_second; /* 0x001a6ce8 */
extern int16_t g_unit_counter; /* 0x0012814e */
extern uint32_t g_buffer_pointer_source; /* 0x0012afc4 */
extern uint32_t g_buffer_pointer_copy; /* 0x001f8e9c */
extern uint8_t g_effects_available; /* 0x0015bac6 */
extern uint8_t g_speech_available; /* 0x0015bac7 */
extern uint8_t g_sound_effects_on; /* 0x0012b070 */
extern uint8_t g_speech_on; /* 0x0012b104 */
extern uint8_t g_voice_warnings_on; /* 0x0012b105 */

/* Short tactical-control, clock and coordinate helpers, 0x40820..0x5f1ec. */
extern ef_tactical_text_entry g_tactical_text_entry; /* 0x001a5240 */
extern uint32_t g_tactical_text_caret; /* 0x00127b20 */
extern uint32_t g_tactical_text_insert_mode; /* 0x00127b24 */
extern int16_t g_tactical_text_caret_ticks; /* 0x00127b28 */
extern uint8_t g_tactical_text_shadow; /* 0x00127b1a */
extern uint8_t g_tactical_slots[16]; /* 0x001a5544 */
extern uint8_t g_tactical_reset_mode; /* 0x001a5532 */
extern uint8_t g_planner_flight_cursor; /* 0x001a5598 */
extern uint8_t g_waypoint_types[26]; /* 0x001a5672, indices 1..25 */
extern uint8_t g_tactical_status_changed; /* 0x001a5708 */
extern uint8_t g_network_players_ready; /* 0x00127da4 */
extern int16_t g_tactical_min_x; /* 0x001a6cf2 */
extern int16_t g_tactical_max_x; /* 0x001a6cf8 */
extern int16_t g_tactical_min_y; /* 0x001a6cf0 */
extern int16_t g_tactical_max_y; /* 0x001a6cf6 */
extern ef_addr32 g_active_coordinate_source; /* 0x001a6b08 */

/* Grid/list/query helpers, 0x40774 and 0x809bc..0x8d0e0. */
extern int16_t g_tactical_lookup_count; /* 0x001357b0 */
extern uint8_t g_tactical_lookup_codes[]; /* 0x001a5510 */
extern uint16_t g_probe_flight_times[5]; /* 0x0020f182 */
extern ef_addr32 g_object_list_head; /* 0x0020f160 */
extern ef_addr32 g_object_list_end; /* 0x0020f164 */

/* Parser, tactical event and activity-array helpers. */
extern uint8_t g_reference_copy_mode; /* 0x00125849 */
extern uint16_t g_reference_source_word; /* 0x0019bbf0 */
extern uint8_t g_reference_source_a[8]; /* 0x0019bbf2 */
extern uint8_t g_reference_source_b[8]; /* 0x0019bbfa */
extern ef_tactical_ring_entry g_tactical_ring[20]; /* 0x001a4a0c */
extern int16_t g_tactical_ring_cursor; /* 0x001a4b9a */
extern ef_addr32 g_text_scan_cursor; /* 0x001a58ac */
extern uint8_t g_text_line_buffer[]; /* 0x001a5986 */
extern uint16_t g_text_line_column; /* 0x00127ce2 */
extern uint8_t g_text_line_count; /* 0x00127ce4 */
extern uint16_t g_active_unit_record_count; /* 0x001a81c2, zero-tested 16-bit count */
extern ef_unit_scan_record g_active_unit_records[]; /* 0x001a7d33 */
extern uint16_t g_radar_contact_cursor; /* 0x001282ac */
extern int16_t g_round_robin_count; /* 0x001a81b0 */
extern uint16_t g_round_robin_ids[]; /* 0x001a78e0 */

/* Callers of existing clock/object/strip helpers and coordinate transforms. */
extern float g_short_to_float_scale; /* 0x00185b50 */
extern uint16_t g_panel_sequence_cursor; /* 0x001fc96c */
extern ef_addr32 g_last_transform_child; /* 0x0020f148 */
extern double g_transform_scale_a; /* 0x0018a478 */
extern double g_transform_scale_b; /* 0x0018a480 */
extern double g_transform_scale_c; /* 0x0018a488 */
extern double g_transform_scale_d; /* 0x0018a490 */

/* UI control table and release-button bookkeeping. */
extern uint8_t g_sample_priorities[11]; /* 0x00420e61, includes the overrun byte */
extern uint32_t g_effect_sample_count; /* 0x0012b090 */
extern uint32_t g_effect_distances[8]; /* 0x0012b094 */
extern uint32_t g_speech_sample_limit; /* 0x0012b10c */
extern uint32_t g_speech_sample_count; /* 0x0012b110 */
extern int32_t g_effect_sample_limit; /* 0x0012b0b4 */
extern ef_addr32 g_effect_samples; /* 0x001f9078 */
extern uint8_t g_voice_kinds[10]; /* 0x001f9088 */
extern uint8_t g_samples_paused; /* 0x001f9095 */
extern ef_addr32 g_menu_animation_sample; /* 0x001f9020 */
extern uint8_t g_planner_mode; /* 0x001a53dc */

/* Packed message command and status-output operands. */
extern uint16_t g_hit_shooter; /* 0x00197c28 */
extern uint8_t g_hit_weapon; /* 0x00197c2e */
extern uint8_t g_effects_volume; /* 0x00420e10 */
extern uint8_t g_music_volume; /* 0x00420a71 */
extern uint8_t g_music_available; /* 0x00420a72 */
extern float g_joystick_scale; /* 0x0015babc */
extern uint8_t g_tactical_display_mode; /* 0x0012b369 */
extern uint8_t g_tactical_indicator_source; /* 0x001a5c0b */
extern uint8_t g_tactical_indicator_latch; /* 0x00127d9d */
extern int16_t g_tactical_coordinate_offset_y; /* 0x001a6cfa */
extern int16_t g_tactical_coordinate_offset_x; /* 0x001a6cfc */
extern uint8_t g_hud_colour; /* 0x00128148 */
extern int16_t g_tactical_bearing_vertices[3][2]; /* 0x1281fa, y then x */
extern uint32_t g_position_bin_packed; /* 0x001a823a, high word rewritten */
extern uint8_t g_flight_world_active; /* 0x00125847 */
extern ef_addr32 g_ui_record_head; /* 0x0020f158 */
extern ef_addr32 g_ui_record_cursor; /* 0x0020f168 */
extern uint32_t g_flyby_target; /* 0x002119e8 */
extern ef_tactical_layout g_tactical_layouts[]; /* 0x00128170 */
extern uint8_t g_tactical_layout_index; /* 0x001a6d1b */
extern double g_tactical_feet_per_meter; /* 0x00185f82 */
extern uint8_t g_landing_gear_down; /* 0x00126528 */
extern int16_t g_tactical_gear_level; /* 0x001281f6 */
extern char g_tactical_gear_transition_text[6]; /* 0x00185f6c */
extern char g_tactical_gear_deployed_text[6]; /* 0x00185f74 */
extern char g_tactical_gear_retracting_text[6]; /* 0x00185f7c */
extern map_display_box g_map_display_boxes[];
extern ef_tactical_line g_line_request; /* 0x004208e4 */
extern ef_tactical_ring_offset g_tactical_altitude_ring[10]; /* 0x001a69b8 */
extern uint8_t g_tactical_altitude_ring_ready; /* 0x001281f4 */
extern char g_tactical_climb_top_text[4]; /* 0x00185f04 */
extern char g_tactical_climb_middle_text[2]; /* 0x00185f08 */
extern char g_tactical_climb_bottom_text[4]; /* 0x00185f0c */
extern double g_tactical_climb_rate; /* 0x001a30c8 */
extern double g_tactical_climb_ft_per_meter; /* 0x00185f10 */
extern double g_tactical_climb_scale; /* 0x00185f18 */
extern double g_tactical_climb_step; /* 0x00185f20 */
extern double g_fuel_remaining; /* 0x001a30a0 */
extern int16_t g_view_pitch; /* 0x00127d3c */
extern int16_t g_view_roll; /* 0x00127d40 */
extern double g_tactical_mach; /* 0x001a30a8 */
extern double g_player_ground_speed; /* 0x001a3078 */
extern double g_tactical_airspeed_scale; /* 0x00185f5a */
extern double g_tactical_bingo_limit; /* 0x00185f62 */
extern int16_t g_tactical_warning_phase; /* 0x0012814a */
extern uint8_t g_tactical_cross_visible; /* 0x001a3627 */
extern char g_tactical_radar_altitude_format[5]; /* 0x00185f28 */
extern char g_tactical_barometric_altitude_format[4]; /* 0x00185f30 */
extern char g_tactical_airspeed_format[5]; /* 0x00185f34 */
extern char g_tactical_mach_format[8]; /* 0x00185f3c */
extern char g_tactical_mach_prefix[4]; /* 0x00185f44 */
extern char g_tactical_fuel_low_text[12]; /* 0x00185f48 */
extern char g_tactical_bingo_text[6]; /* 0x00185f54 */
extern ef_addr32 g_tactical_feature_source; /* 0x001a6b04 */
extern int16_t g_tactical_feature_count; /* 0x001a6cca */
extern ef_tactical_feature_segment g_tactical_feature_segments[]; /* 0x001a6b20 */
extern double g_tactical_feature_heading_scale; /* 0x00185fea */
extern double g_tactical_feature_distance_scale; /* 0x00185ff2 */
extern double g_tactical_feature_half_scale; /* 0x00185ffa */
extern double g_campaign_record_blend; /* 0x0018f318 */
extern double g_campaign_event_weight; /* 0x0018f320 */
extern uint8_t g_scene_transition_flags; /* 0x00122c53 */
extern uint8_t g_tactical_angles_locked; /* 0x00214549 */
extern int32_t g_tactical_view_origin[3]; /* 0x002117b0 */
extern int16_t g_map_scale_choices[]; /* 0x001237e0 */
extern ef_addr32 g_cockpit_map_texture; /* 0x001237e4 */
extern int32_t g_cockpit_map_scale; /* 0x001237e8 */
extern ef_addr32 g_renderer_texture_source; /* 0x00159080 */
extern uint8_t g_cockpit_map_centered; /* 0x00122884 */
extern uint8_t g_cockpit_route_option_a; /* 0x0019b118 */
extern uint8_t g_cockpit_route_option_b; /* 0x0019b11a */
extern uint8_t g_cockpit_map_scale_option; /* 0x0019b11b */
extern char g_cockpit_position_format[]; /* 0x00181abc */
extern double g_cockpit_map_height_factor; /* 0x00181ac8 */
extern double g_cockpit_tick_speed_factor; /* 0x00181ad0 */
extern double g_cockpit_tick_scale_factor; /* 0x00181ad8 */
extern double g_player_horizontal_speed; /* 0x001a3048 */
extern int16_t g_view_heading; /* 0x00127d3e */
extern ef_addr32 g_tactical_selected_object; /* 0x001a821c */
extern ef_addr32 g_tactical_cursor_lock; /* 0x001a8210 */
extern uint8_t g_tactical_panel_mode; /* 0x001282c5 */
extern uint8_t g_tactical_entry_retains_lock; /* 0x0012b4c4 */
extern uint8_t g_tactical_cursor_visible; /* 0x001a6d19 */
extern uint8_t g_tactical_cursor_offscreen; /* 0x001a6d1a */
extern int16_t g_tactical_projected_cursor[2]; /* 0x001a6b0c */
extern int16_t g_tactical_target_cursor_x; /* 0x001a6cd8 */
extern int16_t g_tactical_target_cursor_y; /* 0x001a6cd6 */
extern uint16_t g_tactical_cursor_lock_timer; /* 0x001281f8 */
extern double g_tactical_position_scale; /* 0x00185fb2 */
extern double g_tactical_position_factor; /* 0x00185fba */
extern double g_tactical_target_angle; /* 0x001f7018 */
extern double g_tactical_target_angle_limit; /* 0x00185fc2 */
extern double g_tactical_target_alt_angle_limit; /* 0x00185fca */
extern int16_t g_tactical_cosine_table[0x2000]; /* 0x00142e08 */
extern double g_route_cross_track; /* 0x001f6f98 */
extern double g_target_route_range; /* 0x001f7000 */
extern double g_ai_height_target; /* 0x001f7088 */
extern double g_target_route_course_bias; /* 0x001f6fa8 */
extern double g_ai_target_range; /* 0x001f70a0 */
extern double g_taxi_reverse_angle; /* 0x00186881 */
extern double g_taxi_half_length_scale; /* 0x00186889 */
extern double g_taxi_coordinate_scale; /* 0x00186891 */
extern double g_taxi_entry_radius; /* 0x00186899 */
extern double g_taxi_cross_track_limit; /* 0x001868a1 */
extern double g_taxi_heading_limit; /* 0x001868a9 */
extern double g_taxi_along_track_limit; /* 0x001868b1 */
extern char g_taxi_manoeuvre_error[]; /* 0x00186854 */
extern char g_stack_overflow_message[]; /* 0x0017e606 */
extern ef_addr32 g_route_roster; /* 0x001972e0 */
extern const double g_route_seconds_per_minute; /* 0x0018e8f8 */
extern const double g_route_minutes_to_hours; /* 0x0018e900 */
extern const double g_route_seconds_per_hour; /* 0x0018e908 */
extern const double g_route_action8_delay_numerator; /* 0x0018e910 */
extern const double g_route_action5_delay_minutes; /* 0x0018e918 */
extern uint8_t g_ewr_overlay_mode; /* 0x001a559d */
extern const int16_t g_ewr_overlay_half_widths[10]; /* 0x0004b190 */
extern double g_route_search_offset_scale; /* 0x001803cc */
extern double g_route_coordinate_scale; /* 0x0018682a */
extern double g_route_feature_offsets[][2]; /* 0x00197270 */
extern double g_flight_turn_coefficient; /* 0x001fcc88 */
extern double g_flight_density; /* 0x001fcc90 */
extern double g_flight_turn_limit; /* 0x001fcc98 */
extern double g_flight_frame_time; /* 0x001fcca0 */
extern double g_flight_turn_rate; /* 0x001fcef0 */
extern double g_flight_turn_step; /* 0x001fcf00 */
extern double g_flight_load_limit; /* 0x001fcf08 */
extern double g_flight_gravity; /* 0x001fcf10 */
extern double g_flight_local_velocity[3]; /* 0x001fcf18 */
extern double g_flight_target_direction[3]; /* 0x001fcf30 */
extern double g_flight_speed; /* 0x001fcf48 */
extern double g_flight_mass; /* 0x001fcf50 */
extern double g_flight_turn_axis[3]; /* 0x001fcf70 */
extern double g_flight_target_delta[3]; /* 0x001fcfa0 */
extern double g_flight_turn_cross[3]; /* 0x001fcfb8 */
extern double g_flight_heading; /* 0x001fcfd0 */
extern double g_flight_forward_direction[3]; /* 0x001fcfd8 */
extern double g_flight_world_velocity[3]; /* 0x001fcff0 */
extern double g_flight_bank_axis[3]; /* 0x001fd008 */
extern double g_flight_pitch; /* 0x001fd020 */
extern double g_flight_local_target_delta[3]; /* 0x001fd028 */
extern double g_flight_turn_matrix[9]; /* 0x001fd040 */
extern double g_flight_bank; /* 0x001fd090 */
extern double g_flight_turn_scale; /* 0x0018a5f0 */
extern uint8_t g_preview_approach_phase; /* 0x0020f22f */
extern double g_flight_climb_pitch_threshold; /* 0x0018a5f8 */
extern double g_flight_drag_scale; /* 0x0018a600 */
extern double g_flight_climb_speed_threshold; /* 0x0018a608 */
extern double g_flight_climb_speed_adjustment; /* 0x0018a610 */
extern double g_flight_min_steering_angle; /* 0x0018a618 */
extern double g_flight_min_pitch_ratio; /* 0x0018a620 */
extern double g_flight_drag_coefficient; /* 0x001fcc80 */
extern double g_flight_acceleration; /* 0x001fcca8 */
extern double g_flight_thrust; /* 0x001fcef8 */
extern double g_flight_world_position[3]; /* 0x001fcf58 */
extern double g_flight_target_position[3]; /* 0x001fcf88 */

extern double g_ai_frame_seconds; /* 0x001f7188 */
extern double g_total_drag; /* 0x0012848c */
extern double g_ai_thrust; /* 0x0012850c */
extern double g_ai_dry_thrust; /* 0x00128514 */
extern double g_ai_afterburner_thrust; /* 0x0012851c */
extern double g_ai_afterburner_on; /* 0x001f6f50 */
extern double g_ai_airbrake_drag; /* 0x001f6fa0 */
extern double g_ai_thrust_height_scale; /* 0x001864cc */
extern double g_ai_slowing_margin; /* 0x001864d4 */
extern double g_ai_slowing_density_scale; /* 0x001864dc */
extern double g_ai_slowing_drag_gain; /* 0x001864e4 */
extern double g_ai_thrust_gain; /* 0x001864ec */
extern double g_ai_thrust_damping; /* 0x001864f4 */
extern double g_ai_hover_fuel_step; /* 0x001864fc */
extern double g_ai_gravity_scale; /* 0x00186504 */
extern double g_ai_climb_rate_damping; /* 0x0018650c */
extern double g_ai_ground_drag; /* 0x00186514 */
extern double g_ai_speed_limit; /* 0x0018651c */
extern uint8_t g_ai_type_hovers[]; /* 0x001285a1 */
extern double g_ai_minimum_speed; /* 0x001f7010 */
extern double g_ai_jet_thrust_height_scale; /* 0x00186524 */
extern double g_ai_jet_slowing_margin; /* 0x0018652c */
extern double g_ai_jet_slowing_density_scale; /* 0x00186534 */
extern double g_ai_jet_slowing_drag_gain; /* 0x0018653c */
extern double g_ai_jet_thrust_gain; /* 0x00186544 */
extern double g_ai_jet_thrust_damping; /* 0x0018654c */
extern double g_ai_damaged_thrust_factor; /* 0x00186554 */
extern double g_ai_fuel_flow_scale; /* 0x0018655c */
extern double g_ai_jet_gravity_scale; /* 0x00186564 */
extern double g_ai_jet_climb_rate_damping; /* 0x0018656c */
extern double g_ai_jet_ground_drag; /* 0x00186574 */
extern double g_ai_airbrake_in_speed; /* 0x0018657c */
extern double g_ai_airbrake_out_speed; /* 0x00186584 */
extern double g_ai_airbrake_margin; /* 0x0018658c */
extern uint16_t g_tactical_cross_radius; /* 0x001a6ce2 */
extern uint32_t g_cursor_ray_to_x; /* 0x001fcc2c */
extern uint32_t g_cursor_ray_to_y; /* 0x001fcc30 */
extern uint32_t g_cursor_ray_to_z; /* 0x001fcc34 */
extern uint32_t g_cursor_ray_from_x; /* 0x001fcc14 */
extern uint32_t g_cursor_ray_from_z; /* 0x001fcc1c */
extern uint16_t g_ui_composite_offset_x; /* 0x001fcc44 */
extern uint16_t g_ui_composite_offset_y; /* 0x001fcc46 */
extern uint16_t g_ui_component_enabled; /* 0x0012b4a6 */
extern uint8_t g_ui_component_latch; /* 0x001fcc43 */
extern uint8_t g_ui_active_record_scan_latch; /* 0x0012d7b3 */

extern uint16_t g_debrief_group;       /* 0x00121e98 */
extern int16_t g_match_group_count;    /* 0x001a53c0 */
extern const char g_quit_confirmation_name[5]; /* 0x00189b78 */
extern const char g_quit_notice_text[1];       /* 0x00189b5c */

/* Exactly typed scalar globals. */
extern uint32_t g_parser_error_context; /* 0x00121eac */
extern uint8_t g_runtime_input_byte_c; /* 0x00121e8c */
extern uint32_t g_runtime_current_tick; /* 0x00197c14 */
extern uint8_t g_hit_on_mapped_object; /* 0x00121ec6 */
extern uint16_t g_runtime_slot_generation; /* 0x0012288a */
extern uint8_t g_marker_selection_value; /* 0x0012583b */
extern uint16_t g_player_loss_lockout; /* 0x00127dae */
extern uint32_t g_texture_right_u; /* 0x00485fd8 */
extern uint32_t g_texture_right_v; /* 0x00485fdc */
extern uint32_t g_texture_left_u; /* 0x00485ff0 */
extern uint32_t g_texture_left_v; /* 0x00485ff4 */
extern uint32_t g_renderer_fixed_texture_mode; /* 0x00158f0c */
extern uint32_t g_texture_atlas_page_index; /* 0x00160000 */
extern uint32_t g_current_render_object_flags; /* 0x00420974 */
extern uint32_t g_current_render_object_clip_mask; /* 0x0042099c */
extern uint32_t g_current_render_vertex_count; /* 0x004209d0 */
extern uint8_t g_menu_presentation_disabled; /* 0x001371ee */
extern uint32_t g_data_playback_file_context; /* 0x00160644 */
extern uint32_t g_data_playback_rewind_position; /* 0x00484150 */
extern uint32_t g_data_playback_last_tick; /* 0x00484154 */
extern uint16_t g_data_playback_tick_interval; /* 0x00484466 */
extern uint16_t g_data_playback_pass; /* 0x00484468 */
extern uint8_t g_menu_animation_sounds_open; /* 0x0012b0f4 */
extern uint8_t g_script_condition_automatic; /* 0x001371f9 */
extern uint16_t g_registered_callback_count; /* 0x0041eecc */
extern uint32_t g_script_record_repeat; /* 0x001600b8 */
extern uint32_t g_script_record_lookup_result; /* 0x001600c0 */
extern uint16_t g_page_record_rotation_bias; /* 0x00417222 */
extern uint16_t g_render_queue_count; /* 0x00146e52 */
extern uint8_t g_animation_step_due; /* 0x00137a00 */
extern uint8_t g_network_host; /* 0x001357c8 */
extern uint8_t g_device_event_scan_enabled; /* 0x0013583c */
extern uint8_t g_comms_initialized; /* 0x0013578c */
extern uint8_t g_comms_initialize_status; /* 0x0013578e */
extern uint16_t g_comms_initial_clock_dx; /* 0x001357d6 */
extern uint32_t g_comms_initial_tick; /* 0x00136dd4 */
extern uint8_t g_comms_initialize_flag_2; /* 0x0013581e */
extern uint32_t g_page_load_remaining; /* 0x00417160 */
extern uint8_t g_parser_state_1371fb; /* 0x001371fb */
extern uint8_t g_parser_state_1371ed; /* 0x001371ed */
extern uint8_t g_parser_state_1371ff; /* 0x001371ff */
extern uint8_t g_parser_state_137200; /* 0x00137200 */
extern uint32_t g_raster_pitch; /* 0x001631f4 */
extern uint16_t g_default_entry_override; /* 0x0041eede */
extern uint32_t g_gui_background_bitmap; /* 0x0041eeac */
extern uint8_t g_ui_reset_flag; /* 0x0041f2e7 */
extern uint8_t g_key_scancode; /* 0x0041f833 */
extern uint8_t g_gui_key; /* 0x0041f2e6 */
extern uint16_t g_gui_windows_counted; /* 0x0041eed8 */
extern uint8_t g_ui_pointer_device_enabled; /* 0x0041f2e1 */
extern uint8_t g_ui_state_byte_13725d; /* 0x0013725d */
extern uint8_t g_gui_direct_draw; /* 0x0013725c */
extern uint8_t g_gui_in_window_routine; /* 0x0041f2e5 */
extern uint8_t g_ui_state_byte_41f2e4; /* 0x0041f2e4 */
extern uint8_t g_gui_modal; /* 0x0041f2de */
extern uint16_t g_named_entry_enabled; /* 0x0041eeda */
extern uint8_t g_music_mode; /* 0x00420a70 */
extern uint8_t g_active_tune; /* 0x0012dd0d */
extern uint8_t g_tune_selected; /* 0x0012dd0c */
extern uint8_t g_comms_device_ready; /* 0x00135798 */
extern uint16_t g_parser_group_count; /* 0x004194c2 */
extern uint32_t g_default_file_translation_mode; /* 0x0016062d */
extern uint32_t g_combat_result_count; /* 0x001379b0 */
extern uint8_t g_frontend_connection_mode; /* 0x00125846 */
extern uint8_t g_campaign_step_state; /* 0x00126576 */
extern uint8_t g_frontend_pending_latch; /* 0x0041f2e8 */
extern uint8_t g_assignment_entry_count; /* 0x001a5531 */
extern uint32_t g_file_creation_permission_mask; /* 0x0017d5bc */
extern uint8_t g_session_activity_flag; /* 0x0019f5ae */
extern uint8_t g_session_first_handle_owned; /* 0x0019f59e */
extern uint8_t g_session_second_handle_owned; /* 0x0019f5a3 */
extern uint8_t g_session_state_byte; /* 0x0019f59b */
extern uint32_t g_session_first_handle; /* 0x0019f35c */
extern uint32_t g_session_second_handle; /* 0x0019f360 */
extern uint8_t g_serial_port_index; /* 0x0015f07f */
extern uint8_t g_serial_command_pending; /* 0x0015f694 */
extern uint8_t g_network_driver_mode; /* 0x0013579a */
extern uint8_t g_network_service_clear_gate; /* 0x00125902 */
extern ef_addr32 g_difficulty_row_pool; /* 0x00121e40 */
extern ef_addr32 g_allocation_callback; /* 0x0012dd9c */
extern ef_addr32 g_resource_size_hook; /* 0x00132ab4 */
extern ef_addr32 g_resource_load_hook; /* 0x00132ab8 */
extern ef_addr32 g_page_point_request_hook; /* 0x00132ad4 */
extern ef_addr32 g_positioned_record_hook; /* 0x00132ad8 */
extern ef_addr32 g_page_point_transform_hook; /* 0x00132af0 */
extern ef_addr32 g_page_point_setup_hook; /* 0x00132af4 */
extern ef_addr32 g_quoted_string_table; /* 0x00132b08 */
extern ef_addr32 g_quoted_string_storage; /* 0x00132b0c */
extern ef_addr32 g_script_record_lookup_hook; /* 0x00132b14 */
extern ef_addr32 g_comms_status_message; /* 0x00135790 */
extern ef_addr32 g_device_event_ids; /* 0x00136b84 */
extern ef_addr32 g_device_event_count_pointer; /* 0x00136b88 */
extern ef_addr32 g_combat_results; /* 0x001379bc */
extern ef_addr32 g_mission_goals; /* 0x001379c4 */
extern ef_addr32 g_texture_shade_page; /* 0x00159084 */
extern ef_addr32 g_clock_callback; /* 0x0015b620 */
extern ef_addr32 g_video_present_callback; /* 0x0015b74c */
extern ef_addr32 g_video_prepare_callback; /* 0x0015b750 */
extern ef_addr32 g_raster_framebuffer; /* 0x0015b754 */
extern ef_addr32 g_serial_command_text; /* 0x0015f690 */
extern ef_addr32 g_script_record_parameters; /* 0x001600ac */
extern ef_addr32 g_script_record_world_position; /* 0x001600b0 */
extern ef_addr32 g_script_record_rotation; /* 0x001600b4 */
extern ef_addr32 g_renderer_vertex_base; /* 0x0017bf70 */
extern ef_addr32 g_slot_pointer_table; /* 0x001a1860 */
extern ef_addr32 g_secondary_parser_text; /* 0x001a5904 */
extern ef_addr32 g_active_page_record_data; /* 0x00417174 */
extern ef_addr32 g_active_page_point_data; /* 0x0041717c */
extern ef_addr32 g_menu_picture_path_buffer; /* 0x00417254 */
extern ef_addr32 g_menu_animation_interval_buffer; /* 0x00417258 */
extern ef_addr32 g_menu_animation_effect_buffer; /* 0x00417260 */
extern ef_addr32 g_scrolling_text_record; /* 0x004191d0 */
extern ef_addr32 g_parser_group_head; /* 0x00419200 */
extern ef_addr32 g_ui_style_bitmap_source; /* 0x0041eea8 */
extern ef_addr32 g_current_render_object_prepare; /* 0x00420990 */
extern ef_addr32 g_current_render_object_span; /* 0x00420994 */
extern ef_addr32 g_current_render_object_vertex_list; /* 0x004209bc */
extern ef_addr32 g_data_playback_screen_buffer; /* 0x0048415c */

/* Tracked camera, 0x9211c and 0x94a74. */
extern uint32_t g_follow_fixed_point_active; /* 0x1258f4 */
extern int32_t g_follow_fixed_point[3]; /* 0x19f2f0 */
extern ef_addr32 g_follow_target_override; /* 0x1f890c */
extern ef_addr32 g_scene_follow_source; /* 0x2143f8 */
extern float g_follow_position_scale; /* 0x18ab40 */
extern float g_player_eye_x; /* 0x1a5bbc */
extern float g_player_eye_y; /* 0x1a5c00 */
extern float g_player_eye_z; /* 0x1a5bb8 */
extern uint16_t g_view_distance; /* 0x12dba0 */
extern int32_t g_scene_distance_packed; /* 0x12dba4 */
extern int32_t g_scene_view_matrix[9]; /* 0x12dbec */
extern int32_t g_scene_subject_matrix[9]; /* 0x2143c0 */
extern uint16_t g_scene_direction_words[2]; /* 0x2143e4 */
extern int32_t g_scene_combined_matrix[9]; /* 0x214404 */
extern ef_addr32 g_scene_target; /* 0x214454 */
extern ef_addr32 g_scene_subject; /* 0x214458 */
extern int16_t g_scene_intro_timer; /* 0x12dc88, intro camera countdown */
extern ef_addr32 g_scene_follow_object; /* 0x214338, object the intro camera follows */
extern int32_t g_scene_focus_position[3]; /* 0x21432c */
extern int32_t g_scene_start_position[3]; /* 0x214320 */
extern int32_t g_scene_camera_position[3]; /* 0x21446c */
extern uint16_t g_scene_follow_angles[2]; /* 0x214464 */
extern int32_t g_scene_camera_matrix[9]; /* 0x214378 */
extern int32_t g_scene_offset_x; /* 0x214460 */
extern int32_t g_scene_offset_y; /* 0x2143fc */
extern int32_t g_scene_offset_z; /* 0x21445c */
extern int32_t g_scene_eye_position[3]; /* 0x21436c */
extern uint16_t g_scene_change_pending; /* 0x21449c */
extern uint8_t g_scene_direction_changed; /* 0x1a6d1f */

/* Completion array, 0xb00d0. */
extern uint32_t g_flight_report_count; /* 0x1379b4 */
extern int32_t g_flight_report_limit; /* 0x1379ac */
extern ef_addr32 g_flight_reports; /* 0x1379c0, 0x1b-byte records */
extern const char g_too_many_flight_reports[]; /* 0x180b54 */
extern double g_completion_height_divisor; /* 0x180b70 */

/* Selected view-state sync, 0x6b608. */
extern uint8_t g_view_state_sync_enabled; /* 0x122c50 */

/* Function-key camera views, 0x32c04. */
#include "ef_structs/view_keys.h"
extern ef_key_view_preset g_key_view_presets[EF_KEY_VIEW_PRESET_COUNT]; /* 0x19bf80 */
extern ef_key_view_track g_key_view_tracks[EF_KEY_VIEW_TRACK_COUNT]; /* 0x19cbb0 */
extern int16_t g_key_view_preset_cursor; /* 0x19e543 */
extern int16_t g_key_view_step; /* 0x19e545, step within the preset */
extern int16_t g_key_view_hold; /* 0x19e547, frames left in the step */
extern int32_t g_key_view_focus[3]; /* 0x19e560 */
extern int32_t g_key_view_eye[3]; /* 0x19e5b5 */
extern uint8_t g_key_view_from_preset; /* 0x19e5e4, cleared before 0x2fbc4 in 0x31514 */
extern uint32_t g_key_view_stepped_in_scene_8; /* 0x198408, set when a step ends in scene code 8 */
extern int16_t g_key_view_track_cursor; /* 0x19e549 */
extern uint16_t g_key_view_elapsed;
extern uint8_t g_key_view_position_mode;
extern uint8_t g_key_view_orbit_mode;
extern uint8_t g_key_view_save_requested;
extern int16_t g_key_view_focus_angles[3];
extern int16_t g_key_view_coverage_offset;
extern uint8_t g_key_view_track_selected[2]; /* 0x19e5e1 */

/* Camera chain, 0x97b18. */
#include "ef_structs/camera_chain.h"
#include "ef_structs/camera_view_angles.h"
extern ef_camera_view_angles g_camera_view_angles;
extern uint8_t g_camera_view_blend_percent;
extern uint8_t g_camera_view_mode;
extern uint8_t g_camera_view_keep_target_yaw;
extern const float g_camera_view_percent_scale;
#include "ef_structs/camera_view_smoothing.h"
extern ef_camera_view_smoothing g_camera_view_smoothing;
extern int32_t g_camera_view_target[3];
extern ef_addr32 g_camera_view_subject;
extern ef_addr32 g_camera_view_previous_subject;
extern uint8_t g_camera_view_position_percent;
extern const float g_camera_view_tick_weight;
extern const float g_camera_view_response_weight;
extern const float g_camera_view_response_scale;
extern const double g_camera_view_position_scale;
extern ef_camera_chain_record g_camera_chain_records[]; /* 0x212270, extent unknown */
extern int16_t g_camera_chain_head; /* 0x12dc74 */
extern float g_camera_chain_clock; /* 0x12dc78 */
extern float g_camera_chain_step; /* 0x132b20 */
extern double g_camera_chain_wrap; /* 0x18ac52, constant -1.0 */

/* Plane window callback, 0x69f1c. */
extern uint8_t g_saved_object_pair_marks[60]; /* 0x1f8f78, copy of 20 pair marks */
extern uint8_t g_plane_window_redrawn; /* 0x1f6f4f */
extern uint8_t g_network_session_ready; /* 0x00125935 */

/* Mission-role buttons, 0x4f548. */
extern uint32_t g_assignment_target_record; /* 0x1a54fa */

/* Current-mission dialog, 0x7cad4. */
extern uint8_t g_ground_effects_enabled; /* 0x12854b */
extern uint8_t g_detail_level; /* 0x15b7e4 */
extern uint16_t g_mission_option_word; /* 0x12b058 */

/* Enemy view, 0x7d138. */
#include "ef_structs/unit_types.h"
extern const char g_mission_path_alloc_error[]; /* 0x0018ea94 */
extern const char g_mission_group_alloc_error[]; /* 0x0018eabc */
extern ef_unit_type_record g_unit_type_records[]; /* 0x128564 */
extern int16_t g_enemy_view_types[]; /* 0x12afda, unit type per view slot, 0 = none */
extern int16_t g_enemy_view_page; /* 0x1f8fd8 */
extern int16_t g_enemy_view_detail; /* 0x1f8fdc */

/* Arcade high-score entry, 0x4c50. */
extern int16_t g_hiscore_new_rank; /* 0x121e48 */
extern uint16_t g_difficulty_word; /* 0x121e44, word store over g_difficulty */
extern int16_t g_arcade_mission; /* 0x121e46, 1..12 within a difficulty */
extern uint8_t g_arcade_mission_won; /* 0x121ec5 */
extern uint8_t g_score_file_name[13]; /* 0x1f8fc8, "arcXXX.txt" or a training file */

/* "kots" base selection, 0x5110. */
#include "ef_structs/kots.h"
extern uint8_t g_base_contact_blocked; /* 0x1972ef, contact while +0x12 of the object is 6 or more */
extern uint8_t g_base_contact; /* 0x1972f0, object touches a base area this frame */
extern uint8_t g_base_contact_latched; /* 0x1972f1, contact already handled */
extern uint8_t g_kots_mode; /* 0x12584b, play mode set by 0x522c: 1 solo (base buttons ignored), 2 team, 3 bases */
extern uint8_t g_kots_base_side[]; /* 0x197098, 0/1 per base */
extern uint8_t g_kots_base_side_mirror[]; /* 0x12584c, advanced and reset with the side */
extern ef_addr32 g_kots_side_labels[2]; /* 0x121e28, "GRUN" (0x9a umlaut) / "ROT" */
extern ef_kots_side_base g_kots_side_bases[2]; /* 0x121e30 */
extern const char g_kots_dialog_name[5]; /* 0x0017f7f8 */
extern const char g_kots_solo_name[9]; /* 0x0017f800 */
extern const char g_kots_day_name[4]; /* 0x0017f80c */
extern const char g_kots_good_name[5]; /* 0x0017f810 */
extern const char g_kots_custom_config[11]; /* 0x0017f818 */
extern const char g_kots_team_widget_name[6]; /* 0x0017f824 */
extern const char g_kots_base_widget_name[6]; /* 0x0017f82c */
extern const char g_kots_player_widget_name[8]; /* 0x0017f834 */
extern const char g_kots_assigned_team_widget_name[7]; /* 0x0017f83c */
extern const char g_kots_assigned_base_widget_name[7]; /* 0x0017f844 */
extern const char g_kots_unspecified_text[14]; /* 0x0012f69d */
extern ef_addr32 g_session_roster_entries[8]; /* 0x1368bc */
extern uint8_t g_kots_home_base_choice[8]; /* 0x197090 */

/* Target window, 0xb5d0. */
extern int16_t g_target_group_index; /* 0x1976a0, -1 = none */
extern int16_t g_target_window_open; /* 0x19769a */
extern int16_t g_target_member_index; /* 0x19769c */

/* ATC flight list, 0x4f994. */
extern int16_t g_atc_slot_flights[]; /* 0x1a5722, -1 = no flight */
extern uint8_t g_atc_selected_slot; /* 0x1a5790 */

/* Map marker editing, 0x4595c. */
extern int16_t g_gui_cursor_x; /* 0x41eef4 */
extern int16_t g_gui_cursor_y; /* 0x41eef2 */
extern int16_t g_selected_map_marker; /* 0x126630, -1 = none */
extern ef_addr32 g_current_map_record; /* 0x1a4a9c, the ef_mission_flight the campaign map shows */
extern uint8_t g_map_markers_changed; /* 0x12654c */

/* Campaign target acceptance, 0xa5d8. */
#include "ef_structs/campaign_nodes.h"
#include "ef_structs/campaign_targets.h"
#include "ef_structs/combat_results.h"
#include "ef_structs/mission_goals.h"
#include "ef_structs/unit_names.h"
extern ef_campaign_target_choice g_campaign_target_choices[]; /* 0x197370 */
extern ef_saved_marker_position g_saved_marker_positions[]; /* 0x197500 */
extern int16_t g_selected_flight; /* 0x126574 */

/* Current weapon window, 0x69bdc. */
#include "ef_structs/weapon_records.h"
extern ef_weapon_record g_weapon_records[]; /* 0x12bced */
extern int16_t g_current_weapon; /* 0x1f6f4a, 0 = none */
extern int16_t g_weapon_page_flag; /* 0x1282d8 */

/* Pilot selection close, 0x43020. */
extern int16_t g_flight_window_x; /* 0x126580 */
extern int16_t g_flight_window_y; /* 0x126582 */
extern uint8_t g_performance_value; /* 0x1a364b */
extern uint8_t g_performance_display; /* 0x1a364c */

/* Campaign map mode and layer flags, 0xa6fc. */
extern uint8_t g_map_mode; /* 0x1a53dd, 0 geographical, 1 political, 2 strategic */
extern int16_t g_map_show_nato; /* 0x126554 */
extern int16_t g_map_show_russian; /* 0x126556 */
extern int16_t g_map_show_neutral; /* 0x126558 */
extern int16_t g_map_show_airdef; /* 0x12655a */
extern int16_t g_map_show_airsup; /* 0x12655c */
extern int16_t g_map_show_navy; /* 0x12655e */
extern int16_t g_map_show_comms; /* 0x126564 */
extern int16_t g_map_show_supply; /* 0x126566 */
extern int16_t g_map_show_polit; /* 0x126560 */

/* Flight-info window buttons, 0x431a4. */
extern ef_addr32 g_flightinfo_page; /* 0x12657c, 0 or a page table */
extern uint8_t g_flightinfo_mode; /* 0x126578 */
extern uint8_t g_flightinfo_toggle; /* 0x126577 */
extern int16_t g_flight_count; /* 0x19bb5c */

/* Mission-planner target list, 0x4bcd4. */
extern uint8_t g_planner_map_changed; /* 0x1a54f3 */
extern int16_t g_target_type; /* 0x1a54f4 */
extern uint8_t g_target_ship_class; /* 0x1a559b, 1 awacs, 2 refueller, 3 supply, 4 kill ship */

/* Custom-mission flight slots, 0x7de5c. */
extern uint8_t g_custom_slot; /* 0x1f9009 */
extern uint8_t g_custom_slot_count[5]; /* 0x1f8ff4 */
extern int16_t g_custom_slot_type[5]; /* 0x1f8fb4, 0-based aircraft type */
extern uint8_t g_custom_slot_guns_only[5]; /* 0x1f8fea */
extern uint8_t g_custom_slot_skill[5]; /* 0x1f8ff9, 0 high, 1 medium, 2 low */
extern int16_t g_aircraft_type_text[]; /* 0x12afdc, text index per aircraft type */
extern ef_addr32 g_text_strings[]; /* 0x132dd0, localized text pointers */
extern ef_addr32 g_skill_names[3]; /* 0x12b028 */
extern int16_t g_training_mission_flag; /* 0x1f8fde, 0 for the free flight */

/* Training-mission accept, 0x7c574. */
#include "ef_structs/session_rows.h"
#include "ef_structs/environment_records.h"
extern ef_addr32 g_training_row_pool; /* 0x1f8f74, ef_session_row[] */
extern int16_t g_training_selection; /* 0x12b026, 0-based row */
extern char g_config_file_name[0x12]; /* 0x125828, current mission config name */
extern uint8_t g_custom_player_mode; /* 0x125839, 1 numbers the first custom slot from 0x1357b0 */

/* Campaign map update, 0x426a4. */
extern int16_t g_ground_site_count; /* 0x1a1506 */

/* External-grid weapon scan, 0x90438. */
extern double g_weapon_scan_scale; /* 0x18ab08 */
extern double g_weapon_scan_step; /* 0x18ab10, 1/256 */
extern double g_weapon_scan_floor; /* 0x18ab18 */
extern double g_weapon_scan_shift_floor; /* 0x18ab20 */
extern ef_addr32 g_current_scene_node; /* 0x20f430 */

/* Active widget area and pointer, 0xab95c. */
extern int16_t g_window_area_x; /* 0x41eef6 */
extern int16_t g_window_area_y; /* 0x41eef8 */
extern int16_t g_window_area_width; /* 0x41eefa */
extern int16_t g_pointer_y; /* 0x41eefc, stored by the hit test */
extern int16_t g_pointer_x; /* 0x41eefe, stored by the hit test */
/* Scroll slider grab offsets, 0xf1678 and 0xf1728. */
extern int16_t g_window_resize_pointer_y; /* 0x484670 */
extern int16_t g_window_resize_pointer_x; /* 0x484672 */
extern int16_t g_window_resize_height; /* 0x484674 */
extern int16_t g_window_resize_width; /* 0x484676 */
extern int16_t g_xscroll_slider_grab; /* 0x484678 */
extern int16_t g_yscroll_slider_grab; /* 0x48467a */
extern int16_t g_ui_cursor_x;
extern int16_t g_ui_cursor_y;
extern uint16_t g_cursor_width;
extern const char g_view_edit_overwrite_mode[];
extern const char g_view_edit_insert_mode[];
extern int16_t g_window_area_height; /* 0x41ef00 */
extern uint16_t g_magnifier_zoom; /* 0x137210 */

/* Sun flare script entries, 0xdb4d4. */
extern ef_addr32 g_sun_flares; /* 0x425b20, ef_sun_flare list head */
extern int16_t g_sine_table[0x2000]; /* 0x141e08, full turn; cosine at +0x800 */

/* SAM coverage, 0x4d920. */
extern ef_addr32 g_assignment_selected_record; /* 0x1a54f6 */
extern uint8_t g_sam_full_coverage; /* 0x1a5599 */
extern int16_t g_sam_coverage_width; /* 0x19e5a5 */
extern int32_t g_sam_coverage_range; /* 0x19e597 */
extern uint8_t g_assignment_current_byte; /* 0x1a5540 */
extern uint32_t g_assignment_current_value; /* 0x1a5554 */


/* Environment script (READCOLS) keyword state, 0xdad4c-0xdb8bc. */
extern int32_t g_sun_texture_count; /* 0x15bb60, "sun_texture" entries read, at most 20 */
extern int16_t g_lightning_area_count; /* 0x425bbc, at most 20 */
extern ef_lightning_area g_lightning_areas[20]; /* 0x4218e0 */
extern int32_t g_crater_count; /* 0x425ae0, "set_nb_craters" value 1 */
extern int32_t g_crater_type_count; /* 0x425ae4, value 2, at most 43 */
extern int32_t g_crater_slot_count; /* 0x425ae8, value 3 */
extern ef_addr32 g_crater_slots; /* 0x425aec, 110 bytes per slot */
extern ef_addr32 g_crater_records; /* 0x425af4, 110 bytes per crater */
extern int32_t g_flak_type_count; /* 0x425afc, -1 until "set_nb_flak" */
extern ef_cloud_level g_cloud_levels[2]; /* 0x425b64 */
extern int32_t g_cloud_level_count; /* 0x425b8c */
extern ef_heavenly_body g_heavenly_bodies[40]; /* 0x422398 */
extern uint8_t g_horizon_fixed; /* 0x425c86, set by "fix_horizon", cleared by "unfix_horizon" */
extern int16_t g_heavenly_size_squared; /* 0x425ba2, "heavenly_body" value 4 squared */
extern int16_t g_heavenly_value5; /* 0x425ba4, "heavenly_body" value 5 */
extern int16_t g_heavenly_value3; /* 0x425bb0, "heavenly_body" value 3 */
extern int16_t g_heavenly_value2; /* 0x425bb4, "heavenly_body" value 2 */
extern int16_t g_heavenly_shape; /* 0x425bb8, shape number of "<name>.3" */
extern ef_addr32 g_env_script_cursor; /* 0x425af8, next unread environment script line */
extern char g_coltab_name[13]; /* 0x17d368, "coltab" name with ".dat" */
extern char g_init3d_name[13]; /* 0x15bb64, "init3d_file" name */
extern uint8_t g_east_west_palettes_loaded; /* 0x15bb74, set by "east_west_palettes" */
extern ef_env_keyword g_game_type_keywords[15]; /* 0x15bd40, 14 game types and a sentinel */
extern int16_t g_palette_count; /* 0x425bca, "load_pal" lines read */
extern uint8_t g_palette_banks[12][0x300]; /* 0x422760 */
extern uint8_t g_shade_tables[12][0x4004]; /* 0x433f30, loaded with each palette */
extern int32_t g_palette_values[12]; /* 0x424e60, "load_pal" value per palette */
extern int32_t g_first_palette_value; /* 0x425b98 */
extern uint8_t g_current_palette[0x300]; /* 0x464060 */
extern ef_ref_point g_ref_points[256]; /* 0x421a48 */
extern uint8_t g_ref_point_count; /* 0x425c87, wraps after 256 */
extern ef_addr32 g_crater_ring; /* 0x425b88, first of g_crater_records */
extern ef_addr32 g_crater_slot_ring; /* 0x425b24, first of g_crater_slots */
extern ef_addr32 g_environ; /* 0x160a18, null-terminated "NAME=value" pointers */
extern ef_addr32 g_environ_owned; /* 0x160a1c, one heap-ownership flag per environment entry */
extern int32_t g_mouse_motion_x; /* 0x420dc4, motion since the last poll */
extern int32_t g_mouse_motion_y; /* 0x420dc8 */
extern int16_t g_menu_cursor_y; /* 0x425fc6, menu cursor on the 320x200 screen */
extern int16_t g_menu_cursor_x; /* 0x425fc8 */
extern int32_t g_cursor_repeat_x; /* 0x161e24, ticks until the next slow step */
extern int32_t g_cursor_repeat_y; /* 0x161e28 */
extern int32_t g_directplay_selected_game; /* 0x42920c, zero-based row of g_directplay_rows */
extern char g_directplay_rows[][64]; /* 0x4288f0, one 64-byte name per DirectPlay game */
extern uint8_t g_mouse_button_down; /* 0x15ba2c */
#include "ef_structs/gameport.h"
extern uint8_t g_gameport_extra_buttons[3];
extern ef_gameport_axis g_gameport_axes[4];
extern uint32_t g_gameport_axis_four_first_sample;
extern uint32_t g_gameport_sample_offset;
extern uint32_t g_gameport_sample_limit;
extern uint32_t g_gameport_control;
extern ef_gameport_cursor_calibration g_gameport_cursor_calibration;
extern uint8_t g_gameport_cursor_primary_button;
extern uint8_t g_gameport_cursor_secondary_button;
extern ef_addr32 g_input_poll_hook; /* 0x15bab8, called without arguments before reading the motion */

extern int16_t g_watched_unit; /* 0x1f71ca, unit whose events raise alerts and player messages */
extern uint8_t g_message_filter; /* 0x1f9010, only event kinds 0x4d/0x4f reach the player while set */
extern uint8_t g_time_skip_blocked; /* 0x1f9011, set by 0x46254 */

extern uint8_t g_route_selected_slot; /* 0x1a559f, 0x32 when none */
extern int16_t g_route_slot_x[26]; /* 0x1a55a2 */
extern uint16_t g_route_speed; /* 0x001a56f4, knots */
extern float g_route_total_hours; /* 0x001a56fc */
extern float g_route_target_hours; /* 0x001a5700 */
extern uint32_t g_route_before_target; /* 0x001a5704 */
extern int32_t g_projectile_new_x; /* 0x00420910 */
extern int32_t g_projectile_new_y; /* 0x00420904 */
extern int32_t g_projectile_new_z; /* 0x00420918 */
extern int32_t g_projectile_old_x; /* 0x00420914 */
extern int32_t g_projectile_old_y; /* 0x00420908 */
extern int32_t g_projectile_old_z; /* 0x0042091c */
extern int16_t g_projectile_segment[6]; /* 0x00420930 */
extern int16_t g_projectile_ground_event; /* 0x00425bdc */
extern int16_t g_projectile_cell_event; /* 0x00425be0 */
extern int32_t g_burst_origin_x; /* 0x00125250 */
extern int32_t g_burst_origin_y; /* 0x00125254 */
extern uint16_t g_burst_cooldown; /* 0x0012525a */
extern uint16_t g_burst_seed; /* 0x0012525c */
extern int16_t g_burst_angle; /* 0x0012525e */
extern int16_t g_burst_zone_count; /* 0x001a5a8e */
extern int32_t g_player_x; /* 0x001a5bec */
extern int32_t g_player_y; /* 0x001a5be8 */
extern int32_t g_player_height; /* 0x001a5bf0, negative is up */
extern double g_load_factor; /* 0x001a3040 */
extern uint8_t g_vision_fade_mode; /* 0x001f88fb */
extern uint8_t g_vision_tint_changed; /* 0x00128548 */
extern uint32_t g_info_waypoint_value; /* 0x00197230 */
extern int32_t g_info_altitude; /* 0x00197238 */
extern int16_t g_info_heading; /* 0x0019724a */
extern uint16_t g_info_waypoint_num; /* 0x0019724c */
extern int16_t g_info_percent; /* 0x0019724e */
extern uint16_t g_watched_side; /* 0x00197250 */
extern uint8_t g_info_radar_altitude; /* 0x00197255 */
extern uint8_t g_info_cockpit_mode; /* 0x001a6d1e */
extern uint8_t g_cockpit_mode; /* 0x0012814c */
extern uint8_t g_linked_session; /* 0x00127da8 */
extern double g_engine_power; /* 0x001a30d0 */
extern double g_frame_seconds; /* 0x001a5b30 */
extern uint8_t g_mission_sections; /* 0x001a5a9a */
extern uint8_t g_waypoint_extension[5]; /* 0x001a5a1c */
extern uint32_t g_mission_file_block; /* 0x001a58b0 */
extern int32_t g_mission_start_x; /* 0x001a58f4 */
extern int32_t g_mission_start_y; /* 0x001a58f0 */
extern int16_t g_view_scene_camera; /* 0x0012dc76 */
extern uint16_t g_view_data_word; /* 0x0021448a */
extern int16_t g_view_data_page; /* 0x0021448c */
extern int16_t g_view_offset[3]; /* 0x0012dba2 */
extern int32_t g_eye_offset[3]; /* 0x0012dba8 */
extern int16_t g_view_shake_ticks; /* 0x0012dbc6 */
extern uint32_t g_view_update_mode; /* 0x0012dc7c */
extern int16_t g_route_target_x; /* 0x0019768c */
extern int16_t g_route_target_y; /* 0x0019768e */
extern int16_t g_route_origin_x; /* 0x00197692 */
extern int16_t g_route_origin_y; /* 0x00197694 */
extern uint8_t g_route_side; /* 0x001a559c */
extern uint16_t g_last_route_event; /* 0x0041f328 */
extern int16_t g_route_slot_y[26]; /* 0x1a55d6 */
extern uint8_t g_tally_member_lost; /* 0x121ec0 */
extern uint32_t g_cursor_ray_from_y; /* 0x1fcc18 */
extern int16_t g_cursor_screen_shift_x; /* 0x1fcbd0 */
extern int16_t g_cursor_screen_shift_y; /* 0x1fcbd2 */
extern int32_t g_cursor_target_x; /* 0x1f8eb0 */
extern int32_t g_cursor_target_y; /* 0x1f8eac */
extern int32_t g_cursor_target_z; /* 0x1f8ea8 */
extern int32_t g_draw_clip_left; /* 0x17cf9c */
extern int32_t g_draw_clip_right; /* 0x17cfa0 */
extern int32_t g_draw_clip_top; /* 0x17cfa4 */
extern int32_t g_draw_clip_bottom; /* 0x17cfa8 */
extern int16_t g_element_rect_x; /* 0x41ec00 */
extern int16_t g_element_rect_y; /* 0x41ec02 */
extern int16_t g_element_rect_w; /* 0x41ec04 */
extern int16_t g_element_rect_h; /* 0x41ec06 */
extern int16_t g_element_clip_x; /* 0x41ec08 */
extern int16_t g_element_clip_y; /* 0x41ec0a */
extern int16_t g_element_clip_w; /* 0x41ec0c */
extern int16_t g_element_clip_h; /* 0x41ec0e */
extern uint8_t g_scancode_ascii[256]; /* 0x15b62c */
extern uint8_t g_shifted_scancode_ascii[];
#include "ef_structs/text_edit.h"
extern ef_text_edit_state g_text_edit_state;

extern uint32_t g_ail_drivers[16]; /* 0x004dd670 */
extern ef_addr32 g_map_sprite_sheet; /* 0x00126570 */
extern ef_addr32 g_gui_window; /* 0x0041eea0 */
extern ef_addr32 g_map_marker_outline; /* 0x001a4a08 */
extern int16_t g_map_marker_y_offset; /* 0x0041eee6 */
extern int16_t g_map_marker_x_offset; /* 0x0041eee8 */
extern const char g_norway_map_filename[12]; /* 0x00184424 */
extern const char g_map03_filename[10]; /* 0x00184430 */
extern const char g_strike_target_label[14]; /* 0x0018443c */
extern const ef_addr32 g_map_cursor_labels[]; /* 0x00132c78 */
extern int16_t g_map_cursor_previous_y; /* 0x001a4ba8 */
extern int16_t g_map_cursor_previous_x; /* 0x001a4ba6 */
extern int16_t g_waypoint_digit_sheet_column; /* 0x001345ad */
extern int16_t g_waypoint_digit_sheet_row; /* 0x001345af */
extern const double g_map_cursor_top; /* 0x0018444a */
extern const double g_map_cursor_right; /* 0x00184452 */
extern const double g_map_cursor_bottom; /* 0x0018445a */
extern const double g_map_cursor_left; /* 0x00184462 */
extern int16_t g_war_track_count; /* 0x00126550 */
extern int16_t g_war_event_count; /* 0x0012654e */
extern ef_addr32 g_war_events; /* 0x001a4a98 */
extern int16_t g_war_marker_count; /* 0x001a4b9c */
extern int16_t g_war_end_minute; /* 0x001a4b9e */
extern int16_t g_war_minute; /* 0x001a4ba0 */
extern int16_t g_war_hour; /* 0x001a4ba2 */
extern int16_t g_war_end_hour; /* 0x001a4ba4 */
extern int16_t g_war_start_minute; /* 0x001a4baa */
extern int16_t g_war_start_hour; /* 0x001a4bac */
extern int16_t g_shape_count; /* 0x0015eea0 */
extern uint8_t g_shape_dir_ready; /* 0x0015eea2 */
extern uint32_t g_shape_hashes[1000]; /* 0x00426150 */
extern uint16_t g_shape_ids[1000]; /* 0x00428090 */
extern ef_addr32 g_shape_names; /* 0x00428860 */
extern uint8_t g_shape_dir[130]; /* 0x00428864 */
extern uint8_t g_shape_drive[3]; /* 0x004288e6 */
extern int16_t g_tactical_cursor_y; /* 0x001a6cda */
extern int16_t g_tactical_cursor_x; /* 0x001a6cdc */
extern ef_addr32 g_tactical_target; /* 0x001a820c */
extern ef_addr32 g_tactical_tracked; /* 0x001a8224 */
extern uint32_t g_ail_timer_states[16]; /* 0x0017d664 */
extern uint32_t g_ail_timer_elapsed[16]; /* 0x0017d6a4 */
extern uint32_t g_ail_timer_periods[16]; /* 0x0017d6e4 */
extern uint32_t g_ail_timer_pending[16]; /* 0x0017d724 */
extern uint32_t g_ail_saved_irq_offset; /* 0x0017d7a4 */
extern uint16_t g_ail_saved_irq_selector; /* 0x0017d7a8 */
extern uint32_t g_ail_saved_realmode_irq; /* 0x0017d7aa */
extern uint32_t g_ail_timer_minimum; /* 0x0017d7b2 */
extern uint32_t g_ail_irq_depth; /* 0x0017d7b6 */
extern uint32_t g_ail_timer_lock_depth; /* 0x0017d7ba */
extern uint16_t g_ail_timer_data_selector; /* 0x0017d7be */
extern uint32_t g_ail_timer_divisor; /* 0x0017d7c0 */
extern uint8_t g_huffman_extended_links[512]; /* 0x00162ba0 */
extern uint8_t g_huffman_extended_symbols[512]; /* 0x00162da0 */
extern volatile uint8_t g_ra_branch_bit_width; /* 0x001631e4 */
extern volatile uint8_t g_ra_symbol_bit_width; /* 0x001631e5 */
extern volatile uint32_t g_ra_table_entries_remaining; /* 0x001631e6 */
extern volatile uint32_t g_ra_file_handle; /* 0x0016278c */
extern volatile uint16_t g_ra_output_size_low; /* 0x00162790 */
extern volatile uint16_t g_ra_output_size_high; /* 0x00162792 */
extern volatile ef_addr32 g_ra_output_start; /* 0x00162794 */
extern volatile uint32_t g_ra_matches_remaining; /* 0x00162798 */
extern volatile uint16_t g_ra_header_word; /* 0x0016279c */
extern volatile uint16_t g_ra_expected_checksum; /* 0x0016279e */
extern uint8_t g_ra_literal_links[512]; /* 0x001627a0 */
extern uint8_t g_ra_literal_symbols[512]; /* 0x001629a0 */
extern uint8_t g_ra_distance_links[32]; /* 0x00162fa0 */
extern uint8_t g_ra_distance_symbols[32]; /* 0x00162fc0 */
extern volatile uint32_t g_ra_refill_size; /* 0x001631e0 */
extern ef_addr32 g_renderer_stream_dispatch[]; /* 0x0015b270 */
extern ef_addr32 g_renderer_stream_stack; /* 0x00159064 */
extern uint32_t g_renderer_detail_operand; /* 0x000c8c56 */
extern ef_addr32 g_renderer_detail_dispatch[4]; /* 0x000c5e45 */
extern ef_addr32 g_renderer_global_shape_ids; /* 0x00159134 */
extern uint32_t g_renderer_global_shape_active; /* 0x0015b554 */
extern char g_renderer_not_global_shape_message[]; /* 0x00158eb9 */
extern ef_addr32 g_texture_remap_base; /* 0x00164604 */
extern ef_addr32 g_renderer_object_dispatch_a[4]; /* 0x000c558b */
extern ef_addr32 g_renderer_object_dispatch_b[4]; /* 0x000c56bb */
extern uint16_t g_render_queue_identifier; /* 0x0014ae58 */
extern uint32_t g_renderer_line_points[2]; /* 0x0015908c */
extern ef_addr32 g_renderer_vertex_hook; /* 0x00159158 */
extern ef_addr32 g_renderer_projection_vertices[4]; /* 0x0015b558 */
extern uint32_t g_renderer_quad_corners[4]; /* 0x0015b568 */
extern uint32_t g_renderer_quad_controls[4]; /* 0x0015b578 */
extern uint32_t g_renderer_quad_displacement[3]; /* 0x0015b590 */
extern uint32_t g_renderer_quad_offset_point[3]; /* 0x0015b59c */
extern ef_addr32 g_swapped_renderer_dispatch[4]; /* 0x000c4e62 */
extern uint32_t g_renderer_transform[9]; /* 0x00159108 */
extern uint32_t g_renderer_transform_product[9]; /* 0x0015b234 */
extern uint32_t g_renderer_page_selector; /* 0x00158f48 */
extern ef_addr32 g_renderer_object_handlers[64]; /* 0x00158f4c */
extern uint32_t g_renderer_translate_x_operand; /* 0x000c8c3f */
extern uint32_t g_renderer_translate_y_operand; /* 0x000c8c4b */
extern ef_addr32 g_vesa_mode_info; /* 0x00164610 */
extern ef_addr32 g_vesa_linear_mapping; /* 0x00164614 */
extern uint32_t g_video_frame_bytes; /* 0x00164600 */
extern uint8_t g_video_use_sequencer; /* 0x00146e48 */
extern uint8_t g_video_use_alternate_copy; /* 0x00146e49 */
extern uint8_t g_video_direct_render; /* 0x00146e4a */
extern ef_addr32 g_video_frame_target; /* 0x00146e4c */
extern ef_addr32 g_video_frame_buffer; /* 0x0015b758 */
extern ef_addr32 g_video_copy_callback; /* 0x0041f3d0 */
extern uint32_t g_vesa_bank_chunk_bytes; /* 0x0041f3d8 */
extern uint32_t g_vesa_window_bytes; /* 0x0041f3dc */
extern uint32_t g_vesa_scanline_bytes; /* 0x0041f3e0 */
extern ef_addr32 g_vesa_window_base; /* 0x0041f3e4 */
extern uint32_t g_vesa_bank_step; /* 0x0041f3e8 */
extern const char g_video_missing_linear_message; /* 0x0018eeb4 */
extern const char g_video_buffer_allocation_message; /* 0x0018eec8 */

extern uint32_t g_parser_variable_slots[30]; /* 0x00418708 */
extern uint8_t g_parser_variable_record_flags[30]; /* 0x0041948e */
extern int16_t g_script_return_count; /* 0x004194ac */
extern ef_addr32 g_script_return_table[]; /* 0x00418e38 */
extern ef_addr32 g_script_current_instruction; /* 0x004191dc */
extern uint16_t g_parser_saved_order_target; /* 0x00137202 */
extern const char g_parser_return_save_error; /* 0x0018d994 */
extern const char g_parser_position_save_error; /* 0x0018d9b0 */

extern uint32_t g_serial_io_base; /* 0x0015eed0 */
extern const char g_modem_escape_command[4]; /* 0x001905fc */
extern char g_modem_number[]; /* 0x0015f57d */

extern ef_addr32 g_byte_mask_font; /* 0x004dd96c */
extern uint8_t g_byte_mask_colour; /* 0x004dd970 */
extern int16_t g_byte_mask_y; /* 0x004dd972 */
extern int16_t g_byte_mask_x; /* 0x004dd974 */
extern int32_t g_raster_row_offsets[]; /* 0x00163200 */

extern uint8_t g_left_engine_running; /* 0x001a363f */
extern uint8_t g_right_engine_running; /* 0x001a3638 */
extern double g_player_afterburner; /* 0x001a3100 */
extern double g_player_throttle; /* 0x001a2fe0 */
extern uint8_t g_throttle_keys_inhibited; /* 0x0012b259 */
extern uint16_t g_key_throttle_increase; /* 0x00198454 */
extern uint16_t g_key_throttle_decrease; /* 0x00198456 */
extern uint16_t g_key_afterburner_increase; /* 0x00198440 */
extern uint16_t g_key_afterburner_decrease; /* 0x00198436 */
extern uint8_t g_rudder_hold_mode; /* 0x0012b258 */
extern uint16_t g_key_rudder_left; /* 0x0019842c */
extern uint16_t g_key_rudder_right; /* 0x0019842a */
extern double g_player_rudder; /* 0x001fcb28 */
extern double g_keyboard_rudder_gain; /* 0x001fcb10 */
extern double g_saved_player_rudder; /* 0x001a2f98 */
extern uint8_t g_control_failure_kick; /* 0x0012b25a */
extern double g_player_pitch_input; /* 0x001fcb20 */
extern double g_player_roll_input; /* 0x001fcb18 */
extern double g_keyboard_pitch_gain; /* 0x001fcb08 */
extern double g_keyboard_roll_gain; /* 0x001fcb00 */
extern uint8_t g_flight_control_mode; /* 0x001fcb30 */
extern double g_control_elapsed; /* 0x001a5c10 */
extern uint16_t g_key_pitch_down; /* 0x00198452 */
extern uint16_t g_key_pitch_up; /* 0x0019845a */
extern uint16_t g_key_roll_left; /* 0x0019845c */
extern uint16_t g_key_roll_right; /* 0x00198458 */
extern double g_player_left_brake; /* 0x001a2fd0 */
extern double g_player_right_brake; /* 0x001a2fa8 */
extern uint16_t g_key_left_brake; /* 0x0019843a */
extern uint16_t g_key_right_brake; /* 0x0019843e */
extern uint8_t g_brakes_forced; /* 0x001a362e */
extern double g_player_damage; /* 0x001a3110 */
extern uint8_t g_time_accelerated; /* 0x001a3647 */

extern ef_addr32 g_default_key_handlers[128]; /* 0x00198200 */
extern ef_addr32 g_alternate_key_handlers[128]; /* 0x00198000 */
extern ef_addr32 g_modifier_key_handlers[128]; /* 0x00197e00 */
extern ef_addr32 g_modifier_f1_handler; /* 0x0019840c */
extern ef_addr32 g_modifier_f5_handler; /* 0x00198410 */
extern uint16_t g_scene_transition_ticks; /* 0x00122c54 */
extern uint16_t g_pending_view_entry_count; /* 0x00122c7a */
extern uint16_t g_pending_view_entry_timer; /* 0x00122c7c */
extern uint16_t g_key_binding_reset_word; /* 0x00214578 */
extern uint8_t g_key_bindings_ready; /* 0x00128162 */

extern ef_addr32 g_float_output_conversion; /* 0x0017d498 */

#include "ef_structs/time_zone.h"
extern ef_time_zone_rule g_time_zone_daylight_start; /* 0x0017d50c */
extern ef_time_zone_rule g_time_zone_daylight_end; /* 0x0017d530 */
extern ef_addr32 g_time_zone_daylight_label; /* 0x0017d5a2 */
/* First bytes of the TZ key and the zone name strings (31 bytes each). */
extern char g_time_zone_environment_key; /* 0x00195208 */
extern uint32_t g_time_zone_standard_offset; /* 0x0017d554 */
extern uint32_t g_time_zone_daylight_shift; /* 0x0017d558 */
extern uint32_t g_time_zone_has_daylight; /* 0x0017d55c */
extern char g_time_zone_standard_name; /* 0x0017d560 */
extern char g_time_zone_daylight_name; /* 0x0017d57f */
extern const int16_t g_calendar_month_offsets[13]; /* 0x00195cb0 */
extern const int16_t g_calendar_leap_month_offsets[13]; /* 0x00195cca */

extern ef_addr32 g_horizon_draw_quad; /* 0x0015bb30 */
extern ef_addr32 g_horizon_draw_last_quad; /* 0x0015bb34 */
extern ef_addr32 g_horizon_clip_quad; /* 0x0015bb38 */
extern int16_t g_horizon_clip_distance; /* 0x0015bb3c */
extern ef_addr32 g_horizon_overlay; /* 0x0015bb44 */
extern int16_t g_horizon_height; /* 0x00159098 */
extern ef_addr32 g_horizon_rescale_corners; /* 0x00420e70 */
extern ef_addr32 g_horizon_project_corners; /* 0x00420e74 */
extern int16_t g_horizon_far_point[2]; /* 0x00420e78 */
extern int16_t g_horizon_near_point[2]; /* 0x00420e7c */
extern int16_t g_horizon_slope_sine; /* 0x00420eaa */
extern int16_t g_horizon_slope_cosine; /* 0x00420eac */
extern uint8_t g_horizon_band_flag; /* 0x00420eb0 */
extern uint8_t g_terrain_use_quad_shades; /* 0x0015bb48 */
extern uint8_t g_terrain_reverse_quad_shades; /* 0x00420eb1 */
extern uint16_t g_terrain_previous_quad_index; /* 0x00420eae */
extern uint16_t g_terrain_current_quad_index; /* 0x0015baee */

extern int32_t g_texture_left_depth_fixed; /* 0x00485ffc */
extern int32_t g_texture_right_depth_fixed; /* 0x00485fe4 */
extern float g_masked_left_inverse_depth; /* 0x00486d20 */
extern float g_masked_right_inverse_depth; /* 0x00486d24 */
extern int32_t g_masked_left_depth; /* 0x00486d38 */
extern int32_t g_masked_right_depth; /* 0x00486d34 */
extern uint32_t g_masked_texture_u_mask; /* 0x00158f18 */
extern uint32_t g_masked_texture_v_mask; /* 0x00158f1c */
extern uint32_t g_affine_texture_index_mask; /* 0x00158f20 */
extern uint32_t g_affine_texture_u; /* 0x00486000 */
extern uint32_t g_affine_texture_v; /* 0x00486004 */
extern uint32_t g_affine_texture_u_step; /* 0x0048600c */
extern uint32_t g_affine_texture_v_step; /* 0x00486008 */
extern ef_addr32 g_affine_texture_end; /* 0x00486010 */
extern uint32_t g_polygon_left_x; /* 0x00485fe8 */
extern uint32_t g_polygon_right_x; /* 0x00485fd0 */
extern int32_t g_polygon_left_y; /* 0x00485fec */

/* Campaign debrief scorecard. */
extern uint16_t g_debrief_player_slot; /* 0x00121e9a */
extern uint16_t g_debrief_first_slot; /* 0x00121e9c */
extern int16_t g_debrief_aircraft[]; /* 0x00197310 */
extern int16_t g_debrief_enemy_count[]; /* 0x00197330 */
extern int16_t g_debrief_destroyed_percent[]; /* 0x00197340 */
extern int16_t g_debrief_missing[]; /* 0x00197350 */
extern int16_t g_debrief_additional[]; /* 0x00197360 */
extern float g_match_ratio; /* 0x00197670 */
extern uint8_t g_debrief_role11_completed[]; /* 0x00197678 */
extern uint8_t g_debrief_role1_completed[]; /* 0x0019767e */
extern uint8_t g_debrief_role35_completed[]; /* 0x00197684 */
extern uint16_t g_debrief_player_group; /* 0x00197698 */
extern uint8_t g_debrief_role1_total[]; /* 0x0019b960 */
extern uint8_t g_debrief_role11_total[]; /* 0x0019b966 */
extern uint8_t g_debrief_role35_total[]; /* 0x0019b96c */
extern int16_t g_debrief_custom_player[]; /* 0x001a5290 */
extern char g_custom_player_names[][17]; /* 0x001a62f0 */
extern ef_addr32 g_debrief_role_strings[]; /* 0x00133338 */
extern uint8_t g_player_on_ground; /* 0x001a3634 */
extern uint8_t g_campaign_ended; /* 0x00132ac2 */
extern uint16_t g_player_has_flown; /* 0x001f71d2 */
extern uint8_t g_debrief_performance_pending; /* 0x00126515 */
extern uint16_t g_debrief_roles[]; /* 0x00197320 */

extern uint8_t g_save_menu_cursor_sprite[]; /* 0x001251b0 */
extern uint8_t g_save_menu_cursor_background[]; /* 0x0019b3a0 */

/* Multiplayer score table. */
extern char g_scoreboard_caption[]; /* 0x001a5d20 */
extern uint8_t g_scoreboard_red_caption; /* 0x001a6667 */
extern int16_t g_scoreboard_y; /* 0x001a662c */
extern int16_t g_scoreboard_timer; /* 0x00127dac */
extern int16_t g_scoreboard_cooldown; /* 0x001a6632 */
extern uint16_t g_scoreboard_team_points[2]; /* 0x001a6638 */
extern int16_t g_scoreboard_losses[8]; /* 0x001a6378 */
extern int16_t g_scoreboard_kills[8]; /* 0x001a6388 */
extern int16_t g_scoreboard_bonus[8]; /* 0x001a6398 */
extern uint8_t g_player_pause_timer[8]; /* 0x001a63a8 */

/* Campaign load state. */
extern uint8_t g_campaign_launch_group_count; /* 0x001a5535 */
extern ef_addr32 g_campaign_launch_group; /* 0x001a57c9 */
extern uint8_t g_campaign_render_flags; /* 0x00159130 */
extern uint8_t g_campaign_target_refresh_mode; /* 0x00121e96 */
extern int16_t g_route_target_slot; /* 0x00197690 */
extern uint16_t g_campaign_conflict; /* 0x00137992 */
extern uint16_t g_campaign_load_mode; /* 0x00137994 */
extern uint16_t g_campaign_previous_slots; /* 0x00121e9e */
extern uint16_t g_campaign_external_slot; /* 0x00121ea0 */
extern uint32_t g_campaign_start_minutes; /* 0x0019766c */
extern uint32_t g_campaign_session_time; /* 0x00197674 */
extern uint16_t g_match_group_sizes[]; /* 0x001a53b0 */
extern int16_t g_campaign_hour; /* 0x001379a0 */
extern int16_t g_campaign_minute; /* 0x001379a2 */
extern double g_campaign_map_index_bias; /* 0x0018098a */
extern double g_campaign_map_index_scale; /* 0x00180992 */
extern ef_war_track_point g_war_track[]; /* 0x001a3650 */
extern uint16_t g_map_zoom_mode; /* 0x00121e8e */
extern uint8_t g_target_view_mode; /* 0x00121e95 */
extern char g_campaign_map_filename[]; /* 0x001a49d8 */
extern int32_t g_frontend_selected_pair; /* 0x0019769e */

/* Campaign variable parser. */
extern uint32_t g_campaign_variable_handle; /* 0x00197ab0 */
extern uint8_t g_campaign_difficulty; /* 0x0012584a */
extern int16_t g_campaign_day; /* 0x0013799e */
extern int16_t g_campaign_orientation_spread; /* 0x0041f32a */
extern int16_t g_campaign_orientation_heading; /* 0x0041f32c */
extern int16_t g_campaign_orientation_kind; /* 0x0041f32e */
extern uint16_t g_campaign_mobile_index; /* 0x00121ea6 */
extern ef_addr32 g_parser_text_allocator; /* 0x00121ebc */
extern char g_parser_token_text[81]; /* 0x00197abe */

/* Campaign node setup. */
extern ef_campaign_node_list g_campaign_bases; /* 0x00137958 */
extern ef_campaign_node_list g_campaign_groups; /* 0x00137960 */
extern ef_campaign_node_list g_campaign_mobiles; /* 0x00137970 */
extern ef_campaign_node_list g_campaign_navigation; /* 0x00137978 */
extern int16_t g_campaign_second; /* 0x001379a4 */
extern int32_t g_combat_result_limit; /* 0x001379a8 */
extern ef_campaign_node_list g_campaign_sides; /* 0x00137980 */
extern ef_campaign_node_list g_campaign_targets; /* 0x00137988 */
extern int16_t g_campaign_selected_side; /* 0x00137996 */
extern uint16_t g_campaign_goal_one; /* 0x00137998 */
extern uint16_t g_campaign_goal_two; /* 0x0013799a */
extern int16_t g_campaign_clock_aux; /* 0x0013799c */
extern ef_addr32 g_side_relations; /* 0x001379c8 */
extern uint16_t g_side_relation_count; /* 0x001379cc */
extern uint16_t g_campaign_node_order[24]; /* 0x001379ce */
extern uint8_t g_campaign_grid_template[1600]; /* 0x0013474a */
extern uint8_t g_campaign_territory[1600]; /* 0x00134d8a */
extern uint32_t g_campaign_target_count; /* 0x0041f300 */
extern uint32_t g_campaign_mobile_count; /* 0x0041f304 */
extern uint32_t g_campaign_navigation_count; /* 0x0041f308 */
extern char g_campaign_input_filename[12]; /* 0x0041f30c */
extern int32_t g_campaign_port_index; /* 0x0041f320 */
extern ef_addr32 g_campaign_node_scratch; /* 0x0041f324 */
extern uint16_t g_campaign_team_slots; /* 0x0041f350 */

/* Mission command dispatch (0x3ea0c). */
extern uint16_t g_environment_view_flags; /* 0x00425bc4 */
extern uint8_t g_command_enrol; /* 0x001a361c */
extern uint8_t g_command_vscore; /* 0x001a3624 */
extern uint8_t g_command_sscore; /* 0x001a3626 */
extern uint8_t g_command_save_log; /* 0x001a3619 */
extern uint8_t g_command_read_log; /* 0x001a361a */
extern uint8_t g_command_save_position; /* 0x001a361d */
extern uint8_t g_command_save_training; /* 0x001a3621 */
extern uint8_t g_command_gui; /* 0x001a3622 */
extern uint8_t g_command_campaign; /* 0x001a3617 */
extern uint8_t g_command_mission_name; /* 0x001a3620 */
extern uint8_t g_command_load_effects; /* 0x001a361f */
extern uint8_t g_command_play_midi; /* 0x001a3618 */
extern uint8_t g_mission_ended; /* 0x001a364d */
extern int16_t g_numeric_mission_argument; /* 0x001a35fe */
extern int16_t g_mission_argument_value; /* 0x001a5a88 */
extern ef_addr32 g_mission_dispatch_context; /* 0x001a35d0 */
extern ef_addr32 g_default_mission_dispatch_context; /* 0x001a35cc */
extern uint8_t g_flight_exited_early; /* 0x001a5c0c */
extern uint16_t g_mission_success; /* 0x001a35f6 */
extern uint16_t g_mission_recording_open; /* 0x001a35f2 */
extern int32_t g_quick_mission_flag; /* 0x0012afc8 */
extern char g_option_enrol[]; /* 0x00183a04 */
extern char g_option_vscore[]; /* 0x00183a0c */
extern char g_option_sscore[]; /* 0x00183a14 */
extern char g_option_slog[]; /* 0x00183a1c */
extern char g_option_rlog[]; /* 0x00183a24 */
extern char g_option_spos[]; /* 0x00183a2c */
extern char g_option_strain[]; /* 0x00183a34 */
extern char g_option_gui[]; /* 0x00183a3c */
extern char g_option_cg[]; /* 0x00183a40 */
extern char g_option_missname[]; /* 0x00183a44 */
extern char g_option_loadsfx[]; /* 0x00183a50 */
extern char g_option_playmidi[]; /* 0x00183a58 */
extern char g_quick_flag_env_key[]; /* 0x00183a64 */
extern char g_quick_flag_default[]; /* 0x0018acb0 */
extern char g_quick_flag_enabled[]; /* 0x00183a70 */
extern char g_mission_status_key[]; /* 0x0018397c */
extern char g_mission_outcome_key[]; /* 0x001839fc */
extern char g_mission_level_directory[]; /* 0x00183a74 */
extern char g_mission_level_name[]; /* 0x001a58dc */
extern char g_no_mouse_message[]; /* 0x00183a7c */

/* Cockpit radio message (0x77c90). */
extern uint16_t g_flight_finished; /* 0x00126518 */
extern uint32_t g_radio_previous_sequence; /* 0x0012adf8 */
extern uint32_t g_radio_language; /* 0x0012aeb0 */
extern char g_radio_previous_text[]; /* 0x0012ad94 */
extern char g_radio_message_text[]; /* 0x0012adfc */
extern char g_radio_message_part[]; /* 0x0012ae60 */
extern uint16_t g_radio_unit_row_speech[]; /* 0x0012679c */
extern uint16_t g_radio_active_row_speech[]; /* 0x001267e4 */
extern uint16_t g_radio_tower_speech[]; /* 0x0012b11c */
extern uint16_t g_radio_distance_speech[]; /* 0x0012b164 */
extern ef_addr32 g_radio_code_speech; /* 0x001a5218 */
extern ef_addr32 g_radio_clock_speech; /* 0x001a51f8 */
extern ef_addr32 g_radio_degrees_speech; /* 0x001a51fc */
extern ef_addr32 g_radio_business_speech; /* 0x001a5200 */
extern ef_addr32 g_radio_altitude_speech; /* 0x001a5210 */
extern ef_addr32 g_radio_speed_speech; /* 0x001a5214 */
extern ef_addr32 g_radio_grid_units[]; /* 0x00126848 */
extern ef_addr32 g_radio_grid_tens[]; /* 0x00126898 */
extern ef_addr32 g_radio_aircraft_names[]; /* 0x00132dd0 */
extern ef_addr32 g_radio_ground_names[]; /* 0x001334f4 */
extern ef_addr32 g_radio_ground_names_extended[]; /* 0x001333d4 */
extern char g_radio_no_callsign[]; /* 0x00187ad8 */
extern char g_radio_callsign_separator[]; /* 0x00187adc */
extern char g_radio_tower_text[]; /* 0x0012f5ce */
extern char g_radio_speed_format[]; /* 0x00187ae0 */
extern char g_radio_degrees_format[]; /* 0x00130d45 */
extern char g_radio_clock_number_format[]; /* 0x00187aec */
extern char g_radio_clock_suffix[]; /* 0x00130d40 */
extern char g_radio_clock_high[]; /* 0x0012f45b */
extern char g_radio_clock_low[]; /* 0x0012f461 */
extern char g_radio_group_at[]; /* 0x0012f5d6 */
extern char g_radio_distance_format[]; /* 0x00187af0 */
extern char g_radio_range_altitude_format[]; /* 0x00130d68 */
extern char g_radio_number_format[]; /* 0x00187af8 */
extern char g_radio_three_values_format[]; /* 0x00187afc */
extern char g_radio_score_format[]; /* 0x00130b9d */
extern char g_radio_space[]; /* 0x00187b08 */
extern char g_radio_business[]; /* 0x00130d78 */
extern char g_radio_exclamation[]; /* 0x00187b0c */

/* Simulator custom configuration (0x7d2f8). */
extern int16_t g_sim_saved_slots[5]; /* 0x001f8fbe */
extern uint8_t g_sim_saved_counts[5]; /* 0x001f8fe0 */
extern uint8_t g_sim_saved_guns[5]; /* 0x001f8fef */
extern uint8_t g_sim_saved_skills[5]; /* 0x001f8fe5 */
extern uint16_t g_sim_debrief_group; /* 0x001f8fd6 */
extern ef_addr32 g_sim_scenario_texture; /* 0x0012656c */
extern uint8_t g_sim_session_active; /* 0x001f6f4e */
extern uint8_t g_sim_replay_window_open; /* 0x0012b052 */
extern uint8_t g_sim_saved_terrain; /* 0x001f900a */
extern uint8_t g_sim_encounter; /* 0x001f9008 */
extern uint8_t g_sim_saved_encounter; /* 0x001f9007 */
extern uint8_t g_sim_saved_difficulty; /* 0x001f9006 */
extern uint8_t g_sim_saved_distance; /* 0x001f8ffe */
extern int16_t g_sim_altitudes[5][3]; /* 0x0012b034 */
extern ef_addr32 g_sim_store_names[]; /* 0x001335a0 */
extern ef_addr32 g_sim_flight_names[]; /* 0x00132d34 */
extern char g_sim_custom_token[]; /* 0x00187ef4 */
extern char g_sim_config_filename[]; /* 0x0018803c */
extern char g_sim_create_error[]; /* 0x00188084 */
extern char g_sim_custom_dialog[]; /* 0x00187f94 */
extern char g_sim_guns_yes[]; /* 0x001880b8 */
extern char g_sim_glacier[]; /* 0x00187f9c */
extern char g_sim_fjord[]; /* 0x001880c0 */
extern char g_sim_city[]; /* 0x001880c8 */
extern char g_sim_forest[]; /* 0x001880d0 */
extern char g_sim_fields[]; /* 0x001880d8 */
extern char g_sim_distance_60[]; /* 0x001880e0 */
extern char g_sim_distance_30[]; /* 0x001880e8 */
extern char g_sim_distance_12[]; /* 0x00187fa4 */
extern char g_sim_distance_6[]; /* 0x001880f0 */
extern char g_sim_rookie[]; /* 0x00187ed0 */
extern char g_sim_pro[]; /* 0x00187ecc */
extern char g_sim_topgun[]; /* 0x00187ed8 */
extern char g_sim_headon[]; /* 0x00187fb8 */
extern char g_sim_advantage[]; /* 0x001880f4 */
extern char g_sim_disadvantage[]; /* 0x00188100 */
extern char g_sim_mission_count[]; /* 0x00188110 */
extern char g_sim_world_status[]; /* 0x00188124 */
extern char g_sim_completion[]; /* 0x00188150 */
extern char g_sim_condition[]; /* 0x0018816c */
extern char g_sim_player_mission[]; /* 0x00188188 */
extern char g_sim_player_flight[]; /* 0x001881ac */
extern char g_sim_empty_pylon[]; /* 0x001881cc */
extern char g_sim_pylon[]; /* 0x001881e4 */
extern char g_sim_first_position[]; /* 0x001881f4 */
extern char g_sim_route[]; /* 0x00188218 */
extern char g_sim_first_north_start[]; /* 0x0018822c */
extern char g_sim_first_north_end[]; /* 0x00188254 */
extern char g_sim_first_west_start[]; /* 0x0018827c */
extern char g_sim_first_west_end[]; /* 0x001882a4 */
extern char g_sim_player_target[]; /* 0x001882cc */
extern char g_sim_second_position[]; /* 0x001882e8 */
extern char g_sim_second_north_start[]; /* 0x0018830c */
extern char g_sim_second_north_end[]; /* 0x00188334 */
extern char g_sim_second_west_start[]; /* 0x0018835c */
extern char g_sim_second_west_end[]; /* 0x00188384 */
extern char g_sim_enemy_mission[]; /* 0x001883ac */
extern char g_sim_escort_flight[]; /* 0x001883d4 */
extern char g_sim_supply_flight[]; /* 0x001883f0 */
extern char g_sim_enemy_position[]; /* 0x0018840c */
extern char g_sim_enemy_advantage_start[]; /* 0x0018842c */
extern char g_sim_enemy_advantage_end[]; /* 0x00188450 */
extern char g_sim_enemy_headon_start[]; /* 0x00188474 */
extern char g_sim_enemy_headon_end[]; /* 0x00188498 */
extern char g_sim_enemy_target[]; /* 0x001884bc */
extern char g_sim_base_count[]; /* 0x001884d8 */
extern char g_sim_gardermoen_base[]; /* 0x001884e8 */
extern char g_sim_gardermoen_position[]; /* 0x00188524 */
extern char g_sim_timeslot_count[]; /* 0x00188540 */
extern char g_sim_gardermoen_takeoff[]; /* 0x00188554 */
extern char g_sim_rygge_base[]; /* 0x0018857c */
extern char g_sim_rygge_position[]; /* 0x001885b4 */
extern char g_sim_rygge_takeoff[]; /* 0x001885d0 */
extern char g_sim_flak[]; /* 0x001885f8 */
extern char g_sim_transmit_page[]; /* 0x00187f1c */
extern char g_sim_weapons_page[]; /* 0x00187f24 */
extern char g_sim_loading_page[]; /* 0x00187f2c */

/* Pursuit controls (0x6d948). */
extern double g_pursuit_flight_state; /* 0x001f6fe8 */
extern double g_pursuit_relative_turn; /* 0x001f6ff8 */
extern double g_pursuit_vertical_angle; /* 0x001f7008 */
extern double g_pursuit_target_x; /* 0x001f7020 */
extern double g_pursuit_target_y; /* 0x001f7028 */
extern double g_pursuit_skill_weight; /* 0x001f7068 */
extern double g_pursuit_prediction_divisor; /* 0x001f6f88 */
extern double g_ai_ground_ahead; /* 0x001284d4 */
extern double g_pursuit_maneuver_state; /* 0x001865dc */
extern double g_pursuit_minimum_density; /* 0x001865e4 */
extern double g_pursuit_lift_scale; /* 0x001865ec */
extern double g_pursuit_gravity; /* 0x001865f4 */
extern double g_pursuit_half_heading; /* 0x001865fc */
extern double g_pursuit_eligible_bank_scale; /* 0x00186604 */
extern double g_pursuit_other_bank_scale; /* 0x0018660c */
extern double g_pursuit_maneuver_pitch_limit; /* 0x00186614 */
extern double g_pursuit_heading_limit; /* 0x0018661c */
extern double g_pursuit_demand_angle; /* 0x00186624 */
extern double g_pursuit_demand_scale; /* 0x0018662c */
extern double g_pursuit_bias_scale; /* 0x00186634 */
extern double g_pursuit_match_roll_limit; /* 0x0018663c */
extern double g_pursuit_negative_bank_scale; /* 0x00186644 */
extern double g_pursuit_prediction_scale; /* 0x0018664c */
extern double g_pursuit_ground_margin; /* 0x00186654 */
extern double g_pursuit_deep_margin; /* 0x0018665c */
extern double g_pursuit_shallow_margin; /* 0x00186664 */

extern uint32_t g_model_curve_seed[62]; /* 0x00432060 */
extern uint32_t g_model_motion_seed[168]; /* 0x00432188 */
extern uint32_t g_model_control_seed[134]; /* 0x00432430 */
extern uint32_t g_model_power_seed[196]; /* 0x00432760 */
extern uint32_t g_model_aero_seed[142]; /* 0x00432a70 */
extern uint32_t g_model_profile_seed[36]; /* 0x00432f48 */
extern uint32_t g_rudder_stations[8]; /* 0x00432ff8 */
extern uint32_t g_model_reference_seed[18]; /* 0x00433040 */
extern uint32_t g_fin_box[16]; /* 0x00433408 */
extern uint32_t g_tailplane_box[16]; /* 0x004334e0 */
extern uint32_t g_wing_box[16]; /* 0x00433768 */
extern double g_model_body_axis_bias; /* 0x00432008 */
extern double g_empty_roll_inertia; /* 0x00432f28 */
extern double g_empty_pitch_inertia; /* 0x00432cd8 */
extern double g_yaw_inertia; /* 0x00432d38 */
extern double g_model4_inertia_factors[7]; /* 0x001950f8 */

extern uint32_t g_nose_wheel_position[6]; /* 0x00433310 */
extern uint32_t g_left_wheel_position[6]; /* 0x00433361 */
extern uint32_t g_right_wheel_position[6]; /* 0x004333b2 */
extern ef_addr32 g_model_contacts; /* 0x004ddee0 */
extern uint8_t g_model_contact_count; /* 0x004ddee4 */
extern double g_default_inertia_factors[7]; /* 0x00195130 */
extern double g_model3_contact_reference[2]; /* 0x001950e8 */

extern uint8_t g_model_autopilot_engaged; /* 0x00433979 */
extern double g_air_density; /* 0x00432da0 */
extern double g_airspeed_squared; /* 0x00432278 */
extern double g_wing_area; /* 0x00433058 */
extern double g_lift_coefficient_max; /* 0x00432c40 */
extern double g_load_lift_max; /* 0x004328c8 */
extern uint8_t g_model_level_attitude; /* 0x00433978 */
extern double g_model_tanker_distance; /* 0x00432170 */
extern double g_pitch_rate_demand; /* 0x00432940 */
extern double g_pitch_angle; /* 0x00432298 */
extern double g_roll_rate_demand; /* 0x00432890 */
extern double g_roll_angle; /* 0x004321f8 */
extern uint8_t g_model_level_wings; /* 0x00433975 */
extern double g_flap; /* 0x00432828 */
extern double g_flap_demand; /* 0x004323b0 */
extern double g_flight_control_time_step; /* 0x004330d0 */
extern double g_airbrake_position; /* 0x004328b8 */
extern uint8_t g_model_on_ground; /* 0x0043397c */
extern double g_nose_steering_speed; /* 0x00432468 */
extern uint8_t g_nose_steering_active; /* 0x0043398a */
extern double g_airspeed; /* 0x00432200 */
extern double g_roll_stick; /* 0x004328e8 */
extern double g_aileron; /* 0x00432998 */
extern double g_pitch_stick; /* 0x004328f0 */
extern double g_elevator; /* 0x00432990 */
extern double g_rudder_pedal; /* 0x004328f8 */
extern double g_rudder; /* 0x00432948 */
extern uint8_t g_fly_by_wire; /* 0x0043397f */
extern uint8_t g_automatic_flaps; /* 0x00433981 */
extern double g_lift_per_flap; /* 0x00432c10 */
extern double g_full_flap_angle; /* 0x00432818 */
extern double g_zero_alpha_lift; /* 0x00432ca0 */
extern double g_control_lift_response; /* 0x00432c38 */
extern double g_fbw_lift_per_alpha; /* 0x00432cb0 */
extern double g_lift_per_alpha; /* 0x00432c68 */
extern double g_angle_of_attack; /* 0x00432c28 */
extern double g_yaw_per_rudder; /* 0x00432b28 */
extern double g_full_rudder_angle; /* 0x00432908 */
extern double g_full_aileron_angle; /* 0x004328e0 */
extern double g_roll_per_aileron; /* 0x00432ab0 */
extern double g_pitch_per_elevator; /* 0x00432c08 */
extern double g_full_elevator_angle; /* 0x00432968 */
extern double g_wing_chord; /* 0x00433068 */
extern double g_fbw_yaw_per_sideslip; /* 0x00432b20 */
extern double g_yaw_per_sideslip; /* 0x00432a40 */
extern double g_sideslip_angle; /* 0x00432c48 */
extern double g_fbw_yaw_per_yaw_rate; /* 0x00432b40 */
extern double g_yaw_per_yaw_rate; /* 0x00432ac0 */
extern double g_yaw_rate; /* 0x00432348 */
extern double g_wing_span; /* 0x00433040 */
extern double g_fbw_roll_per_roll_rate; /* 0x00432b30 */
extern double g_roll_per_rudder; /* 0x00432ae8 */
extern double g_roll_per_sideslip; /* 0x00432be0 */
extern double g_roll_per_roll_rate; /* 0x00432af0 */
extern double g_air_velocity[3]; /* 0x004322c8 */
extern double g_center_of_gravity[3]; /* 0x00433070 */
extern double g_lift_per_alpha_rate; /* 0x00432c80 */
extern double g_contact_density_scale; /* 0x001959d4 */
extern double g_roll_rate; /* 0x00432338 */
extern double g_zero_alpha_pitch; /* 0x00432c00 */
extern double g_fbw_zero_alpha_pitch; /* 0x00432b48 */
extern double g_fbw_pitch_per_pitch_rate; /* 0x00432b78 */
extern double g_pitch_rate; /* 0x00432340 */
extern double g_pitch_per_pitch_rate; /* 0x00432b80 */
extern double g_pitch_per_alpha; /* 0x00432ba8 */
extern double g_elevator_offset; /* 0x00432938 */
extern double g_load_factor_min; /* 0x00432880 */
extern double g_load_factor_max; /* 0x00432840 */
extern double g_slat_lift; /* 0x00432c30 */
extern double g_lift_coefficient_min; /* 0x00432ca8 */
extern double g_load_lift_min; /* 0x00432858 */
extern double g_elevator_limit_down; /* 0x00432838 */
extern double g_elevator_limit_up; /* 0x00432888 */
extern double g_max_roll_rate; /* 0x00432318 */
extern double g_aileron_limit; /* 0x00432830 */
extern double g_rudder_limit; /* 0x00432820 */
extern double g_max_sideslip; /* 0x004322c0 */
extern double g_pitch_rate_max; /* 0x004328c0 */
extern double g_pitch_rate_min; /* 0x00432848 */
extern double g_roll_rate_limit; /* 0x00432878 */
extern double g_elevator_trim; /* 0x004322e0 */
extern double g_pilot_elevator; /* 0x00432970 */
extern double g_flap_zero_alpha_lift; /* 0x00432cc0 */
extern uint8_t g_elevator_trim_held; /* 0x00433983 */
extern uint8_t g_flap_demand_held; /* 0x0043397e */
extern uint8_t g_mach_limit_enabled; /* 0x0043397d */
extern double g_mach_number; /* 0x00432ad8 */
extern double g_mach_limit; /* 0x00432358 */
extern double g_speed_of_sound; /* 0x00432d98 */

extern const double g_cap_orbit_shape_x[6]; /* 0x000b46c0 */
extern const double g_cap_orbit_shape_y[6]; /* 0x000b46f0 */
extern int16_t g_cap_orbit_sector; /* 0x0041f390 */
extern const char g_cap_route_error[]; /* 0x0018e954 */
extern const double g_cap_quadrant_limits[3]; /* 0x0018e979 */
extern const double g_cap_speed_to_knots; /* 0x0018e991 */
extern const double g_cap_minutes_to_hours; /* 0x0018e999 */
extern const double g_cap_speed_divisor; /* 0x0018e9a1 */
extern const double g_cap_speed_scale; /* 0x0018e9a9 */
extern const double g_cap_slot_interval; /* 0x0018e9b1 */

extern int16_t g_dialog_active_index_count; /* 0x001357b0 */
extern ef_addr32 g_parser_enum_names[11]; /* 0x00132f5c */
extern const char g_kots_setup_token[7]; /* 0x0017f884 */
extern const char g_kots_create_error[51]; /* 0x0017f88c */
extern const char g_kots_mission_count[18]; /* 0x0017f8c0 */
extern const char g_kots_world_status[44]; /* 0x0017f8d4 */
extern const char g_kots_completion[22]; /* 0x0017f900 */
extern const char g_kots_pylon_empty[21]; /* 0x0017f9d4 */
extern const char g_kots_solo_mission[46]; /* 0x0017f918 */
extern const char g_kots_team_mission[35]; /* 0x0017f948 */
extern const char g_kots_base_mission[35]; /* 0x0017f96c */
extern const char g_kots_interceptor[28]; /* 0x0017f990 */
extern const char g_kots_pylon_sidewinder[18]; /* 0x0017f9ac */
extern const char g_kots_pylon_crv7[17]; /* 0x0017f9c0 */
extern const char g_kots_pylon_mk83[17]; /* 0x0017f9ec */
extern const char g_kots_team_position[33]; /* 0x0017fa00 */
extern const char g_kots_air_route[17]; /* 0x0017fa24 */
extern const char g_kots_team_takeoff[47]; /* 0x0017fa38 */
extern const char g_kots_team_patrol[39]; /* 0x0017fa68 */
extern const char g_kots_base_position[33]; /* 0x0017fa90 */
extern const char g_kots_base_takeoff[47]; /* 0x0017fab4 */
extern const char g_kots_base_patrol[39]; /* 0x0017fae4 */
extern const char g_kots_target[27]; /* 0x0017fb0c */
extern const char g_kots_ground_nato_0[45]; /* 0x0017fb28 */
extern const char g_kots_vulcan_0[36]; /* 0x0017fb58 */
extern const char g_kots_ground_near[24]; /* 0x0017fb7c */
extern const char g_kots_ground_route[17]; /* 0x0017fb94 */
extern const char g_kots_scan_nato_0[51]; /* 0x0017fba8 */
extern const char g_kots_ground_nato_1[45]; /* 0x0017fbdc */
extern const char g_kots_vulcan_1[36]; /* 0x0017fc0c */
extern const char g_kots_ground_far[25]; /* 0x0017fc30 */
extern const char g_kots_scan_nato_1[51]; /* 0x0017fc4c */
extern const char g_kots_ground_russian_0[48]; /* 0x0017fc80 */
extern const char g_kots_shilka_0[39]; /* 0x0017fcb0 */
extern const char g_kots_scan_russian_0[51]; /* 0x0017fcd8 */
extern const char g_kots_ground_russian_1[48]; /* 0x0017fd0c */
extern const char g_kots_shilka_1[39]; /* 0x0017fd3c */
extern const char g_kots_scan_russian_1[51]; /* 0x0017fd64 */
extern const char g_kots_ground_nato_2[45]; /* 0x0017fd98 */
extern const char g_kots_challenger_0[33]; /* 0x0017fdc8 */
extern const char g_kots_patrol_near[24]; /* 0x0017fdec */
extern const char g_kots_patrol_nato_0[38]; /* 0x0017fe04 */
extern const char g_kots_ground_nato_3[45]; /* 0x0017fe2c */
extern const char g_kots_challenger_1[33]; /* 0x0017fe5c */
extern const char g_kots_patrol_far[26]; /* 0x0017fe80 */
extern const char g_kots_patrol_nato_1[38]; /* 0x0017fe9c */
extern const char g_kots_ground_russian_2[48]; /* 0x0017fec4 */
extern const char g_kots_t80[27]; /* 0x0017fef4 */
extern const char g_kots_patrol_russian_0[38]; /* 0x0017ff10 */
extern const char g_kots_ground_russian_3[48]; /* 0x0017ff38 */
extern const char g_kots_patrol_russian_1[38]; /* 0x0017ff68 */
extern const char g_kots_base_count[14]; /* 0x0017ff90 */
extern const char g_kots_nato_airfield[55]; /* 0x0017ffa0 */
extern const char g_kots_airfield_position[27]; /* 0x0017ffd8 */
extern const char g_kots_timeslot_count[18]; /* 0x0017fff4 */
extern const char g_kots_nato_timeslot_0[39]; /* 0x00180008 */
extern const char g_kots_nato_timeslot_1[39]; /* 0x00180030 */
extern const char g_kots_nato_timeslot_2[39]; /* 0x00180058 */
extern const char g_kots_nato_timeslot_3[39]; /* 0x00180080 */
extern const char g_kots_nato_timeslot_4[39]; /* 0x001800a8 */
extern const char g_kots_nato_timeslot_5[39]; /* 0x001800d0 */
extern const char g_kots_nato_timeslot_6[39]; /* 0x001800f8 */
extern const char g_kots_nato_timeslot_7[39]; /* 0x00180120 */
extern const char g_kots_russian_airfield[57]; /* 0x00180148 */
extern const char g_kots_russian_timeslot_0[39]; /* 0x00180184 */
extern const char g_kots_russian_timeslot_1[39]; /* 0x001801ac */
extern const char g_kots_russian_timeslot_2[39]; /* 0x001801d4 */
extern const char g_kots_russian_timeslot_3[39]; /* 0x001801fc */
extern const char g_kots_russian_timeslot_4[39]; /* 0x00180224 */
extern const char g_kots_russian_timeslot_5[39]; /* 0x0018024c */
extern const char g_kots_russian_timeslot_6[39]; /* 0x00180274 */
extern const char g_kots_russian_timeslot_7[39]; /* 0x0018029c */
extern const char g_kots_flak[9]; /* 0x001802c4 */
extern const char g_kots_weapons_page[8]; /* 0x001802d0 */

extern uint8_t g_model_autopilot_mode; /* 0x00433976 */
extern double g_model_autopilot_target[3]; /* 0x004321b0 */
extern double g_flight_position[3]; /* 0x00432320 */
extern double g_autopilot_target_distance; /* 0x00432040 */
extern double g_model_autopilot_heading; /* 0x004321a8 */
extern double g_model_autopilot_height; /* 0x004321d8 */
extern double g_pitch_angle_copy; /* 0x00432228 */
extern double g_flight_path_angle; /* 0x00432168 */
extern double g_heading_angle_copy; /* 0x00432248 */
extern double g_model_minimum_pitch; /* 0x00432180 */
extern double g_approach_horizontal_range; /* 0x004330b8 */
extern double g_autopilot_pitch_rate; /* 0x00432048 */
extern double g_autopilot_bank_error; /* 0x00432160 */
extern double g_autopilot_roll_rate; /* 0x00432058 */

extern uint8_t g_dos_extender_mode; /* 0x00132a5e */
extern ef_addr32 g_heap_list_head; /* 0x0016464c */
extern uint8_t g_heap_resize_latch; /* 0x004dd8a0 */
extern uint8_t g_x32_dpmi_submode; /* 0x00132a5f */

/* Flight key actions. */
extern ef_addr32 g_selected_reference_record; /* 0x0019af78 */
extern ef_addr32 g_reference_records; /* 0x0019af7c */
extern int16_t g_reference_record_cursor; /* 0x0019af80 */
extern int16_t g_reference_record_count; /* 0x0019af82 */
extern int16_t g_view_target_unit; /* 0x001a823c */
extern int32_t g_cd_track; /* 0x0012dcf8 */
extern int32_t g_cd_playing_track; /* 0x0012dcfc */

/* In-flight map page (0x2f040). */
extern uint8_t g_map_files[125]; /* 0x00425bf0 */
extern ef_spatial_slot g_map_circle[20]; /* 0x0019bb90 */
extern ef_spatial_slot g_map_pointer_tip; /* 0x0019bbe0 */
extern uint8_t g_map_view_ready; /* 0x0019bbe6 */
extern int32_t g_map_view_height; /* 0x00125820 */
extern uint8_t g_map_circle_ready; /* 0x00125824 */
extern uint8_t g_debug_page; /* 0x00122c52 */
extern uint8_t g_menu_picture_palette[0x300]; /* 0x00425c8c */
extern uint8_t g_frame_palette[0x300]; /* 0x001f74e0 */
extern double g_player_heading_angle; /* 0x001a2fa0 */
extern double g_player_pitch_angle; /* 0x001a2fb0 */
extern double g_player_roll_angle; /* 0x001a2fd8 */

/* Radio command menu and shared message text table. */
typedef struct EF_PACKED radio_phrase {
    ef_addr32 text;
    uint8_t required_role;
    uint8_t reserved[2];
} radio_phrase;
EF_STATIC_ASSERT(radio_phrase_size, sizeof(radio_phrase) == 7);
EF_STATIC_ASSERT(radio_phrase_text_off, offsetof(radio_phrase, text) == 0);
EF_STATIC_ASSERT(radio_phrase_role_off, offsetof(radio_phrase, required_role) == 4);
extern radio_phrase g_radio_phrases[];
extern uint8_t g_radio_menu_open; /* 0x00126654 */
extern int16_t g_radio_menu_ticks; /* 0x00126656 */
extern uint8_t g_radio_main_menu[9]; /* 0x0012665c */
extern uint8_t g_radio_tactics_menu[6]; /* 0x00126665 */
extern uint8_t g_radio_formation_menu[5]; /* 0x0012666b */
extern uint8_t g_radio_attack_menu[11]; /* 0x00126670 */
extern uint8_t g_radio_group_menu[5]; /* 0x0012667b */
extern uint8_t g_radio_report_menu[7]; /* 0x00126680 */
extern ef_addr32 g_radio_menu; /* 0x00126688 */
extern uint8_t g_radio_menu_items[]; /* 0x001a521c */
extern uint8_t g_radio_menu_cursor; /* 0x001a5229 */
extern int16_t g_watched_group; /* 0x001f71cc */
extern double g_radio_target_scale; /* 0x0018471e */
extern double g_radio_target_fraction; /* 0x00184726 */
extern char g_radio_item_format[7]; /* 0x00187b1c */

/* In-flight options page (0x66e30). */
extern ef_options_widget g_options_widgets[16]; /* 0x001a8250 */
extern int16_t g_options_page_state; /* 0x001a857a */
extern int16_t g_options_pending_action; /* 0x001a857c */
extern int16_t g_options_widget_count; /* 0x001a857e */
extern uint8_t g_options_speech_enabled; /* 0x001a8580 */
extern uint8_t g_options_sfx_enabled; /* 0x001a8581 */
extern int32_t g_options_cursor_trail; /* 0x001a8584 */
extern int16_t g_options_button_width; /* 0x001282c8 */
extern int16_t g_options_button_height; /* 0x001282ca */
extern int16_t g_options_pointer_x; /* 0x001282cc */
extern int16_t g_options_pointer_y; /* 0x001282ce */
extern uint8_t g_alternate_palette_active; /* 0x0012854c */
extern uint8_t g_gear_damage_enabled; /* 0x001a3640 */
extern uint8_t g_pilot_aids_enabled; /* 0x00197256 */
extern uint8_t g_local_paused; /* 0x00122c5c */
extern int16_t g_menu_mouse_buttons; /* 0x00425fc4 */

/* Cockpit camera pages: laser designator, missile seeker, placed pages. */
extern int16_t g_seeker_pitch; /* 0x00123802 */
extern int16_t g_seeker_yaw; /* 0x00123804 */
extern int16_t g_seeker_cursor_y; /* 0x0019b110 */
extern int16_t g_seeker_cursor_x; /* 0x0019b112 */
extern ef_addr32 g_seeker_target; /* 0x001a8208 */
extern ef_addr32 g_seeker_lock; /* 0x001a8214 */
extern ef_addr32 g_seeker_candidate; /* 0x001a8220 */
extern char g_seeker_lock_text[5]; /* 0x00181bc0 */
extern char g_seeker_range_format[8]; /* 0x00181bc8 */
extern char g_seeker_in_range_text[9]; /* 0x0012f95b */
extern int32_t g_target_range; /* 0x00197218 */
extern int32_t g_weapon_reach; /* 0x00197234 */
extern int32_t g_thermal_picture_ready; /* 0x001237dc */
extern uint8_t g_thermal_levels[256]; /* 0x0019b11c */
extern int16_t g_thermal_bottom; /* 0x0019b21c */
extern int16_t g_thermal_right; /* 0x0019b21e */
extern int16_t g_thermal_top; /* 0x0019b220 */
extern int16_t g_thermal_left; /* 0x0019b222 */
extern int16_t g_cloud_layer_offset; /* 0x00425baa */
extern int16_t g_cloud_layer_scenery; /* 0x00425bc2 */
extern ef_addr32 g_placed_pages; /* 0x0012b0f8 */
extern int16_t g_placed_page_count; /* 0x0012b0fc */
extern ef_addr32 g_next_placed_page; /* 0x001fc960 */
extern ef_addr32 g_oldest_placed_page; /* 0x001fc964 */
extern ef_addr32 g_placed_pages_end; /* 0x001fc968 */
extern uint8_t g_placed_pages_empty; /* 0x001fc970 */
extern uint8_t g_designator_flags; /* 0x001fcbbc */
extern int32_t g_designator_depression; /* 0x001fcbcc */
extern uint8_t g_designator_view_flags; /* 0x001fcbe2 */
extern int16_t g_designator_heading; /* 0x001fcc22 */
extern uint16_t g_designator_bearing; /* 0x001fcc3a */
extern int16_t g_designator_point_x; /* 0x001fcc3e */
extern int16_t g_designator_point_y; /* 0x001fcc40 */
extern uint8_t g_designator_box_radius; /* 0x001fcc42 */
extern uint8_t g_saved_view_scale_shift; /* 0x001fcc48 */
extern uint8_t g_view_scale_shift; /* 0x0015912e */
extern int16_t g_designator_scale_shift; /* 0x0012b4a4 */
extern float g_designator_miles_per_unit; /* 0x00188c45 */
extern char g_designator_miles_format[6]; /* 0x00188c28 */
extern char g_designator_range_format[6]; /* 0x00188c30 */
extern char g_designator_firing_text[13]; /* 0x00188c38 */
extern char g_designator_slew_text[5]; /* 0x001301ea */
extern char g_designator_slave_text[9]; /* 0x001301ef */
extern char g_designator_track_text[9]; /* 0x001301f8 */
extern char g_designator_offset_text[13]; /* 0x00130201 */

/* Floating-point text conversion (float_text_hooks.c). */
extern ef_addr32 g_float_input_conversion; /* 0x0017d49c */

/* Settings (setting_handlers.c). */
extern ef_addr32 g_speech_sample_table; /* 0x001fca00 */
extern uint8_t g_palette_flash_level; /* 0x001f88fa */
extern uint32_t g_menu_name_values[4]; /* 0x0013577c */
extern uint8_t g_chosen_control_mode; /* 0x00420960 */
extern uint8_t g_model_detail; /* 0x001a5c0d */
extern int8_t g_effects_detail; /* 0x0015b7e5 */
extern int16_t g_stick_saved_position; /* 0x00198432 */
extern int32_t g_stick_position_y; /* 0x0015ba78 */
extern int32_t g_stick_centre_x; /* 0x001fcba8 */
extern int32_t g_stick_centre_y; /* 0x001fcba4 */
extern int32_t g_rudder_setting_centre; /* 0x001fcba0 */
extern int16_t g_stick_dead_zone_x; /* 0x00420d90 */
extern int16_t g_stick_dead_zone_y; /* 0x00420d94 */
extern int16_t g_throttle_axis_low; /* 0x00198450 */
extern int16_t g_throttle_axis_high; /* 0x00198448 */
extern int16_t g_rudder_axis_span; /* 0x00198446 */
extern int16_t g_rudder_axis_centre; /* 0x0019844c */
extern uint8_t g_realism_option_2; /* 0x001a363e */
extern uint8_t g_realism_option_3; /* 0x001a3636 */
extern uint8_t g_realism_option_5; /* 0x001a3639 */
extern uint8_t g_realism_option_6; /* 0x001a3641 */
extern uint8_t g_auto_level_enabled; /* 0x0015b7e6 */
extern uint16_t g_vrhelmet_mode; /* 0x00464470 */
extern char g_setting_text[80]; /* 0x001fcb50 */
extern uint32_t g_effect_sample_total; /* 0x001f9084 */
extern char g_effect_sample_line[80]; /* 0x001f9028 */
extern uint32_t g_speech_sample_total; /* 0x001fc9fc */
extern char g_speech_sample_name[80]; /* 0x001fc9a8 */
extern uint8_t g_network_segment_count; /* 0x00484665 */

/* Campaign clock (campaign_clock_step.c) and GUI definitions
 * (gui_definition_handlers.c). */
extern int16_t g_table_slot_count; /* 0x001972e6 */
extern uint8_t g_tracked_pair_count; /* 0x0019726a */
extern ef_addr32 g_tracked_pairs; /* 0x00197260 */
extern int32_t g_step_next_unit; /* 0x001a49fc */
extern int32_t g_step_next_site; /* 0x001a49f4 */
extern int32_t g_step_next_table; /* 0x001a49e8 */
extern int32_t g_step_next_pair; /* 0x001a49f0 */
extern int32_t g_step_unit_batch; /* 0x001a49ec */
extern int32_t g_step_site_batch; /* 0x001a49f8 */
extern int32_t g_step_table_batch; /* 0x001a4a00 */
extern int32_t g_step_pair_batch; /* 0x001a4a04 */
#include "ef_structs/gui_sprite.h"
extern uint8_t g_gui_section; /* 0x0041f2e2 */
extern ef_addr32 g_gui_icon; /* 0x0041eccc */
extern uint16_t g_gui_sprite_count; /* 0x0041eee0 */
extern ef_gui_sprite g_gui_sprites[65]; /* 0x0013727e */

/* Globals named in globals.tsv, by address. */
extern ef_addr32 g_active_entry_block; /* 0x000831a0 */
extern uint32_t g_parser_input_length; /* 0x00121eb0 */
extern uint32_t g_parser_input_offset; /* 0x00121eb4 */
extern uint8_t g_runtime_reinitializing_slots; /* 0x00122882 */
extern uint8_t g_cockpit_radar_page_enabled; /* 0x00122885 */
extern uint8_t g_radar_page_enabled; /* 0x00122886 */
extern uint8_t g_tactical_compact_display; /* 0x00122888 */
extern uint16_t g_scroll_text_column; /* 0x001237ec */
extern uint16_t g_scroll_text_row; /* 0x001237ee */
extern ef_addr32 g_scroll_text_cursor; /* 0x001237f0 */
extern ef_addr32 g_scroll_last_text; /* 0x001237f4 */
extern uint8_t g_network_provider_selected; /* 0x00125936 */
extern uint8_t g_serial_displayed_stage; /* 0x0012598c */
extern uint8_t g_contact_range_ring_ready; /* 0x0012635e */
extern uint8_t g_tactical_contact_style; /* 0x0012635f */
extern uint16_t g_roster_draw_cooldown; /* 0x0012665a */
extern uint8_t g_scene_selection_inhibited; /* 0x00127d43 */
extern int16_t g_cockpit_aperture_x; /* 0x00128214 */
extern int16_t g_cockpit_aperture_y; /* 0x00128216 */
extern int8_t g_cockpit_range_index; /* 0x0012821e */
extern uint8_t g_radar_scan_mode; /* 0x0012823e */
extern uint8_t g_cockpit_tilt_index; /* 0x0012823f */
extern uint8_t g_radar_ring_ready; /* 0x001282b0 */
extern uint8_t g_palette_flash_request; /* 0x00128549 */
extern uint32_t g_scenery_initialized; /* 0x0012afd0 */
extern uint32_t g_speech_buffer_remaining; /* 0x0012b118 */
extern uint8_t g_map_marker_alternate; /* 0x0012dd0e */
extern ef_addr32 g_tune_records; /* 0x0012dd98 */
extern uint8_t g_x87_extender_restore_enabled; /* 0x00132a60 */
extern uint8_t g_dos_error_version; /* 0x00132a67 */
extern ef_addr32 g_soft_float_signal_callback; /* 0x00132a69 */
extern uint32_t g_conventional_free_list; /* 0x00132a70 */
extern ef_addr32 g_page_request_scale_pointer; /* 0x00132ac8 */
extern uint8_t g_comms_initialize_gate; /* 0x0013578d */
extern ef_addr32 g_comms_output_buffer; /* 0x00135794 */
extern uint8_t g_network_channel_number; /* 0x001357b6 */
extern uint16_t g_network_socket_number; /* 0x001357b8 */
extern uint8_t g_network_player_fields_enabled; /* 0x001357ba */
extern uint32_t g_selected_network_loop; /* 0x001357bc */
extern uint32_t g_menu_name_identifier; /* 0x001357c0 */
extern uint16_t g_serial_packet_errors; /* 0x001357d4 */
extern uint8_t g_comms_initial_clock_dl; /* 0x0013581c */
extern uint8_t g_comms_initialize_flag_1; /* 0x0013581d */
extern uint8_t g_parser_state_137201; /* 0x00137201 */
extern uint8_t g_menu_picture_state; /* 0x00137205 */
extern ef_addr32 g_text_style_bitmap; /* 0x001378dd */
extern uint8_t g_window_outer_frame_colour; /* 0x00137945 */
extern uint8_t g_window_inner_frame_colour; /* 0x00137947 */
extern uint8_t g_window_upper_frame_colour; /* 0x0013794a */
extern uint16_t g_record_pool_state_word; /* 0x001379b8 */
extern uint32_t g_stack_pool_remaining; /* 0x00146e20 */
extern uint16_t g_stack_pool_handle_count; /* 0x00146e24 */
extern uint16_t g_stack_pool_handle_bias; /* 0x00146e2c */
extern uint16_t g_renderer_handler_count; /* 0x00146e50 */
extern uint32_t g_texture_coordinate_mask; /* 0x00158f24 */
extern uint16_t g_texture_coordinates_first_u; /* 0x0015997c */
extern int32_t g_texture_left_depth; /* 0x0015b8f4 */
extern int32_t g_texture_right_depth; /* 0x0015b8f8 */
extern uint32_t g_texture_block_start_u; /* 0x0015b904 */
extern uint32_t g_texture_block_start_v; /* 0x0015b908 */
extern int32_t g_texture_current_inverse_depth; /* 0x0015b90c */
extern int32_t g_texture_right_inverse_depth; /* 0x0015b910 */
extern int32_t g_texture_inverse_depth_step; /* 0x0015b914 */
extern uint32_t g_texture_span_pixel_count; /* 0x0015b918 */
extern ef_addr32 g_texture_blend_table; /* 0x0015b91c */
extern int32_t g_texture_span_blocks; /* 0x0015b920 */
extern uint8_t g_texture_atlas_bias; /* 0x0015b960 */
extern uint8_t g_view_marker_enabled; /* 0x0015bb5f */
extern uint8_t g_serial_parity_index; /* 0x0015f07d */
extern uint8_t g_serial_fifo_toggle_guard; /* 0x0015f098 */
extern uint8_t g_serial_fifo_mode; /* 0x0015f099 */
extern uint8_t g_serial_fifo_length_index; /* 0x0015f09a */
extern uint8_t g_serial_connection_stage; /* 0x0015f686 */
extern uint8_t g_modem_initialization_choice; /* 0x0015f688 */
extern ef_addr32 g_serial_reply_text; /* 0x0015f68c */
extern uint8_t g_serial_reply_pending; /* 0x0015f695 */
extern int32_t g_script_record_identifier; /* 0x001600a8 */
extern uint32_t g_script_record_page; /* 0x001600bc */
extern ef_addr32 g_break_vector_cleanup; /* 0x0016078c */
extern uint8_t g_stored_error_pending; /* 0x00160795 */
extern uint16_t g_saved_x87_machine_status; /* 0x00160a82 */
extern uint32_t g_heap_growth_enabled; /* 0x0017e5dc */
extern uint16_t g_saved_x87_vector_selector; /* 0x0017ee34 */
extern uint32_t g_saved_x87_vector_offset; /* 0x0017ee36 */
extern uint8_t g_x87_vector_number; /* 0x0017f05c */
extern uint8_t g_x87_delivery_mode; /* 0x0017f05f */
extern uint32_t g_x32_dos_registers[6]; /* 0x00196148 */
extern uint16_t g_x32_dos_segments[6]; /* 0x00196164 */
extern uint8_t g_cockpit_mode_initialized; /* 0x00197252 */
extern uint8_t g_player_leads_flight; /* 0x00197253 */
extern uint16_t g_runtime_input_word_a; /* 0x00197696 */
extern uint32_t g_runtime_previous_tick; /* 0x00197c10 */
extern int16_t g_runtime_residual_x; /* 0x00197c24 */
extern int16_t g_runtime_residual_y; /* 0x00197c26 */
extern int16_t g_hit_x; /* 0x00197c2a */
extern int16_t g_hit_z; /* 0x00197c2c */
extern int16_t g_tactical_full_picture; /* 0x00198438 */
extern uint16_t g_scroll_text_queue_count; /* 0x0019b114 */
extern uint8_t g_radar_zoom; /* 0x0019b117 */
extern uint8_t g_autopilot_adjust_axis; /* 0x0019b119 */
extern ef_addr32 g_network_loop_widget; /* 0x0019f320 */
extern ef_addr32 g_credits_text_buffer; /* 0x0019f36c */
extern uint8_t g_session_shutdown_requested; /* 0x0019f59c */
extern int32_t g_scenery_name_count; /* 0x001a2e74 */
extern ef_addr32 g_scenery_name_table; /* 0x001a2e78 */
extern double g_autopilot_target_z; /* 0x001a30f0 */
extern uint8_t g_level_attitude_command; /* 0x001a3637 */
extern uint8_t g_autopilot_engaged; /* 0x001a363b */
extern uint8_t g_unit_event_cooldown_active; /* 0x001a5228 */
extern uint16_t g_scene_latch_a; /* 0x001a6630 */
extern uint32_t g_cockpit_range_squared; /* 0x001a7d10 */
extern uint32_t g_cockpit_range; /* 0x001a7d24 */
extern int16_t g_radar_altitude_filter; /* 0x001a81be */
extern uint8_t g_radar_surface_mode; /* 0x001a81e2 */
extern uint8_t g_radar_priority_mode; /* 0x001a81e4 */
extern uint8_t g_ecm_enabled; /* 0x001a81e5 */
extern uint8_t g_cockpit_range_toggle_enabled; /* 0x001a81e6 */
extern int16_t g_shown_target_unit; /* 0x001a8236 */
extern int16_t g_nearest_tanker_unit; /* 0x001a8242 */
extern int32_t g_palette_last_position; /* 0x001f88e0 */
extern uint32_t g_palette_selected_bank; /* 0x001f88e4 */
extern uint16_t g_palette_in_cloud; /* 0x001f88e8 */
extern int16_t g_cloud_marker_ticks; /* 0x001f88ec */
extern uint32_t g_scenery_name_slot; /* 0x001f8e98 */
extern uint32_t g_scenery_stream_slot; /* 0x001f8ea0 */
extern uint8_t g_low_value_warning_latched; /* 0x001f9099 */
extern uint8_t g_unit_warning_latched; /* 0x001f909a */
extern int16_t g_flash_world_x; /* 0x001fcae0 */
extern int16_t g_flash_world_z; /* 0x001fcae4 */
extern uint8_t g_tactical_awacs_by_side[]; /* 0x001fcc63 */
extern uint8_t g_tactical_jstars_by_side[]; /* 0x001fcc66 */
extern int16_t g_ground_loss_history[3][20]; /* 0x0040cd80 */
extern int16_t g_total_loss_history[3][20]; /* 0x0040cdf8 */
extern uint16_t g_units_left[4][3]; /* 0x0040ce70 */
extern int16_t g_area_loss_history[3][20]; /* 0x0040ce88 */
extern int16_t g_plane_loss_history[3][20]; /* 0x0040cf00 */
extern uint16_t g_units_before[4][3]; /* 0x0040cf78 */
extern uint16_t g_lost_air_defences[]; /* 0x0040cf90 */
extern uint16_t g_lost_transporters[]; /* 0x0040cf96 */
extern uint16_t g_lost_tanks[]; /* 0x0040cf9c */
extern uint16_t g_lost_supply_ships[]; /* 0x0040cfa2 */
extern uint16_t g_lost_carriers[]; /* 0x0040cfa8 */
extern uint16_t g_lost_battleships[]; /* 0x0040cfae */
extern uint16_t g_lost_fighters[]; /* 0x0040cfb4 */
extern uint16_t g_lost_bombers[]; /* 0x0040cfba */
extern uint16_t g_lost_transport_planes[]; /* 0x0040cfc0 */
extern uint16_t g_lost_helicopters[]; /* 0x0040cfc6 */
extern uint16_t g_lost_tankers[]; /* 0x0040cfcc */
extern uint16_t g_lost_awacs[]; /* 0x0040cfd2 */
extern int16_t g_ground_history_count; /* 0x0040d026 */
extern int16_t g_plane_history_count; /* 0x0040d02c */
extern int16_t g_area_history_count; /* 0x0040d02e */
extern uint16_t g_losses_by_kind[3][4]; /* 0x0040d00e */
extern uint16_t g_destroyed_ewr_sites[]; /* 0x0040cfde */
extern uint16_t g_destroyed_choke_points[]; /* 0x0040cfe4 */
extern uint16_t g_destroyed_political_sites[]; /* 0x0040cfea */
extern uint16_t g_destroyed_oil_rigs[]; /* 0x0040cff0 */
extern uint16_t g_destroyed_airfields[]; /* 0x0040cff6 */
extern uint16_t g_destroyed_ports[]; /* 0x0040cffc */
extern uint16_t g_destroyed_dams[]; /* 0x0040d002 */
extern uint16_t g_loss_totals[3]; /* 0x0040d008 */
extern int16_t g_loss_side; /* 0x0040d028 */
extern uint32_t g_localized_default_prefix_length; /* 0x0040d1e0 */
extern int32_t g_page_view_world[3]; /* 0x00417154 */
extern uint32_t g_page_record_world_origin[3]; /* 0x00417164 */
extern ef_addr32 g_page_name_identifiers; /* 0x00417170 */
extern ef_addr32 g_page_name_pointers; /* 0x00417180 */
extern uint32_t g_page_name_count; /* 0x00417184 */
extern uint16_t g_page_record_adjusted_rotation[3]; /* 0x00417188 */
extern int16_t g_page_record_rotation[3]; /* 0x0041718e */
extern uint16_t g_page_point_word_offsets[3]; /* 0x00417194 */
extern int16_t g_page_record_visibility_gate; /* 0x00417196 */
extern uint16_t g_page_point_work_coordinates[3]; /* 0x00417224 */
extern ef_addr32 g_menu_animation_option0; /* 0x00417250 */
extern ef_addr32 g_parser_option_buffers[10]; /* 0x00417250 */
extern uint32_t g_remembered_clock; /* 0x0041915c */
extern ef_addr32 g_script_pending_branch; /* 0x004191ec */
extern uint32_t g_parser_state_419214; /* 0x00419214 */
extern uint16_t g_scrolling_text_total_characters; /* 0x004194ae */
extern uint16_t g_scrolling_text_left; /* 0x004194b2 */
extern uint16_t g_scrolling_text_top; /* 0x004194b6 */
extern int16_t g_scrolling_text_line_count; /* 0x004194b8 */
extern uint16_t g_scrolling_text_tick_remainder; /* 0x004194ba */
extern int16_t g_parser_variable_count; /* 0x004194c4 */
extern uint32_t g_ui_state_dword_41ecd0; /* 0x0041ecd0 */
extern uint16_t g_gui_windows_defined; /* 0x0041eeb6 */
extern int16_t g_gui_drag_start_y; /* 0x0041eec0 */
extern uint16_t g_pointer_motion_level; /* 0x0041eec2 */
extern uint16_t g_cursor_height; /* 0x0041eec8 */
extern uint16_t g_gui_entries_defined; /* 0x0041eece */
extern uint16_t g_gui_entries_counted; /* 0x0041eed0 */
extern uint16_t g_cursor_index; /* 0x0041eedc */
extern ef_gui_pointer g_gui_pointer; /* 0x0041f284 */
extern ef_gui_icon g_gui_icon_defaults; /* 0x0041ec28 */
extern ef_gui_icon g_gui_icon_template; /* 0x0041ecd8 */
extern uint16_t g_open_menus[16]; /* 0x0041ed84 */
extern uint8_t g_gui_menu_open; /* 0x0041f2e0 */
extern ef_addr32 g_help_shown; /* 0x0041ed7c */
extern int32_t g_view_minimum_plane_distance; /* 0x004208a8 */
extern int32_t g_render_clip_max_y; /* 0x004208b4 */
extern int32_t g_render_clip_max_x; /* 0x004208b8 */
extern int32_t g_render_clip_min_x; /* 0x004208bc */
extern int32_t g_render_clip_min_y; /* 0x004208c0 */
extern ef_addr32 g_video_callback; /* 0x00420950 */
extern uint8_t g_darkside_fade_enabled; /* 0x00425c88 */
extern int16_t g_scrolling_text_visible_characters; /* 0x00425fa6 */
extern uint32_t g_selected_network_service; /* 0x00428cf0 */
extern int32_t g_network_service_count; /* 0x00428cf4 */
extern int32_t g_directplay_row_count; /* 0x00429210 */
extern double g_left_engine_output; /* 0x00432800 */
extern double g_right_engine_output; /* 0x00432810 */
extern uint8_t g_model_airbrake_out; /* 0x00433991 */
extern uint32_t g_rotation_matrix[9]; /* 0x00464440 */
extern uint16_t g_data_playback_planar_layout; /* 0x00484464 */
extern uint16_t g_data_playback_fade_applied; /* 0x0048446a */
extern uint32_t g_heap_dos_reservation_size; /* 0x004ddee8 */

extern uint16_t g_current_button; /* 0x00122880 */
extern uint8_t g_frame_paused; /* 0x00122c5d */
extern uint16_t g_demo_script_position; /* 0x00122c7e */
extern uint16_t g_map_marker_labels_shown; /* 0x0012656a */
extern uint8_t g_message_visible; /* 0x00126655 */
extern uint16_t g_message_timer; /* 0x00126658 */
extern ef_addr32 g_settings_file_name; /* 0x0012b36c */
extern int16_t g_scene_camera_distance; /* 0x0012db9c */
extern uint8_t g_view_member_index; /* 0x0012dc34 */
extern uint32_t g_overhead_camera_height; /* 0x0012dc84 */
extern uint8_t g_archive_enable_bits; /* 0x00132ab0 */
extern uint32_t g_state_file_handle; /* 0x00132b18 */
extern int16_t g_page_record_chain_head; /* 0x00132b26 */
extern uint16_t g_local_machine_id; /* 0x001357ae */
extern uint16_t g_outgoing_packet_type; /* 0x001357b2 */
extern ef_addr32 g_session_id_list; /* 0x00136b74 */
extern ef_addr32 g_session_id_count_ptr; /* 0x00136b78 */
extern uint16_t g_pending_packet_length; /* 0x00136bd0 */
extern ef_addr32 g_work_frame_a; /* 0x00146e40 */
extern ef_addr32 g_work_frame_b; /* 0x00146e44 */
extern uint32_t g_renderer_shade_mode; /* 0x0015907c */
extern uint8_t g_renderer_colour; /* 0x00159138 */
extern uint32_t g_span_probe_colour; /* 0x00159144 */
extern uint32_t g_polygon_hook; /* 0x00159160 */
extern uint32_t g_object_polygon_hook; /* 0x00159168 */
extern uint32_t g_polygon_span_index; /* 0x0015918c */
extern ef_addr32 g_step_script_cursor; /* 0x0015b628 */
extern int32_t g_picture_row_bytes; /* 0x0015b7cc */
extern uint8_t g_midi_driver_ready; /* 0x0015b968 */
extern uint8_t g_sfx_driver_ready; /* 0x0015bac4 */
extern uint8_t g_video_display_page; /* 0x0015bdd1 */
extern int32_t g_view_scale_x; /* 0x0015bdd4 */
extern int32_t g_view_scale_y; /* 0x0015bdd8 */
extern uint8_t g_cd_subunit; /* 0x0015ee98 */
extern uint8_t g_serial_link_up; /* 0x0015f088 */
extern uint8_t g_serial_receive_state; /* 0x0015f089 */
extern uint8_t g_serial_sync_match; /* 0x0015f08f */
extern uint16_t g_serial_sync_timeout; /* 0x0015f090 */
extern uint8_t g_serial_framed; /* 0x0015f0a2 */
extern uint32_t g_arena_free_bytes; /* 0x0015f758 */
extern uint32_t g_resource_write_handle; /* 0x0015f8f8 */
extern uint32_t g_resource_read_handle; /* 0x0015f8fc */
extern uint16_t g_resource_entry_count; /* 0x0015f900 */
extern uint8_t g_text_parser_mode; /* 0x001600a4 */
extern uint32_t g_gui_script_line; /* 0x00161ea8 */
extern uint32_t g_ail_trace_enabled; /* 0x0017d2c8 */
extern uint32_t g_ail_file_error; /* 0x0017d2d8 */
extern int32_t g_free_vector_slots; /* 0x00196140 */
extern int32_t g_free_request_slots; /* 0x00196144 */
extern uint8_t g_aid_active; /* 0x00196fe8 */
extern uint8_t g_aid_filter; /* 0x00196fe9 */
extern uint8_t g_aid_priority; /* 0x0019707f */
extern uint8_t g_aid_situation; /* 0x00197080 */
extern int32_t g_info_range; /* 0x00197220 */
extern uint16_t g_alt_held; /* 0x00198420 */
extern uint16_t g_control_held; /* 0x00198422 */
extern uint16_t g_shift_held; /* 0x0019843c */
extern int32_t g_steer_offset_x; /* 0x0019b380 */
extern int32_t g_steer_offset_z; /* 0x0019b384 */
extern ef_addr32 g_effect_node_list; /* 0x0019b8c4 */
extern uint32_t g_transfer_clock; /* 0x0019f338 */
extern ef_addr32 g_outgoing_buffer; /* 0x0019f34c */
extern uint32_t g_outgoing_length; /* 0x0019f350 */
extern uint16_t g_expected_packet_type; /* 0x0019f586 */
extern uint16_t g_transfer_counter; /* 0x0019f58e */
extern uint8_t g_packet_received; /* 0x0019f598 */
extern uint8_t g_menu_screen_next_state; /* 0x0019f5a0 */
extern uint8_t g_incoming_transfer_kind; /* 0x0019f5a1 */
extern uint8_t g_outgoing_packet_key; /* 0x0019f5a6 */
extern uint8_t g_menu_screen_state; /* 0x0019f5a7 */
extern uint8_t g_setup_screen_state; /* 0x0019f5a8 */
extern uint8_t g_incoming_transfer_state; /* 0x0019f5a9 */
extern uint8_t g_outgoing_transfer_state; /* 0x0019f5aa */
extern uint8_t g_setup_screen_next_state; /* 0x0019f5ac */
extern uint8_t g_outgoing_transfer_kind; /* 0x0019f5af */
extern uint32_t g_mission_timer; /* 0x001a35ac */
extern uint8_t g_drift_phase; /* 0x001a364e */
extern int16_t g_picked_x; /* 0x001a54fe */
extern int16_t g_picked_y; /* 0x001a5500 */
extern uint16_t g_fired_trigger_count; /* 0x001a5a82 */
extern int16_t g_trigger_count; /* 0x001a5a86 */
extern uint32_t g_drift_ticks; /* 0x001a5b5c */
extern int32_t g_player_speed; /* 0x001a5be4 */
extern uint16_t g_tracked_pair_cursor; /* 0x001a5c18 */
extern ef_addr32 g_notice_list; /* 0x001a7c54 */
extern uint16_t g_rwr_contact_count; /* 0x001a81aa */
extern int16_t g_target_unit_mirror; /* 0x001a8238 */
extern int16_t g_target_unit; /* 0x001a823e */
extern uint16_t g_player_unit; /* 0x001f71ce */
extern uint8_t g_time_skip_running; /* 0x001f9012 */
extern ef_addr32 g_follow_target; /* 0x0020f15c */
extern ef_addr32 g_token_cursor; /* 0x0020f42c */
extern uint16_t g_scene_scan_cursor; /* 0x00211ae2 */
extern uint8_t g_previous_view_mode; /* 0x00214486 */
extern int32_t g_progress_percent; /* 0x0040c11c */
extern int16_t g_tally_history_count; /* 0x0040d02a */
extern ef_addr32 g_unpacked_resource; /* 0x0040d1e8 */
extern ef_addr32 g_archive_first; /* 0x0040d1f0 */
extern ef_addr32 g_archive_second; /* 0x0040d1f4 */
extern uint32_t g_page_text_handler; /* 0x00417178 */
extern ef_addr32 g_current_menu_strip; /* 0x004191f8 */
extern uint16_t g_open_menu_count; /* 0x0041eed6 */
extern ef_addr32 g_step_script_values; /* 0x0041f700 */
extern uint32_t g_picture_file_handle; /* 0x00420944 */
extern uint32_t g_span_pixel_count; /* 0x00420a54 */
extern uint32_t g_midi_sequence; /* 0x00420a64 */
extern uint32_t g_midi_driver; /* 0x00420a6c */
extern uint8_t g_head_tracker_error; /* 0x00420f54 */
extern uint32_t g_cd_int_ebx; /* 0x004260c4 */
extern uint32_t g_cd_int_edx; /* 0x004260c8 */
extern uint32_t g_cd_int_ecx; /* 0x004260cc */
extern uint32_t g_cd_int_eax; /* 0x004260d0 */
extern uint32_t g_resource_write_hook; /* 0x0042922c */
extern uint16_t g_dirty_rect_count; /* 0x00433eac */
extern ef_addr32 g_remote_script_cursor; /* 0x00485924 */
extern ef_addr32 g_remote_script; /* 0x00485928 */
extern uint32_t g_ail_trace_stream; /* 0x004dd620 */

extern int16_t g_autopilot_repeat_ticks; /* 0x00121ece */
extern uint16_t g_button_hover_time; /* 0x00121ed0 */
extern uint8_t g_cockpit_stores_panel; /* 0x00123791 */
extern uint8_t g_mfd2_enabled; /* 0x00123792 */
extern uint8_t g_cockpit_map_panel; /* 0x00123793 */
extern uint8_t g_mfd3_enabled; /* 0x00123794 */
extern uint8_t g_cockpit_radar_panel; /* 0x00123795 */
extern double g_autopilot_waypoint_speed; /* 0x001237a4 */
extern double g_autopilot_selected_heading; /* 0x001237b4 */
extern double g_autopilot_selected_height; /* 0x001237bc */
extern double g_autopilot_heading_speed; /* 0x001237c4 */
extern double g_autopilot_tracking_speed; /* 0x001237cc */
extern double g_autopilot_throttle_speed; /* 0x001237d4 */
extern int32_t g_texture_reciprocal_table_first; /* 0x00159b7c */
extern double g_autopilot_speed; /* 0x001a30f8 */
extern int16_t g_match_group_ids[]; /* 0x001a5280 */
extern int32_t g_radar_scan_far; /* 0x001a7d1c */
extern int32_t g_radar_scan_near; /* 0x001a7d20 */
extern double g_ground_speed; /* 0x00432218 */
extern double g_throttle_demand; /* 0x004327c0 */
extern double g_reheat_level; /* 0x004327f8 */
extern double g_body_force[3]; /* 0x00432a90 */
extern double g_total_mass; /* 0x00433050 */

extern int16_t g_player_mission_group; /* 0x00125835 */
extern uint8_t g_player_mission_flight; /* 0x00125837 */
extern uint8_t g_player_mission_target; /* 0x00125838 */
extern int16_t g_probe_sample_index; /* 0x0020f18e */
extern int16_t g_probe_sample_count; /* 0x0020f190 */
extern int16_t g_probe_trail_index; /* 0x0020f19a */
extern uint16_t g_probe_flight_time; /* 0x0020f19c */
extern uint16_t g_last_ordered_object; /* 0x00121e84 */
extern uint16_t g_overview_flight_code; /* 0x00121e8a */
extern uint16_t g_overview_flight_role; /* 0x00121e90 */
extern uint8_t g_briefing_target_window_open; /* 0x00121e97 */
extern uint8_t g_mission_clock_restart; /* 0x00121ec1 */
extern uint8_t g_mission_quota_reported; /* 0x00121ec2 */
extern uint8_t g_mission_refuelling; /* 0x00121ec3 */
extern uint8_t g_mission_target_reported; /* 0x00121ec4 */
extern uint8_t g_cursor_press_state; /* 0x00122883 */
extern uint16_t g_cursor_display; /* 0x0012288e */
extern int16_t g_ticker_position; /* 0x0012289c */
extern uint8_t g_full_screen_map_latched; /* 0x0012289e */
extern uint8_t g_ticker_repeat; /* 0x001228a0 */
extern int16_t g_ticker_remainder; /* 0x001228a8 */
extern uint32_t g_hat_repeat_count; /* 0x00122dc8 */
extern uint8_t g_stores_glyph_height; /* 0x00123021 */
extern uint8_t g_view_failure; /* 0x00123767 */
extern uint8_t g_left_display_enabled; /* 0x00123790 */
extern uint8_t g_engine_dial_built; /* 0x001237f8 */
extern int16_t g_wave_roll; /* 0x00123806 */
extern int16_t g_wave_shear; /* 0x00123808 */
extern int16_t g_wave_phase; /* 0x0012380a */
extern uint8_t g_rare_frame; /* 0x001251ac */
extern uint8_t g_connection_mode_was_3; /* 0x00125848 */
extern int16_t g_dial_x; /* 0x00125ac6 */
extern int16_t g_dial_y; /* 0x00125ac8 */
extern int16_t g_dial_radius; /* 0x00125aca */
extern uint8_t g_dial_foreground; /* 0x00125acc */
extern uint8_t g_dial_background; /* 0x00125acd */
extern uint8_t g_dial_shape; /* 0x00125ace */
extern int8_t g_dial_texture_slot; /* 0x00125acf */
extern uint8_t g_ring_tables_ready; /* 0x00126350 */
extern int32_t g_track_report_countdown; /* 0x00126358 */
extern uint8_t g_eject_key_presses; /* 0x001264e0 */
extern uint8_t g_mission_decided; /* 0x0012651e */
extern uint32_t g_target_allocations; /* 0x00127b2c */
extern uint8_t g_script_returned; /* 0x00127d00 */
extern uint8_t g_type_stored; /* 0x00127d01 */
extern uint8_t g_world_stored; /* 0x00127d02 */
extern uint8_t g_way_stored; /* 0x00127d03 */
extern uint8_t g_last_position_1_set; /* 0x00127d04 */
extern uint8_t g_last_position_2_set; /* 0x00127d05 */
extern uint8_t g_script_line_peeked; /* 0x00127d30 */
extern uint8_t g_time_skip_allowed; /* 0x00127d9c */
extern uint16_t g_net_read_depth; /* 0x00127dbc */
extern uint32_t g_cockpit_panels_drawn; /* 0x0012813c */
extern uint8_t g_full_map_enabled; /* 0x00128151 */
extern int16_t g_start_fuel; /* 0x00128156 */
extern uint16_t g_last_panel_transition; /* 0x0012816a */
extern int16_t g_contact_blink_timer; /* 0x00128234 */
extern int16_t g_display_origin_x; /* 0x00128236 */
extern int16_t g_display_origin_y; /* 0x00128238 */
extern int16_t g_display_text_origin_x; /* 0x0012823a */
extern int16_t g_display_text_origin_y; /* 0x0012823c */
extern double g_parasite_drag; /* 0x00128484 */
extern double g_lift_demand; /* 0x00128494 */
extern uint16_t g_frame_ticks; /* 0x0012afd4 */
extern int16_t g_mission_list_count; /* 0x0012b056 */
extern uint16_t g_enemy_view_pitch; /* 0x0012b05c */
extern uint16_t g_enemy_view_roll; /* 0x0012b05e */
extern uint32_t g_view_sound_volume; /* 0x0012b07c */
extern int32_t g_rolling_knots; /* 0x0012b084 */
extern uint8_t g_rolling_sound_on; /* 0x0012b088 */
extern uint8_t g_rolling_start_played; /* 0x0012b089 */
extern uint32_t g_view_sound_volume_sent; /* 0x0012b0b8 */
extern uint16_t g_view_sound_throttle_sent; /* 0x0012b0bc */
extern int32_t g_rolling_knots_sent; /* 0x0012b0cc */
extern uint16_t g_trail_speckle_index; /* 0x0012b0fe */
extern int32_t g_gun_range; /* 0x0012bd34 */
extern uint8_t g_missile_warning; /* 0x0012d7aa */
extern uint8_t g_missile_warning_radar; /* 0x0012d7ab */
extern uint8_t g_missile_warning_infrared; /* 0x0012d7ac */
extern int16_t g_flare_stock; /* 0x0012d7ae */
extern int16_t g_chaff_stock; /* 0x0012d7b0 */
extern int16_t g_live_object_cursor; /* 0x0012db6c */
extern int16_t g_view_transition_angle; /* 0x0012dc48 */
extern uint8_t g_view_transition_slot; /* 0x0012dc6e */
extern int16_t g_view_transition_step; /* 0x0012dc70 */
extern uint8_t g_view_transition_active; /* 0x0012dc72 */
extern uint8_t g_view_transition_returning; /* 0x0012dc82 */
extern uint8_t g_view_transition_instant; /* 0x0012dc83 */
extern uint16_t g_lost_target_view_timer; /* 0x0012dcb6 */
extern uint8_t g_page_script_state; /* 0x00132ac3 */
extern uint16_t g_page_script_saved_value; /* 0x00132ac4 */
extern uint16_t g_page_script_saved_page; /* 0x00132ad0 */
extern uint32_t g_page_script_points_hook; /* 0x00132ae4 */
extern uint32_t g_page_script_pair_hook; /* 0x00132ae8 */
extern uint32_t g_page_script_idle_hook; /* 0x00132aec */
extern uint32_t g_serial_control_list; /* 0x00136b6c */
extern uint32_t g_serial_data_list; /* 0x00136b7c */
extern uint16_t g_side_record_turn; /* 0x00137990 */
extern uint16_t g_side_to_move; /* 0x00146e30 */
extern uint32_t g_divide_handler_remove; /* 0x0015906c */
extern uint16_t g_renderer_data_selector; /* 0x00159070 */
extern int16_t g_shape_detail_distance; /* 0x0015912c */
extern uint8_t g_shape_object_flags; /* 0x0015913e */
extern uint32_t g_scene_index_hook; /* 0x0015af8c */
extern uint16_t g_scene_index_base; /* 0x0015af90 */
extern uint8_t g_fade_in_pending; /* 0x0015b5fa */
extern uint32_t g_sprite_colour; /* 0x0015bddc */
extern uint32_t g_sprite_id; /* 0x0015bde0 */
extern uint32_t g_sprite_frame; /* 0x0015bde4 */
extern uint32_t g_sprite_x; /* 0x0015bde8 */
extern uint32_t g_sprite_y; /* 0x0015bdec */
extern uint32_t g_sprite_z; /* 0x0015bdf0 */
extern uint32_t g_sprite_margin; /* 0x0015be0c */
extern uint16_t g_use_data_directory; /* 0x0015ee9a */
extern uint32_t g_serial_settings; /* 0x0015eec0 */
extern uint32_t g_serial_tx_pointer; /* 0x0015ef20 */
extern uint32_t g_serial_tx_left; /* 0x0015ef24 */
extern uint8_t g_serial_tx_active; /* 0x0015ef28 */
extern int8_t g_serial_tx_segment; /* 0x0015ef29 */
extern uint32_t g_serial_tx_saved_crc; /* 0x0015ef2c */
extern uint32_t g_serial_tx_crc; /* 0x0015ef30 */
extern uint32_t g_serial_rx_header; /* 0x0015ef54 */
extern uint32_t g_serial_rx_pointer; /* 0x0015ef58 */
extern int32_t g_serial_rx_left; /* 0x0015ef5c */
extern int8_t g_serial_rx_segment; /* 0x0015ef60 */
extern uint32_t g_serial_rx_sent_crc; /* 0x0015ef64 */
extern uint32_t g_serial_rx_crc; /* 0x0015ef68 */
extern uint32_t g_serial_rx_saved_crc; /* 0x0015ef6c */
extern int8_t g_serial_rx_packet; /* 0x0015eff5 */
extern uint8_t g_serial_sent_index; /* 0x0015f076 */
extern uint8_t g_serial_tx_packet; /* 0x0015f077 */
extern uint32_t g_serial_link_detail; /* 0x0015f080 */
extern uint32_t g_serial_link_event; /* 0x0015f084 */
extern uint16_t g_serial_error_run; /* 0x0015f09c */
extern uint16_t g_serial_tx_sent; /* 0x0015f09e */
extern uint16_t g_serial_line_errors; /* 0x0015f0a0 */
extern uint32_t g_serial_fifo_size; /* 0x0015f0a4 */
extern uint8_t g_serial_discard_count; /* 0x0015f684 */
extern uint8_t g_serial_discarding; /* 0x0015f685 */
extern uint8_t g_serial_control_count; /* 0x0015f697 */
extern uint8_t g_serial_data_count; /* 0x0015f698 */
extern uint32_t g_cpu_signature; /* 0x00161146 */
extern uint8_t g_cpu_family; /* 0x00161156 */
extern uint8_t g_cpu_model; /* 0x00161157 */
extern uint8_t g_cpu_stepping; /* 0x00161158 */
extern uint8_t g_cpu_has_cpuid; /* 0x00161159 */
extern uint8_t g_cpu_is_intel; /* 0x0016115b */
extern int32_t g_clip_x_min; /* 0x0017cfb0 */
extern int32_t g_clip_x_max; /* 0x0017cfb4 */
extern int32_t g_clip_y_max; /* 0x0017cfb8 */
extern int32_t g_clip_y_min; /* 0x0017cfbc */
extern uint32_t g_tracker_verbose; /* 0x0017d364 */
extern int16_t g_aid_banner_countdown; /* 0x00196fea */
extern uint8_t g_aid_rule_set; /* 0x00197085 */
extern uint8_t g_aid_rule_row; /* 0x00197086 */
extern uint8_t g_aid_alternative_set; /* 0x00197087 */
extern uint8_t g_aid_rule; /* 0x00197088 */
extern uint32_t g_info_speed; /* 0x001971b0 */
extern int32_t g_waypoint_time; /* 0x0019721c */
extern uint32_t g_info_heading_degrees; /* 0x00197224 */
extern uint32_t g_waypoint_distance; /* 0x0019722c */
extern uint32_t g_info_height; /* 0x0019723c */
extern uint8_t g_tactical_overlay_enabled; /* 0x00197257 */
extern uint8_t g_info_category; /* 0x00197258 */
extern int16_t g_airbase_owner_limit; /* 0x001972e4 */
extern uint16_t g_target_window_text; /* 0x0019768a */
extern int32_t g_mission_decided_at; /* 0x00197c20 */
extern uint8_t g_hit_was_unguided; /* 0x00197c2f */
extern uint16_t g_goal_start_hours; /* 0x00197c30 */
extern int16_t g_goal_start_minutes; /* 0x00197c32 */
extern int16_t g_goal_start_seconds; /* 0x00197c34 */
extern uint16_t g_cursor_drag_x; /* 0x00197c40 */
extern uint16_t g_cursor_drag_y; /* 0x00197c42 */
extern uint16_t g_cursor_drag_button; /* 0x00197c44 */
extern uint8_t g_ticker_ended; /* 0x00197de2 */
extern uint8_t g_joystick_flags; /* 0x00198466 */
extern double g_object_frame_seconds; /* 0x0019af70 */
extern double g_target_closing_speed; /* 0x0019b278 */
extern double g_target_cross_speed; /* 0x0019b280 */
extern double g_target_vertical_speed; /* 0x0019b288 */
extern double g_bearing_range_xy; /* 0x0019b2a8 */
extern double g_bearing_range_yz; /* 0x0019b2b0 */
extern double g_target_axis_offset; /* 0x0019b2c8 */
extern uint16_t g_break_stage_saved_slot; /* 0x0019b2d0 */
extern uint16_t g_attack_stage_saved_slot; /* 0x0019b2d2 */
extern int32_t g_unit_last_distance; /* 0x0019bb50 */
extern int32_t g_flight_capacity; /* 0x0019bb54 */
extern int16_t g_mission_shape_count; /* 0x0019bf74 */
extern int16_t g_general_view_page; /* 0x0019e54b */
extern uint8_t g_key_view_subject_mode; /* 0x0019e555 */
extern uint8_t g_key_view_subject_track; /* 0x0019e556 */
extern uint32_t g_key_view_focus_height; /* 0x0019e582 */
extern int32_t g_formation_target_z; /* 0x001a14fc */
extern int32_t g_formation_target_x; /* 0x001a1500 */
extern uint8_t g_tactical_page_kind; /* 0x001a2de0 */
extern double g_terrain_pitch_limit; /* 0x001a2f28 */
extern int16_t g_substep_clock; /* 0x001a35e6 */
extern uint8_t g_debug_taxi_slot; /* 0x001a3628 */
extern uint8_t g_drag_chute_fitted; /* 0x001a362d */
extern uint8_t g_drag_chute_open; /* 0x001a3631 */
extern uint8_t g_flight_frozen; /* 0x001a363a */
extern uint8_t g_drag_chute_released; /* 0x001a363d */
extern uint8_t g_weapons_armed; /* 0x001a3645 */
extern uint32_t g_picked_range; /* 0x001a5502 */
extern uint32_t g_planner_airbase_node; /* 0x001a5506 */
extern uint32_t g_planner_airbase; /* 0x001a550a */
extern int16_t g_planner_airbase_page; /* 0x001a550e */
extern uint8_t g_planner_target_count; /* 0x001a5541 */
extern int16_t g_planner_assignment_page; /* 0x001a5542 */
extern uint8_t g_planner_target_kind; /* 0x001a559a */
extern uint8_t g_planner_height_zoom; /* 0x001a55a1 */
extern uint32_t g_script_return_value_address; /* 0x001a58a4 */
extern int16_t g_player_plane_index; /* 0x001a5a84 */
extern uint8_t g_complete_kind; /* 0x001a5a90 */
extern uint32_t g_complete_value; /* 0x001a5a91 */
extern uint32_t g_complete_text; /* 0x001a5a95 */
extern uint8_t g_world_theatre; /* 0x001a5a9c */
extern uint8_t g_start_landed; /* 0x001a5a9d */
extern uint8_t g_semaphore_count; /* 0x001a5aa0 */
extern uint8_t g_message_count; /* 0x001a5aa1 */
extern uint16_t g_impact_cursor; /* 0x001a6634 */
extern uint16_t g_tactical_labels_enabled; /* 0x001a6636 */
extern uint8_t g_net_sender; /* 0x001a6668 */
extern uint8_t g_net_stop; /* 0x001a6669 */
extern uint8_t g_message_channel; /* 0x001a666a */
extern int16_t g_sprite_font_id; /* 0x001a6d02 */
extern int32_t g_radar_own_z; /* 0x001a7d14 */
extern int32_t g_radar_own_x; /* 0x001a7d18 */
extern uint16_t g_ranked_top_id; /* 0x001a81ac */
extern int16_t g_ranked_contact_count; /* 0x001a81d6 */
extern uint8_t g_radar_page_mode; /* 0x001a81df */
extern uint8_t g_contact_symbol_size; /* 0x001a81e0 */
extern uint8_t g_radar_jammed; /* 0x001a81e1 */
extern uint8_t g_ranked_contacts_changed; /* 0x001a81e3 */
extern uint32_t g_ground_target_candidate; /* 0x001a8218 */
extern int16_t g_radar_zoom_target; /* 0x001a8240 */
extern uint8_t g_last_panel_mode; /* 0x001a8245 */
extern double g_ai_formation_height; /* 0x001f6f80 */
extern double g_stores_drag; /* 0x001f6fb8 */
extern double g_ai_bank_error; /* 0x001f7090 */
extern double g_ai_height_error; /* 0x001f70a8 */
extern double g_ai_roll_rate_scale; /* 0x001f70b8 */
extern double g_ai_pitch_rate_minimum; /* 0x001f70c8 */
extern double g_leader_bearing; /* 0x001f70d8 */
extern double g_ai_yaw_rate; /* 0x001f7148 */
extern double g_ai_pitch_rate; /* 0x001f7150 */
extern double g_drag_coefficient; /* 0x001f7168 */
extern double g_induced_drag; /* 0x001f7190 */
extern double g_ai_roll_rate; /* 0x001f7198 */
extern int16_t g_cockpit_panel_y; /* 0x001f88f2 */
extern int16_t g_cockpit_panel_x; /* 0x001f88f4 */
extern int16_t g_cockpit_panel_shown_y; /* 0x001f88f8 */
extern uint8_t g_cockpit_panel_settle_frames; /* 0x001f88fc */
extern uint8_t g_skip_screen; /* 0x001f8d58 */
extern uint32_t g_mission_list_cursor; /* 0x001f8f70 */
extern int16_t g_debrief_percent; /* 0x001f8fda */
extern uint32_t g_view_sound_distance; /* 0x001f907c */
extern int32_t g_view_sound_pitch; /* 0x001f9080 */
extern uint32_t g_followed_weapon; /* 0x0020f154 */
extern int16_t g_player_gun_rounds; /* 0x0020f19e */
extern uint32_t g_follow_camera_distance; /* 0x0021433c */
extern uint32_t g_mission_end_timer; /* 0x002143e8 */
extern int32_t g_flyby_camera_y; /* 0x00214440 */
extern int32_t g_flyby_camera_z; /* 0x00214444 */
extern uint16_t g_follow_camera_roll; /* 0x00214468 */
extern uint8_t g_view_transition_enabled; /* 0x00214547 */
extern uint8_t g_view_external; /* 0x0021454a */
extern uint32_t g_last_player_height; /* 0x00214558 */
extern int16_t g_share_nato; /* 0x0040cfd8 */
extern int16_t g_share_neutral; /* 0x0040cfda */
extern int16_t g_share_enemy; /* 0x0040cfdc */
extern uint16_t g_page_script_resume_a; /* 0x00417150 */
extern uint16_t g_page_script_resume_b; /* 0x00417152 */
extern uint32_t g_page_script_last_entry; /* 0x0041722c */
extern uint16_t g_page_script_test_value; /* 0x00417230 */
extern int16_t g_page_script_test_index; /* 0x00417232 */
extern uint32_t g_page_script_last_slot; /* 0x00417234 */
extern int16_t g_page_script_equal_skip; /* 0x00417248 */
extern int16_t g_page_script_unequal_skip; /* 0x0041724a */
extern uint32_t g_flow_list_head; /* 0x004191fc */
extern uint32_t g_gui_clock; /* 0x0041eea4 */
extern uint16_t g_gui_drag_start_x; /* 0x0041eeb2 */
extern uint16_t g_gui_icon_number; /* 0x0041eec6 */
extern uint16_t g_gui_drag_dy; /* 0x0041ef02 */
extern uint16_t g_gui_drag_dx; /* 0x0041ef04 */
extern uint8_t g_gui_placed_in_front; /* 0x0041f2dd */
extern uint32_t g_iff_decode_row; /* 0x0041f3a4 */
extern uint32_t g_iff_header_check; /* 0x0041f3c4 */
extern uint32_t g_iff_close; /* 0x0041f3cc */
extern int32_t g_line_major; /* 0x004208d0 */
extern int32_t g_line_minor; /* 0x004208d4 */
extern int32_t g_line_minor_step; /* 0x004208d8 */
extern int32_t g_line_sign_x; /* 0x004208dc */
extern int32_t g_line_sign_y; /* 0x004208e0 */
extern int32_t g_tile_hit_x; /* 0x004208f0 */
extern int32_t g_tile_hit_y; /* 0x004208f4 */
extern int32_t g_tile_hit_z; /* 0x004208f8 */
extern int32_t g_tile_result_y; /* 0x004208fc */
extern int32_t g_tile_result_z; /* 0x00420900 */
extern int32_t g_tile_result_x; /* 0x0042090c */
extern uint32_t g_render_span_argument; /* 0x00420998 */
extern uint8_t g_attitude_frozen; /* 0x00420a80 */
extern uint32_t g_sfx_driver_handle; /* 0x00420e0c */
extern uint32_t g_level_text_line_start; /* 0x00425af0 */
extern int16_t g_cd_first_track; /* 0x0042611c */
extern int16_t g_cd_track_count; /* 0x00426122 */
extern double g_flight_time; /* 0x00431fd0 */
extern double g_normal_load; /* 0x00432f40 */
extern uint8_t g_flight_model_frozen; /* 0x0043399c */
extern uint8_t g_flight_attitude_mode; /* 0x0043399d */
extern uint32_t g_line_shape_x; /* 0x00464370 */
extern uint32_t g_line_shape_y; /* 0x00464374 */
extern uint32_t g_line_shape_z; /* 0x00464378 */
extern uint8_t g_line_shape_rotation; /* 0x0046437c */
extern uint8_t g_line_colour_a; /* 0x0046437d */
extern uint8_t g_line_colour_b; /* 0x0046437e */
extern uint32_t g_texture_window_base; /* 0x00485fa0 */
extern uint16_t g_texture_window_selector; /* 0x00485fa8 */
extern int32_t g_span_shade_right; /* 0x00485fe0 */
extern int32_t g_span_shade_left; /* 0x00485ff8 */
extern uint32_t g_dig_service_rate; /* 0x004dd7cc */
extern uint32_t g_dig_rate_preference; /* 0x004dd7d0 */
extern int32_t g_dig_buffer_size; /* 0x004dd7d4 */
extern int32_t g_dig_latency; /* 0x004dd7d8 */
extern int32_t g_dig_samples; /* 0x004dd7dc */
extern uint32_t g_dig_use_stereo; /* 0x004dd7e8 */
extern uint32_t g_dig_use_16_bits; /* 0x004dd7ec */
extern int32_t g_xmidi_service_rate; /* 0x004dd7f8 */
extern int32_t g_xmidi_sequences; /* 0x004dd7fc */
extern uint32_t g_xmidi_volume; /* 0x004dd800 */
extern uint32_t g_xmidi_bend_range; /* 0x004dd80c */
extern uint32_t g_xmidi_scan_io; /* 0x004dd810 */
extern uint32_t g_xmidi_channel; /* 0x004ddcb4 */
extern uint32_t g_xmidi_quarter_rate; /* 0x004ddcb8 */
extern uint32_t g_xmidi_status; /* 0x004ddcc0 */
extern uint32_t g_xmidi_event_length; /* 0x004ddcc4 */
extern uint32_t g_xmidi_meta_type; /* 0x004ddcc8 */
extern uint32_t g_xmidi_sequence; /* 0x004ddccc */
extern uint32_t g_xmidi_sequences_left; /* 0x004ddcd8 */
extern uint32_t g_xmidi_stream_ended; /* 0x004ddcdc */

extern uint8_t g_aid_tick_divider; /* 0x00121195 */
extern uint8_t g_tracked_pair_capacity; /* 0x00121e55 */
extern uint32_t g_mission_elapsed_ticks; /* 0x001228a4 */
extern int16_t g_gun_burst_ticks; /* 0x00122c56 */
extern uint16_t g_gamma_overridden; /* 0x00122c78 */
extern uint16_t g_mission_hour; /* 0x0012583c */
extern uint16_t g_mission_minute; /* 0x0012583e */
extern uint16_t g_mission_second; /* 0x00125840 */
extern int16_t g_packet_payload_limit; /* 0x00125900 */
extern uint32_t g_placement_record; /* 0x001264c8 */
extern uint8_t g_external_players_gone; /* 0x001264e1 */
extern int16_t g_proximity_flash_level; /* 0x0012651c */
extern uint8_t g_flight_input_blocked; /* 0x00127d42 */
extern int32_t g_broadcast_ring_index; /* 0x00127db8 */
extern int32_t g_hit_component_index; /* 0x001282e0 */
extern uint8_t g_map_grid_shown; /* 0x0012854a */
extern int16_t g_tile_window_size; /* 0x0012afd6 */
extern uint16_t g_local_hour_offset; /* 0x0012b054 */
extern int16_t g_next_trigger_index; /* 0x0012b360 */
extern uint32_t g_effect_list; /* 0x0012db5c */
extern uint32_t g_temporary_directory; /* 0x00132aa8 */
extern uint16_t g_setup_shape_page; /* 0x00132ad2 */
extern uint32_t g_page_relation_hook; /* 0x00132ae0 */
extern uint16_t g_next_resource_slot; /* 0x00132b10 */
extern uint8_t g_state_file_mode; /* 0x00132b1c */
extern uint16_t g_packet_size_limit; /* 0x001357ac */
extern uint16_t g_session_entry_limit; /* 0x001357b4 */
extern uint8_t g_session_discovered; /* 0x001357c9 */
extern uint16_t g_clock_sample_count; /* 0x001357da */
extern int32_t g_clock_sample_sum; /* 0x001357ec */
extern uint32_t g_packets_sent; /* 0x00135820 */
extern uint32_t g_bytes_received; /* 0x00135824 */
extern uint32_t g_packets_failed; /* 0x00135828 */
extern uint32_t g_packets_sent_this_cycle; /* 0x00135830 */
extern uint32_t g_cycle_send_size; /* 0x00135834 */
extern uint32_t g_cycle_receive_size; /* 0x00135838 */
extern uint32_t g_comms_shutdown_hook; /* 0x00136ba4 */
extern uint32_t g_comms_start_hook; /* 0x00136ba8 */
extern uint32_t g_comms_stop_hook; /* 0x00136bac */
extern uint32_t g_comms_send_hook; /* 0x00136bbc */
extern uint32_t g_comms_poll_hook; /* 0x00136bc0 */
extern uint8_t g_comms_device_started; /* 0x00136bc8 */
extern uint8_t g_data_on_cd; /* 0x00137206 */
extern uint32_t g_ui_pool_base; /* 0x0013726c */
extern uint32_t g_ui_pool_cursor; /* 0x00137270 */
extern uint32_t g_ui_pool_end; /* 0x00137274 */
extern uint32_t g_renderer_pitch; /* 0x001590a8 */
extern uint32_t g_renderer_heading; /* 0x001590ac */
extern uint32_t g_renderer_roll; /* 0x001590b0 */
extern uint8_t g_source_colour; /* 0x0015913c */
extern uint8_t g_colour_offset; /* 0x00159140 */
extern uint8_t g_input_service_state; /* 0x0015b72e */
extern uint8_t g_joystick_axes_present; /* 0x0015bac0 */
extern uint16_t g_pointer_width; /* 0x0015ee88 */
extern uint16_t g_pointer_height; /* 0x0015ee8a */
extern uint32_t g_pointer_saved_pixels; /* 0x0015ee90 */
extern int16_t g_pointer_saved_x; /* 0x0015ee94 */
extern int16_t g_pointer_saved_y; /* 0x0015ee96 */
extern uint8_t g_cd_available; /* 0x0015ee99 */
extern uint32_t g_serial_line_status_port; /* 0x0015ef34 */
extern uint8_t g_modem_hangup_running; /* 0x0015f4fc */
extern uint32_t g_arena_cursor; /* 0x0015f754 */
extern uint32_t g_arena_base; /* 0x0015f75c */
extern uint32_t g_arena_size; /* 0x0015f760 */
extern uint32_t g_arena_live_bytes; /* 0x0015f764 */
extern uint32_t g_arena_taken_bytes; /* 0x0015f768 */
extern uint16_t g_overlay_polygon_count; /* 0x001616e8 */
extern int16_t g_overlay_colour; /* 0x00161e1c */
extern uint32_t g_colour_table_base; /* 0x00164608 */
extern uint32_t g_heap_rover; /* 0x00164650 */
extern uint32_t g_heap_largest_before_rover; /* 0x00164654 */
extern uint8_t g_projection_shift_x; /* 0x00164660 */
extern uint8_t g_projection_shift_y; /* 0x00164664 */
extern uint32_t g_mission_message_text; /* 0x00197228 */
extern uint32_t g_pilot_records; /* 0x00197668 */
extern uint8_t g_gun_trigger_frames; /* 0x00198463 */
extern uint32_t g_chain_free_list; /* 0x0019b8cc */
extern uint8_t g_round_finish_pending; /* 0x0019bc02 */
extern uint32_t g_transfer_retry_delay; /* 0x0019f328 */
extern uint32_t g_incoming_bytes_done; /* 0x0019f32c */
extern uint32_t g_incoming_file_name; /* 0x0019f330 */
extern uint32_t g_session_page_clock; /* 0x0019f334 */
extern uint32_t g_incoming_block_size; /* 0x0019f33c */
extern uint32_t g_received_settings; /* 0x0019f340 */
extern uint32_t g_incoming_total_size; /* 0x0019f344 */
extern uint32_t g_incoming_buffer; /* 0x0019f354 */
extern uint32_t g_briefing_file_handle; /* 0x0019f364 */
extern uint16_t g_fragments_received; /* 0x0019f584 */
extern uint16_t g_fragments_expected; /* 0x0019f588 */
extern uint16_t g_incoming_settings_size; /* 0x0019f58a */
extern uint16_t g_incoming_block_number; /* 0x0019f592 */
extern uint16_t g_outgoing_block_number; /* 0x0019f594 */
extern uint16_t g_transfer_announce_count; /* 0x0019f596 */
extern uint8_t g_transfer_block_complete; /* 0x0019f59f */
extern uint8_t g_transfer_last_block; /* 0x0019f5a5 */
extern uint8_t g_unit_slot_count; /* 0x001a1864 */
extern uint32_t g_placement_shape_name; /* 0x001a2e80 */
extern int16_t g_placement_page; /* 0x001a2ea2 */
extern uint16_t g_placement_angle; /* 0x001a2ea4 */
extern uint8_t g_planner_tasks_shown; /* 0x001a553a */
extern uint8_t g_planner_flags_mode; /* 0x001a559e */
extern uint8_t g_route_point_count; /* 0x001a55a0 */
extern uint16_t g_tracked_pair_refresh_index; /* 0x001a5c1a */
extern uint16_t g_next_ground_site; /* 0x001a5c1c */
extern uint16_t g_player_slot_mask; /* 0x001a662e */
extern int32_t g_nearest_feature_distance; /* 0x001a6b00 */
extern int16_t g_feature_scan_index; /* 0x001a6ccc */
extern int16_t g_nearest_feature_index; /* 0x001a6cce */
extern uint8_t g_tactical_outline_mode; /* 0x001a6d1c */
extern uint32_t g_notice_free_list; /* 0x001a7c58 */
extern int16_t g_notice_count; /* 0x001a81b2 */
extern uint16_t g_hostile_contact_count; /* 0x001a81ce */
extern uint8_t g_target_changed_by_key; /* 0x001a8246 */
extern double g_pursuit_turn_rate; /* 0x001f7058 */
extern uint32_t g_marked_objects; /* 0x001f8900 */
extern uint16_t g_marked_object_count; /* 0x001f891c */
extern int16_t g_marked_objects_page; /* 0x001f891e */
extern int16_t g_hint_message_ticks; /* 0x001f8d52 */
extern uint32_t g_queued_messages; /* 0x001fcc50 */
extern uint16_t g_queued_message_count; /* 0x001fcc54 */
extern int16_t g_event_ring_index; /* 0x002119f0 */
extern uint16_t g_next_scene_node; /* 0x00211ade */
extern uint16_t g_scene_camera_pending; /* 0x002144a2 */
extern int16_t g_view_message_ticks; /* 0x002144b2 */
extern uint32_t g_pool_bytes_free; /* 0x00408580 */
extern uint16_t g_progress_strip_y; /* 0x0040cd72 */
extern uint16_t g_progress_strip_x; /* 0x0040cd74 */
extern uint32_t g_unpacked_read_end; /* 0x0040d1e4 */
extern uint32_t g_unpacked_read_cursor; /* 0x0040d1ec */
extern uint32_t g_script_branch_target; /* 0x004191d4 */
extern uint8_t g_script_branch_countdown; /* 0x0041955f */
extern uint32_t g_ui_pool_size; /* 0x0041ecd4 */
extern uint16_t g_gui_include_count; /* 0x0041eec4 */
extern uint16_t g_status_text_pending; /* 0x0041eed2 */
extern uint32_t g_world_remap_table; /* 0x0041f3d4 */
extern uint16_t g_key_queue_count; /* 0x0041f830 */
extern uint8_t g_key_prefix_countdown; /* 0x0041f832 */
extern uint32_t g_planar_sprite_width; /* 0x004201a0 */
extern uint32_t g_planar_sprite_height; /* 0x004201a4 */
extern uint32_t g_mouse_int_ebx; /* 0x004201c0 */
extern uint32_t g_mouse_int_eax; /* 0x004201cc */
extern uint32_t g_picture_bytes_written; /* 0x00420940 */
extern uint32_t g_drawn_object_count; /* 0x004209c0 */
extern uint32_t g_visible_object_count; /* 0x004209c4 */
extern uint32_t g_render_object_count; /* 0x004209c8 */
extern uint32_t g_cd_request_header; /* 0x00426098 */
extern uint32_t g_cd_transfer_block; /* 0x004260a4 */
extern uint32_t g_cd_control_block; /* 0x004260b0 */
extern int16_t g_cd_drive_number; /* 0x00426120 */
extern uint16_t g_cd_drive_count; /* 0x00426128 */
extern uint16_t g_cd_first_drive; /* 0x0042612a */
extern uint8_t g_cd_audio_playing; /* 0x00426147 */
extern uint32_t g_resource_string_ids; /* 0x00429224 */
extern uint32_t g_resource_strings; /* 0x00429228 */
extern uint32_t g_dirty_rect_index; /* 0x00433ea0 */
extern uint8_t g_dirty_rect_added; /* 0x00433eae */
extern uint32_t g_open_stream_list; /* 0x00485f9c */
extern int32_t g_arc_depth; /* 0x00485fb0 */
extern uint32_t g_ail_trace_mode; /* 0x004dd634 */
extern int32_t g_view_rotation_q15[9]; /* 0x0015ffda */

/* The player's flight model. */
extern double g_autopilot_target_x; /* 0x001a30e0, position the autopilot flies to */
extern double g_autopilot_target_y; /* 0x001a30e8 */
extern double g_tanker_distance; /* 0x001a3130, distance to the tanker in cockpit mode 6 */
extern double g_autopilot_heading; /* 0x001a3138, commanded heading, radians */
extern uint8_t g_model_unused_switch_3; /* 0x00433999, set with the model, never read */
extern uint8_t g_surface_loads_enabled; /* 0x00433985, the force comes from the five lifting surfaces instead of the coefficients */
extern uint8_t g_model_unused_switch_2; /* 0x00433984, set with the model, never read */
extern uint8_t g_model_unused_switch_1; /* 0x00433982, set with the model, never read */
extern double g_player_position[3]; /* 0x001a3020, world position in metres, z down */
extern ef_flight_output g_flight_output; /* 0x004330d9, state of the flight model for the game */
extern ef_flight_start g_flight_start; /* 0x004332c8, start of a flight for the flight model */
extern ef_flight_input g_flight_input; /* 0x00433840, controls and surroundings for the flight model */
extern double g_player_velocity[3]; /* 0x001a2f30, velocity in world axes, metres per second, z down */
extern double g_player_acceleration[3]; /* 0x001a2f58, acceleration in body axes */
extern double g_player_equivalent_airspeed; /* 0x001a30d8, airspeed at sea level density with the same dynamic pressure */
extern double g_player_flap_angle; /* 0x001a3038, flap angle shown on the aircraft, radians */
extern double g_player_elevator_angle; /* 0x001a3050, elevator angle shown on the aircraft, radians */
extern double g_player_aileron_angle; /* 0x001a3000, aileron angle shown on the aircraft, radians */
extern double g_player_rudder_angle; /* 0x001a3060, rudder angle shown on the aircraft, radians */
extern uint8_t g_player_nose_wheel_angle; /* 0x001a362b, steering angle of the nose wheel cut to an integer, never read */
extern double g_player_nose_strut; /* 0x001a3088, how far the nose wheel is pressed in */
extern double g_player_left_strut; /* 0x001a3090, how far the left wheel is pressed in */
extern double g_player_right_strut; /* 0x001a3098, how far the right wheel is pressed in */
extern double g_player_heading_copy_1; /* 0x001a3070, copy of the heading, never read */
extern double g_player_heading_copy_2; /* 0x001a3080, copy of the heading, never read */
extern double g_player_roll_copy; /* 0x001a3058, bank for the flight model page */
extern double g_player_pitch_copy; /* 0x001a3010, pitch for the flight model page */
extern double g_player_angle_of_attack; /* 0x001a2ef0, angle of attack in radians */
extern double g_player_body_rates[3]; /* 0x001a2f10, roll, pitch and yaw rate, radians per second */
extern double g_player_fuel_flow; /* 0x001a3068, fuel used per second */
extern double g_player_airbrake_position; /* 0x001a2fc0, airbrake position 0..1 */
extern uint8_t g_player_hook_down; /* 0x001a3630, arrestor hook is down in the flight model, never read */
extern uint8_t g_player_cable_present; /* 0x001a362f, an arrestor cable is in reach; nothing sets it */
extern uint8_t g_level_wings_command; /* 0x001a3642, set in cockpit mode 2, asks the flight model to cancel the roll */
extern double g_player_attitude_00; /* 0x001a2f80, body to world matrix, row 0, column 0 */
extern double g_player_attitude_01; /* 0x001a2f78, body to world matrix, row 0, column 1 */
extern double g_player_attitude_02; /* 0x001a2f88, body to world matrix, row 0, column 2 */
extern double g_player_attitude_10; /* 0x001a2f90, body to world matrix, row 1, column 0 */
extern double g_player_attitude_11; /* 0x001a2ec8, body to world matrix, row 1, column 1 */
extern double g_player_attitude_12; /* 0x001a2ed0, body to world matrix, row 1, column 2 */
extern double g_player_attitude_20; /* 0x001a2f50, body to world matrix, row 2, column 0 */
extern double g_player_attitude_21; /* 0x001a2f48, body to world matrix, row 2, column 1 */
extern double g_player_attitude_22; /* 0x001a2f70, body to world matrix, row 2, column 2 */
extern double g_player_external_force[3]; /* 0x001a2ed8, force from hits and recoil, given to the flight model */
extern double g_player_external_moment[3]; /* 0x001a2ef8, moment from hits and recoil, given to the flight model */
extern double g_player_flap_demand; /* 0x00126534, flap position 0..1 for the flight model; always 0 */
extern double g_player_elevator_trim; /* 0x0012653c, elevator trim for the flight model; always 0 */
extern double g_wind[3]; /* 0x001a3118, wind in world axes, metres per second */
extern double g_player_unused_inputs[3]; /* 0x001a2eb0, always 0, copied to the flight model */
extern double g_player_store_mass; /* 0x001a30b0, mass of the stores in kilograms */
extern double g_player_store_drag; /* 0x001a3018, drag coefficient of the stores */
extern uint8_t g_unused_flight_option_1; /* 0x001a3643, copied to the flight model, never read there */
extern uint8_t g_unused_flight_option_2; /* 0x001a3633, copied to the flight model, never read there */
extern uint8_t g_unused_flight_option_3; /* 0x001a3635, copied to the start record, never read */
extern uint8_t g_player_probe_out; /* 0x001a362c, the refuelling probe is out */
extern uint8_t g_model_realism_option_6; /* 0x0015fa84, never read */
extern uint8_t g_wet_runway; /* 0x0015fa85, less wheel grip */
extern uint8_t g_model_unused_option_1; /* 0x0015fa86, never read */
extern uint8_t g_model_unused_option_2; /* 0x0015fa87, never read */
extern uint8_t g_model_gear_damage; /* 0x0015fa88, never read */
extern uint8_t g_model_realism_option_3; /* 0x0015fa89, never read */
extern double g_model_unused_input_1; /* 0x00432020, never read */
extern double g_model_unused_input_2; /* 0x00432018, never read */
extern double g_model_unused_input_3; /* 0x00432050, never read */
extern double g_model_unused_control; /* 0x004329f0, cleared with the controls, never read */
extern uint8_t g_model_linked_session; /* 0x0043397a, wheels keep almost no side grip */
extern uint8_t g_model_base_contact_blocked; /* 0x0043397b, wheels keep almost no side grip */
extern uint8_t g_catapult_engaged; /* 0x00433988, catapult push with both engines at 0.6 throttle; nothing sets it */
extern uint8_t g_model_brakes_set; /* 0x0043398b, brakes set by the player */
extern uint8_t g_model_unused_flag; /* 0x0043399b, never read */
extern double g_nose_strut_travel; /* 0x00433359, how far the nose wheel is pressed in */
extern double g_left_strut_travel; /* 0x004333aa, how far the left wheel is pressed in; always 0 */
extern double g_right_strut_travel; /* 0x004333fb, how far the right wheel is pressed in; always 0 */
extern uint8_t g_player_airbrake_out; /* 0x001a3632, airbrake switch */
extern uint8_t g_player_airbrake_fitted; /* 0x001a3629, the aircraft has an airbrake */
extern double g_target_speed; /* 0x00432198, speed the autothrottle holds */
extern double g_wind_velocity[3]; /* 0x00432028, wind in world axes, metres per second */
extern double g_steep_precession_rate; /* 0x00432190, rate of g_steep_precession_angle */
extern double g_steep_tilt_rate; /* 0x004321a0, rate of g_steep_tilt_angle */
extern double g_steep_spin_rate; /* 0x004321e0, rate of g_steep_spin_angle */
extern double g_steep_spin_angle; /* 0x004321f0, last of the three angles used while the nose is steep */
extern double g_track_angle; /* 0x00432208, direction of the horizontal velocity, radians */
extern double g_equivalent_airspeed; /* 0x00432210, airspeed at sea level density with the same dynamic pressure */
extern double g_steep_precession_angle; /* 0x00432220, first of the three angles used while the nose is steep */
extern double g_heading_angle; /* 0x00432230, heading in radians */
extern double g_horizontal_speed; /* 0x00432238, length of the horizontal velocity */
extern double g_ground_height; /* 0x00432240, height of the ground below the aircraft, z down */
extern double g_pitch_angle_rate; /* 0x00432250, rate of the pitch angle */
extern double g_pilot_roll_arm; /* 0x00432268, arm of the roll rate term in the normal load */
extern double g_altitude_km; /* 0x00432270, altitude in kilometres, not below 0 */
extern double g_heading_angle_rate; /* 0x00432280, rate of the heading */
extern double g_steep_tilt_angle; /* 0x00432288, angle between the body z axis and the vertical */
extern double g_roll_angle_copy; /* 0x00432290, roll angle at the start of the step */
extern double g_roll_angle_rate; /* 0x004322a0, rate of the roll angle */
extern double g_flight_velocity[3]; /* 0x004322a8, velocity in world axes, metres per second, z down */
extern double g_body_velocity[3]; /* 0x004322e8, velocity over the ground in body axes */
extern double g_cable_stretch_z; /* 0x00432350, z of the hook from the anchor */
extern double g_world_acceleration[3]; /* 0x00432360, g_world_force over the mass */
extern double g_body_acceleration[3]; /* 0x00432378, g_body_force over the mass */
extern double g_stall_alpha; /* 0x00432390, angle of attack at the maximum lift coefficient */
extern double g_roll_acceleration; /* 0x00432398, roll moment over the inertia */
extern double g_pitch_acceleration; /* 0x004323a0, pitch moment over the inertia */
extern double g_yaw_acceleration; /* 0x004323a8, yaw moment over the inertia */
extern double g_cable_body_pull[3]; /* 0x004323b8, pull of the cable in body axes */
extern double g_nose_wheel_angle_max; /* 0x004323d0, full steering angle of the nose wheel */
extern double g_cable_anchor[3]; /* 0x004323d8, world position where the hook caught the cable */
extern double g_cable_length; /* 0x004323f0, distance of the hook from the anchor */
extern double g_hook_world_offset[3]; /* 0x00432400, arrestor hook from the aircraft in world axes */
extern double g_cable_stretch[2]; /* 0x00432420, x and y of the hook from the anchor */
extern double g_hook_position[3]; /* 0x00432438, arrestor hook in body axes */
extern double g_nose_wheel_angle; /* 0x00432460, steering angle of the nose wheel */
extern double g_cable_stiffness; /* 0x00432480, pull of the cable per speed */
extern double g_cable_moment[3]; /* 0x00432488, moment of the cable pull */
extern double g_cable_pull[3]; /* 0x004324a0, pull of the cable in world axes */
extern double g_wheel_springs[3]; /* 0x004324d0, spring rate of each strut */
extern double g_wheel_side_force; /* 0x004324f8, force across the wheel */
extern double g_wheel_dampers[3]; /* 0x00432530, damper rate of each strut */
extern double g_model_left_brake; /* 0x00432568, left wheel brake from the inputs */
extern double g_model_right_brake; /* 0x00432590, right wheel brake from the inputs */
extern double g_wheel_damper; /* 0x00432598, damper rate of the wheel being worked on */
extern double g_wheel_spring; /* 0x004325a0, spring rate of the wheel being worked on */
extern double g_wheel_world_point[3]; /* 0x00432660, wheel position in world axes */
extern double g_wheel_body_point[3]; /* 0x00432678, wheel position in body axes */
extern double g_wet_friction_factor; /* 0x00432698, friction share left on a wet runway */
extern double g_wheel_grip; /* 0x004326a8, friction coefficient along the wheel */
extern double g_wheel_side_grip; /* 0x004326d8, friction coefficient across the wheel */
extern double g_wheel_ground_height; /* 0x004326e8, ground height below the wheel */
extern double g_wheel_world_velocity[3]; /* 0x00432708, wheel velocity in world axes */
extern double g_wheel_body_velocity[3]; /* 0x00432728, wheel velocity in body axes */
extern double g_wheel_depth; /* 0x00432748, depth of the wheel or contact point in the ground */
extern double g_wheel_sink_speed; /* 0x00432758, downward speed of the wheel */
extern double g_wheel_friction; /* 0x00432760, friction coefficient of the braked wheels */
extern double g_left_nozzle_angle; /* 0x00432768, left thrust vector angle */
extern double g_dry_thrust; /* 0x00432770, full thrust without reheat at sea level */
extern double g_engine_position[3]; /* 0x00432778, engine arm in body axes: along, across, vertical */
extern double g_propeller_power; /* 0x00432798, engine power of the propeller model */
extern double g_thrust; /* 0x004327a0, thrust in newtons */
extern double g_thrust_ceiling_km; /* 0x004327a8, altitude without thrust, kilometres */
extern double g_propeller_efficiency; /* 0x004327b0, share of the power turned into thrust */
extern double g_reheat_thrust; /* 0x004327b8, added thrust at full reheat */
extern double g_propeller_power_max; /* 0x004327c8, full engine power of the propeller model */
extern double g_thrust_altitude_exponent; /* 0x004327d0, exponent of the thrust loss with altitude */
extern double g_dry_fuel_rate; /* 0x004327d8, fuel flow per thrust without reheat */
extern double g_engine_spool; /* 0x004327e0, engine speed, follows the throttle demand */
extern double g_fuel_flow; /* 0x004327e8, fuel used per second */
extern double g_right_nozzle_angle; /* 0x004327f0, right thrust vector angle */
extern double g_reheat_fuel_rate; /* 0x00432808, fuel flow per reheat thrust */
extern double g_slat_position; /* 0x00432850, leading edge flap 0..1; LE FLAP */
extern double g_drag_chute_area; /* 0x00432898, area of the drag chute */
extern double g_full_slat; /* 0x004328d0, share of g_slat_lift at full extension */
extern double g_pilot_rudder; /* 0x00432900, rudder position from the pedals; PL RD */
extern double g_aero_moment[3]; /* 0x00432910, aerodynamic moment */
extern double g_pilot_aileron; /* 0x00432928, aileron position from the stick; PL AIL */
extern double g_aero_force[3]; /* 0x00432950, aerodynamic force in body axes */
extern double g_thrust_moment[3]; /* 0x00432978, engine moment */
extern double g_thrust_force[3]; /* 0x004329a0, engine force in body axes */
extern double g_ground_moment[3]; /* 0x004329c0, moment of the ground and the arrestor cable */
extern double g_external_moment[3]; /* 0x004329f8, moment from hits and recoil taken from the inputs */
extern double g_ground_force[3]; /* 0x00432a28, force of the ground and the arrestor cable in body axes */
extern double g_yaw_moment_coefficient; /* 0x00432a48, CN on the debug page */
extern double g_external_force[3]; /* 0x00432a50, force from hits and recoil taken from the inputs */
extern double g_side_force_coefficient; /* 0x00432a70, CY on the debug page */
extern double g_world_force[3]; /* 0x00432a78, total force in world axes */
extern double g_drag_force; /* 0x00432ab8, drag in newtons */
extern double g_side_per_sideslip; /* 0x00432ac8, side force coefficient per sideslip angle; CY B */
extern double g_lift_force; /* 0x00432ad0, lift in newtons */
extern double g_side_per_rudder; /* 0x00432ae0, side force coefficient per rudder angle */
extern double g_pitch_moment; /* 0x00432af8, aerodynamic pitch moment */
extern double g_roll_moment; /* 0x00432b00, aerodynamic roll moment */
extern double g_body_moment[3]; /* 0x00432b08, total moment in body axes */
extern double g_side_force; /* 0x00432b38, side force in newtons */
extern double g_pitch_moment_coefficient; /* 0x00432b50, pitch moment coefficient times the speed */
extern double g_roll_moment_coefficient; /* 0x00432b58, roll moment coefficient times the speed */
extern double g_airbrake_drag; /* 0x00432b68, drag coefficient of the airbrake */
extern double g_wave_drag_max; /* 0x00432bb0, full wave drag coefficient */
extern double g_wave_drag_start_mach; /* 0x00432bb8, Mach number where the wave drag begins */
extern double g_wave_drag_full_mach; /* 0x00432bc0, Mach number of the full wave drag */
extern double g_induced_drag_factor; /* 0x00432bc8, drag coefficient per squared lift coefficient; CDCL2 */
extern double g_subsonic_drag; /* 0x00432bd0, zero lift drag coefficient below the wave drag */
extern double g_wave_drag; /* 0x00432bd8, wave drag at the present Mach number */
extern double g_fbw_pitch_per_alpha; /* 0x00432be8, pitch stiffness the fly-by-wire control aims at */
extern double g_gear_drag; /* 0x00432bf8, drag coefficient of the landing gear */
extern double g_lift_coefficient; /* 0x00432c18, total lift coefficient; CL */
extern double g_clean_lift_coefficient_max; /* 0x00432c20, maximum lift coefficient, flaps up */
extern double g_zero_lift_drag; /* 0x00432c60, drag coefficient without lift; CD0 */
extern double g_wing_lift_coefficient; /* 0x00432c70, lift coefficient of the wing, limited at the stall */
extern double g_elevator_lift_coefficient; /* 0x00432c78, lift coefficient of the elevator */
extern double g_lift_max_per_flap; /* 0x00432c88, maximum lift coefficient per flap angle */
extern double g_alpha_rate; /* 0x00432c90, rate of the angle of attack */
extern double g_store_drag; /* 0x00432cb8, drag coefficient of the stores */
extern double g_model_drag_coefficient; /* 0x00432cc8, CD on the debug page */
extern double g_lift_per_elevator; /* 0x00432cd0, lift coefficient per elevator angle */
extern double g_pitch_inertia; /* 0x00432ce0, pitch moment of inertia */
extern double g_full_wing_planform[10]; /* 0x00432ce8, planform of g_full_wing_box */
extern double g_exposed_wing_planform[10]; /* 0x00432d40, planform of g_exposed_wing_box */
extern double g_sea_level_density; /* 0x00432da8, 1.225 kg per cubic metre */
extern double g_air_pressure; /* 0x00432db0, air pressure in kilopascals */
extern double g_sea_level_pressure; /* 0x00432db8, pressure at sea level density and the present temperature */
extern double g_air_temperature; /* 0x00432dc0, air temperature in kelvin */
extern double g_temperature_lapse_rate; /* 0x00432dc8, 0.0065 K per metre */
extern double g_tropopause_height; /* 0x00432dd0, 11000 metres */
extern double g_sea_level_temperature; /* 0x00432dd8, 288.15 K */
extern double g_flap_chord_ratio; /* 0x00432de0, chord share of the flaps and ailerons */
extern double g_fuselage_measures[5]; /* 0x00432de8, diameter, cross section, volume, surface and slenderness */
extern double g_elevator_chord_ratio; /* 0x00432e10, chord share of the elevator */
extern double g_fin_planform[10]; /* 0x00432e18, area, span, chord and angles of the fin */
extern double g_rudder_chord_ratio; /* 0x00432e68, chord share of the rudder */
extern double g_tailplane_planform[10]; /* 0x00432e70, area, span, chord and angles of the tailplane */
extern double g_wing_planform[10]; /* 0x00432ec0, area, span, chord and angles of the wing */
extern double g_roll_inertia; /* 0x00432f30, roll moment of inertia */
extern double g_store_mass; /* 0x00432f50, mass of the stores in kilograms */
extern double g_fuel_mass; /* 0x00432f58, fuel on board in kilograms */
extern double g_flap_stations[4]; /* 0x00432f60, span and chord of the flap ends */
extern double g_fuselage_size[3]; /* 0x00432fa0, two lengths and the radius of the fuselage */
extern double g_elevator_stations[4]; /* 0x00432fb8, span and chord of the elevator ends */
extern double g_empty_mass; /* 0x00433048, mass of the empty aircraft in kilograms */
extern double g_fuel_capacity; /* 0x00433060, full fuel mass in kilograms */
extern double g_axis_swap_matrix[9]; /* 0x00433088, swaps x and z */
extern double g_full_wing_box[8]; /* 0x004335b8, wing corners extended to the centre line */
extern double g_exposed_wing_box[8]; /* 0x00433690, wing corners measured from the root */
extern uint8_t g_slats_enabled; /* 0x00433980, the leading edge flap raises the maximum lift */
extern uint8_t g_arrestor_cable_present; /* 0x00433986, an arrestor cable is in reach */
extern uint8_t g_arrestor_hook_down; /* 0x00433987, the hook is down */
extern uint8_t g_arrestor_state; /* 0x00433989, 0 free, 1 caught, 2 braking */
extern uint8_t g_model_gear_down; /* 0x0043398c, landing gear down in the flight model */
extern uint8_t g_thrust_vectoring; /* 0x0043398d, the nozzles turn the thrust */
extern uint8_t g_engine_type; /* 0x0043398f, 1 jet, 2 propeller */
extern uint8_t g_reheat_available; /* 0x00433990, the engine has reheat */
extern uint8_t g_airbrake_fitted; /* 0x00433993, the aircraft has an airbrake */
extern uint8_t g_model_drag_chute_fitted; /* 0x00433994, the aircraft has a drag chute */
extern uint8_t g_model_drag_chute_open; /* 0x00433995, the drag chute is out */
extern uint8_t g_lift_limited; /* 0x00433996, the lift coefficient reached its limit */
extern uint8_t g_flight_model_kind; /* 0x0043399e, 3 and 4 have their own geometry, 2 the default */
extern double g_attitude_matrix[3][3]; /* 0x00464480, body to world rotation, rows are world axes; the last is down in body axes */
extern uint8_t g_model_geometry_changed; /* 0x0043399a, recompute planforms and coefficients */
extern double g_body_contact_points[3][3]; /* 0x004325a8, airframe points that touch the ground */

extern double g_saved_throttle; /* 0x00198400 */
extern uint8_t g_saved_reheat; /* 0x00198465 */
extern uint16_t g_saved_autopilot_mode; /* 0x0019844a */
extern uint16_t g_saved_autopilot_engaged; /* 0x0019844e */

extern uint8_t g_view_hears_cockpit; /* 0x0012b078 */
extern uint32_t g_view_sound_sample; /* 0x0012b080 */
extern uint8_t g_seeker_tone; /* 0x001f9094 */
extern uint8_t g_gun_sound_state; /* 0x001f9096 */
extern uint8_t g_seeker_tone_wanted; /* 0x001f9098 */
extern uint8_t g_launch_cue_state; /* 0x001f909b */
extern uint32_t g_loaded_texture_count; /* 0x0015b730 */
extern uint8_t g_texture_release_unregistered; /* 0x0015b734 */
extern ef_addr32 g_texture_slots[600]; /* 0x0041f840 */

#ifdef EF_DECOMP_NATIVE
#include "ef_native_globals.h"
#endif

#endif
