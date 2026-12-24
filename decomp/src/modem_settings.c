/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x33888, 228 bytes. EAX=root; preserves all GPRs except scratch EAX.
 * Keep formatting before lookup and reread FIFO mode after the final lookup. */
void show_modem_settings_33888(ef_addr32 root)
{
    char text[16];
    ef_addr32 buffer = ef_guest_address(text);
    ef_addr32 widget;
    int32_t rate;

    (void)guest_sprintf_a4342(buffer, 0x00182bbcu,
                            (uint32_t)g_serial_port_index + 1u);
    widget = find_gui_icon(root, 0x00182bf0u);
    set_icon_text(widget, buffer);
    rate = serial_baud_rate();
    (void)guest_sprintf_a4342(buffer, 0x00182bfcu, rate);
    widget = find_gui_icon(root, 0x00182c00u);
    set_icon_text(widget, buffer);
    (void)guest_sprintf_a4342(buffer, 0x00182bc0u,
                            EF_U32(0x00125960u + (uint32_t)g_serial_fifo_mode * 4u));
    widget = find_gui_icon(root, 0x00182c0cu);
    set_icon_text(widget, buffer);
    widget = find_gui_icon(root, 0x00182c18u);
    if (g_serial_fifo_mode != 0) {
        (void)guest_sprintf_a4342(buffer, 0x00182bbcu,
                                EF_U32(0x000335b0u + (uint32_t)g_serial_fifo_length_index * 4u));
        set_icon_text(widget, buffer);
    } else {
        set_icon_text(widget, 0x00182c24u);
    }
}
