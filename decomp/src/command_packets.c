/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* All eight wrappers pass EAX=pointer to their temporary stack bytes and
 * EDX=byte length into the original game helper at 0xa3f74. The host
 * dependency records bytes synchronously before the stack buffer expires. */
static void send_three_bytes(uint8_t opcode, int16_t index)
{
    uint16_t word = (uint16_t)index;
    uint8_t bytes[3];
    bytes[0] = opcode;
    bytes[1] = (uint8_t)word;
    bytes[2] = (uint8_t)(word >> 8);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x56f0c, 0x21 bytes, four caller functions. */
void send_object_state_packet(int16_t index, uint8_t value)
{
    uint16_t word = (uint16_t)index;
    uint8_t bytes[4];
    bytes[0] = 0x32;
    bytes[1] = (uint8_t)word;
    bytes[2] = (uint8_t)(word >> 8);
    bytes[3] = value;
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x57140, 0x1f bytes, two caller functions. */
void send_object_code_39(int16_t index)
{
    send_three_bytes(0x39, index);
}

/* 0x57198, 0x1f bytes, two caller functions. */
void send_object_code_3a(int16_t index)
{
    send_three_bytes(0x3a, index);
}

/* 0x57684, 0x1f bytes, two caller functions. */
void send_object_code_4a(int16_t index)
{
    send_three_bytes(0x4a, index);
}

/* 0x576b4, 0x1f bytes, two caller functions. */
void send_object_code_4b(int16_t index)
{
    send_three_bytes(0x4b, index);
}

/* 0x576e4, 0x1f bytes, two caller functions. */
void send_object_code_4c(int16_t index)
{
    send_three_bytes(0x4c, index);
}

/* 0x545b8, 0x2a bytes, two caller functions. Includes the runtime grid
 * marker at offset three, and the original low DL byte at offset four. */
void send_grid_marker_packet(int16_t index, uint8_t value)
{
    uint16_t word = (uint16_t)index;
    uint8_t bytes[5];
    bytes[0] = 0x0c;
    bytes[1] = (uint8_t)word;
    bytes[2] = (uint8_t)(word >> 8);
    bytes[3] = g_local_player;
    bytes[4] = value;
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x546c0, 0x28 bytes, three caller functions. */
void send_grid_marker_short_packet(int16_t index)
{
    uint16_t word = (uint16_t)index;
    uint8_t bytes[4];
    bytes[0] = 0x16;
    bytes[1] = (uint8_t)word;
    bytes[2] = (uint8_t)(word >> 8);
    bytes[3] = g_local_player;
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x56d68, 42 bytes. Packet 0x30: on the network host, take the player named
 * by byte +1 out of the player mask 0x1a662e. The shift count is masked to
 * five bits as by SHL. */
void receive_player_left(ef_addr32 record)
{
    if (g_network_host != 0) {
        uint32_t bit = 1u << (EF_U8(record + 1u) & 31u);
        g_player_slot_mask = (uint16_t)(g_player_slot_mask & ~bit);
    }
}

/* 0x56fa8, 35 bytes. Packet 0x34: set the mission clock. */
void receive_mission_clock(ef_addr32 record)
{
    g_mission_hour = EF_U16(record + 1u);
    g_mission_minute = EF_U16(record + 3u);
    g_mission_second = EF_U16(record + 5u);
}

/* 0x57134, 9 bytes. Packet 0x38: set the time acceleration. */
void receive_time_acceleration(ef_addr32 record)
{
    g_time_acceleration_on = EF_U8(record + 1u);
}

/* 0x57670, 18 bytes. Packet 0x2e: report the tactical action (0x741f0) of
 * the object named by signed word +1; 0 when there is none. */
uint32_t receive_object_action(ef_addr32 record)
{
    ef_addr32 object = lookup_filtered_indexed_object(EF_S16(record + 1u));
    if (object == 0)
        return 0;
    return guest_fn_741f0(object);
}
