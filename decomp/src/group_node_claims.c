/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Collecting unclaimed campaign nodes into group records. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xbe7e4 (827 bytes). For each of the CTX+0x12 group records
 * (0x7c bytes each at CTX+0x13) allocate a 22-byte-per-slot record table
 * (+0x69) and a word table (+0x78) sized by the group's count (+1), then walk
 * the node list whose head pointer is stored at HEADPTR and, for every node
 * that matches the group (owner block byte +9 below LIMIT and the key words at
 * +0x19..+0x27 matching the group index/CTX+0x10, or VALUE for CTX+0xa == 2),
 * claim it (+0x17, owner +9 incremented), clone its owner block into the next
 * slot and remember its +0x13 id, until the group's slots are full. */
void collect_group_nodes_be7e4(ef_addr32 ctx, ef_addr32 headPtr, uint32_t value, uint8_t limit)
{
    int16_t j;

    for (j = 0; EF_MISSION(ctx)->flight_count > j; j++) {
        ef_mission_flight *group = EF_MISSION_FLIGHT(ctx, j);
        uint32_t m = group->count;
        ef_addr32 node, table, ids;
        int16_t k = 0;

        node = 0u;
        node = EF_U32(headPtr);
        group->pilots = guest_fn_cc6c0_z(m * 0x16u, 0x0018ecbcu, m);
        group->unit_numbers = guest_fn_cc6c0_z(m * 2u, 0x0018ecf0u, m);
        if (node == 0u)
            continue;
        while (1) {
            ef_addr32 owner, src, slot;
            uint16_t match = 0u;

            if ((int16_t)group->count <= k)
                break;
            if (EF_U8(node + 0xbu) == 0u) {
                owner = EF_U32(node + 0x4du);
                if (EF_U8(owner + 9u) < limit) {
                    if (EF_MISSION(ctx)->type == EF_MISSION_CAP) {
                        if (EF_U16(node + 0x19u) == (uint16_t)value && EF_U16(node + 0x21u) == 0u)
                            match = 1u;
                    } else if (EF_U16(node + 0x19u) == (uint16_t)EF_MISSION(ctx)->number &&
                               (uint16_t)j == EF_U16(node + 0x21u)) {
                        match = 1u;
                    } else if (EF_U16(node + 0x1bu) == (uint16_t)EF_MISSION(ctx)->number &&
                               (uint16_t)j == EF_U16(node + 0x23u)) {
                        match = 1u;
                    } else if (EF_U16(node + 0x1du) == (uint16_t)EF_MISSION(ctx)->number &&
                               (uint16_t)j == EF_U16(node + 0x25u)) {
                        match = 1u;
                    } else if (EF_U16(node + 0x1fu) == (uint16_t)EF_MISSION(ctx)->number &&
                               (uint16_t)j == EF_U16(node + 0x27u)) {
                        match = 1u;
                    }
                }
            }
            if (match != 0u) {
                uint32_t copy;

                EF_U16(node + 0x17u) = (uint16_t)(EF_U16(node + 0x17u) + 1u);
                owner = EF_U32(node + 0x4du);
                EF_U8(owner + 9u) = (uint8_t)(EF_U8(owner + 9u) + 1u);
                copy = alloc_checked_cc744(EF_U32(EF_U32(node + 0x4du)));
                table = group->pilots;
                slot = table + (uint32_t)((int32_t)k * 0x16);
                EF_U32(slot) = copy;
                src = EF_U32(node + 0x4du);
                EF_U8(slot + 4u) = EF_U8(src + 4u);
                EF_U8(slot + 5u) = EF_U8(src + 5u);
                EF_U8(slot + 6u) = EF_U8(src + 6u);
                EF_U8(slot + 7u) = EF_U8(src + 7u);
                EF_U8(slot + 8u) = EF_U8(src + 8u);
                EF_U16(slot + 0xau) = EF_U16(src + 0xau);
                EF_U8(slot + 9u) = EF_U8(src + 9u);
                EF_U16(slot + 0xcu) = EF_U16(src + 0xcu);
                EF_U16(slot + 0xeu) = EF_U16(src + 0xeu);
                EF_U16(slot + 0x10u) = EF_U16(src + 0x10u);
                EF_U16(slot + 0x12u) = EF_U16(src + 0x12u);
                EF_U16(slot + 0x14u) = EF_U16(src + 0x14u);
                ids = group->unit_numbers;
                EF_U16(ids + (uint32_t)((int32_t)k * 2)) = EF_U16(node + 0x13u);
                k++;
            }
            node = EF_U32(node + 4u);
            if (node == 0u)
                break;
        }
    }
}

