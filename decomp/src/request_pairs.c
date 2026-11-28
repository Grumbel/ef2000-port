/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The node pass that plans paired request missions for strength-scaled
 * groups (0xbf444); run by run_node_passes_bc610 beside scan_nodes_bfa58. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define NODE_NEXT        0x04u
#define NODE_ID          0x0bu /* byte */
#define NODE_KIND        0x0cu /* byte */
#define NODE_RATE        0x48u /* int16 */
#define NODE_SPLIT       0x4eu /* word: 0 halves, 1 full, 2 quarters, 3 sixths */
#define NODE_STATE       0x50u /* int16 */
#define KIND_GROUP       0x31u

#define RECORD_SLOTS     0x06u /* pointer to the slot sizes, bytes +2 and +3 */

/* Entries of the S2 list renumbered after a fitted pair. */
#define ENTRY_NEXT       0x04u
#define ENTRY_STATE      0x09u /* int16 */
#define ENTRY_FLAG_B     0x0bu
#define ENTRY_FLAG_D     0x0du
#define ENTRY_ID         0x19u /* int16 */
#define ENTRY_PHASE      0x21u /* int16 */
#define ENTRY_SECOND     0x29u /* int16 */
#define MAX_ENTRIES      8     /* the original's stack array; a ninth match overruns its frame */

#define PAIR_COUNT       EF_S16(0x0041f390u) /* kept in memory, read back every round */
#define PAIR_SPACING     0xfc

static int large_groups(void)
{
    return g_custom_player_mode == 1u && g_world_grid_marker == 0u;
}

static void set_slot_size(ef_addr32 record, uint8_t size)
{
    EF_U8(EF_U32(record + RECORD_SLOTS) + 2u) = size;
    EF_U8(EF_U32(record + RECORD_SLOTS) + 3u) = EF_U8(EF_U32(record + RECORD_SLOTS) + 2u);
}

/* Number of pairs for a group of STRENGTH: an eighth of it up to 8 with
 * large groups, else a quarter up to 4. */
static int16_t pair_count(int16_t strength)
{
    int32_t count;
    int32_t limit = large_groups() ? 8 : 4;

    count = strength / limit;
    if (count < 0)
        count = 0;
    if (count > limit)
        count = limit;
    return (int16_t)count;
}

/* Give the first entries of LIST waiting for request ID (state 1, phase 0,
 * both flags clear) the pair's ids: the first two keep ID, later ones get
 * ID + 1; all but the first and third are marked second. */
static void renumber_entries(ef_addr32 list, int16_t id)
{
    ef_addr32 entries[MAX_ENTRIES];
    ef_addr32 entry;
    int16_t count = 0, i;

    for (entry = EF_U32(list); entry != 0u; entry = EF_U32(entry + ENTRY_NEXT)) {
        if (EF_S16(entry + ENTRY_ID) == id && EF_S16(entry + ENTRY_PHASE) == 0 && EF_U8(entry + ENTRY_FLAG_B) == 0u &&
            EF_S16(entry + ENTRY_STATE) == 1 && EF_U8(entry + ENTRY_FLAG_D) == 0u && count < MAX_ENTRIES)
            entries[count++] = entry;
    }
    for (i = 0; i < count; i++) {
        entry = entries[i];
        EF_S16(entry + ENTRY_ID) = (int16_t)(i < 2 ? id : id + 1);
        EF_S16(entry + ENTRY_PHASE) = 0;
        EF_S16(entry + ENTRY_SECOND) = (int16_t)(i == 2 || i == 0 ? 0 : 1);
    }
}

/* 0xbf444, 984 bytes. For every active group node (kind 0x31, state 1)
 * of LIST that 0xcc51c finds among S3's kind-2 nodes, take its strength
 * (0xbef2c) scaled by its split and plan that many pairs: each pair that
 * fits a slot record (0xbdbf8) becomes two request missions spaced
 * 0xfc / rate apart, threading the accumulator VALUE, and renumbers the
 * waiting entries of S2. Groups with id 0 get at most two pairs. A split
 * above 3 aborts the pass with 0; otherwise returns the accumulator. */
uint16_t plan_request_pairs_bf444(uint16_t value, ef_addr32 list, uint32_t arg_b, uint32_t arg_c, uint32_t s1,
                                  uint32_t s2, uint32_t s3)
{
    ef_addr32 node, record;
    int16_t strength, pairs, divisor, id, i;

    for (node = EF_U32(list); node != 0u; node = EF_U32(node + NODE_NEXT)) {
        if (EF_U8(node + NODE_KIND) != KIND_GROUP || EF_S16(node + NODE_STATE) != 1)
            continue;
        if ((uint16_t)find_node_matching_cc51c(EF_U8(node + NODE_ID), s3, 2) == 0u)
            continue;
        strength = (int16_t)sum_char_table_diff_bef2c(2, 3, node);
        if (strength == 0)
            continue;
        switch (EF_U16(node + NODE_SPLIT)) {
        case 0:
            strength /= 2;
            break;
        case 1:
            break;
        case 2:
            strength /= 4;
            break;
        case 3:
            strength /= 6;
            break;
        default:
            return 0;
        }
        pairs = pair_count(strength);
        if (EF_U8(node + NODE_ID) == 0u && pairs > 3)
            pairs = 2;
        if (pairs == 0)
            continue;
        record = create_slot_record_fc0ec(EF_U8(node + NODE_ID), 2);
        if (record == 0u)
            continue;
        divisor = (int16_t)divisor_for_rate(EF_S16(node + NODE_RATE));
        PAIR_COUNT = 0;
        do {
            set_slot_size(record, large_groups() ? 8 : 4);
            if ((uint16_t)fit_slot_record_bdbf8(record, node, (int16_t)value, s2, s3) != 0u) {
                id = (int16_t)value;
                set_slot_size(record, large_groups() ? 4 : 2);
                for (i = 0; i < 2; i++) {
                    value = create_request_mission_be59c(record, 0, 0, node, (uint32_t)(int32_t)(int16_t)value,
                                                         (uint32_t)(int32_t)id, (uint8_t)(i + 1), arg_c, s1, 0, s2,
                                                         list, arg_b,
                                                         (uint32_t)(int32_t)(int16_t)(i * PAIR_SPACING / divisor),
                                                         s3);
                    reset_slots_bd688(record);
                }
                renumber_entries(s2, id);
            }
        } while (++PAIR_COUNT < pairs);
        free_entry_array_b16c0(record);
    }
    return value;
}
