/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x34d94, 131 bytes. No consumed register arguments; callers 34f79 and
 * 352c7 discard EAX. Clear each ownership flag before closing its handle.
 * Read the second flag only after the first close, which can change it. */
void shutdown_menu_session_34d94(void)
{
    uint32_t handle;

    g_session_activity_flag = 0;
    if (g_comms_initialized != 0) {
        if (g_device_event_mode != 0)
            run_progress_delay_34d50();
        shutdown_device_a3da0();
    }
    clear_session_34ea4();
    set_pending_name_ac7a8(0x00182f24u);
    g_session_shutdown_requested = 1;
    if (g_session_first_handle_owned != 0) {
        handle = g_session_first_handle;
        g_session_first_handle_owned = 0;
        close_handle_a7990(handle);
    }
    if (g_session_second_handle_owned != 0) {
        handle = g_session_second_handle;
        g_session_second_handle_owned = 0;
        close_handle_a7990(handle);
    }
    g_session_state_byte = 0xff;
}
