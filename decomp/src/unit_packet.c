/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The network packet describing one unit's state. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PACKET_UNIT_STATE 0x0b
#define PACKET_SIZE 0x2a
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

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, (uint16_t)v);
    put16(p + 2, (uint16_t)(v >> 16));
}

/* 0x000548e0, 700 bytes. Send packet 0x0b (42 bytes) with the state of
 * unit INDEX: position and orientation, the flag words +0x24/+0x26 as
 * single bits, host flag, speeds scaled to bytes (x127), altitude, the
 * target's id (-1 for none) and whether it is the player's unit. Bit 7
 * of bytes 0x17 and 0x19 and bits 3..7 of byte 0x1a are not written. */
void send_unit_state_548e0(int32_t index)
{
    uint8_t packet[PACKET_SIZE];
    ef_addr32 unit;
    ef_addr32 target;
    uint32_t flags;
    uint32_t more;
    double scale;

    unit = lookup_filtered_indexed_object((int16_t)index);
    if (unit == 0u)
        return;
    packet[0] = PACKET_UNIT_STATE;
    put32(packet + 0x01, (uint32_t)EF_UNIT(unit)->x);
    put32(packet + 0x05, (uint32_t)EF_UNIT(unit)->y);
    put32(packet + 0x09, (uint32_t)EF_UNIT(unit)->z);
    put16(packet + 0x0d, EF_UNIT(unit)->pitch_word);
    put16(packet + 0x0f, EF_UNIT(unit)->heading_word);
    put16(packet + 0x11, EF_UNIT(unit)->roll_word);
    put32(packet + 0x13, (uint32_t)EF_UNIT(unit)->speed_word);
    flags = EF_U16(unit + 0x24u);
    more = EF_U16(unit + 0x26u);
    packet[0x17] = (uint8_t)((packet[0x17] & 0x80u) | bit(flags, 1) | (bit(flags, 2) << 1) |
                             (bit(flags, 3) << 2) | (bit(more, 5) << 3) |
                             ((g_player_loss_lockout != 0u ? 1u : 0u) << 4) | (bit(more, 2) << 5) |
                             (bit(flags, 0) << 6));
    put16(packet + 0x1d, (uint16_t)EF_UNIT(unit)->target);
    scale = EF_F64(BYTE_SCALE);
    packet[0x1f] = (uint8_t)store_integer(truncate_9d72c(EF_UNIT(unit)->tracking * scale));
    put16(packet + 0x20, (uint16_t)EF_UNIT(unit)->threat);
    packet[0x22] = (uint8_t)store_integer(truncate_9d72c(scale * EF_UNIT(unit)->threat_tracking));
    put16(packet + 0x1b, (uint16_t)EF_UNIT(unit)->id);
    packet[0x19] = (uint8_t)((packet[0x19] & 0x80u) | bit(flags, 6) | (bit(flags, 10) << 1) |
                             ((EF_UNIT(unit)->on_ground & 1u) << 2) | ((EF_UNIT(unit)->ecm_on & 1u) << 3) |
                             ((EF_UNIT(unit)->attached & 1u) << 4) | ((EF_UNIT(unit)->hose & 3u) << 5));
    put16(packet + 0x28, (uint16_t)EF_UNIT(unit)->tanker);
    packet[0x1a] = (uint8_t)((packet[0x1a] & 0xf8u) | (EF_UNIT(unit)->hose_slot & 7u));
    packet[0x23] = EF_UNIT(unit)->mode;
    put16(packet + 0x24, (uint16_t)store_integer(truncate_9d72c(EF_UNIT(unit)->fuel)));
    target = EF_UNIT(unit)->missile;
    put16(packet + 0x26, target != 0u ? EF_U16(target + 0x51u) : 0xffffu);
    packet[0x18] = (uint8_t)(((EF_U8(unit + 0x45u) & 0x1fu) << 3) |
                             ((int16_t)index == g_watched_unit ? 1u : 0u));
    append_packet_a3f74(ef_guest_address(packet), PACKET_SIZE);
}
