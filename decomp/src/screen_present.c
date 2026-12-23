/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Showing the finished frame, and the screen's buffers and modes. */

#include "ef_abi.h"
#include "ef_globals.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0xc3824, 6 bytes. Address of work frame A. */
uint32_t get_work_frame_a(void)
{
    return g_work_frame_a;
}

/* 0xc382c, 6 bytes. Address of work frame B. */
uint32_t get_work_frame_b(void)
{
    return g_work_frame_b;
}

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#include "ef_mem.h"
#else
typedef void (__stdcall *screen_blit_callback_t)(uint32_t, uint32_t, uint32_t);
#endif

/* 0xc3d7c, 118 bytes. Present the frame through the VESA window, one bank
 * at a time, when the scan line is exactly the frame width. */
void present_vesa_banked_c3d7c(void)
{
    int32_t left = (int32_t)g_video_frame_bytes;
    ef_addr32 source = g_raster_framebuffer;
    uint32_t bank = 0u;

    while (left > 0) {
        uint32_t chunk = g_vesa_window_bytes;
        if (left <= (int32_t)chunk)
            chunk = (uint32_t)left;
        set_vesa_bank_fc69c(bank);
        left -= (int32_t)chunk;
#ifdef EF_DECOMP_NATIVE
        if (g_video_copy_callback != 0xe9a24u) {
            native_menu_boundary(g_video_copy_callback);
            return;
        }
        copy_blocks_e9a24(chunk, source, g_vesa_window_base);
#else
        ((screen_blit_callback_t)g_video_copy_callback)(chunk, source, g_vesa_window_base);
#endif
        source += chunk;
        bank += g_vesa_bank_step;
    }
    if (g_video_use_alternate_copy != 0)
#ifdef EF_DECOMP_NATIVE
        swap_buffers_c3a28();
#else
        guest_fn_c3a28();
#endif
}

/* 0xc3f1c, 52 bytes. Blit the screen buffer through the driver callback. */
void blit_screen_c3f1c(void)
{
#ifdef EF_DECOMP_NATIVE
    if (g_video_copy_callback != 0xe9a24u) {
        native_menu_boundary(g_video_copy_callback);
        return;
    }
    copy_blocks_e9a24(g_video_frame_bytes, g_raster_framebuffer,
                      g_runtime_segment_base + 0xa0000u);
    if (g_video_use_alternate_copy != 0)
        swap_buffers_c3a28();
#else
    ((screen_blit_callback_t)g_video_copy_callback)(
        g_video_frame_bytes, g_raster_framebuffer, g_runtime_segment_base + 0xa0000u);
    if (g_video_use_alternate_copy != 0)
        guest_fn_c3a28();
#endif
}

/* 0xd1da8, 61 bytes. Pick the 640x400 video mode if either mode is available. */
void set_mode_640x400_d1da8(uint32_t first, uint32_t second)
{
    initialize_vesa_fc534();
    if (((uint8_t)set_video_mode_fc600(first) & 0xffu) == 0 && ((uint8_t)set_video_mode_fc600(second) & 0xffu) == 0)
        ui_report_missing_record(0x0018f73cu);
    init_video_d1d40(0x280u, 0x190u);
}

/* 0xd1de8, 82 bytes. Set up the 640x480 video mode; other modes abort but continue. */
void set_video_mode_d1de8(uint32_t mode, uint32_t mode_id, uint32_t height, uint32_t width)
{
    if (mode == 5) {
        mode_id = 0x101;
        width = 0x280;
        height = 0x1e0;
    } else {
        ui_report_missing_record(0x0018f75cu);
    }
    initialize_vesa_fc534();
    if (((uint8_t)set_video_mode_fc600(mode_id) & 0xffu) == 0)
        ui_report_missing_record(0x0018f77cu);
    init_video_d1d40(width, height);
}

/* 0xdc250, 46 bytes. Show the page just drawn and prepare the other one. */
void flip_video_page(void)
{
    check_error_flag_eb35c();
#ifdef EF_DECOMP_NATIVE
    guest_callptr_eax_x(g_video_present_callback, g_video_display_page);
#else
    guest_callptr_eax_x(g_video_present_callback, (uint32_t)(g_video_display_page));
#endif
    g_video_display_page = (uint8_t)((g_video_display_page ^ 1u) & 1u);
#ifdef EF_DECOMP_NATIVE
    guest_callptr_eax_x(g_video_prepare_callback, g_video_display_page);
#else
    guest_callptr_eax_x(g_video_prepare_callback, (uint32_t)(g_video_display_page));
#endif
}

/* 0xdc280, 60 bytes. Cycle the page flag through 0..2 around the page callbacks. */
void cycle_page_dc280(void)
{
    check_error_flag_eb35c();
#ifdef EF_DECOMP_NATIVE
    guest_callptr_eax_x(g_video_present_callback, g_video_display_page);
#else
    guest_callptr_eax_x(g_video_present_callback, (uint32_t)(g_video_display_page));
#endif
    g_video_display_page = (uint8_t)(g_video_display_page + 1u);
    if (g_video_display_page > 2)
        g_video_display_page = 0;
#ifdef EF_DECOMP_NATIVE
    guest_callptr_eax_x(g_video_prepare_callback, g_video_display_page);
#else
    guest_callptr_eax_x(g_video_prepare_callback, (uint32_t)(g_video_display_page));
#endif
}

/* 0xc37ec, 55 bytes. Free the two buffers at 0x146e40/0x146e44. */
void free_buffers_c37ec(void)
{
    if (g_work_frame_a != 0)
        guest_fn_c3f80(g_work_frame_a);
    if (g_work_frame_b != 0)
        guest_fn_c3f80(g_work_frame_b);
    g_work_frame_a = 0;
    g_work_frame_b = 0;
}

/* 0xcdc38, 44 bytes. Run 0xc37ec, then release dword 0x15b758 as 0xc3a48 does. */
void release_buffer_cdc38(void)
{
    uint32_t buffer;
    free_buffers_c37ec();
    buffer = g_video_frame_buffer;
    if (buffer != 0 && g_video_direct_render == 0) {
        guest_fn_c3f80(buffer);
        g_video_frame_buffer = 0;
    }
}