/* 0xc193c, 591 bytes. Walk the node list whose head pointer is at LISTHEAD and collect up to COLLECTION[1] unclaimed nodes whose keys at +0x3b/+0x3f equal KEYA/KEYB: allocate a word table (COLLECTION+0x78) and 22-byte record table (COLLECTION+0x69), claim each match (+9 = 1, +0x17 incremented, owner block +9 incremented), copy its owner block fields into the record and store its +0x13 id in the table. Returns the number of nodes collected. */
int32_t collect_list_entries_c193c(ef_addr32 collection, ef_addr32 listHead, uint32_t keyA, uint32_t keyB)
{
    ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(collection);
    uint32_t n = flight->count;
    ef_addr32 node;
    int32_t count;

    node = EF_U32(listHead);
    flight->unit_numbers = guest_fn_cc6c0_x(n * 2u, 0x0018ed98u);
    flight->pilots = guest_fn_cc6c0_x(n * 22u, 0x0018ed98u);
    count = 0;
    while (node != 0u) {
        if ((int16_t)count >= (int16_t)n)
            break;
        if (EF_U8(node + 0xbu) == 0u && EF_U16(node + 9u) == 0u) {
            uint8_t flag = EF_U8(node + 0xdu);

            EF_U16(node + 9u) = 1u;
            if (flag == 0u && keyA == EF_U32(node + 0x3bu) && keyB == EF_U32(node + 0x3fu)) {
                int32_t index = (int16_t)count;
                ef_addr32 idTable = flight->unit_numbers;
                ef_addr32 rec;
                ef_addr32 src;

                EF_U16(idTable + (uint32_t)index * 2u) = EF_U16(node + 0x13u);
                EF_U16(node + 0x17u) = (uint16_t)(EF_U16(node + 0x17u) + 1u);
                EF_U8(EF_U32(node + 0x4du) + 9u) = (uint8_t)(EF_U8(EF_U32(node + 0x4du) + 9u) + 1u);
                {
                    uint32_t block = alloc_checked_cc744(EF_U32(EF_U32(node + 0x4du)));

                    rec = flight->pilots + (uint32_t)index * 0x16u;
                    EF_U32(rec) = block;
                }
                src = EF_U32(node + 0x4du);
                EF_U8(rec + 4u) = EF_U8(src + 4u);
                EF_U8(rec + 5u) = EF_U8(src + 5u);
                EF_U8(rec + 6u) = EF_U8(src + 6u);
                EF_U8(rec + 7u) = EF_U8(src + 7u);
                EF_U8(rec + 8u) = EF_U8(src + 8u);
                EF_U16(rec + 0xau) = EF_U16(src + 0xau);
                EF_U8(rec + 9u) = EF_U8(src + 9u);
                EF_U16(rec + 0xcu) = EF_U16(src + 0xcu);
                EF_U16(rec + 0xeu) = EF_U16(src + 0xeu);
                EF_U16(rec + 0x10u) = EF_U16(src + 0x10u);
                EF_U16(rec + 0x12u) = EF_U16(src + 0x12u);
                EF_U16(rec + 0x14u) = EF_U16(src + 0x14u);
                count++;
                EF_U16(flight->unit_numbers + (uint32_t)index * 2u) = EF_U16(node + 0x13u);
            }
        }
        node = EF_U32(node + 4u);
    }
    return count;
}

/* Original 0xccdbc (882 bytes). Gather up to COUNT matching nodes from the
 * list whose head pointer is *UNITS (type B, unclaimed, same 64-bit key as
 * KEY, kind not 1/2 and pair-matching), claim them for request A, then create
 * the request object (type 2/0x14, 0x7c-byte group, 0x19-byte detail record),
 * insert it into the list and return A + 1. */
