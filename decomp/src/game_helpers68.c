/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Menu back-step and table stream setup. */

/* 0xdf4f4, 360 bytes. Step the menu back one level; returns 1 when an earlier entry was re-latched. */
uint8_t menu_step_back_df4f4(void)
{
    uint32_t edx = g_serial_link_detail;
    uint32_t shifted = edx << 8;
    ef_addr32 entry;
    int32_t sel;

    g_modem_hangup_running = 1;
    g_serial_receive_state = 0;
    EF_U8(0x0015f093u) = 0;
    g_serial_rx_segment = 0;
    if (EF_U8(0x0015eff4u) == 0) {
        EF_U8(0x0015f093u) = 1;
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x11u;
        return 0;
    }
    if (g_serial_rx_packet != -1) {
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x12u;
        return 0;
    }
    if (g_serial_receive_state != 0) {
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x13u;
        return 0;
    }
    if (g_serial_link_up == 0) {
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x14u;
        return 0;
    }
    EF_U8(0x0015eff4u) = (uint8_t)(EF_U8(0x0015eff4u) - 1);
    g_serial_rx_packet = EF_U8(0x0015ef70u + EF_U8(0x0015eff4u));
    sel = g_serial_rx_packet;
    entry = 0x00135870u + (uint32_t)sel * 32u;
    g_serial_rx_header = EF_U32(entry + 8u);
    g_serial_line_status_port = EF_U32(entry + 8u) + 5u;
    EF_U32(0x0015ef3cu) = EF_U32(entry + 12u);
    g_serial_rx_pointer = g_serial_line_status_port;
    g_serial_rx_left = EF_U32(0x0015ef38u);
    EF_U8(EF_U32(entry) + 1u) = 3;
    if (g_serial_framed != 0) {
        g_serial_receive_state = 1;
    } else {
        g_serial_receive_state = 2;
        g_serial_sync_match = 1;
        g_serial_sync_timeout = 0x1f6;
    }
    g_modem_hangup_running = 0;
    g_serial_link_detail = edx;
    return 1;
}

/* 0xe393c, 401 bytes. Stream the saved table blocks (sizes scale with the count at 0x146e50). */
void stream_saved_tables_e393c(void)
{
    uint32_t n;

    guest_fn_e3170_w(0x0015f904u, 8);
    guest_fn_e3170_w(0x001590a8u, 2);
    guest_fn_e3170_w(0x001590acu, 2);
    guest_fn_e3170_w(0x001590b0u, 2);
    guest_fn_e3170_w(0x00146e50u, 2);
    n = g_renderer_handler_count;
    guest_fn_e3170_w(0x00146e56u, (n * 2u) & 0xffffu);
    guest_fn_e3170_w(0x00147e56u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e3170_w(0x00148e58u, g_renderer_handler_count);
    guest_fn_e330c_w(0, 0x00149658u, g_renderer_handler_count);
    guest_fn_e330c_w(1, 0x00149e58u, g_renderer_handler_count);
    guest_fn_e3170_w(0x0014ae58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014be58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014ce58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014de58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014ee58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e3170_w(0x00150e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    guest_fn_e3170_w(0x00152e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    guest_fn_e3170_w(0x00154e58u, (g_renderer_handler_count * 4u) & 0xffffu);
}
