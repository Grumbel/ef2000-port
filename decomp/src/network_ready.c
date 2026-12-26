/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Waiting until all players of a network game are ready. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x558b0, 117 bytes. Finish the pending marker round: mark this player ready and update the scene. */
void finish_marker_round_558b0(void)
{
    if (g_round_finish_pending != 0) {
        g_round_finish_pending = 0;
        g_network_players[0].ready = 1;
        g_network_players[g_local_player].ready = 1;
        count_ready_network_players();
        if (g_message_filter == 0) {
            if ((int16_t)g_player_unit > (int16_t)g_indexed_object_count)
                ui_report_missing_record(0x00185c3cu);
            configure_scene_feature((int16_t)g_player_unit);
        }
    }
    send_marker_packet_1e();
}

/* 0x56ba8, 52 bytes. True when every ready word in table 0x1a5dd0 is nonzero. */
uint8_t all_ready_56ba8(void)
{
    int16_t count = g_dialog_active_index_count;
    int16_t i;

    for (i = 0; i < count; i++) {
        if (EF_U16(0x001a5dd0u + (uint32_t)((int32_t)i * 2)) == 0)
            return 0;
    }
    return 1;
}

/* 0x56bdc, 159 bytes. Announce readiness (command 0x4d) until everyone answers or 150 ticks pass. */
void announce_ready_56bdc(void)
{
    ef_packet_plain packet;
    int16_t count = g_dialog_active_index_count;
    int16_t i = 0;
    uint32_t deadline;

    packet.opcode = EF_PACKET_END_FLIGHT;
    if (count > 0) {
        do {
            EF_U16(0x001a5dd0u + (uint32_t)((int32_t)i * 2)) = 0;
            i++;
        } while (i < count);
    }
    EF_U16(0x001a5dd0u + (uint32_t)g_local_player * 2u) = 1;
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x96u;
    while ((all_ready_56ba8() & 0xffu) == 0 && g_flight_finished == 0
           && guest_callptr0_ret_x(g_clock_callback) < deadline) {
        EF_SEND_PACKET(packet);
        flush_pending_bytes_a3f30();
        wait_for_counter_15f748(5);
        get_net_data_581b0();
    }
    g_flight_finished = 1;
}

/* 0x56cbc, 15 bytes. Mark the ready word of the unit in a message at +1 (table 0x1a5dd0). */
void mark_ready_56cbc(ef_addr32 message)
{
    EF_U16(0x001a5dd0u + (uint32_t)((int32_t)EF_PACKET(unit, message)->index * 2)) = 1;
}

/* 0x56efc, 15 bytes. Packet 0x33: the player in word +1 has received the
 * text. */
void mark_text_received(ef_addr32 message)
{
    EF_U16(0x001a5dc0u + (uint32_t)((int32_t)EF_PACKET(unit, message)->index * 2)) = 1;
}

/* 0x56ffc, 52 bytes. True when every ready word in table 0x1a5de0 is nonzero. */
uint8_t all_ready_56ffc(void)
{
    int16_t count = g_dialog_active_index_count;
    int16_t i;

    for (i = 0; i < count; i++) {
        if (EF_U16(0x001a5de0u + (uint32_t)((int32_t)i * 2)) == 0)
            return 0;
    }
    return 1;
}

/* 0x57030, 152 bytes. Announce readiness (command 0x36) until everyone answers or 100 ticks pass. */
void announce_ready_57030(void)
{
    ef_packet_plain packet;
    int16_t count = g_dialog_active_index_count;
    int16_t i = 0;
    uint32_t deadline;

    packet.opcode = EF_PACKET_QUERY_READY;
    if (count > 0) {
        do {
            EF_U16(0x001a5de0u + (uint32_t)((int32_t)i * 2)) = 0;
            i++;
        } while (i < count);
    }
    EF_U16(0x001a5de0u + (uint32_t)g_local_player * 2u) = 1;
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x64u;
    while ((all_ready_56ffc() & 0xffu) == 0 && g_flight_finished == 0
           && guest_callptr0_ret_x(g_clock_callback) < deadline) {
        EF_SEND_PACKET(packet);
        flush_pending_bytes_a3f30();
        wait_for_counter_15f748(2);
        get_net_data_581b0();
    }
}

/* 0x570c8, 51 bytes. */
void send_player_57_570c8(void)
{
    ef_packet_player packet;

    configure_navigation_record(EF_LOCALIZED(0x0012f3d3u));
    packet.opcode = EF_PACKET_ANSWER_READY;
    packet.value = g_local_player;
    EF_SEND_PACKET(packet);
    flush_pending_bytes_a3f30();
}

