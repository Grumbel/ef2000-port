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
    for (node = g_campaign_targets.head; node != 0u; node = EF_U32(node + 4u)) {
        if (EF_U8(node + 0xbu) != 0x31u)
            continue;
        if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 9u), 0x00137980u))
            EF_U16(0x0040cfd8u)++;
        else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 9u), 0x00137980u))
            EF_U16(0x0040cfdcu)++;
        else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 9u), 0x00137980u))
            EF_U16(0x0040cfdau)++;
    }
    selector = EF_U16(request + 0x10u);
    if (selector <= 2u) {
        ef_addr32 entry = list_nth(0x00137960u, (uint32_t)(EF_S32(request + 0x14u) >> 16));

        flag = EF_U8(entry + 0xbu);
        if ((EF_S32(request + 0x18u) >> 16) == -1)
            result = (result & 0xffff0000u) | EF_U8(EF_U32(entry + 0x13u));
    } else if (selector == 3u) {
        uint32_t walk = g_campaign_targets.head;

        if (EF_S16(request + 0x12u) > 0) {
            int16_t n = 0;

            do {
                n++;
                walk = EF_U32(walk + 4u);
            } while (n < EF_S16(request + 0x12u));
        }
        flag = EF_U8(walk + 9u);
        result = (result & 0xffff0000u) | EF_U8(walk + 0xbu);
    } else {
        return result;
    }
    if ((flag & 0xffu) == 0xffu)
        return result;
    index = (uint32_t)(EF_S32(request + 0xeu) >> 16);
    if ((uint16_t)group_flag_positive_cc22c(0u, flag & 0xffu, 0x00137980u)) {
        g_event_counter_slot = 0u;
        EF_U16(0x0040d00eu + index * 2u)++;
    } else if ((uint16_t)group_flag_zero_cc1ec(0u, flag & 0xffu, 0x00137980u)) {
        g_event_counter_slot = 1u;
        EF_U16(0x0040d016u + index * 2u)++;
    } else if ((uint16_t)group_flag_negative_cc1ac(0u, flag & 0xffu, 0x00137980u)) {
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
    EF_U8(rec + 9u) = 1;
    claim_map_cells_cb3c4((int32_t)EF_U32(rec + 0x16u), (int32_t)EF_U32(rec + 0x1au), EF_U8(rec + 9u), 0x00134d8au, 0x00137980u);
    lookup_tiles_cbc54(0x00134d8au, 0x00137988u);
    node = EF_U32(list);
    while (node != 0u) {
        uint32_t type = EF_U8(node + 0xbu);

        if (type == 0x31u || type == 0x49u) {
            for (c = EF_U32(EF_U32(ptr)); c != 0u; c = EF_U32(c + 4u)) {
                if (EF_U32(c + 0x3bu) == EF_U32(node + 0x16u) && EF_U32(c + 0x3fu) == EF_U32(node + 0x1au)) {
                    if ((uint16_t)group_flag_negative_cc1ac(EF_U8(c + 0xeu), EF_U8(node + 9u), head) != 0u &&
                        EF_U8(c + 0xdu) == 0u)
                        EF_U8(c + 0xdu) = 7;
                }
            }
            count = 0;
            for (c = EF_U32(EF_U32(ptr)); c != 0u; c = EF_U32(c + 4u)) {
                if (EF_U32(c + 0x3bu) == EF_U32(node + 0x16u) && EF_U32(c + 0x3fu) == EF_U32(node + 0x1au)) {
                    if ((uint16_t)group_flag_positive_cc22c(EF_U8(c + 0xeu), EF_U8(node + 9u), head) != 0u) {
                        if ((int16_t)count < 0x31) {
                            count++;
                            EF_U8(c + 0xdu) = 0;
                        } else {
                            EF_U8(c + 0xdu) = 7;
                        }
                    }
                }
            }
        }
        node = EF_U32(node + 4u);
    }
}

