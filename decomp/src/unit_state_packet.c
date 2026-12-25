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
    ef_packet_flight_state packet = {0};
    ef_flight_group *unit = EF_FLIGHT_GROUP((int16_t)index);
    double k;
    uint32_t i;
    uint8_t owner = unit->owner;

    if (owner != 0xffu && owner != g_local_player)
        return;

    k = EF_F64(WORLD_SCALE);
    packet.opcode = EF_PACKET_FLIGHT_STATE;
    packet.flight = (int16_t)index;
    packet.position_y = scaled(unit->position[1], k);
    packet.position_z = scaled(unit->position[2], k);
    packet.position_x = scaled(unit->position[0], k);
    packet.mode = unit->mode;
    for (i = 0; i < 6u; i++)
        packet.units[i] = unit->units[i];
    packet.base = unit->base;
    packet.runway = unit->runway;
    packet.intercept_target = unit->intercept_target;
    packet.intercept_kind = unit->intercept_kind;
    packet.target = unit->target;
    packet.target_kind = unit->target_kind;
    packet.active = unit->active;
    packet.waypoint = unit->waypoint;
    packet.formation = unit->formation;
    packet.intercept_position[0] = scaled(unit->intercept_position[0], k);
    packet.intercept_position[1] = scaled(unit->intercept_position[1], k);
    packet.intercept_position[2] = scaled(unit->intercept_position[2], k);
    packet.attack_heading = (int16_t)(int32_t)truncate_9d72c(
        unit->attack_heading * EF_F64(HEADING_SCALE_A) * EF_F64(HEADING_SCALE_B));
    packet.attack_weapon = unit->attack_weapon;
    packet.heading = (uint8_t)(int32_t)truncate_9d72c(
        (unit->heading + EF_F64(THROTTLE_BIAS))
        * EF_F64(THROTTLE_SCALE_A) * EF_F64(THROTTLE_SCALE_B));
    EF_SEND_PACKET(packet);
}

/* 0x54ba0, 109 bytes. Packet 0x25: the position of a ground site and
 * whether it has units left. */
void receive_ground_site_position(ef_addr32 message)
{
    const ef_packet_ground_site *packet = EF_PACKET(ground_site, message);
    ef_ground_site *site = EF_GROUND_SITE(packet->site);
    site->position_y = packet->position_y;
    site->position_height = packet->position_height;
    site->position_x = packet->position_x;
    site->active = packet->active;
}
