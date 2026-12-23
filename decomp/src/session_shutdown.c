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
        if (g_network_host != 0)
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

/* 0x34ca4, 170 bytes. Start a new session: clear the flags and open the device if needed. */
void start_session_34ca4(void)
{
    uint8_t running = g_comms_initialized;

    EF_U8(0x0019f59du) = 0;
    g_session_shutdown_requested = 0;
    g_session_activity_flag = 0;
    g_session_state_byte = 0xff;
    EF_U8(0x0019f59au) = 0xff;
    if (running == 0 && g_network_player_fields_enabled == 0 && latch_decoded_key_a29cc(0) != 0) {
        uint32_t mode = g_comms_initialize_status;

        if (mode == 9) {
            ui_report_missing_record(0x00182ee4u);
        } else if (mode == 8 || mode == 0xc) {
            guest_fn_a29f8();
            guest_fn_a2bdc();
            g_network_player_fields_enabled = 1;
        } else {
            ui_report_missing_record(0x00182f08u);
        }
    }
    guest_fn_33630();
    g_session_activity_flag = 0;
    guest_fn_a41d0();
    EF_U8(0x0019f5a4u) = 0;
    g_session_page_clock = guest_callptr0_ret_x(g_clock_callback);
}

/* 0x34d50, 68 bytes. Show the 60-step progress sequence, waiting five clock ticks per step. */
void run_progress_delay_34d50(void)
{
    int32_t step;

    g_outgoing_packet_type = 7;
    for (step = 0; step < 0x3c; step++) {
        guest_fn_a3eac_args(0x00125921u, 0x14u);
        g_transfer_clock = guest_callptr0_ret_x(g_clock_callback);
        while (guest_callptr0_ret_x(g_clock_callback) - g_transfer_clock < 5u)
            ;
    }
}

/* 0x34e18, 140 bytes. Wait for the device to stop, then shut it down and clear the session. */
void end_session_34e18(void)
{
    g_session_activity_flag = 0;
    guest_fn_a41c8();
    if (g_comms_initialized != 0 && g_network_host != 0) {
        g_session_page_clock = guest_callptr0_ret_x(g_clock_callback);
        while (guest_callptr0_ret_x(g_clock_callback) - g_session_page_clock < 0x64u)
            guest_fn_a4030();
    }
    if (g_comms_initialized != 0) {
        if (g_comms_device_ready == 0
            || (g_network_host != 0 && g_dialog_active_index_count < 2)) {
            shutdown_device_a3da0();
            clear_session_34ea4();
        }
    }
    /* 0x34e93 jumps to the return of the function before this one. */
    if (g_comms_initialize_gate == 0)
        return;
    guest_fn_a3e04();
    g_session_state_byte = 0xff;
    clear_session_34ea4();
}

/* 0x34ea4, 139 bytes. Clear the session flags and check the device state in mode 3. */
void clear_session_34ea4(void)
{
    g_session_activity_flag = 0;
    g_network_service_clear_gate = 0;
    g_network_session_ready = 0;
    g_linked_session = 0;
    g_custom_player_mode = 0;
    g_network_game = 0;
    g_local_player = 0;
    g_session_state_byte = 0xff;
    g_sim_scenario_texture = 0;
    if (g_network_driver_mode == 3) {
        if (g_network_provider_selected != 0) {
            if ((guest_fn_e1780() & 0xffu) == 0 && (guest_fn_e1744(g_selected_network_service) & 0xffu) == 0)
                ui_report_missing_record(0x00182d98u);
        }
        if (g_network_host != 0)
            guest_fn_a4d90(0x00182cf4u);
    }
}

/* 0x34390, 76 bytes. */
void show_notice_34390(void)
{
    ef_addr32 dialog;
    if (g_session_activity_flag != 0 || g_network_service_clear_gate != 0)
        return;
    guest_fn_e1730();
    if ((uint32_t)g_network_service_count != 0) {
        guest_fn_a4d90(0x00182db8u);
        return;
    }
    dialog = find_named_or_abort_a46cc(0x00182df0u);
    activate_widget_a4cb4(EF_U8(dialog + 0x10u));
    guest_fn_ac9a0(dialog);
}

/* 0x343dc, 109 bytes. Make sure a network service and a game are chosen
 * (names 0x125937 and 0x19f566); otherwise show the dialog "sernotselect" or
 * "gamnotselect" and return 0. */
uint8_t require_service_and_game(void)
{
    ef_addr32 dialog;
    if ((uint32_t)guest_strcmp(0x00182b34u, 0x00125937u) == 0) {
        dialog = find_named_or_abort_a46cc(0x00182dd0u);
        activate_widget_a4cb4(EF_U8(dialog + 0x10u));
        guest_fn_ac9a0(dialog);
        return 0;
    }
    if ((uint32_t)guest_strcmp(0x00182b34u, 0x0019f566u) == 0) {
        dialog = find_named_or_abort_a46cc(0x00182e00u);
        activate_widget_a4cb4(EF_U8(dialog + 0x10u));
        guest_fn_ac9a0(dialog);
        return 0;
    }
    return 1;
}
