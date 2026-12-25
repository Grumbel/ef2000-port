/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Counters and names of the network players. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x6330, 81 bytes. Count down a timer for an active object; call 0x56a4c and rewind on underflow. */
void tick_object_timer_6330(ef_addr32 object)
{
    uint8_t flags;
    int16_t value;

    if (object == 0 || g_flight_finished != 0)
        return;
    flags = EF_U8(object + 0x24u);
    if ((flags & 4u) != 0 || (flags & 8u) != 0)
        return;
    if (g_network_game == 0)
        return;
    value = (int16_t)(EF_U16(0x00121e4cu) - g_simulation_tick_step);
    EF_U16(0x00121e4cu) = (uint16_t)value;
    if (value < 0) {
        send_owner_summary_56a4c();
        EF_U16(0x00121e4cu) = (uint16_t)(EF_U16(0x00121e4cu) + 0x32u);
    }
}

/* 0x56208, 94 bytes. Clear ten 55-byte record counters and the 80x8 ready-word grid. */
void clear_score_counters(void)
{
    int16_t i;
    int16_t row;

    for (i = 0; i < 10; i++) {
        EF_U16((uint32_t)((int32_t)i * 0x37) + 0x001a63cau) = 0;
        EF_U16((uint32_t)((int32_t)i * 0x37) + 0x001a63c8u) = 0;
    }
    for (row = 0; row < 0x50; row++) {
        int16_t column;

        for (column = 0; column < 8; column++)
            EF_U16((uint32_t)((int32_t)row << 4) + (uint32_t)column * 2u + 0x001a5df0u) = 0;
    }
}

/* 0x562d8, 61 bytes. Bump the per-slot counter of the first record whose key equals value. */
void bump_counter_562d8(uint32_t key, int16_t slot)
{
    int16_t i;
    uint8_t found = 0;

    for (i = 0; ; ) {
        ef_addr32 record = (uint32_t)((int32_t)i * 0x37);

        if (key == EF_U32(0x001a63f3u + record)) {
            found = 1;
            if (slot < 8)
                EF_U8(0x001a63c0u + record + (uint32_t)(int32_t)slot) += found;
        }
        i++;
        if (found != 0)
            break;
        if (i >= 10)
            break;
    }
}

/* 0x56a4c, 166 bytes. Send packet 0x12 with the local owner's name and counters. */
void send_owner_summary_56a4c(void)
{
    ef_packet_score packet = {0};
    uint32_t owner = g_local_player;
    uint32_t i;

    if ((int32_t)owner >= 8)
        return;
    packet.opcode = EF_PACKET_SCORE;
    packet.player = (int16_t)owner;
    packet.unit = (int16_t)g_player_unit;
    for (i = 0; i < sizeof(packet.name); i++) {
        packet.name[i] = g_custom_player_names[owner][i];
        if (packet.name[i] == 0)
            break;
    }
    owner = g_local_player;
    packet.kills = (uint16_t)g_scoreboard_kills[owner];
    packet.losses = (uint16_t)g_scoreboard_losses[owner];
    packet.bonus = (uint16_t)g_scoreboard_bonus[owner];
    packet.paused = g_local_paused;
    packet.finished = EF_U8(0x00126518u);
    g_player_pause_timer[owner] = (uint8_t)(packet.paused * 0xf4u);
    EF_SEND_PACKET(packet);
}

/* 0x56af4, 179 bytes. Store an owner summary message: name, counters and flags. */
void apply_owner_summary_56af4(ef_addr32 message)
{
    const ef_packet_score *packet = EF_PACKET(score, message);

    copy_string_9d749(ef_guest_address(g_custom_player_names[packet->player]), ef_guest_address(packet->name));
    if (packet->player < 8) {
        if (packet->finished != 0 && ((uint32_t)unit_is_a_players(packet->unit) & 0xffu) != 0)
            g_flight_finished = 1;
        EF_S16(0x001a63b0u + (uint32_t)(packet->player * 2)) = packet->unit;
        g_scoreboard_kills[packet->player] = (int16_t)packet->kills;
        g_scoreboard_losses[packet->player] = (int16_t)packet->losses;
        g_scoreboard_bonus[packet->player] = (int16_t)packet->bonus;
        g_player_pause_timer[packet->player] = (uint8_t)(packet->paused * 0xf4u);
    }
    if (g_network_host != 0)
        g_scoreboard_cooldown = 0xc8;
}

/* 0x789d0, 58 bytes. Store the text line (122 bytes) of player OWNER and
 * show it for 0x118 ticks. The lines leave out this player. */
void show_player_text(uint8_t owner, ef_addr32 name)
{
    uint32_t index = owner;
    uint32_t offset;

    if (owner > g_local_player)
        index = (uint8_t)(owner - 1u);
    offset = index * 122u;
    copy_string_9d749(0x001f8930u + offset, name);
    EF_U16(offset + 0x001f89a8u) = 0x118;
}

/* 0x56a44. Packet 0x2d: append its record to the ring (0x8fbc8). */
uint32_t receive_ring_record(uint32_t a)
{
    return guest_tail_8fbc8(a + 1u);
}
