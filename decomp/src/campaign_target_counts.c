/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Counting and flagging the campaign's target nodes. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9a6fc, 440 bytes. Recount the 0x31-typed nodes of the list at 0x137988 into the three counters at 0x40cfd8/da/dc by flag group, then for the request (selector word at +0x10) find the target node's flag byte and group, bump the matching counters at 0x40d00e/0x40d016/0x40d01e and the result mode at 0x40d028; returns the target's byte (upper word 0xffff when none found, as in the original). */
uint32_t classify_target_flags_9a6fc(ef_addr32 request)
{
    uint32_t node;
    uint32_t result = 0xffffffffu;
    uint32_t flag;
    uint16_t selector;
    uint32_t index;

    guest_fn_b3fb0(0x0040cfd8u, 0u, 6u);
    for (node = g_campaign_targets.head; node != 0u; node = EF_AREA(node)->next) {
        if (EF_AREA(node)->type != EF_TARGET_AIRFIELD)
            continue;
        if ((uint16_t)side_is_friendly(0u, EF_AREA(node)->side, ef_guest_address(&g_campaign_sides)))
            EF_U16(0x0040cfd8u)++;
        else if ((uint16_t)side_is_hostile(0u, EF_AREA(node)->side, ef_guest_address(&g_campaign_sides)))
            EF_U16(0x0040cfdcu)++;
        else if ((uint16_t)side_is_neutral(0u, EF_AREA(node)->side, ef_guest_address(&g_campaign_sides)))
            EF_U16(0x0040cfdau)++;
    }
    selector = EF_U16(request + 0x10u);
    if (selector <= 2u) {
        ef_addr32 entry = list_nth(ef_guest_address(&g_campaign_groups), (uint32_t)(EF_S32(request + 0x14u) >> 16));

        flag = EF_MISSION(entry)->side;
        if ((EF_S32(request + 0x18u) >> 16) == -1)
            result = (result & 0xffff0000u) | EF_MISSION_FLIGHT(entry, 0)->type;
    } else if (selector == 3u) {
        uint32_t walk = g_campaign_targets.head;

        if (EF_S16(request + 0x12u) > 0) {
            int16_t n = 0;

            do {
                n++;
                walk = EF_AREA(walk)->next;
            } while (n < EF_S16(request + 0x12u));
        }
        flag = EF_AREA(walk)->side;
        result = (result & 0xffff0000u) | EF_AREA(walk)->type;
    } else {
        return result;
    }
    if ((flag & 0xffu) == 0xffu)
        return result;
    index = (uint32_t)(EF_S32(request + 0xeu) >> 16);
    if ((uint16_t)side_is_friendly(0u, flag & 0xffu, ef_guest_address(&g_campaign_sides))) {
        g_event_counter_slot = 0u;
        EF_U16(0x0040d00eu + index * 2u)++;
    } else if ((uint16_t)side_is_neutral(0u, flag & 0xffu, ef_guest_address(&g_campaign_sides))) {
        g_event_counter_slot = 1u;
        EF_U16(0x0040d016u + index * 2u)++;
    } else if ((uint16_t)side_is_hostile(0u, flag & 0xffu, ef_guest_address(&g_campaign_sides))) {
        g_event_counter_slot = 2u;
        EF_U16(0x0040d01eu + index * 2u)++;
    }
    return result;
}

/* Original 0xb0df4 (359 bytes). Pick a random free slot number (13 - v, v
 * drawn from the cursor row plus 0..2 and clamped to 0..9, never 7, 8 or
 * 10), mark that node of LIST and update its lookup tile, then for every
 * type-0x31/0x49 node of LIST set the state byte (+0xd) of the matching
 * entries of the list at *PTR: 7 when the negative group flag is set (and
 * the state is 0), otherwise count the positive-flag matches: state 0 for the
 * first 0x31 of them, 7 after that. */
void assign_slot_flags_b0df4(ef_addr32 ptr, ef_addr32 list, ef_addr32 head)
{
    ef_addr32 node, c, rec;
    int32_t v, d;
    uint16_t count;

    do {
        uint32_t r = half_word_9c960();

        v = (int32_t)g_combat_skill_level + (int32_t)(r & 0xffffu) % 3 - 1;
        if ((int16_t)v > 9) v = 9;
        if ((int16_t)v < 0) v = 0;
        d = (int16_t)(uint16_t)(13 - v);
    } while (d == 7 || d == 10 || d == 8);
    rec = list_nth(list, (uint32_t)d);
    EF_AREA(rec)->side = 1;
    claim_map_cells_cb3c4((int32_t)EF_AREA(rec)->position.x, (int32_t)EF_AREA(rec)->position.y,
        EF_AREA(rec)->side, ef_guest_address(g_campaign_territory), ef_guest_address(&g_campaign_sides));
    lookup_tiles_cbc54(ef_guest_address(g_campaign_territory), ef_guest_address(&g_campaign_targets));
    node = EF_U32(list);
    while (node != 0u) {
        uint32_t type = EF_AREA(node)->type;

        if (type == EF_TARGET_AIRFIELD || type == EF_TARGET_PORT) {
            for (c = EF_U32(ptr); c != 0u; c = EF_MOBILE(c)->next) {
                if (EF_MOBILE(c)->position.x == EF_AREA(node)->position.x && EF_MOBILE(c)->position.y == EF_AREA(node)->position.y) {
                    if ((uint16_t)side_is_hostile(EF_MOBILE(c)->side, EF_AREA(node)->side, head) != 0u &&
                        EF_MOBILE(c)->status == EF_STATUS_OK)
                        EF_MOBILE(c)->status = EF_STATUS_RESERVED;
                }
            }
            count = 0;
            for (c = EF_U32(ptr); c != 0u; c = EF_MOBILE(c)->next) {
                if (EF_MOBILE(c)->position.x == EF_AREA(node)->position.x && EF_MOBILE(c)->position.y == EF_AREA(node)->position.y) {
                    if ((uint16_t)side_is_friendly(EF_MOBILE(c)->side, EF_AREA(node)->side, head) != 0u) {
                        if ((int16_t)count < 0x31) {
                            count++;
                            EF_MOBILE(c)->status = EF_STATUS_OK;
                        } else {
                            EF_MOBILE(c)->status = EF_STATUS_RESERVED;
                        }
                    }
                }
            }
        }
        node = EF_AREA(node)->next;
    }
}

