/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Menu entry activation and table refresh. */

/* 0xdf65c, 218 bytes. Latch the selected menu entry's geometry; returns 1 when an entry was latched. */
uint8_t latch_menu_entry_df65c(void)
{
    int32_t sel = g_serial_rx_packet;
    uint32_t pos = g_serial_link_detail << 8;
    ef_addr32 entry;
    ef_addr32 sub;

    if (sel == -1) {
        g_serial_link_detail = pos + 0x22u;
        return 0;
    }
    if (g_serial_link_up == 0) {
        g_serial_link_detail = pos + 0x21u;
        return 0;
    }
    entry = 0x00135870u + (uint32_t)sel * 32u;
    g_serial_rx_header = EF_U32(entry + 8u);
    g_serial_line_status_port = EF_U32(entry + 8u) + 5u;
    EF_U32(0x0015ef3cu) = EF_U32(entry + 12u);
    g_serial_rx_pointer = g_serial_line_status_port;
    g_serial_rx_left = EF_U32(0x0015ef38u);
    sub = EF_U32(entry);
    EF_U8(sub + 1u) = 3;
    if (g_serial_framed != 0) {
        g_serial_receive_state = 1;
    } else {
        g_serial_receive_state = 2;
        g_serial_sync_match = 1;
        g_serial_sync_timeout = 0x1f6;
    }
    g_serial_rx_segment = 0;
    return 1;
}

/* 0xe3ad0, 134 bytes. Reload the halfword table one step at a time; returns whether more steps remain. */
uint8_t reload_halfword_table_e3ad0(void)
{
    if (g_resource_entry_count != 0) {
        int16_t count;
        int16_t i;

        guest_fn_e393c_w();
        count = (int16_t)g_renderer_handler_count;
        for (i = 0; i < count; i++) {
            int32_t r = guest_fn_e3908_w(EF_S32(0x0014ae56u + (uint32_t)i * 2u) >> 16);

            EF_U16(0x0014ae58u + (uint32_t)i * 2u) =
                load_shape_de864(EF_U32(g_resource_strings + (uint32_t)(int32_t)(int16_t)r * 4u));
        }
        set_params_and_run_c4654(g_renderer_roll, g_renderer_heading, g_renderer_pitch);
        g_resource_entry_count = (uint16_t)(g_resource_entry_count - 1);
    }
    return g_resource_entry_count != 0;
}