uint32_t build_group_request_ccdbc(uint32_t a, uint8_t b, uint8_t count, ef_addr32 key,
                                   ef_addr32 owner, uint32_t missions, ef_addr32 missions_tail,
                                   uint32_t units, uint32_t arg4)
{
    ef_addr32 table, node, req, detail;
    ef_mission_flight *flight;
    ef_mission_waypoint *waypoint;
    int16_t n = 0;
    int16_t i;

    table = guest_fn_cc6c0_x((uint32_t)count * 2u, 0x0018f454u);
    node = EF_U32(units);
    while (node != 0u && n < (int16_t)count) {
        if (EF_U8(node + 0xcu) == b && EF_U16(node + 9u) == 0u &&
            EF_U32(node + 0x3bu) == EF_U32(key) && EF_U32(node + 0x3fu) == EF_U32(key + 4u) &&
            EF_U8(node + 0xdu) != 1u && EF_U8(node + 0xdu) != 2u &&
            ((uint16_t)pair_matches_cc7e8(EF_U8(node + 0xbu), EF_U8(node + 0xcu)) != 0u ||
             (uint16_t)pair_matches_cc81c(EF_U8(node + 0xbu), EF_U8(node + 0xcu)) != 0u)) {
            EF_U16(node + 0x21u) = 0u;
            EF_U16(node + 9u) = 1u;
            EF_U16(node + 0x19u) = (uint16_t)a;
            EF_U16(owner + 0x32u) = (uint16_t)(EF_U16(owner + 0x32u) - 1u);
            EF_U16(table + (uint32_t)((int32_t)n * 2)) = EF_U16(node + 0x13u);
            n++;
        }
        node = EF_U32(node + 4u);
    }

    req = guest_fn_cc6c0_z((uint32_t)sizeof(ef_mission), 0x0018f484u, (uint32_t)sizeof(ef_mission));
    EF_MISSION(req)->kind = EF_MISSION_KIND_GROUND;
    EF_MISSION(req)->type = EF_MISSION_AIR_DEFENSE;
    EF_MISSION(req)->status = 0u;
    EF_MISSION(req)->base = -1;
    EF_MISSION(req)->flight_count = 1u;
    EF_MISSION(req)->has_awacs = 0u;
    EF_MISSION(req)->has_jstars = 0u;
    EF_MISSION(req)->side = EF_U8(owner + 9u);
    EF_MISSION(req)->number = (uint16_t)a;
    EF_MISSION(req)->flights = guest_fn_cc6c0_z(0x7cu, 0x0018f4c0u, 0x7cu);
    flight = EF_MISSION_FLIGHT(req, 0);
    flight->type = b;
    flight->count = count;
    flight->role = 3u;
    flight->status = 0u;
    flight->start.x = EF_U32(owner + 0x16u);
    flight->start.y = EF_U32(owner + 0x1au);
    flight->start.height = EF_U32(owner + 0x1eu);
    flight->start.offset_x = EF_S16(key + 0xcu);
    flight->start.offset_y = EF_S16(key + 0xeu);
    flight->start.offset_height = EF_S16(key + 0x10u);
    flight->area_kind = 0xffu;
    flight->area_name = 0u;
    fill_bytes_b3fb0(ef_guest_address(&flight->area), 0u, sizeof flight->area);
    flight->pilots = 0u;
    flight->targets = 0u;
    fill_bytes_b3fb0(ef_guest_address(flight->pylons), 0u, sizeof flight->pylons);
    flight->attack_route = 0u;
    flight->target_family = 0xffu;
    flight->target_mission = -1;
    flight->target_flight = -1;
    flight->reserved_72 = 1u;
    EF_MISSION_FLIGHT(req, 0)->unit_numbers = guest_fn_cc6c0_z((uint32_t)count * 2u, 0x0018f4f8u, 2u);
    for (i = 0; i < (int16_t)count; i++)
        EF_U16(EF_MISSION_FLIGHT(req, 0)->unit_numbers + (uint32_t)((int32_t)i * 2)) =
            EF_U16(table + (uint32_t)((int32_t)i * 2));
    flight = EF_MISSION_FLIGHT(req, 0);
    flight->speed = 0;
    flight->waypoint_count = 1;
    flight->last_waypoint = 0;
    detail = guest_fn_cc6c0_z(0x19u, 0x0018f52cu, 0x19u);
    EF_MISSION_FLIGHT(req, 0)->waypoints = detail;
    waypoint = ef_guest_memory_ptr(detail);
    waypoint->x = EF_U32(owner + 0x16u);
    waypoint->y = EF_U32(owner + 0x1au);
    waypoint->offset_x = EF_S16(key + 0xcu);
    waypoint->offset_y = EF_S16(key + 0xeu);
    waypoint->height = 0;
    waypoint->slot = 0;
    waypoint->hour = (int16_t)g_campaign_hour;
    waypoint->minute = (int16_t)g_campaign_minute;
    waypoint->second = EF_S16(0x001379a4u);
    waypoint->speed = 0;
    waypoint->action =
        ((uint16_t)node_has_negative_flag_cc468(EF_U8(owner + 9u), arg4) != 0u) ? EF_ACTION_SCAN_TO_FIRE : EF_ACTION_SCAN_TO_LOCK;
    guest_fn_bc570_x(req, missions, missions_tail);
    a++;
    if (table != 0u)
        guest_fn_cc768(table);
    return a;
}