/* 0xcaa28, 392 bytes. Prepare the ground nodes of the list HEAD. In a new
 * campaign or conflict turn the map's y axis round, choose the stocks
 * (+0x32, +0x34; random for the kinds 0x31, 0x49, 0x0b and 0x56), the grid
 * cell and the side from TABLE_A. Always clear +0x30 and +0x36, take byte +9
 * from TABLE_B and reset the parts of each node. */
void init_ground_nodes(ef_addr32 head, ef_addr32 table_a, ef_addr32 table_b)
{
    ef_addr32 node;

    for (node = EF_U32(head); node != 0u; node = EF_AREA(node)->next) {
        int32_t cell;
        int16_t count;
        int16_t i;

        if (g_campaign_conflict != 0u || g_campaign_load_mode != 0u) {
            uint32_t first = EF_AREA(node)->position.height;
            uint32_t second = EF_AREA(node)->position.y;
            uint8_t type;

            EF_AREA(node)->position.y = first;
            type = EF_AREA(node)->type;
            EF_AREA(node)->position.height = second;
            if (type == EF_TARGET_AIRFIELD || type == EF_TARGET_PORT || type == EF_TARGET_SUPPLY_DUMP || type == EF_TARGET_OIL_AND_SUPPLY_DUMP) {
                uint32_t r = (uint16_t)step_generator_a45b3();
                int32_t v;

                EF_AREA(node)->supply = (int16_t)(((int32_t)(r % 5u) + 1) * 1000);
                v = EF_AREA(node)->supply;
                EF_AREA(node)->supply_used = (int16_t)(v / 2);
            } else {
                EF_AREA(node)->supply = 1000;
                EF_AREA(node)->supply_used = 500;
            }
            EF_AREA(node)->grid_cell = (int16_t)grid_index_ca9fc((int32_t)EF_AREA(node)->position.x,
                                                              0x190 - (int32_t)EF_AREA(node)->position.y);
            cell = ((0x190 - (int32_t)EF_AREA(node)->position.y) / 10) * 0x28 + (int32_t)EF_AREA(node)->position.x / 10;
            EF_AREA(node)->country = EF_U8(table_a + (uint32_t)cell);
        }
        cell = ((0x190 - (int32_t)EF_AREA(node)->position.y) / 10) * 0x28 + (int32_t)EF_AREA(node)->position.x / 10;
        EF_AREA(node)->mission_count = 0u;
        EF_AREA(node)->active = 0u;
        EF_AREA(node)->side = EF_U8(table_b + (uint32_t)cell);
        count = EF_AREA(node)->part_count;
        for (i = 0; i < count; i = (int16_t)(i + 1)) {
            ef_mission_target *rec = EF_AREA_PART(node, i);

            rec->value = scan_code_weight_cbd30(rec->kind);
            if (g_campaign_conflict != 0u)
                rec->health = 100;
            rec->name = 0u;
            rec->uses = 0u;
            count = EF_AREA(node)->part_count;
        }
    }
}

/* 0xb059c, 236 bytes. Classify every entry of the list: entries of kind 0x31 whose type is 2 get state 2 if some other qualifying entry matches them, otherwise state 1; all others take the type byte of their group node as state (word +0x4e). */
void classify_entries_b059c(ef_addr32 list_holder, ef_addr32 head_a, ef_addr32 list_b)
{
    ef_addr32 node = EF_U32(list_holder);

    while (node != 0) {
        ef_addr32 side = find_campaign_side(EF_BASE(node)->side, head_a);
        if (EF_SIDE(side)->stance == EF_STANCE_ATTACK && EF_BASE(node)->type == EF_TARGET_AIRFIELD) {
            ef_addr32 other = EF_U32(list_holder);
            int16_t free_state = 1;
            while (other != 0 && free_state != 0) {
                if ((uint16_t)side_is_hostile(EF_BASE(node)->side, EF_BASE(other)->side, head_a) != 0
                    && EF_BASE(other)->type == EF_TARGET_AIRFIELD
                    && (uint16_t)guest_fn_b04e8_x(node, other) != 0
                    && (uint16_t)list_has_match_b0554(node, other, list_b) != 0) {
                    EF_BASE(node)->stance = 2;
                    free_state = 0;
                }
                other = EF_BASE(other)->next;
            }
            if (free_state != 0)
                EF_BASE(node)->stance = 1;
        } else {
            EF_BASE(node)->stance = EF_SIDE(side)->stance;
        }
        node = EF_BASE(node)->next;
    }
}
