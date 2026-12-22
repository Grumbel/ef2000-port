/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Page handler for the mission dialog stack. */

/* 0x34f94, 403 bytes. Per-frame update of the mission dialog page: reload, timers and dialog switching. */
void update_mission_page_34f94(void)
{
    uint32_t dlg;
    uint32_t now;
    uint32_t kind;

    guest_fn_a4138_x();
    if (g_session_activity_flag != 0 && (guest_fn_a41dc_x() & 0xffu) == 1) {
        g_session_activity_flag = 0;
        g_network_service_clear_gate = 1;
        g_socket_pending_ready = 1;
        guest_fn_33630();
        g_session_state_byte = EF_U8(0x001357b0u);
        guest_fn_a42c4_x();
    }
    if (g_comms_initialized != 0 && g_comms_device_ready == 1) {
        guest_fn_a4030();
        guest_fn_34f30_x();
        if (g_session_state_byte != (uint16_t)g_dialog_active_index_count)
            guest_fn_33630();
        if (g_device_event_mode != 0) {
            now = guest_callptr0_ret_x(g_clock_callback);
            if (now - EF_U32(0x0019f334u) > 0x32u) {
                guest_fn_a3f0c_x();
                EF_U32(0x0019f334u) = guest_callptr0_ret_x(g_clock_callback);
            }
        }
    }
    if (g_comms_initialized == 0) {
        g_session_state_byte = 0xff;
        if (EF_U8(0x0012598du) != g_comms_initialize_gate) {
            guest_fn_33630();
            EF_U8(0x0012598du) = g_comms_initialize_gate;
        }
        if (g_comms_initialize_gate != 0) {
            dlg = guest_fn_a46cc_x(0x00182f34u);
            guest_destroy_named_dialog(dlg);
            dlg = guest_fn_a46cc_x(0x00182d00u);
            guest_fn_33b5c_x(dlg);
            dlg = guest_fn_a46cc_x(0x00182cd4u);
            guest_fn_33888_x(dlg);
            kind = guest_fn_a3bdc_x() & 0xffu;
            if (kind < 0x16u || kind > 0x17u) {
                guest_fn_34b2c_x();
            } else if (kind == 0x17u) {
                g_session_activity_flag = 1;
                dlg = guest_fn_a46cc_x(0x00182d00u);
                guest_fn_33b5c_x(dlg);
                dlg = guest_fn_a46cc_x(0x00182cd4u);
                guest_fn_33888_x(dlg);
            }
        }
    }
    if (g_comms_initialize_gate != EF_U8(0x0019f59au)) {
        EF_U8(0x0019f59au) = g_comms_initialize_gate;
        guest_fn_ac9e8();
    }
    if (EF_U8(0x0013583du) == 2) {
        dlg = guest_fn_a46cc_x(0x00182f40u);
        guest_emit_dialog_flag(EF_U8(dlg + 0x10u));
        guest_fn_34ea4_x();
        shutdown_device_a3da0();
        guest_fn_33630();
    }
}
