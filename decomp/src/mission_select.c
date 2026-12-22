/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Filling the mission selection list with the flyable groups. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define GROUP_LIST 0x00137960u     /* first group node, next at +4 */
#define PLAYER_RANK 0x001379a0u    /* int16 */
#define PILOT_MODE 0x00125839u     /* byte */
#define PILOTS_FREE 0x001357b0u    /* int16 */
#define PAIRS 0x00197370u          /* (group id, flight) word pairs */
#define PAIR_COUNT 0x0019769au     /* int16 */
#define FLIGHT_SIZE 0x7cu
#define ENTRY_SIZE 0x19u

/* 0x94fc, 801 bytes. Walk the missions (0xb4aec/0xb4cdc over 0x137958) and,
 * for each, the groups of the same mission number (+0xe) that are not done
 * (+9 == 0) and not of kind 1 (+0xa). Each idle flight (byte 0 and word
 * +0x1e clear) whose first and last waypoint ranks (+0x10 of the 25-byte
 * entries at +0x20) fit the player's rank 0x1379a0 is listed as (group id
 * +0x10, flight) at 0x197370; with 0x125839 set only the first flight is
 * listed, and only if the group has enough free pilots (0x1357b0). Kind 2
 * groups are limited to five, from the first two missions. The list widget
 * "missionsel" is sized to the entries, opened or closed and filled with
 * "Einsatz %d, Gruppe# %d" lines after sorting. */
void fill_mission_list_94fc(void)
{
    char line[60];
    ef_addr32 list = find_named_or_abort_a46cc(0x00180550u /* "missionsel" */);
    ef_addr32 mission;
    ef_addr32 group;
    ef_addr32 flight;
    ef_addr32 entries;
    ef_addr32 item;
    int16_t count = 0;
    int16_t kind2 = 0;
    int16_t mission_index = 0;
    int16_t number;
    int16_t limit;
    int16_t first_rank;
    int16_t last_rank;
    int16_t pilots;
    int16_t i;

    if (EF_U32(GROUP_LIST) == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018055cu /* "Null mission list ptr in setmisssel" */);
    mission = find_group_node_b4aec(0x00137958u, 0x0013795cu, 0u, 0x00137980u);
    for (i = 0; i < 10; ++i)
        EF_U16(PAIRS + (uint32_t)i * 4u) = 0xffffu;
    for (; mission != 0u; ++mission_index) {
        number = (int16_t)EF_U16(mission + 9u);
        for (group = EF_U32(GROUP_LIST); group != 0u; group = EF_U32(group + 4u)) {
            limit = (int16_t)(EF_U16(PLAYER_RANK) + 8u);
            if (EF_U8(group + 9u) != 0u || EF_U8(group + 0xau) == 1u ||
                (int16_t)EF_U16(group + 0xeu) != number)
                continue;
            pilots = 0;
            for (i = 0; i < (int16_t)EF_U8(group + 0x12u); ++i) {
                flight = EF_U32(group + 0x13u) + (uint32_t)(int32_t)i * FLIGHT_SIZE;
                if (EF_U8(flight) == 0u)
                    pilots += EF_U8(flight + 1u);
            }
            for (i = 0; i < (int16_t)EF_U8(group + 0x12u); ++i) {
                flight = EF_U32(group + 0x13u) + (uint32_t)(int32_t)i * FLIGHT_SIZE;
                entries = EF_U32(flight + 0x20u);
                first_rank = (int16_t)EF_U16(entries + 0x10u);
                last_rank = (int16_t)EF_U16(entries + ((int32_t)(int16_t)EF_U16(flight + 0x1cu) - 1) * ENTRY_SIZE +
                                            0x10u);
                if (EF_U8(flight) != 0u || EF_U16(flight + 0x1eu) != 0u)
                    continue;
                if (first_rank < (int16_t)EF_U16(PLAYER_RANK) && (EF_U16(PLAYER_RANK) != 0u || first_rank >= 8))
                    continue;
                if (last_rank >= limit)
                    continue;
                if (EF_U8(PILOT_MODE) != 0u && pilots < (int16_t)EF_U16(PILOTS_FREE))
                    continue;
                if (EF_U8(group + 0xau) == 2u) {
                    if (kind2 >= 5 || mission_index >= 2)
                        continue;
                    ++kind2;
                }
                if (i > 0 && EF_U8(PILOT_MODE) != 0u)
                    continue;
                EF_U16(PAIRS + (uint32_t)(int32_t)count * 4u) = EF_U16(group + 0x10u);
                EF_U16(PAIRS + 2u + (uint32_t)(int32_t)count * 4u) = (uint16_t)i;
                ++count;
            }
        }
        mission = find_child_b4cdc(mission, 0u, 0x00137958u, 0x00137980u);
    }

    EF_U16(list + 0x67u) = (uint16_t)(count * 0x14);
    resize_widget_a520c(list, (uint32_t)(int32_t)(int16_t)EF_U16(list + 0x45u),
                        count > 5 ? 0x7cu : (uint32_t)(int32_t)(int16_t)(count * 0x14 + 0x18), 0u);
    if (count == 1 || count == 0)
        close_widget_a4b80(EF_U8(list + 0x10u));
    else
        activate_widget_a4cb4(EF_U8(list + 0x10u));
    EF_U16(PAIR_COUNT) = (uint16_t)count;
    sort_pairs_946c();
    item = find_widget_checked_a78bc(list, 0x00180580u /* "1" */);
    for (i = 0; i < (int16_t)EF_U16(PAIR_COUNT); ++i) {
        guest_sprintf_a4342(ef_guest_address(line), 0x0012f682u /* "Einsatz  %d,   Gruppe#  %d" */,
                            (int32_t)(int16_t)EF_U16(PAIRS + (uint32_t)(int32_t)i * 4u) + 1,
                            (int32_t)(int16_t)EF_U16(PAIRS + 2u + (uint32_t)(int32_t)i * 4u) + 1);
        if (item != 0u) {
            show_widget_a7588(item, ef_guest_address(line));
            item = EF_U32(item + 0x21u);
        }
    }
}
