/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Weapons left on units and flights, and using them up. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x16d60, 255 bytes. Count down the 20 three-byte slots of the given kind by the given amount. */
void count_down_slots_16d60(ef_addr32 base, uint8_t kind, int16_t amount)
{
    int16_t i;

    for (i = 0; i < 0x14; i++) {
        ef_addr32 slot = base + (uint32_t)((int32_t)i * 3);

        if (EF_U8(slot + 0x19bu) != kind)
            continue;
        if (amount >= (int16_t)EF_U16(slot + 0x19cu)) {
            int32_t type;

            amount = (int16_t)(amount - (int16_t)EF_U16(slot + 0x19cu));
            if (g_flight_world_active != 0) {
                type = (int32_t)EF_U32(slot + 0x198u) >> 24;
                if (type != 9 && type != 0x14) {
                    update_station_part_8f22c((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                    if (g_network_game != 0)
                        send_object_state_packet((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                }
            }
            EF_U16(base + (uint32_t)((int32_t)i * 3) + 0x19cu) = 0;
        } else {
            int16_t left = (int16_t)(EF_U16(slot + 0x19cu) - amount);

            EF_U16(slot + 0x19cu) = (uint16_t)left;
            if (g_flight_world_active != 0 && left == 0) {
                int32_t type = (int32_t)EF_U32(slot + 0x198u) >> 24;

                if (type != 9 && type != 0x14) {
                    update_station_part_8f22c((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                    if (g_network_game != 0)
                        send_object_state_packet((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                }
            }
        }
    }
}

/* 0x173c4, 112 bytes. Scan the owner's linked units for a slot code of 6 or 0x15. */
uint32_t find_special_slot_173c4(int16_t owner)
{
    int32_t member;

    for (member = 0; member < 7; member++) {
        uint32_t linked = (uint16_t)EF_FLIGHT_GROUP(owner)->units[member];
        ef_addr32 unit;
        int32_t slot;

        if (linked == 0xff)
            continue;
        unit = lookup_filtered_indexed_object((int16_t)linked);
        if (unit == 0)
            continue;
        for (slot = 0; slot < 0x14; slot++) {
            uint16_t code = (uint16_t)(int16_t)(int8_t)EF_U8(unit + 0x19bu + (uint32_t)slot * 3u);

            if (code == 6)
                return 6;
            if (code == 0x15)
                return 0x15; /* the original leaves the high word of EAX unspecified here */
        }
    }
    return 0;
}

/* 0x17434, 63 bytes. Search the 20 three-byte slots of a unit for kind 6 or 0x15. */
uint32_t find_slot_kind_17434(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    ef_addr32 slot;
    uint32_t i;

    if (unit == 0)
        return 0;
    slot = unit + 0x19bu;
    for (i = 0; i < 0x14u; i++, slot += 3u) {
        uint16_t kind = (uint16_t)(int16_t)(int8_t)EF_U8(slot);

        if (kind == 6u)
            return 6;
        if (kind == 0x15u)
            return (unit & 0xffff0000u) | 0x15u; /* only AX is set by the original */
    }
    return 0;
}

/* 0x17538, 95 bytes. Take one charge from the first of the ten word slots that has one. */
uint32_t take_charge_17538(int16_t index)
{
    ef_addr32 slot = g_ground_sites + (uint32_t)((int32_t)index * 69) + 0x28u;
    uint32_t i;

    for (i = 0; i < 10; i++, slot += 2u) {
        uint16_t id = EF_U16(slot);
        ef_addr32 object;
        ef_addr32 state;
        uint16_t charges;

        if (id == 0)
            continue;
        object = guest_lookup_object_8ffe8((int16_t)id);
        state = EF_U32(object + 0x48u);
        charges = EF_U16(state + 0x1cu);
        if (charges != 0) {
            EF_U16(state + 0x1cu) = (uint16_t)(charges - 1u);
            return 1;
        }
    }
    return 0;
}

/* 0x755c8, 85 bytes. Sum the weights of the unit's slots whose class equals filter. */
uint32_t sum_slot_weights_755c8(int16_t unit_id, uint8_t filter)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    uint32_t total = 0;
    uint8_t i;

    if (unit == 0)
        return 0;
    for (i = 0; i < 0x13; i++) {
        ef_addr32 slot = unit + (uint32_t)i * 3u;
        int32_t kind = (int32_t)EF_U32(slot + 0x198u) >> 24;

        if (EF_U8(0x0012bc94u + (uint32_t)(kind * 0x91)) == filter)
            total = (total & 0xffff0000u) | (uint16_t)(total + EF_U16(slot + 0x19cu));
    }
    return total;
}

/* 0x84a80, 60 bytes. Does the unit own a slot of kind 0x21 or 0x22? */
uint8_t unit_has_slot_84a80(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    int16_t i;

    if (unit == 0)
        return 0;
    for (i = 0; i < 0x14; i++) {
        int32_t kind = (int32_t)EF_U32(unit + (uint32_t)((int32_t)i * 3) + 0x198u) >> 24;

        if (kind == 0x22 || kind == 0x21)
            return 1;
    }
    return 0;
}

/* 0x8600c, 179 bytes. Find the next slot after the current one that holds the given kind. */
uint16_t find_next_slot_8600c(uint8_t kind)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    int32_t type = (int32_t)EF_U32(unit + 0x1d4u) >> 24;
    int16_t index = (int8_t)EF_U8(unit + 0x1d7u);
    int16_t wanted;

    if (type == 0x14)
        return 0x14;
    wanted = (int8_t)EF_U8(unit + (uint32_t)(type * 3) + 0x19bu);
    for (;;) {
        ef_addr32 slot;
        int32_t slot_type;

        index = (int16_t)(index + 1);
        if (index >= 0x14)
            index = 0;
        if (index == (int8_t)EF_U8(unit + 0x1d7u))
            return 0x14;
        slot = unit + (uint32_t)((int32_t)index * 3);
        slot_type = (int32_t)EF_U32(slot + 0x198u) >> 24;
        if (kind != EF_U8(0x0012bc94u + (uint32_t)(slot_type * 0x91)))
            continue;
        if ((int8_t)EF_U8(slot + 0x19bu) != wanted)
            continue;
        if (EF_U16(slot + 0x19cu) == 0)
            continue;
        if (slot_type == 0x21 || slot_type == 0x22)
            continue;
        return (uint16_t)index;
    }
}
