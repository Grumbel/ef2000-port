/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network wait loops and session text setup, 0x558b0..0x7e7e0.
 * In the flat 32-bit guest, host stack buffers are valid guest pointers. */

/* 0x558b0, 117 bytes. Finish the pending marker round: mark this player ready and update the scene. */
void finish_marker_round_558b0(void)
{
    if (EF_U8(0x0019bc02u) != 0) {
        EF_U8(0x0019bc02u) = 0;
        EF_U8(0x001a5c32u) = 1;
        EF_U8(0x001a5c32u + (uint32_t)g_world_grid_marker * 27u) = 1;
        count_external_grid_markers();
        if (g_message_filter == 0) {
            if ((int16_t)EF_U16(0x001f71ceu) > (int16_t)g_ui_record_pool_count)
                ui_report_missing_record(0x00185c3cu);
            configure_scene_feature((int16_t)((int32_t)EF_U32(0x001f71ccu) >> 16));
        }
    }
    send_marker_packet_1e();
}

/* 0x56bdc, 159 bytes. Announce readiness (command 0x4d) until everyone answers or 150 ticks pass. */
void announce_ready_56bdc(void)
{
    uint8_t packet[1];
    int16_t count = (int16_t)(uint16_t)g_dialog_active_index_count;
    int16_t i = 0;
    uint32_t deadline;

    packet[0] = 0x4d;
    if (count > 0) {
        do {
            EF_U16(0x001a5dd0u + (uint32_t)((int32_t)i * 2)) = 0;
            i++;
        } while (i < count);
    }
    EF_U16(0x001a5dd0u + (uint32_t)g_world_grid_marker * 2u) = 1;
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x96u;
    while ((all_ready_56ba8() & 0xffu) == 0 && g_flight_finished == 0
           && guest_callptr0_ret_x(g_clock_callback) < deadline) {
        emit_command_packet(packet, 1);
        flush_pending_bytes_a3f30();
        wait_for_counter_15f748(5);
        get_net_data_581b0();
    }
    g_flight_finished = 1;
}

/* 0x57030, 152 bytes. Announce readiness (command 0x36) until everyone answers or 100 ticks pass. */
void announce_ready_57030(void)
{
    uint8_t packet[1];
    int16_t count = (int16_t)(uint16_t)g_dialog_active_index_count;
    int16_t i = 0;
    uint32_t deadline;

    packet[0] = 0x36;
    if (count > 0) {
        do {
            EF_U16(0x001a5de0u + (uint32_t)((int32_t)i * 2)) = 0;
            i++;
        } while (i < count);
    }
    EF_U16(0x001a5de0u + (uint32_t)g_world_grid_marker * 2u) = 1;
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x64u;
    while ((all_ready_56ffc() & 0xffu) == 0 && g_flight_finished == 0
           && guest_callptr0_ret_x(g_clock_callback) < deadline) {
        emit_command_packet(packet, 1);
        flush_pending_bytes_a3f30();
        wait_for_counter_15f748(2);
        get_net_data_581b0();
    }
}

/* 0x7a4a4, 106 bytes. Allocate the status text buffer, copying the description when enabled. */
void init_status_text_7a4a4(void)
{
    if ((uint32_t)g_quick_mission_flag != 0) {
        ef_addr32 text = build_status_description(0x00187ba8u);
        uint32_t length = guest_callptr_eaxedx_ret_x(g_resource_size_hook, text, 0u);
        ef_addr32 copy;

        if (length == 0)
            guest_report_parser_enum_error(0x00187bacu, text, 0);
        copy = arena_alloc_e2a94(length);
        g_buffer_start = copy;
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, text, copy);
    } else {
        g_buffer_start = arena_alloc_e2a94(0x4000u);
    }
    g_buffer_cursor = g_buffer_start;
}

