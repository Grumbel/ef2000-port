/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_MENU_H
#define EF_NATIVE_MENU_H

#include <stdint.h>

#include "ef_mem.h"

#define g_scrolling_text_record EF_U32(0x004191d0u)
#define g_raster_framebuffer EF_U32(0x0015b754u)
#define g_video_frame_bytes EF_U32(0x00164600u)
#define g_video_copy_callback EF_U32(0x0041f3d0u)
#define g_video_use_alternate_copy EF_U8(0x00146e49u)
#define g_video_width EF_U32(0x0015b744u)
#define g_video_height EF_U32(0x0015b748u)
#define g_video_present_callback EF_U32(0x0015b74cu)
#define g_video_prepare_callback EF_U32(0x0015b750u)
#ifndef g_draw_clip_left
#define g_draw_clip_left EF_S32(0x0017cf9cu)
#endif
#ifndef g_draw_clip_right
#define g_draw_clip_right EF_S32(0x0017cfa0u)
#endif
#ifndef g_draw_clip_top
#define g_draw_clip_top EF_S32(0x0017cfa4u)
#endif
#ifndef g_draw_clip_bottom
#define g_draw_clip_bottom EF_S32(0x0017cfa8u)
#endif
#define g_runtime_segment_base EF_U32(0x00120cc6u)
#define g_small_glyph_stride EF_U32(0x001631f4u)
#define g_gui_error_hook EF_U32(0x00132a74u)
#define g_conventional_free_list EF_U32(0x00132a70u)
/* Command-line parser and mission option state. */
#define g_character_class_table ((uint8_t *)ef_guest_memory_ptr(0x00195af0u))
#define g_command_campaign EF_U8(0x001a3617u)
#define g_command_enrol EF_U8(0x001a361cu)
#define g_command_gui EF_U8(0x001a3622u)
#define g_command_load_effects EF_U8(0x001a361fu)
#define g_command_mission_name EF_U8(0x001a3620u)
#define g_command_play_midi EF_U8(0x001a3618u)
#define g_command_read_log EF_U8(0x001a361au)
#define g_command_save_log EF_U8(0x001a3619u)
#define g_command_save_position EF_U8(0x001a361du)
#define g_command_save_training EF_U8(0x001a3621u)
#define g_default_mission_dispatch_context EF_U32(0x001a35ccu)
#define g_menu_presentation_disabled EF_U8(0x001371eeu)
#define g_mission_argument_value EF_S16(0x001a5a88u)
#define g_mission_dispatch_context EF_U32(0x001a35d0u)
#define g_mission_ended EF_U8(0x001a364du)
#define g_mode_input_enabled_a EF_U8(0x0015bac6u)
#define g_mode_input_enabled_b EF_U8(0x0015bac7u)
#define g_numeric_mission_argument EF_S16(0x001a35feu)
#define g_parser_state_1371fb EF_U8(0x001371fbu)
#define g_parser_state_1371ff EF_U8(0x001371ffu)
#define g_parser_state_137200 EF_U8(0x00137200u)
#define g_ui_status_flag_c EF_U8(0x00420a72u)
/* VESA BIOS and banked presentation state. */
#define g_vesa_controller_info EF_U32(0x0016460cu)
#define g_vesa_mode_info EF_U32(0x00164610u)
#define g_vesa_linear_mapping EF_U32(0x00164614u)
#define g_video_use_sequencer EF_U8(0x00146e48u)
#define g_video_direct_render EF_U8(0x00146e4au)
#define g_video_frame_target EF_U32(0x00146e4cu)
#define g_video_frame_buffer EF_U32(0x0015b758u)
#define g_vesa_bank_chunk_bytes EF_U32(0x0041f3d8u)
#define g_vesa_window_bytes EF_U32(0x0041f3dcu)
#define g_vesa_scanline_bytes EF_U32(0x0041f3e0u)
#define g_vesa_window_base EF_U32(0x0041f3e4u)
#define g_vesa_bank_step EF_U32(0x0041f3e8u)
/* Guest addresses of objects whose address the recovered code passes on;
 * a host build cannot take them with &. */
#define EF_NATIVE_VESA_BIOS_REGISTERS 0x00164618u
#define EF_NATIVE_VESA_UNSUPPORTED_MESSAGE 0x00193684u
#define EF_NATIVE_VIDEO_MISSING_LINEAR_MESSAGE 0x0018eeb4u
#define EF_NATIVE_VIDEO_BUFFER_ALLOCATION_MESSAGE 0x0018eec8u
/* Animation playback state; include after ef_globals.h. */
#define g_data_playback_file_context EF_U32(0x00160644u)
#define g_data_playback_rewind_position EF_U32(0x00484150u)
#define g_data_playback_last_tick EF_U32(0x00484154u)
#define g_data_playback_screen_buffer EF_U32(0x0048415cu)
#define g_data_playback_tick_interval EF_U16(0x00484466u)
#define g_data_playback_pass EF_U16(0x00484468u)

uint32_t native_video_bios(uint32_t ax);
uint32_t native_dos_alloc(uint32_t paragraphs);
void native_real_mode_call(const uint32_t in[7], uint32_t out[7]);
uint32_t native_decode_rj(ef_addr32 destination, ef_addr32 packed,
                          uint32_t bytes, uint32_t capacity);
void native_menu_boundary(uint32_t address);
/* Spend 1 ms of virtual time in a busy-wait so timer interrupts arrive. */
void native_busy_wait(void);
ef_addr32 native_palette_frame(void);
ef_addr32 native_iff_frame(void);
ef_addr32 native_menu_frame(void);
/* Shared by the animation block reader and decoder. */
#define native_playback_size_cell (native_menu_frame() + 0x120u)
/* Bounded RJ decode and plane validation of one playback block. */
void native_decode_playback_frame(ef_addr32 frame, ef_addr32 packed);
void native_menu_interval(ef_addr32 dest, int32_t interval);
void native_menu_path(ef_addr32 dest, uint32_t capacity, ef_addr32 name,
                      ef_addr32 base, ef_addr32 prefix);

#endif