/* 0x570fc, 19 bytes. Mark the ready word indexed by the message byte at +1 (table 0x1a5de0). */
void mark_ready_570fc(ef_addr32 message)
{
    EF_U16(0x001a5de0u + (uint32_t)EF_PACKET(player, message)->value * 2u) = 1;
}

/* 0x7e5a0, 205 bytes. Mark unowned players as ours and resend until all players answer or time runs out. */
uint8_t claim_players_7e5a0(void)
{
    uint32_t deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;
    int16_t pending;

    do {
        int16_t count = g_flight_count;
        int16_t i = 0;

        wait_for_counter_15f748(0x1e);
        pending = 0;
        if (count > 0) {
            do {
                ef_flight_group *player = EF_FLIGHT_GROUP(i);

                if (player->owner == 0xfe)
                    player->owner = g_local_player;
                if (EF_FLIGHT_GROUP(i)->owner != g_local_player) {
                    send_flight_state_request(i);
                    pending++;
                }
                i++;
            } while (i < g_flight_count);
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
    g_network_players[g_local_player].ready = 0;
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;
    pending = g_network_players_ready;
    if (pending != 0) {
        while (g_flight_finished == 0 && guest_callptr0_ret_x(g_clock_callback) < deadline) {
            send_command_1d();
            guest_fn_58094();
            wait_for_counter_15f748(0x1e);
            get_net_data_581b0();
            if (g_network_players_ready == 0)
                break;
        }
    }
    return 1;
}

/* 0x7e7e0, 187 bytes. Wait for the pending round to clear, then mark this player ready. */
void wait_round_clear_7e7e0(void)
{
    uint32_t deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;

    if (g_round_finish_pending != 0) {
        while (g_flight_finished == 0 && guest_callptr0_ret_x(g_clock_callback) < deadline) {
            wait_for_counter_15f748(0x1e);
            get_net_data_581b0();
            guest_fn_58094();
            if (g_round_finish_pending == 0)
                break;
        }
    }
    if (guest_callptr0_ret_x(g_clock_callback) >= deadline) {
        g_network_players[0].ready = 1;
        g_round_finish_pending = 0;
        g_network_players[g_local_player].ready = 1;
        count_ready_network_players();
        if (g_message_filter == 0) {
            if ((int16_t)g_player_unit > (int16_t)g_indexed_object_count)
                ui_report_missing_record(0x00188698u);
            configure_scene_feature((int16_t)g_player_unit);
        }
    }
}

/* 0x7eccc, 216 bytes. Wait until the counter at 0x127da4 reaches the target at 0x12583a. */
void wait_target_count_7eccc(void)
{
    uint32_t deadline;

    g_network_players[g_local_player].ready = 1;
    count_ready_network_players();
    deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;
    if (g_network_player_count <= g_network_players_ready)
        return;
    while (g_flight_finished == 0 && guest_callptr0_ret_x(g_clock_callback) < deadline) {
        if (g_network_players_ready < g_network_player_count)
            send_command_1f();
        guest_fn_58094();
        wait_for_counter_15f748(0x1e);
        get_net_data_581b0();
        guest_fn_58094();
        draw_roster_list_7eda4();
        if (g_keyboard_held_keys[1] != 0
            || ((g_keyboard_held_keys[42] != 0 || g_keyboard_held_keys[54] != 0) && g_keyboard_held_keys[16] != 0)) {
            g_network_player_count = g_network_players_ready;
            return;
        }
        update_frame_time();
        if (g_network_players_ready >= g_network_player_count)
            break;
    }
}

/* 0x56c7c, 20 bytes. Run 0x56c90 with mode 1 and set the flag word. */
void run_mode_one_56c7c(uint32_t a)
{
    guest_fn_56c90_m(a, 1);
    g_flight_finished = 1;
}

/* 0x56c90, 42 bytes. Packet 4e plus marker as a zero-extended word, then 0xa3f30. */
void send_marker_word_packet_4e(void)
{
    ef_packet_unit packet;

    packet.opcode = EF_PACKET_END_FLIGHT_RECEIVED;
    packet.index = g_local_player;
    EF_SEND_PACKET(packet);
    flush_pending_bytes_a3f30();
}

/* 0x56ed0, 42 bytes. As 0x56c90 with opcode 0x33. */
void send_marker_word_packet_33(void)
{
    ef_packet_unit packet;

    packet.opcode = EF_PACKET_TEXT_RECEIVED;
    packet.index = g_local_player;
    EF_SEND_PACKET(packet);
    flush_pending_bytes_a3f30();
}

/* 0x56fe8, 17 bytes. If the grid marker is zero set byte 0x1264e1 to 1. */
void flag_marker_zero(void)
{
    if (g_local_player == 0)
        g_external_players_gone = 1;
}