/* 0x7c4fc, 119 bytes. Build a path from a name, remember it and hand a copy to the loader. */
void set_session_text_7c4fc(ef_addr32 name, uint32_t target)
{
    uint8_t path[0x90];
    ef_addr32 buf = ef_guest_address(path);
    uint32_t length;
    ef_addr32 copy = 0x001301bau;

    build_default_path_9c980(buf);
    guest_fn_9ca57(buf, 0x00187ce4u);
    guest_fn_9ca57(buf, name);
    copy_string_9d749(0x001971b4u, buf);
    length = guest_callptr_eaxedx_ret_x(g_resource_size_hook, buf, 0u);
    if (length != 0) {
        copy = arena_take_e29e8(length + 1u);
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, buf, copy);
        EF_U8(copy + length) = 0;
    }
    guest_fn_e1e6c_3(target, copy, 0);
}

/* 0x7e5a0, 205 bytes. Mark unowned players as ours and resend until all players answer or time runs out. */
uint8_t claim_players_7e5a0(void)
{
    uint32_t deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;
    int16_t pending;

    do {
        int16_t count = (int16_t)(uint16_t)g_unit_count;
        int16_t i = 0;

        wait_for_counter_15f748(0x1e);
        pending = 0;
        if (count > 0) {
            do {
                ef_addr32 player = g_world_grid_base + (uint32_t)((int32_t)i * 0xca);

                if (EF_U8(player) == 0xfe)
                    EF_U8(player) = g_world_grid_marker;
                if (EF_U8(g_world_grid_base + (uint32_t)((int32_t)i * 0xca)) != g_world_grid_marker) {
                    send_grid_marker_short_packet(i);
                    pending++;
                }
                i++;
            } while (i < (int16_t)(uint16_t)g_unit_count);
        }
        get_net_data_581b0();
        guest_fn_58094();
    } while (pending != 0 && g_flight_finished == 0
             && guest_callptr0_ret_x(g_clock_callback) < deadline);
    if (pending != 0 && g_flight_finished == 0)
        guest_report_parser_enum_error(0x00188640u, (uint32_t)(int32_t)pending, 0);
    return 1;
}

/* 0x7e758, 135 bytes. Claim the players, then send command 0x1d until the pending counter drains. */
uint8_t sync_players_7e758(void)
{
    uint8_t pending;
    uint32_t deadline;

    if ((claim_players_7e5a0() & 0xffu) == 0)
        return 0;
    if (((uint8_t)run_unit_setup_7e670() & 0xffu) == 0)
        return 0;
    EF_U8(0x001a5c32u + (uint32_t)g_world_grid_marker * 27u) = 0;
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;
    pending = g_external_grid_marked_count;
    if (pending != 0) {
        while (g_flight_finished == 0 && guest_callptr0_ret_x(g_clock_callback) < deadline) {
            send_command_1d();
            guest_fn_58094();
            wait_for_counter_15f748(0x1e);
            get_net_data_581b0();
            if (g_external_grid_marked_count == 0)
                break;
        }
    }
    return 1;
}

/* 0x7e7e0, 187 bytes. Wait for the pending round to clear, then mark this player ready. */
void wait_round_clear_7e7e0(void)
{
    uint32_t deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;

    if (EF_U8(0x0019bc02u) != 0) {
        while (g_flight_finished == 0 && guest_callptr0_ret_x(g_clock_callback) < deadline) {
            wait_for_counter_15f748(0x1e);
            get_net_data_581b0();
            guest_fn_58094();
            if (EF_U8(0x0019bc02u) == 0)
                break;
        }
    }
    if (guest_callptr0_ret_x(g_clock_callback) >= deadline) {
        EF_U8(0x001a5c32u) = 1;
        EF_U8(0x0019bc02u) = 0;
        EF_U8(0x001a5c32u + (uint32_t)g_world_grid_marker * 27u) = 1;
        count_external_grid_markers();
        if (g_message_filter == 0) {
            if ((int16_t)EF_U16(0x001f71ceu) > (int16_t)g_ui_record_pool_count)
                ui_report_missing_record(0x00188698u);
            configure_scene_feature((int16_t)((int32_t)EF_U32(0x001f71ccu) >> 16));
        }
    }
}
