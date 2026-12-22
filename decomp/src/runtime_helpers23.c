/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Driver query, screen blit and name lookup helpers, 0xc3714..0xcc744. */

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#else
typedef void (__stdcall *screen_blit_callback_t)(uint32_t, uint32_t, uint32_t);
#endif

/* 0xc3714, 81 bytes. Query the driver and return its two 16-bit status words. */
uint8_t query_driver_words_c3714(uint32_t request, ef_addr32 first, ef_addr32 second)
{
#ifdef EF_DECOMP_NATIVE
    if (load_iff_file_c3430(request) != 0)
        native_menu_boundary(0xc3430u);
    if (!guest_callptr0_ret_x(EF_U32(0x0041f3c4u)))
        native_menu_boundary(0xc3714u);
#else
    if ((load_iff_file_c3430(request) & 0xffu) != 0)
        guest_report_parser_enum_error(0x0018ee70u, request, 0);
    if ((((uint32_t (*)(void))EF_U32(0x0041f3c4u))() & 0xffu) == 0)
        guest_fatal_arg(0x0018ee4cu, request);
#endif
    EF_U16(first) = EF_U16(0x0041f3a8u);
    EF_U16(second) = EF_U16(0x0041f3aau);
    release_mode_buffer_c3328();
    return 1;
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

/* 0xca780, 85 bytes. Find a name in the table of 25-byte entries at 0x13727e. */
uint32_t find_name_index_ca780(ef_addr32 name)
{
    ef_addr32 entry = 0x0013727eu;
    uint32_t index = 0;

    if (EF_U8(name) == 0)
        return 0;
    for (;;) {
        if (guest_string_length(entry) == 0) {
            guest_report_parser_enum_error(0x0018f2ecu, name, 0);
            return 0;
        }
        if ((uint32_t)ascii_stricmp_9d524(name, entry) == 0)
            return index;
        entry += 0x19u;
        index++;
    }
}

/* 0xcc744, 34 bytes. Allocate a block for a non-null request, aborting on failure. */
uint32_t alloc_checked_cc744(uint32_t size)
{
    uint32_t block;

    if (size == 0)
        return size;
    block = tail_jump_c3f78(size);
    if (block == 0)
        ui_report_missing_record(0x0018f41cu);
    return block;
}
