/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x33630, 328 body bytes in two ranges (33630..336be, 33dbe..33e78).
 * No arguments. All decisions precede the refresh and apply callbacks. */
void refresh_network_controls_33630(void)
{
    uint8_t primary;
    uint8_t secondary;
    uint8_t unavailable;
    uint8_t inactive;
    uint8_t hosting;
    uint8_t waiting;
    uint8_t joined;
    uint8_t allow_primary;

    primary = g_network_host != 0 ||
        (g_comms_device_ready == 0 && g_comms_initialize_gate == 0);
    allow_primary = g_comms_initialized != 0 &&
        (g_network_host == 0 || g_dialog_active_index_count >= 2) &&
        (g_network_host != 0 || g_comms_device_ready != 0);
    unavailable = !allow_primary;
    secondary = g_comms_initialize_gate != 0;
    inactive = 0;
    hosting = 0;
    waiting = 0;
    joined = 0;
    if (g_comms_initialized == 0 && g_comms_initialize_gate == 0) {
        inactive = 1;
    } else if (g_network_host != 0) {
        hosting = 1;
    } else if (g_dialog_active_index_count > 1) {
        joined = 1;
    } else {
        waiting = 1;
    }
    close_all_gui_windows();
    if (primary)
        open_named_gui_window(0x00182d34u);
    if (inactive || secondary)
        open_named_gui_window(0x00182d3cu);
    if (unavailable)
        open_named_gui_window(0x00182c4cu);
    if (allow_primary)
        open_named_gui_window(0x00182d48u);
    if (hosting)
        open_named_gui_window(0x00182d50u);
    if (waiting)
        open_named_gui_window(0x00182d60u);
    if (joined)
        show_status_34a04();
}
