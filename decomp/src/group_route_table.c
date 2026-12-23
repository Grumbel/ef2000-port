/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The table of routes and flights of the mission groups. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x49cd4, 86 bytes. Copy the row words selected by an object's count into the 0x1a5280 list. */
void copy_row_words_49cd4(ef_addr32 object)
{
    ef_addr32 rows = g_mission_groups;
    int16_t source = 0;
    uint32_t dest = 0;

    while (source < (int16_t)EF_U8(object + 0x12u)) {
        int32_t row = g_player_mission_group;
        ef_addr32 entry = (ef_addr32)(row * 0x11) + rows + (uint32_t)((int32_t)source * 2);

        EF_U16(0x001a5280u + (uint32_t)(int32_t)(int16_t)dest * 2u) = EF_U16(entry + 1u);
        source++;
        dest++;
    }
    g_match_group_count = (uint16_t)dest;
    g_mission_groups = rows;
}

/* 0x49d2c, 210 bytes. Walk the segment list to the node holding the budget in 0x1a666b. */
void seek_segment_49d2c(ef_addr32 list)
{
    ef_addr32 node = list;
    int16_t i = 0;
    int16_t count = 1;
    int16_t remaining;

    if (g_frontend_connection_mode != 3) {
        g_player_mission_flight = 0;
        g_player_mission_group = 0;
        g_player_mission_target = 0;
    }
    if (node != 0) {
        int16_t limit = (int16_t)(uint16_t)g_player_mission_group;

        while (i < limit) {
            node = EF_U32(node + 4u);
            i++;
            if (node == 0)
                break;
        }
    }
    remaining = g_local_player;
    for (;;) {
        int16_t step = EF_U8(EF_U32(node + 0x13u) + (uint32_t)g_player_mission_flight * 0x7cu + 1u);

        if (step > remaining)
            break;
        remaining = (int16_t)(remaining - step);
        g_player_mission_flight = (uint8_t)(g_player_mission_flight + 1u);
        while (EF_U8(EF_U32(node + 0x13u) + (uint32_t)g_player_mission_flight * 0x7cu) != 0) {
            if (count > (int16_t)EF_U8(node + 0x12u))
                ui_report_missing_record(0x001847d0u);
            g_player_mission_flight = (uint8_t)(g_player_mission_flight + 1u);
            count++;
        }
    }
    g_player_mission_target = (uint8_t)remaining;
}

/* 0x49f28, 171 bytes. Unit C of flight B of mission group A. A group or
 * flight that does not exist or is on the ground is a fatal error. */
uint16_t mission_group_unit(int16_t a, int16_t b, int16_t c)
{
    ef_addr32 row;
    int16_t unit;

    if (a >= (int16_t)EF_U16(0x001a53c2u))
        guest_fatal_arg3(0x00184804u, (uint32_t)(int32_t)a, (uint32_t)(int32_t)b, (uint32_t)(int32_t)c);
    row = g_mission_groups + (uint32_t)((int32_t)a * 17);
    unit = (int16_t)EF_U16(row + (uint32_t)((int32_t)b * 2) + 1u);
    if (EF_U8(row) != 0)
        guest_fatal_arg3(0x00184844u, (uint32_t)(int32_t)a, (uint32_t)(int32_t)b, (uint32_t)(int32_t)c);
    if (unit == 0xff || unit >= g_flight_count)
        guest_fatal_arg3(0x00184884u, (uint32_t)(int32_t)a, (uint32_t)(int32_t)b, (uint32_t)(int32_t)c);
    return (uint16_t)EF_FLIGHT_GROUP(unit)->units[c];
}

/* 0x4b0d0, 183 bytes. Find the segment holding the budget in 0x1357ae and publish its cell word. */
void locate_segment_4b0d0(ef_addr32 list)
{
    ef_addr32 node = list;
    uint16_t budget = g_local_machine_id;
    uint8_t found = 0;
    uint16_t index = 0;
    uint32_t group = 0;

    while (node != 0) {
        ef_addr32 segment = EF_U32(node + 0x13u) + (uint32_t)((int32_t)(int16_t)index * 0x7c);

        if (EF_U8(segment) == 0) {
            int16_t size = EF_U8(segment + 1u);

            if ((int16_t)budget < size)
                found = 1;
            else
                budget = (uint16_t)(budget - size);
        }
        if (found == 0) {
            index++;
            if ((int16_t)index >= (int16_t)EF_U8(node + 0x12u)) {
                group++;
                node = EF_U32(node + 4u);
                index = 0;
            }
        }
        if (found != 0)
            break;
    }
    if (node != 0) {
        g_player_mission_group = (uint16_t)group;
        g_player_mission_flight = (uint8_t)index;
        g_player_mission_target = (uint8_t)budget;
    } else {
        guest_fatal_arg(0x00184998u, g_local_machine_id);
    }
    g_player_unit = mission_group_unit((int16_t)g_player_mission_group,
                                               (int16_t)g_player_mission_flight, (int16_t)g_player_mission_target);
}

/* 0x82060, 125 bytes. Allocate the table of mission groups, 17 bytes each,
 * without flights. */
void allocate_mission_groups(int16_t rows)
{
    int32_t bytes = (int32_t)rows * 17;
    ef_addr32 table;
    int16_t i = 0;

    table = g_mission_groups;
    table = guest_callptr_eax_ret_x(g_allocation_callback, (uint32_t)bytes);
    g_mission_groups = table;
    guest_fn_b3fb0(table, 0, (uint32_t)bytes);
    table = g_mission_groups;
    if (rows > 0) {
        do {
            int16_t j = 0;

            do {
                EF_U16(table + (uint32_t)((int32_t)i * 17) + (uint32_t)((int32_t)j * 2) + 1u) = 0xff;
                j++;
            } while (j < 8);
            i++;
        } while (i < rows);
    }
    g_mission_groups = table;
}

/* 0x82168, 142 bytes. Claim the first free (0xff) slot in a row of eight and link both tables. */
void claim_slot_82168(int16_t owner, int16_t row, uint8_t kind)
{
    uint8_t claimed = 0;
    uint8_t i;

    for (i = 0; i < 8; i++) {
        ef_addr32 base = (ef_addr32)((int32_t)row * 0x11) + g_mission_groups;
        ef_addr32 entry = base + (uint32_t)i * 2u;

        if ((int16_t)EF_U16(entry + 1u) == 0xff && claimed == 0) {
            EF_U16(entry + 1u) = (uint16_t)owner;
            EF_U8(base) = kind;
            if (kind == 0)
                EF_FLIGHT_GROUP(owner)->mission_group = (uint16_t)row;
            else
                EF_U16(g_ground_sites + (uint32_t)((int32_t)owner * 0x45) + 0x21u) = (uint16_t)row;
            claimed = 1;
        }
    }
}

/* 0x821f8, 70 bytes. Number of a flight within mission group ROW. */
uint8_t flight_number_in_mission_group(uint16_t value, int16_t row)
{
    ef_addr32 table = g_mission_groups;
    uint8_t found = 0; /* ORIGINAL BUG: the original returns an uninitialised byte when nothing matches. */
    uint8_t i;

    for (i = 0; i < 8; i++) {
        if (value == EF_U16(table + (uint32_t)((int32_t)row * 0x11) + (uint32_t)i * 2u + 1u))
            found = i;
    }
    g_mission_groups = table;
    return found;
}
