/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Pages and buttons of the network menus. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x33e78, 109 bytes. Open the dialog "socketerror" with message 1, or
 * message 2 for start-up status 4. */
void show_socket_error(void)
{
    ef_addr32 button = find_named_or_abort_a46cc(0x00182d6cu);
    uint8_t flag = 1;

    guest_fn_33630();
    if (g_comms_initialize_status == 4u)
        flag = 0;
    guest_fn_a73cc(button, 0x00182d78u, flag);
    guest_fn_a73cc(button, 0x00182d80u, (uint32_t)(flag ^ 1u));
    activate_widget_a4cb4(EF_U8(button + 0x10u));
    apply_a4cb4_a4d90(0x00182d88u);
}

/* 0x34a04, 52 bytes. */
void show_status_34a04(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(0x00182e64u);

    if (widget != 0) {
        wrap_text_lines_e1e6c(widget, 0x00130ef6u, 0);
        activate_widget_a4cb4(EF_U8(widget + 0x10u));
        EF_U8(0x0019f59du) = 1;
    }
}

/* 0x34a38, 45 bytes. */
void show_status_34a38(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(0x00182e64u);

    if (widget != 0) {
        wrap_text_lines_e1e6c(widget, 0x00130f14u, 0);
        activate_widget_a4cb4(EF_U8(widget + 0x10u));
    }
}

/* 0x34a68, 45 bytes. */
void show_status_34a68(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(0x00182e64u);

    if (widget != 0) {
        wrap_text_lines_e1e6c(widget, 0x00130f35u, 0);
        activate_widget_a4cb4(EF_U8(widget + 0x10u));
    }
}

