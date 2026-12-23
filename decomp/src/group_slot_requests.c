/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fill the open slots of every owner with group requests built from the
 * unclaimed nodes that share the owner's key. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define TYPE_COUNT        27
#define GROUP_LIMIT       8

#define POSITION_AT(positions, index) ((ef_mission_position *)ef_guest_memory_ptr(positions) + (index))

/* Node type for slot I (0..3) of an owner of kind 0, 2 or 5 (air types)
 * or of kind 1, 3 or 4. */
static uint8_t slot_type(uint8_t kind, uint16_t slot, uint8_t previous)
{
    switch (kind) {
    case 0:
    case 2:
    case 5:
        switch (slot) {
        case 0: return 0x11u;
        case 1: return 0x08u;
        case 2: return 0x13u;
        case 3: return 0x0eu;
        }
        break;
    default:
        switch (slot) {
        case 0: return 0x1au;
        case 1: return 0x16u;
        case 2:
        case 3: return 0x17u;
        }
        break;
    }
    return previous;
}

/* 0xcc90c, 1199 bytes. For every owner in the list at *OWNERS that has
 * open slots (count_open_entries_cc840), collect the key of each open slot
 * (owner position plus the slot's three words) into a temporary table and
 * count, per node type, the unclaimed groupable nodes of *NODES whose key
 * matches the owner's. The slots then take node types in a rotation that
 * depends on the owner's kind; for each slot a request is built
 * (build_group_request_ccdbc) for up to eight nodes of that type that are
 * not yet requested, so that a type with more than eight spare nodes gets a
 * request of eight and the rest of a type all in one. NEXT_ID numbers the
 * requests and the next free number is returned. */
uint16_t request_slot_groups_cc90c(int16_t next_id, uint32_t arg1, uint32_t head, ef_addr32 nodes,
                                   ef_addr32 owners, uint32_t arg4)
{
    ef_addr32 owner;

    for (owner = EF_U32(owners); owner != 0u; owner = EF_AREA(owner)->next) {
        int16_t open = (int16_t)count_open_entries_cc840(owner);
        int16_t available[TYPE_COUNT];
        int16_t requested[TYPE_COUNT];
        ef_addr32 keys, node;
        int16_t total, i, j, k;
        uint16_t slot;
        uint8_t type = 0;

        if (open == 0)
            continue;
        keys = guest_fn_cc6c0_z((uint32_t)open * (uint32_t)sizeof(ef_mission_position), 0x0018f430u, (uint32_t)(int32_t)open);
        k = 0;
        for (j = 0; j < EF_AREA(owner)->part_count; j++) {
            ef_mission_target *entry = EF_AREA_PART(owner, j);
            uint32_t state = entry->kind;

            if (state == EF_TARGET_DEFENCE_SITE || (state == EF_TARGET_RESERVED_SITE && EF_AREA(owner)->type != EF_TARGET_PORT &&
                                   EF_AREA(owner)->type != EF_TARGET_DAM)) {
                ef_mission_position *key = POSITION_AT(keys, k);

                key->x = EF_AREA(owner)->position.x;
                key->y = EF_AREA(owner)->position.y;
                key->height = EF_AREA(owner)->position.height;
                key->offset_x = entry->x;
                key->offset_y = entry->y;
                key->offset_height = entry->height;
                k++;
            }
        }

        fill_bytes_b3fb0(ef_guest_address(available), 0u, sizeof available);
        fill_bytes_b3fb0(ef_guest_address(requested), 0u, sizeof requested);
        total = 0;
        for (node = EF_U32(nodes); node != 0u; node = EF_MOBILE(node)->next) {
            if (EF_MOBILE(node)->position.x != EF_AREA(owner)->position.x ||
                EF_MOBILE(node)->position.y != EF_AREA(owner)->position.y)
                continue;
            if ((uint16_t)pair_matches_cc7e8(EF_MOBILE(node)->kind, EF_MOBILE(node)->type) == 0u &&
                (uint16_t)pair_matches_cc81c(EF_MOBILE(node)->kind, EF_MOBILE(node)->type) == 0u)
                continue;
            if (EF_MOBILE(node)->status == EF_STATUS_DEAD || EF_MOBILE(node)->status == EF_STATUS_CRIPPLED ||
                EF_MOBILE(node)->assigned != 0u)
                continue;
            total++;
            available[EF_MOBILE(node)->type]++;
        }

        if (total != 0) {
            slot = 0;
            for (i = 0; i < open; i++) {
                int32_t spare;

                slot++;
                if ((int16_t)slot > 3)
                    slot = 0;
                if (EF_AREA(owner)->side > 5u)
                    continue;
                type = slot_type(EF_AREA(owner)->side, slot, type);
                spare = (int32_t)available[type] - (int32_t)requested[type];
                if (spare > GROUP_LIMIT) {
                    next_id = (int16_t)build_group_request_ccdbc((uint32_t)(int32_t)next_id, type, GROUP_LIMIT,
                                                                 ef_guest_address(POSITION_AT(keys, i)),
                                                                 owner, arg1, head, nodes, arg4);
                    requested[type] = (int16_t)(requested[type] + GROUP_LIMIT);
                } else if (spare > 0) {
                    next_id = (int16_t)build_group_request_ccdbc((uint32_t)(int32_t)next_id, type,
                                                                 (uint8_t)(available[type] - requested[type]),
                                                                 ef_guest_address(POSITION_AT(keys, i)),
                                                                 owner, arg1, head, nodes, arg4);
                    requested[type] = (int16_t)(requested[type] + available[type]);
                }
            }
        }
        free_checked(keys);
    }
    return (uint16_t)next_id;
}
