/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x33b5c, 244 bytes. EAX=root; refresh pending serial status fields.
 * The reply pointer is reloaded after showing it, then stored unconditionally. */
void refresh_serial_status_33b5c(ef_addr32 root)
{
    char stage[64];
    ef_addr32 widget;
    ef_addr32 text;
    uint32_t offset;
    uint8_t character;

    if (g_serial_connection_stage != g_serial_displayed_stage) {
        g_serial_displayed_stage = g_serial_connection_stage;
        format_ui_status_value(ef_guest_address(stage), 0x00182bc0u,
                              EF_U32(0x00125968u + g_serial_connection_stage * 4u));
        widget = find_widget_checked_a78bc(root, 0x00182c94u);
        show_widget_a7588(widget, ef_guest_address(stage));
    }
    if (g_serial_command_pending != 0) {
        text = g_serial_command_text;
        if (text != 0) {
            g_serial_command_pending = 0;
            widget = find_widget_checked_a78bc(root, 0x00182c9cu);
            show_widget_a7588(widget, text);
        }
    }
    text = g_serial_reply_text;
    if (g_serial_reply_pending != 0 && text != 0) {
        g_serial_reply_pending = 0;
        for (offset = 0; offset < 31u; ++offset) {
            character = EF_U8(text + offset);
            if (character == 13u || character == 255u)
                break;
        }
        /* ORIGINAL BUG: NUL does not terminate the reply scan. */
        EF_U8(text + offset) = 0;
        g_serial_reply_text = text;
        widget = find_widget_checked_a78bc(root, 0x00182ca8u);
        show_widget_a7588(widget, text);
        text = g_serial_reply_text;
    }
    g_serial_reply_text = text;
}
