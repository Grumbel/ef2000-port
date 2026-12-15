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
#define g_draw_clip_left EF_S32(0x0017cf9cu)
#define g_draw_clip_right EF_S32(0x0017cfa0u)
#define g_draw_clip_top EF_S32(0x0017cfa4u)
#define g_draw_clip_bottom EF_S32(0x0017cfa8u)
#define g_runtime_segment_base EF_U32(0x00120cc6u)
#define g_small_glyph_stride EF_U32(0x001631f4u)
/* Animation playback state; include after ef_globals.h. */
#define g_data_playback_file_context EF_U32(0x00160644u)
#define g_data_playback_rewind_position EF_U32(0x00484150u)
#define g_data_playback_last_tick EF_U32(0x00484154u)
#define g_data_playback_screen_buffer EF_U32(0x0048415cu)
#define g_data_playback_tick_interval EF_U16(0x00484466u)
#define g_data_playback_pass EF_U16(0x00484468u)

uint32_t native_video_bios(uint32_t ax);
void native_real_mode_call(const uint32_t in[7], uint32_t out[7]);
uint32_t native_decode_rj(ef_addr32 destination, ef_addr32 packed,
                          uint32_t bytes, uint32_t capacity);
void native_menu_boundary(uint32_t address);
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
