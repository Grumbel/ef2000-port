/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#define VIDEO_MISSING_LINEAR_MESSAGE EF_NATIVE_VIDEO_MISSING_LINEAR_MESSAGE
#define VIDEO_BUFFER_ALLOCATION_MESSAGE EF_NATIVE_VIDEO_BUFFER_ALLOCATION_MESSAGE
#else
#define VIDEO_MISSING_LINEAR_MESSAGE (ef_guest_address(&g_video_missing_linear_message))
#define VIDEO_BUFFER_ALLOCATION_MESSAGE (ef_guest_address(&g_video_buffer_allocation_message))
#endif

/* 0xd1d40, 102 bytes. EAX width, EDX height; EBX/ECX/EDX and
 * ESI/EDI/EBP preserved, plain RET. Callers d1dde and d1e31. */
void init_video_d1d40(uint32_t width, uint32_t height)
{
    uint32_t step;
    uint32_t count;

    g_video_height = height;
    g_video_width = width;
    g_video_callback = 0x000fedfcu;
    query_video_fc6c8(width);
    /* Reload after the video query; the original pushes width first. */
    step = g_video_width;
    count = g_video_height;
    build_row_table_fc39c(count, step);
    configure_vesa_framebuffer_c3ae8();
    fill_table_fef26();
    apply_palette_d663c(0x00420a90u);
    free_buffers_c37ec();
    init_work_buffers_c3770();
    guest_callptr_eax_x(g_video_prepare_callback, 0u);
    clear_buffer_dc2c0();
    guest_callptr_eax_x(g_video_present_callback, 0u);
}

typedef struct vesa_mode_prefix {
    uint16_t attributes;
    uint8_t window_a_attributes;
    uint8_t window_b_attributes;
    uint16_t granularity_kib;
    uint16_t window_kib;
    uint16_t window_a_segment;
    uint16_t window_b_segment;
    ef_addr32 window_switch;
    uint16_t scanline_bytes;
} vesa_mode_prefix;

typedef char vesa_mode_prefix_layout[
    offsetof(vesa_mode_prefix, attributes) == 0
    && offsetof(vesa_mode_prefix, granularity_kib) == 4
    && offsetof(vesa_mode_prefix, window_kib) == 6
    && offsetof(vesa_mode_prefix, window_a_segment) == 8
    && offsetof(vesa_mode_prefix, scanline_bytes) == 16 ? 1 : -1];

/* Entries called by the original video dispatchers with their guest ABI. */
enum video_guest_callbacks {
    VESA_PRESENT_BANKED = 0xc3df4,
    VESA_PRESENT_MATCHING_STRIDE = 0xc3d7c,
    VESA_PRESENT_LINEAR = 0xc3d4c,
    VESA_PRESENT_SEQUENCER = 0xc3c8c,
    VESA_PRESENT_DIRECT = 0xc3a70,
    VESA_COPY_BLOCKS = 0xe9a24,
    VESA_COPY_ALTERNATE = 0xfc3d0
};

/* 0xc3ae8. Configure VESA window geometry, presentation and frame storage. */
ef_addr32 configure_vesa_framebuffer_c3ae8(void)
{
    const vesa_mode_prefix *mode = ef_guest_memory_ptr(g_vesa_mode_info);
    uint32_t granularity = mode->granularity_kib;
    uint32_t window = mode->window_kib;

    g_vesa_window_base = g_runtime_segment_base + (uint32_t)mode->window_a_segment * 16u;
    g_vesa_window_bytes = window * 1024u;
    g_vesa_bank_step = window / granularity;
    g_vesa_scanline_bytes = mode->scanline_bytes;
    g_vesa_bank_chunk_bytes = g_vesa_bank_step * granularity * 1024u;
    g_video_present_callback = VESA_PRESENT_BANKED;
    g_video_copy_callback = g_video_use_alternate_copy ? VESA_COPY_ALTERNATE : VESA_COPY_BLOCKS;

    if (g_vesa_scanline_bytes == g_video_width)
        g_video_present_callback = VESA_PRESENT_MATCHING_STRIDE;
    if (g_vesa_linear_mapping != 0u && (mode->attributes & 0x80u) != 0u)
        g_video_present_callback = VESA_PRESENT_LINEAR;
    if (g_video_use_sequencer != 0u) {
        guest_outpw_x(0x3c4u, 0x1206u);
        g_video_present_callback = VESA_PRESENT_SEQUENCER;
    }

    if (g_video_direct_render != 0u) {
        if (g_video_present_callback != VESA_PRESENT_LINEAR)
            guest_callptr1_x(g_gui_error_hook, VIDEO_MISSING_LINEAR_MESSAGE);
        g_video_frame_buffer = g_vesa_linear_mapping;
        g_video_present_callback = VESA_PRESENT_DIRECT;
    } else {
        release_buffer_c3a48();
        g_video_frame_buffer = tail_jump_c3f70(g_video_width * 2u + g_video_frame_bytes + 4u);
        if (g_video_frame_buffer == 0u)
            guest_callptr1_x(g_gui_error_hook, VIDEO_BUFFER_ALLOCATION_MESSAGE);
    }

    g_video_frame_target = g_video_frame_buffer;
    return g_video_frame_buffer;
}
