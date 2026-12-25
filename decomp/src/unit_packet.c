/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The network packet describing one unit's state. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define BYTE_SCALE 0x00185bbcu /* 127.0 */

/* fistp of an already truncated value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

static uint8_t bit(uint32_t value, unsigned shift)
{
    return (uint8_t)((value >> shift) & 1u);
}

/* 0x000548e0, 700 bytes. Send packet 0x0b (42 bytes) with the state of
 * unit INDEX: position and orientation, the flag words +0x24/+0x26 as
 * single bits, host flag, speeds scaled to bytes (x127), altitude, the
 * target's id (-1 for none) and whether it is the player's unit. Bit 7
 * of bytes 0x17 and 0x19 and bits 3..7 of byte 0x1a are not written. */
void send_unit_state_548e0(int32_t index)
{
    ef_packet_unit_state packet;
    ef_addr32 unit;
    ef_addr32 target;
    uint32_t flags;
    uint32_t more;
    double scale;

    unit = lookup_filtered_indexed_object((int16_t)index);
    if (unit == 0u)
        return;
    packet.opcode = EF_PACKET_UNIT_STATE;
    packet.x = EF_UNIT(unit)->x;
    packet.y = EF_UNIT(unit)->y;
    packet.z = EF_UNIT(unit)->z;
    packet.pitch = EF_UNIT(unit)->pitch_word;
    packet.heading = EF_UNIT(unit)->heading_word;
    packet.roll = EF_UNIT(unit)->roll_word;
    packet.speed = EF_UNIT(unit)->speed_word;
    flags = EF_UNIT(unit)->flags | ((uint32_t)EF_UNIT(unit)->flags2 << 8);
    more = EF_UNIT(unit)->flags3;
    packet.flags = (uint8_t)((packet.flags & 0x80u) | bit(flags, 1) | (bit(flags, 2) << 1) |
                             (bit(flags, 3) << 2) | (bit(more, 5) << 3) |
                             ((g_player_loss_lockout != 0u ? 1u : 0u) << 4) | (bit(more, 2) << 5) |
                             (bit(flags, 0) << 6));
    packet.target = EF_UNIT(unit)->target;
    scale = EF_F64(BYTE_SCALE);
    packet.tracking = (int8_t)store_integer(truncate_9d72c(EF_UNIT(unit)->tracking * scale));
    packet.threat = EF_UNIT(unit)->threat;
    packet.threat_tracking = (int8_t)store_integer(truncate_9d72c(scale * EF_UNIT(unit)->threat_tracking));
    packet.unit = EF_UNIT(unit)->id;
    packet.state = (uint8_t)((packet.state & 0x80u) | bit(flags, 6) | (bit(flags, 10) << 1) |
                             ((EF_UNIT(unit)->on_ground & 1u) << 2) | ((EF_UNIT(unit)->ecm_on & 1u) << 3) |
                             ((EF_UNIT(unit)->attached & 1u) << 4) | ((EF_UNIT(unit)->hose & 3u) << 5));
    packet.tanker = EF_UNIT(unit)->tanker;
    packet.hose_slot = (uint8_t)((packet.hose_slot & 0xf8u) | (EF_UNIT(unit)->hose_slot & 7u));
    packet.mode = EF_UNIT(unit)->mode;
    packet.fuel = (int16_t)store_integer(truncate_9d72c(EF_UNIT(unit)->fuel));
    target = EF_UNIT(unit)->missile;
    packet.missile = target != 0u ? EF_S16(target + 0x51u) : (int16_t)-1;
    packet.parts_and_player = (uint8_t)(((EF_UNIT(unit)->unknown_45 & 0x1fu) << 3) |
                             ((int16_t)index == g_watched_unit ? 1u : 0u));
    append_packet_a3f74(ef_guest_address(&packet), sizeof(packet));
}
