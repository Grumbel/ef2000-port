/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* The wrappers pass EAX=pointer to their temporary stack bytes and
 * EDX=byte length into the original game helper at 0xa3f74. The host
 * dependency records bytes synchronously before the stack buffer expires. */
static void send_index_packet(uint8_t opcode, int16_t index)
{
    ef_packet_unit packet;

    packet.opcode = opcode;
    packet.index = index;
    EF_SEND_PACKET(packet);
}

/* 0x56f0c, 0x21 bytes, four caller functions. */
void send_object_state_packet(int16_t index, uint8_t value)
{
    ef_packet_station_empty packet;

    packet.opcode = EF_PACKET_STATION_EMPTY;
    packet.unit = index;
    packet.store = value;
    EF_SEND_PACKET(packet);
}

/* 0x57140, 0x1f bytes, two caller functions. */
void send_object_code_39(int16_t index)
{
    send_index_packet(EF_PACKET_TANKER_TEXT_29, index);
}

/* 0x57198, 0x1f bytes, two caller functions. */
void send_object_code_3a(int16_t index)
{
    send_index_packet(EF_PACKET_TANKER_TEXT_28, index);
}

/* 0x57684, 0x1f bytes, two caller functions. */
void send_object_code_4a(int16_t index)
{
    send_index_packet(EF_PACKET_GUN_FIRED, index);
}

/* 0x576b4, 0x1f bytes, two caller functions. */
void send_object_code_4b(int16_t index)
{
    send_index_packet(EF_PACKET_BOMB_DROPPED, index);
}

/* 0x576e4, 0x1f bytes, two caller functions. */
void send_object_code_4c(int16_t index)
{
    send_index_packet(EF_PACKET_MISSILE_FIRED, index);
}

/* 0x545b8. Tell the other machines that this player takes over unit INDEX
 * (packet 0x0c); VALUE is passed on. */
void send_unit_takeover_packet(int16_t index, uint8_t value)
{
    ef_packet_unit_request packet;

    packet.opcode = EF_PACKET_UNIT_REQUEST;
    packet.unit = index;
    packet.player = g_local_player;
    packet.granted = value;
    EF_SEND_PACKET(packet);
}

/* 0x546c0, 28 bytes. Ask the other machines for flight INDEX (packet 0x16). */
void send_flight_state_request(int16_t index)
{
    ef_packet_flight_player packet;

    packet.opcode = EF_PACKET_FLIGHT_REQUEST;
    packet.flight = index;
    packet.player = g_local_player;
    EF_SEND_PACKET(packet);
}

/* 0x56d68, 42 bytes. Packet 0x30: on the network host, take the player named
 * by byte +1 out of the player mask 0x1a662e. The shift count is masked to
 * five bits as by SHL. */
void receive_player_left(ef_addr32 record)
{
    if (g_network_host != 0) {
        uint32_t bit = 1u << (EF_PACKET(player, record)->value & 31u);
        g_player_slot_mask = (uint16_t)(g_player_slot_mask & ~bit);
    }
}

/* 0x56fa8, 35 bytes. Packet 0x34: set the mission clock. */
void receive_mission_clock(ef_addr32 record)
{
    g_mission_hour = EF_PACKET(mission_clock, record)->hour;
    g_mission_minute = EF_PACKET(mission_clock, record)->minute;
    g_mission_second = EF_PACKET(mission_clock, record)->second;
}

/* 0x57134, 9 bytes. Packet 0x38: set the time acceleration. */
void receive_time_acceleration(ef_addr32 record)
{
    g_time_acceleration_on = EF_PACKET(player, record)->value;
}

/* 0x57670, 18 bytes. Packet 0x2e: report the tactical action (0x741f0) of
 * the object named by signed word +1; 0 when there is none. */
uint32_t receive_object_action(ef_addr32 record)
{
    ef_addr32 object = lookup_filtered_indexed_object(EF_PACKET(unit, record)->index);
    if (object == 0)
        return 0;
    return guest_fn_741f0(object);
}
