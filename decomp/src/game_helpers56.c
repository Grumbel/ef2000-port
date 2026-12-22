/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Assorted small state helpers. */

/* 0x53c10, 69 bytes. Accumulate the frame ticks and clear the idle flag once past the limit. */
void accumulate_ticks_53c10(void)
{
    g_drift_ticks += (int32_t)g_simulation_tick_step;
    guest_fn_53350_w(0, 0, 0, 0, 0, 1.0f, 0);
    if (g_flight_finished == 0 && (int32_t)g_drift_ticks > 0xfa)
        g_flight_frozen = 0;
}

/* 0x70698, 67 bytes. Clear the motion accumulators and set the default scale limits. */
void reset_motion_limits_70698(void)
{
    EF_U32(0x001f7100u) = 0;
    EF_U32(0x001f7104u) = 0;
    EF_U32(0x001f70b0u) = 0;
    EF_U32(0x001f70b4u) = 0;
    guest_fn_6e8d8_w(0, 0, 0, 0, 2.5);
    EF_U32(0x001f7110u) = 0;
    EF_U32(0x001f7114u) = 0;
    guest_fn_6eaf4_w(0, 0, 0, 0, 1.3);
}

/* 0x7feb0, 69 bytes. Start the page, or fall back to the default control mode. */
void start_page_7feb0(void)
{
    EF_U32(0x0015bac8u) = 0x001327d8u;
    if (guest_fn_d6e58_w() != 0) {
        g_mode_input_enabled_a = 0;
        g_mode_input_enabled_b = 0;
        guest_fn_82e40_w();
        return;
    }
    g_page_script_points_hook = 0x0007fcdcu;
    set_control_mode_a(1);
    guest_fn_80120_w();
}

/* 0xc39ac, 68 bytes. Latch the view scroll and leave the pending-scroll mode. */
void leave_scroll_mode_c39ac(void)
{
    g_raster_framebuffer = g_video_frame_target;
    if (EF_U8(0x00146e4bu) == 0)
        return;
    EF_U8(0x00146e4bu) = 0;
    EF_U8(0x0041f3ecu) = 0;
    g_texture_remap_base = EF_U32(0x00164608u);
    EF_U32(0x0041f3d4u) = EF_U32(0x00164608u);
    build_row_table_fc39c(g_video_height, g_video_width);
}

/* 0xc39f0, 54 bytes. Enter the pending-scroll mode with the given latch value. */
void enter_scroll_mode_c39f0(uint32_t value, uint32_t width, uint32_t height)
{
    uint32_t base = EF_U32(0x00164608u) + 0x4000u;

    EF_U8(0x00146e4bu) = 1;
    g_texture_remap_base = base;
    EF_U32(0x0041f3d4u) = base;
    g_raster_framebuffer = value;
    EF_U8(0x0041f3ecu) = 1;
    build_row_table_fc39c(height, width);
}
