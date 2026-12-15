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
#define g_clip_vertices ((ef_clip_vertex *)(uintptr_t)0x00420508u)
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
#define g_clip_parallel_message ((const char *)(uintptr_t)0x0018f670u)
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

#endif