/* 0xcaa28, 392 bytes. Initialise every node of the list whose head pointer is at HEAD (next at +4): when 0x137992 or 0x137994 is set swap the dwords at +0x1a and +0x1e, pick the words +0x32/+0x34 (random 1000..5000 for node types 0x31, 0x49, 0x0b, 0x56, else 1000/500), the word +0x28 from 0xca9fc and the byte +0xa from TABLE_A at the cell index (y/10*0x28 + x/10, y = 0x190 - dword +0x1a, x = dword +0x16); then always clear +0x30/+0x36, set the byte +9 from TABLE_B at the same index and reset the sub-records (count word +0x2a, array at +0x2c, stride 0x15: weight byte +6 from 0xcbd30, byte +5 = 100 when 0x137992 is set, dword +1 and byte +0x14 cleared). */
void init_nodes_from_grids_caa28(ef_addr32 head, ef_addr32 table_a, ef_addr32 table_b)
{
    ef_addr32 node;

    for (node = EF_U32(head); node != 0u; node = EF_U32(node + 4u)) {
        int32_t cell;
        int16_t count;
        int16_t i;

        if (g_campaign_conflict != 0u || g_campaign_load_mode != 0u) {
            uint32_t first = EF_U32(node + 0x1eu);
            uint32_t second = EF_U32(node + 0x1au);
            uint8_t type;

            EF_U32(node + 0x1au) = first;
            type = EF_U8(node + 0xbu);
            EF_U32(node + 0x1eu) = second;
            if (type == 0x31u || type == 0x49u || type == 0x0bu || type == 0x56u) {
                uint32_t r = (uint16_t)step_generator_a45b3();
                int32_t v;

                EF_U16(node + 0x32u) = (uint16_t)(((int32_t)(r % 5u) + 1) * 1000);
                v = EF_S16(node + 0x32u);
                EF_U16(node + 0x34u) = (uint16_t)(v / 2);
            } else {
                EF_U16(node + 0x32u) = 0x3e8u;
                EF_U16(node + 0x34u) = 0x1f4u;
            }
            EF_U16(node + 0x28u) = (uint16_t)grid_index_ca9fc((int32_t)EF_U32(node + 0x16u),
                                                              0x190 - (int32_t)EF_U32(node + 0x1au));
            cell = ((0x190 - (int32_t)EF_U32(node + 0x1au)) / 10) * 0x28 + (int32_t)EF_U32(node + 0x16u) / 10;
            EF_U8(node + 0xau) = EF_U8(table_a + (uint32_t)cell);
        }
        cell = ((0x190 - (int32_t)EF_U32(node + 0x1au)) / 10) * 0x28 + (int32_t)EF_U32(node + 0x16u) / 10;
        EF_U8(node + 0x30u) = 0u;
        EF_U16(node + 0x36u) = 0u;
        EF_U8(node + 9u) = EF_U8(table_b + (uint32_t)cell);
        count = EF_S16(node + 0x2au);
        for (i = 0; i < count; i = (int16_t)(i + 1)) {
            uint32_t rec = EF_U32(node + 0x2cu) + (uint32_t)((int32_t)i * 0x15);

            EF_U8(rec + 6u) = scan_code_weight_cbd30(EF_U8(rec));
            if (g_campaign_conflict != 0u)
                EF_U8(rec + 5u) = 0x64u;
            EF_U32(rec + 1u) = 0u;
            EF_U8(rec + 0x14u) = 0u;
            count = EF_S16(node + 0x2au);
        }
    }
}

/* 0xb059c, 236 bytes. Classify every entry of the list: entries of kind 0x31 whose type is 2 get state 2 if some other qualifying entry matches them, otherwise state 1; all others take the type byte of their group node as state (word +0x4e). */
void classify_entries_b059c(ef_addr32 list_holder, ef_addr32 head_a, ef_addr32 list_b)
{
    ef_addr32 node = EF_U32(list_holder);

    while (node != 0) {
        ef_addr32 group = find_node_by_byte_b(EF_U8(node + 0xbu), head_a);
        if (EF_U8(group + 0x2eu) == 2 && EF_U8(node + 0xcu) == 0x31) {
            ef_addr32 other = EF_U32(list_holder);
            int16_t free_state = 1;
            while (other != 0 && free_state != 0) {
                if ((uint16_t)group_flag_negative_cc1ac(EF_U8(node + 0xbu), EF_U8(other + 0xbu), head_a) != 0
                    && EF_U8(other + 0xcu) == 0x31
                    && (uint16_t)guest_fn_b04e8_x(node, other) != 0
                    && (uint16_t)list_has_match_b0554(node, other, list_b) != 0) {
                    EF_U16(node + 0x4eu) = 2;
                    free_state = 0;
                }
                other = EF_U32(other + 4u);
            }
            if (free_state != 0)
                EF_U16(node + 0x4eu) = 1;
        } else {
            EF_U16(node + 0x4eu) = EF_U8(group + 0x2eu);
        }
        node = EF_U32(node + 4u);
    }
}