/* 0x34a98, 76 bytes. Rebuild the child dialog list with the given text and return the dialog. */
ef_addr32 rebuild_child_dialog_34a98(ef_addr32 text)
{
    ef_addr32 dialog;

    guest_fn_a3e04();
    guest_fn_34ea4_x();
    dialog = find_named_or_abort_a46cc(0x00182e70u);
    /* DL still holds the 1 loaded for 0xa46cc, which preserves EDX:
     * every message child is flagged first, then the two named ones. */
    set_children_bit6(dialog, 1);
    guest_fn_a73cc(dialog, text, 0);
    guest_fn_a73cc(dialog, 0x00182e7cu, 0);
    guest_fn_a4dd0_x(dialog);
    return dialog;
}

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
        g_network_session_ready = 1;
        guest_fn_33630();
        g_session_state_byte = EF_U8(0x001357b0u);
        guest_fn_a42c4_x();
    }
    if (g_comms_initialized != 0 && g_comms_device_ready == 1) {
        guest_fn_a4030();
        guest_fn_34f30_x();
        if (g_session_state_byte != (uint16_t)g_dialog_active_index_count)
            guest_fn_33630();
        if (g_network_host != 0) {
            now = guest_callptr0_ret_x(g_clock_callback);
            if (now - g_session_page_clock > 0x32u) {
                guest_fn_a3f0c_x();
                g_session_page_clock = guest_callptr0_ret_x(g_clock_callback);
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

/* 0x35528, 59 bytes. Forget the fragments of the incoming block and expect a
 * new one. */
void reset_transfer_block(void)
{
    g_fragments_expected = 0x7fff;
    g_transfer_block_complete = 0;
    g_fragments_received = 0;
    guest_fn_b3fb0(0x0019f310u, 0, 8);
    g_incoming_block_size = 0;
}

/* 0x357a4, 70 bytes. */
void start_screen_357a4(void)
{
    if (g_session_shutdown_requested != 0)
        return;
    g_frontend_pending_latch = 1;
    stop_device_a42f4();
    recompute_total_a4030();
    recompute_total_a4030();
    g_outgoing_packet_type = 0;
    if (g_frontend_connection_mode == 3u)
        launch_group_mission_b1e0();
    copy_last_token_abe44(0x00182f24u);
}

/* 0x35cc8, 49 bytes. */
void mark_slot_35cc8(void)
{
    g_transfer_counter = 1;
    guest_fn_b3fb0(0x0019f318u, 0, 8);
    EF_U8(0x0019f318u + g_local_machine_id) = 1;
}

/* Shared body of the four button-pair helpers below. */
static void set_button_pair(ef_addr32 key, uint32_t mode, uint32_t flag)
{
    ef_addr32 button = find_named_or_abort_a46cc(key);

    if (button == 0)
        return;
    guest_fn_a520c(button, EF_S16(button + 0x45u), mode, 0);
    guest_fn_a73cc(button, 0x0018310cu, flag);
    guest_fn_a73cc(button, 0x00183104u, flag);
}

/* 0x35fbc, 71 bytes. */
void set_buttons_35fbc(void)
{
    set_button_pair(0x001830f8u, 0x86, 0);
}

/* 0x36004, 77 bytes. */
void set_buttons_36004(void)
{
    set_button_pair(0x001830f8u, 0x72, 1);
}

/* 0x36964, 71 bytes. */
void set_buttons_36964(void)
{
    set_button_pair(0x00182fb0u, 0x86, 0);
}

/* 0x369ac, 77 bytes. */
void set_buttons_369ac(void)
{
    set_button_pair(0x00182fb0u, 0x72, 1);
}

/* 0x3711c, 114 bytes. Reset the list view and load the heading string for the current page. */
void reset_list_view_3711c(void)
{
    if (g_session_shutdown_requested != 0)
        return;
    switch (g_frontend_connection_mode) {
    case 1:
        copy_last_token_abe44(0x00183274u);
        break;
    case 2:
        copy_last_token_abe44((uint16_t)g_training_mission_flag != 0 ? 0x00183280u : 0x00183288u);
        break;
    case 3:
        copy_last_token_abe44(0x0018326cu);
        break;
    default:
        break;
    }
    g_frontend_pending_latch = 1;
    stop_device_a42f4();
    guest_fn_a4030();
    guest_fn_a4030();
    g_outgoing_packet_type = 0;
}

/* 0x35748, 90 bytes. Arm the timer record unless one is already active. */
void arm_timer_record_35748(uint8_t kind, uint16_t duration, uint8_t flag)
{
    if (g_incoming_transfer_state != 0)
        ui_report_missing_record(0x00182fbcu);
    EF_U8(0x0019f5a2u) = kind;
    g_expected_packet_type = duration;
    g_received_settings = 0;
    g_incoming_transfer_kind = 2;
    g_menu_screen_next_state = flag;
    g_incoming_transfer_state = 1;
    g_incoming_settings_size = 0;
    g_transfer_last_block = 0;
}

/* 0x36054, 172 bytes. Open the named stream for playback and arm the stream state. */
void open_stream_36054(ef_addr32 name, uint8_t volume)
{
    uint32_t handle;
    uint32_t block = 0;

    if (g_outgoing_transfer_state != 0)
        ui_report_missing_record(0x00183124u);
    guest_fn_35fbc();
    g_outgoing_buffer = arena_alloc_e2a94(((uint32_t)g_packet_payload_limit) << 3);
    handle = (uint32_t)open_slot_a7900(name);
    g_session_second_handle = handle;
    if (handle != 0xffffffffu) {
        block = guest_fn_a7b3c(name);
        g_outgoing_length = block;
    }
    if (handle == 0xffffffffu || block == 0)
        guest_report_parser_enum_error(0x00183148u, name, 0);
    g_session_second_handle_owned = 1;
    EF_U32(0x0019f348u) = g_outgoing_length;
    g_outgoing_transfer_state = 2;
    g_outgoing_block_number = 0;
    g_outgoing_transfer_kind = 1;
    g_setup_screen_next_state = volume;
    EF_U32(0x0019f358u) = 0;
}

/* 0x34f30, 97 bytes. */
void scan_entries_34f30(void)
{
    uint32_t i;
    for (i = 0; i < EF_U8(g_session_id_count_ptr); ++i) {
        uint32_t type = EF_U8(g_session_id_list + i);
        uint16_t state = EF_U16(EF_U32(0x00135878u + (type << 5)) + 7u);
        if (state == 5) {
            guest_fn_ac7a8(0x00182f2cu);
            EF_U8(0x0019f5a4u) = 1;
            guest_fn_35218();
        } else if (state == 7) {
            guest_fn_34d94(0);
        }
    }
}

/* 0x35144, 85 bytes. Reset the transfer, session and page state of the
 * network menus and open "players". */
void reset_network_pages(void)
{
    g_incoming_transfer_state = 0;
    g_outgoing_packet_key = 0x43;
    g_menu_screen_state = 0;
    EF_U8(0x0019f5abu) = 0;
    g_session_first_handle_owned = 0;
    g_session_second_handle_owned = 0;
    g_incoming_transfer_kind = 0;
    g_plane_window_redrawn = 0;
    EF_U8(0x0019f5a4u) = 1;
    g_custom_player_mode = 1;
    g_network_game = 1;
    guest_fn_a4d90(0x00182f4cu);
}

/* 0x35ab8, 113 bytes. Show the text for the session kind in the widget. */
void select_screen_35ab8(ef_addr32 widget)
{
    uint8_t mode = g_frontend_connection_mode;
    uint32_t text;
    if (mode == 2) {
        wrap_text_lines_e1e6c(widget, 0x00130fc8u, 0);
    } else if (mode == 1) {
        uint8_t variant = g_kots_mode;
        if (variant == 1)
            text = 0x00132137u;
        else if (variant == 2)
            text = 0x00132155u;
        else
            text = 0x00132171u;
        wrap_text_lines_e1e6c(widget, text, 0);
        g_player_mission_group = g_local_player;
        g_player_mission_flight = 0;
        g_player_mission_target = 0;
    }
}

/* 0x35bb8, 78 bytes. */
void copy_counts_35bb8(void)
{
    g_network_player_count = EF_U8(0x001357b0u);
    g_custom_player_mode = 1;
    if (g_frontend_connection_mode != 1)
        g_player_mission_target = EF_U8(0x001357aeu);
    g_local_player = EF_U8(0x001357aeu);
    g_network_game = 1;
    if (g_frontend_connection_mode == 1)
        g_linked_session = 1;
}

/* 0x363c4, 80 bytes. Walk the list from dword 0x19f320 (next at +0x21), toggling each node by the flag bytes at 0x19f318. */
void sync_list_363c4(void)
{
    ef_addr32 node = g_network_loop_widget;
    int32_t i;
    for (i = 0; i < g_dialog_active_index_count; ++i) {
        if (EF_U8(0x0019f318u + (uint32_t)i) == 0) {
            if (!(EF_U8(node + 0x1du) & 1u))
                enable_widget_a72d8(node);
        } else if (EF_U8(node + 0x1du) & 1u) {
            clear_widget_dirty(node);
        }
        node = EF_U32(node + 0x21u);
    }
}
