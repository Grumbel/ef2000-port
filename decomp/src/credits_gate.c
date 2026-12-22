/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x37260,83 bytes including the shared 3718e..371ad tail. No inputs,
 * six registers preserved, EAX scratch, plain RET. Callback name retained
 * from the original registry; it does not describe every branch. */
void gui_open_credits_37260(void)
{
    uint32_t mode = g_frontend_connection_mode;

    if (mode != 3u) {
        if (mode == 1u) {
            if (g_network_session_ready != 0u)
                set_pending_name_ac7a8(0x00183290u);
            else
                g_frontend_pending_latch = 100u;
        }
    } else if (g_campaign_step_state == 0u) {
        if ((g_frontend_selected_pair >> 16) != -1)
            launch_group_mission_b1e0();
    }
}

/* 0x37254,12 bytes. Falls through into 37260 after setting mode one.
 * Preserve that shared logic rather than specializing the callback. */
void gui_new_socket_37254(void)
{
    g_frontend_connection_mode = 1u;
    gui_open_credits_37260();
}
