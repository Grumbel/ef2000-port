/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define WORLD_SCALE         0x00185bc4u /* double: position/velocity scale */
#define HEADING_SCALE_A     0x00185bccu /* double */
#define HEADING_SCALE_B     0x00185bd4u /* double */
#define THROTTLE_BIAS       0x00185bdcu /* double */
#define THROTTLE_SCALE_A    0x00185be4u /* double */
#define THROTTLE_SCALE_B    0x00185becu /* double */

#define UNIT_STATE_PACKET   0x14u
#define UNIT_STATE_SIZE     0x39u

static void put_word(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

static void put_dword(uint8_t *bytes, uint32_t value)
{
    put_word(bytes, (uint16_t)value);
    put_word(bytes + 2, (uint16_t)(value >> 16));
}

static int32_t scaled(double value, double scale)
{
    return (int32_t)truncate_9d72c(value * scale);
}

/* 0x54c10, 426 bytes. Broadcast the full state of unit INDEX as a 0x39-byte
 * packet 0x14, but only for units with no owner (0xff) or owned by this
 * machine. Positions (+0x61/+0x69/+0x71) and velocities (+0x27/+0x2f/+0x37)
 * go out as truncated fixed-point dwords; +0xc1 and +0x81 are rescaled into
 * a word and a byte. Bytes 0x1c..0x1d are never written by the original
 * (stack garbage); they are zero here. */
void send_unit_state_packet_54c10(uint32_t index)
{
    uint8_t bytes[UNIT_STATE_SIZE] = { 0 };
    ef_flight_group *unit = EF_FLIGHT_GROUP((int16_t)index);
    double k;
    uint32_t i;
    uint8_t owner = unit->owner;

    if (owner != 0xffu && owner != g_local_player)
        return;

    k = EF_F64(WORLD_SCALE);
    bytes[0x00] = UNIT_STATE_PACKET;
    put_word(bytes + 0x01, (uint16_t)index);
    put_dword(bytes + 0x03, (uint32_t)scaled(unit->position[1], k));
    put_dword(bytes + 0x07, (uint32_t)scaled(unit->position[2], k));
    put_dword(bytes + 0x0b, (uint32_t)scaled(unit->position[0], k));
    bytes[0x0f] = unit->mode;
    for (i = 0; i < 6u; i++)
        put_word(bytes + 0x10 + 2u * i, (uint16_t)unit->units[i]);
    bytes[0x1e] = unit->base;
    bytes[0x1f] = unit->runway;
    put_word(bytes + 0x20, (uint16_t)unit->intercept_target);
    bytes[0x22] = unit->intercept_kind;
    put_word(bytes + 0x23, (uint16_t)unit->target);
    bytes[0x25] = unit->target_kind;
    bytes[0x26] = unit->active;
    bytes[0x27] = unit->waypoint;
    bytes[0x28] = unit->formation;
    put_dword(bytes + 0x29, (uint32_t)scaled(unit->intercept_position[0], k));
    put_dword(bytes + 0x2d, (uint32_t)scaled(unit->intercept_position[1], k));
    put_dword(bytes + 0x31, (uint32_t)scaled(unit->intercept_position[2], k));
    put_word(bytes + 0x35, (uint16_t)(int32_t)truncate_9d72c(
        unit->attack_heading * EF_F64(HEADING_SCALE_A) * EF_F64(HEADING_SCALE_B)));
    bytes[0x37] = unit->attack_weapon;
    bytes[0x38] = (uint8_t)(int32_t)truncate_9d72c(
        (unit->heading + EF_F64(THROTTLE_BIAS))
        * EF_F64(THROTTLE_SCALE_A) * EF_F64(THROTTLE_SCALE_B));
    emit_command_packet(bytes, UNIT_STATE_SIZE);
}

/* 0x54ba0, 109 bytes. Packet 0x25: copy three dwords and a byte into the
 * ground site in word +1. */
void receive_ground_site_position(ef_addr32 message)
{
    ef_addr32 record = g_ground_sites + (uint32_t)(int32_t)(int16_t)EF_U16(message + 1u) * 69u;
    EF_U32(record + 7u) = EF_U32(message + 3u);
    EF_U32(record + 0xbu) = EF_U32(message + 7u);
    EF_U32(record + 0xfu) = EF_U32(message + 0xbu);
    EF_U8(record + 0x13u) = EF_U8(message + 0xfu);
}
