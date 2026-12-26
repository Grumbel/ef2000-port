/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x33c64, 346 bytes. EAX=root; jump table maps driver modes 0..4.
 * Unsupported modes still update the name and host-status fields. */
void gnInitSettingsWindow(ef_addr32 root)
{
    ef_addr32 status = find_gui_icon(root, 0x00182cb0u);
    ef_addr32 name = find_gui_icon(root, 0x00182c58u);
    ef_addr32 driver = find_gui_icon(root, 0x00182cbcu);
    ef_addr32 text;

    close_named_gui_window(0x00182cc8u);
    close_named_gui_window(0x00182cd4u);
    close_named_gui_window(0x00182ce4u);
    close_named_gui_window(0x00182cf4u);
    close_named_gui_window(0x00182d00u);
    if (g_network_player_fields_enabled == 0) {
        set_icon_text(status, 0);
        set_icon_text(name, 0);
        set_icon_text(driver, 0);
        return;
    }
    switch (g_network_driver_mode) {
    case 0:
        open_named_gui_window(0x00182cc8u);
        text = 0x00182d0cu;
        break;
    case 1:
        open_named_gui_window(0x00182cd4u);
        text = 0x00182d10u;
        break;
    case 2:
        open_named_gui_window(0x00182cd4u);
        open_named_gui_window(0x00182ce4u);
        if (g_comms_initialize_gate != 0)
            open_named_gui_window(0x00182d00u);
        text = 0x00182d18u;
        break;
    case 3:
        open_named_gui_window(0x00182cf4u);
        text = 0x00182d20u;
        break;
    case 4:
        text = 0x00182d28u;
        break;
    default:
        goto update_name;
    }
    set_icon_text(driver, text);
update_name:
    set_icon_text(name, 0x0013579bu);
    set_icon_text(status, g_network_host != 0 ? EF_LOCALIZED(0x00130268u) : EF_LOCALIZED(0x0013026bu));
}
