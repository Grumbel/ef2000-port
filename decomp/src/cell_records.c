/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Records at a cell of the campaign map: counting, disabling, recharging. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xbfb2c, 91 bytes. Count the idle records at cell (x,y) that pass bcf18 and whose code is in the cc584 set or 10..15. */
uint32_t count_records_at_cell_bfb2c(int16_t x, int16_t y, ef_addr32 head)
{
    ef_addr32 rec = EF_U32(head);
    uint32_t n = 0;

    while (rec != 0) {
        if (EF_MOBILE(rec)->kind == EF_MISSION_KIND_PLANE
            && (int32_t)x == (int32_t)EF_MOBILE(rec)->position.x
            && (int32_t)y == (int32_t)EF_MOBILE(rec)->position.y
            && (uint16_t)guest_fn_bcf18_x(rec) != 0
            && ((uint16_t)code_in_set_cc584(EF_MOBILE(rec)->type) != 0
                || (uint16_t)code_is_10_to_15(EF_MOBILE(rec)->type) != 0))
            n++;
        rec = EF_MOBILE(rec)->next;
    }
    return n;
}

/* 0xc07a0, 305 bytes. Disable (state 7) every record at the object's position with the object's type, decrementing the object's counters. */
/* ORIGINAL BUG: for record kinds other than 0/1 the first counter is stored at +0x3d instead of +0x32. */
void deactivate_records_at_object_c07a0(ef_addr32 object, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);

    while (rec != 0) {
        if (EF_MOBILE(rec)->position.x == EF_BASE(object)->position.x
            && EF_MOBILE(rec)->position.y == EF_BASE(object)->position.y
            && EF_MOBILE(rec)->position.height == EF_BASE(object)->position.height
            && EF_MOBILE(rec)->side == EF_BASE(object)->side
            && EF_MOBILE(rec)->status != EF_STATUS_DEAD
            && EF_MOBILE(rec)->status != EF_STATUS_RESERVED) {
            uint32_t kind;
            int32_t v;
            int32_t c;
            ef_addr32 table;

            EF_MOBILE(rec)->status = EF_STATUS_RESERVED;
            EF_MOBILE(rec)->health = 100;
            kind = EF_MOBILE(rec)->kind;
            v = EF_BASE(object)->unit_count - 1;
            if (v < 0)
                v = 0;
            if (kind == 0 || kind == 1) {
                EF_BASE(object)->unit_count = (uint8_t)v;
                table = EF_BASE(object)->units;
            } else {
                EF_BASE(object)->ground_count = (uint8_t)v;
                table = EF_BASE(object)->ground_units;
            }
            c = (int32_t)EF_U8(table + EF_MOBILE(rec)->type) - 1;
            if (c < 0)
                c = 0;
            EF_U8(table + EF_MOBILE(rec)->type) = (uint8_t)c;
        }
        rec = EF_MOBILE(rec)->next;
    }
}

/* 0xc08d4, 270 bytes. For each record at the object's position with the given type, reactivate state-7 records (counting them in the object's tables, capped at 0x31) and state-2 records. */
void reactivate_records_at_object_c08d4(uint8_t type, ef_addr32 object, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);

    while (rec != 0 && EF_BASE(object)->unit_count < 0x31) {
        if (EF_MOBILE(rec)->kind == EF_MISSION_KIND_PLANE) {
            if (EF_MOBILE(rec)->position.x == EF_BASE(object)->position.x
                && EF_MOBILE(rec)->position.y == EF_BASE(object)->position.y
                && EF_MOBILE(rec)->position.height == EF_BASE(object)->position.height
                && EF_MOBILE(rec)->side == type
                && EF_MOBILE(rec)->status == EF_STATUS_RESERVED) {
                uint32_t n;
                uint32_t v;

                EF_MOBILE(rec)->status = EF_STATUS_OK;
                EF_MOBILE(rec)->health = 100;
                n = (uint32_t)EF_BASE(object)->unit_count + 1u;
                if (n > 0x31)
                    n = 0x31;
                EF_BASE(object)->unit_count = (uint8_t)n;
                v = (uint32_t)EF_U8(EF_BASE(object)->units + EF_MOBILE(rec)->type) + 1u;
                if (v > 0x31)
                    v = 0x31;
                EF_U8(EF_BASE(object)->units + EF_MOBILE(rec)->type) = (uint8_t)v;
            }
        } else if (EF_MOBILE(rec)->kind == EF_MISSION_KIND_GROUND) {
            if (EF_MOBILE(rec)->position.x == EF_BASE(object)->position.x
                && EF_MOBILE(rec)->position.y == EF_BASE(object)->position.y
                && EF_MOBILE(rec)->position.height == EF_BASE(object)->position.height
                && EF_MOBILE(rec)->side == type) {
                EF_MOBILE(rec)->status = EF_STATUS_OK;
                EF_MOBILE(rec)->health = 100;
            }
        }
        rec = EF_MOBILE(rec)->next;
    }
}

/* 0xc09e4, 202 bytes. Refill an object's sub-entries of kind 0x35/0x37, then reactivate matching non-idle records up to the free capacity of its cell (0x30 minus the cell's record count). */
void refill_object_cell_c09e4(ef_addr32 object, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);
    int16_t i = 0;
    int16_t limit;
    int16_t done = 0;

    while (i < EF_S16(object + 0x2au)) {
        ef_addr32 sub = EF_U32(object + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;
        uint8_t code = EF_U8(sub);

        if (code == 0x35 || code == 0x37)
            EF_U8(sub + 5u) = 100;
        i++;
    }
    limit = (int16_t)(0x30 - (int16_t)count_records_at_cell_bfb2c((int16_t)EF_S16(object + 0x16u), (int16_t)EF_S16(object + 0x1au), list));
    if (limit < 0)
        limit = 0;
    while (rec != 0 && done < limit) {
        if (EF_MOBILE(rec)->position.x == EF_U32(object + 0x16u)
            && EF_MOBILE(rec)->position.y == EF_U32(object + 0x1au)
            && EF_MOBILE(rec)->side == EF_U8(object + 9u)
            && EF_MOBILE(rec)->status != EF_STATUS_OK) {
            EF_MOBILE(rec)->status = EF_STATUS_OK;
            EF_MOBILE(rec)->health = 100;
            done++;
            EF_MOBILE(rec)->assigned = 0;
        }
        rec = EF_MOBILE(rec)->next;
    }
}

#define MOVE_SIDE   0x00146e30u /* word: side to move, 0 or 1 */
#define MOVE_NONE   10u
/* The original re-reads the side for every use. */
#define MOVE_SIDE_BYTE EF_U8(MOVE_SIDE)

enum { MOVE_SKIP, MOVE_ONE, MOVE_PAIR };

/* Move RECORD into the box: point its node at SIDE, take it off the cells
 * of LIST, mark it as SIDE's and put it back; returns its node. */
static ef_addr32 move_record_c0b04(ef_addr32 record, ef_addr32 list, ef_addr32 nodes)
{
    ef_addr32 node = find_node_by_record_a(record, nodes);

    EF_U8(node + 9u) = MOVE_SIDE_BYTE;
    deactivate_records_at_object_c07a0(record, list);
    EF_BASE(record)->side = MOVE_SIDE_BYTE;
    reactivate_records_at_object_c08d4(MOVE_SIDE_BYTE, record, list);
    return node;
}

/* 0xc0b04, 1326 bytes, three stack arguments (callee pops; the third is
 * unused): one move of the side whose turn it is. The side alternates with
 * the turn counter, unless the performance display (0x1a364c) forces side 0
 * above 70 or side 1 below 30 without counting the turn. If the side has a
 * movable record (0xcc468, 0xcc51c), its record and group are looked up;
 * the record's type (+9) decides whether it moves alone, together with its
 * sibling (0xb4c7c) or with its child (0xb4c20), some types also marking
 * list entries. A move needs every moved record inside the box (0xbfb88);
 * then the moved records' and the group's cells are refilled and the side
 * returned. Otherwise 10. The side is 0 or 1, so the side switch over
 * 0..5 reduces to these two cases.
 *
 * Types not listed below leave the original's action word uninitialised
 * (stack residue); here they make no move. */
uint16_t move_side_record_c0b04(ef_addr32 head_a, ef_addr32 head_b, ef_addr32 list, ef_addr32 nodes,
                                uint32_t context, ef_addr32 box, uint32_t unused)
{
    uint16_t turn = (uint16_t)(g_side_record_turn + 1u);
    ef_addr32 record;
    ef_addr32 group;
    ef_addr32 partner = 0;
    ef_addr32 node;
    int action = MOVE_SKIP;

    (void)unused;
    if (g_performance_display != 0u && g_performance_value > 0x46u) {
        g_side_to_move = 0;
    } else if (g_performance_display != 0u && g_performance_value < 0x1eu) {
        g_side_to_move = 1;
    } else {
        g_side_record_turn = turn;
        g_side_to_move = (turn & 1u) == 0u;
    }

    if ((uint16_t)node_has_negative_flag_cc468(MOVE_SIDE_BYTE, context) == 0u)
        return MOVE_NONE;
    if ((uint16_t)find_node_matching_cc51c((uint32_t)(int32_t)(int16_t)g_side_to_move, context, 0x15u) == 0u)
        return MOVE_NONE;
    record = find_node_b4db0(head_a, head_b, MOVE_SIDE_BYTE, context);
    group = find_group_node_b4aec(head_a, head_b, MOVE_SIDE_BYTE, context);

    switch ((uint16_t)EF_BASE(record)->number) {
    case 2: case 6: case 11:
        partner = find_sibling_b4c7c(record, MOVE_SIDE_BYTE, head_a, context);
        action = MOVE_PAIR;
        break;
    case 3: case 8: case 12:
        partner = find_child_b4c20(record, MOVE_SIDE_BYTE, head_a, context);
        action = MOVE_PAIR;
        break;
    case 0: case 1: case 4: case 5: case 7: case 9: case 10: case 13: case 14:
        action = MOVE_ONE;
        break;
    case 15: case 16: case 23: case 24:
        if (g_side_to_move != 0u)
            action = MOVE_ONE;
        break;
    default:
        break;
    }
    if (g_side_to_move != 0u && (EF_BASE(record)->number == 6 || EF_BASE(record)->number == 8)) {
        mark_list_entry_64(2, 0, context);
        mark_list_entry_64(0, 2, context);
    } else if (g_side_to_move == 0u && (EF_BASE(record)->number == 11 || EF_BASE(record)->number == 12)) {
        mark_list_entry_9c(3, 1, context);
    }

    if (action == MOVE_SKIP)
        return MOVE_NONE;
    if ((uint16_t)position_in_box_bfb88(record, box, list) == 0u)
        return MOVE_NONE;
    if (action == MOVE_PAIR && (uint16_t)position_in_box_bfb88(partner, box, list) == 0u)
        return MOVE_NONE;

    node = move_record_c0b04(record, list, nodes);
    if (action == MOVE_PAIR) {
        refill_object_cell_c09e4(node, list);
        node = move_record_c0b04(partner, list, nodes);
    }
    turn = g_side_to_move;
    refill_object_cell_c09e4(node, list);
    refill_object_cell_c09e4(find_node_by_record_a(group, nodes), list);
    return turn;
}

/* 0xc10c4, 181 bytes. Reactivate up to count disabled (state 7) records at the given cell whose code passes the group and set tests; returns how many. */
uint32_t reactivate_records_at_cell_c10c4(int16_t x, int16_t y, uint32_t count, uint8_t type, ef_addr32 head_addr, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);
    int16_t n = 0;

    while (rec != 0 && n < (int16_t)count) {
        if (EF_MOBILE(rec)->kind == EF_MISSION_KIND_PLANE
            && (uint16_t)group_flag_positive_cc22c(EF_MOBILE(rec)->side, (uint32_t)type, head_addr) != 0
            && (int32_t)x == (int32_t)EF_MOBILE(rec)->position.x
            && (int32_t)y == (int32_t)EF_MOBILE(rec)->position.y
            && EF_MOBILE(rec)->status == EF_STATUS_RESERVED
            && ((uint16_t)code_in_set_cc584(EF_MOBILE(rec)->type) != 0
                || (uint16_t)code_is_10_to_15(EF_MOBILE(rec)->type) != 0)) {
            EF_MOBILE(rec)->status = EF_STATUS_OK;
            n++;
            EF_MOBILE(rec)->health = 100;
        }
        rec = EF_MOBILE(rec)->next;
    }
    return (uint32_t)(int32_t)n;
}

/* 0xc117c, 124 bytes. Whether the record may be reactivated: its cell holds more than 12 records and reactivating at most 0x30 - count of them fails, with the count between 7 and 24. */
int32_t can_reactivate_c117c(ef_addr32 rec, ef_addr32 list_a, ef_addr32 list_b)
{
    int16_t count = (int16_t)count_records_at_cell_bfb2c((int16_t)EF_BASE(rec)->position.x, (int16_t)EF_BASE(rec)->position.y, list_a);
    int32_t need;

    if (count > 0xc) {
        need = 0x30 - count;
        /* ORIGINAL BUG: a positive remainder is zeroed instead of being negated. */
        if (need > 0)
            need = 0;
        if ((uint16_t)reactivate_records_at_cell_c10c4((int16_t)EF_BASE(rec)->position.x, (int16_t)EF_BASE(rec)->position.y, (uint32_t)(int32_t)(int16_t)need,
                                                       EF_BASE(rec)->side, list_b, list_a) == 0
            && count <= 0x18 && count > 6)
            return 1;
    }
    return 0;
}

/* 0xcac4c, 270 bytes. Add a random amount (mod 35 for kinds 0x35/0x37, mod 10 for elite records, else mod 5) to every sub-entry counter below 100, capped at 100. */
void recharge_sub_entries_cac4c(ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);

    while (rec != 0) {
        int16_t i = 0;

        while (i < EF_S16(rec + 0x2au)) {
            ef_addr32 sub = EF_U32(rec + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;

            if (EF_U8(sub + 5u) < 100) {
                uint8_t code = EF_U8(sub);
                uint32_t div;
                uint32_t r;
                uint32_t v;

                if (code == 0x35 || code == 0x37)
                    div = 0x23;
                else if ((uint16_t)record_is_elite(sub) != 0)
                    div = 10;
                else
                    div = 5;
                r = (uint16_t)step_generator_a45b3() % div;
                EF_U8(sub + 5u) = (uint8_t)(EF_U8(sub + 5u) + r);
                v = EF_U8(EF_U32(rec + 0x2cu) + (uint32_t)(int32_t)i * 0x15u + 5u);
                if (v > 100)
                    v = 100;
                EF_U8(EF_U32(rec + 0x2cu) + (uint32_t)(int32_t)i * 0x15u + 5u) = (uint8_t)v;
            }
            i++;
        }
        rec = EF_U32(rec + 4u);
    }
}

/* 0xcb184, 111 bytes. Mark up to count pristine records matching type and position as used. */
void mark_matching_records_cb184(uint32_t x, uint32_t y, uint32_t type, uint32_t count, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);
    int16_t n = 0;

    while (rec != 0 && n < (int16_t)count) {
        if (EF_MOBILE(rec)->kind == EF_MISSION_KIND_PLANE
            && EF_MOBILE(rec)->side == (uint8_t)type
            && (int32_t)(int16_t)x == (int32_t)EF_MOBILE(rec)->position.x
            && (int32_t)(int16_t)y == (int32_t)EF_MOBILE(rec)->position.y
            && EF_MOBILE(rec)->assigned == 0
            && EF_MOBILE(rec)->health == 100
            && EF_MOBILE(rec)->status == EF_STATUS_OK
            && n < (int16_t)count) {
            EF_MOBILE(rec)->status = EF_STATUS_DEAD;
            n++;
            EF_MOBILE(rec)->health = 0;
        }
        rec = EF_MOBILE(rec)->next;
    }
}

/* 0xcb55c, 155 bytes. Mark records whose map cell (position / 10, 40 cells per row) passes the cc1ac test as used. */
void mark_records_by_map_cell_cb55c(ef_addr32 list, ef_addr32 map, uint32_t extra)
{
    ef_addr32 rec = EF_U32(list);

    while (rec != 0) {
        uint32_t type = EF_MOBILE(rec)->status;
        if (type != 1 && type != 7) {
            int32_t row = 0x27 - (int32_t)EF_MOBILE(rec)->position.y / 10;
            int32_t col = (int32_t)EF_MOBILE(rec)->position.x / 10;
            int16_t cell = (int16_t)(row * 0x28);
            cell = (int16_t)((int32_t)cell + col);
            if (cell >= 0x640)
                cell = 0x63f;
            if ((uint16_t)guest_fn_cc1ac_x((uint32_t)EF_MOBILE(rec)->side, (uint32_t)EF_U8(map + (uint32_t)(int32_t)cell), extra) != 0) {
                EF_MOBILE(rec)->health = 0;
                EF_MOBILE(rec)->status = EF_STATUS_DEAD;
            }
        }
        rec = EF_MOBILE(rec)->next;
    }
}

/* 0xcb614, 116 bytes. For type-3 table entries clear a flag byte of the indexed sub-entry of the n-th list record. */
void clear_indexed_subentry_flags_cb614(ef_addr32 list, ef_addr32 table, uint32_t count)
{
    int16_t i = 0;

    while ((int32_t)i < (int32_t)count) {
        ef_addr32 e = table + (uint32_t)(int32_t)i * 0x36u;
        if ((EF_S32(e + 0xeu) >> 16) == 3) {
            ef_addr32 node = EF_U32(list);
            int16_t j = 0;
            int16_t k;
            while (node != 0 && j < EF_S16(e + 0x12u)) {
                node = EF_U32(node + 4u);
                j++;
            }
            k = EF_S16(e + 0x14u);
            if (k < EF_S16(node + 0x2au) && k >= 0)
                EF_U8(EF_U32(node + 0x2cu) + (uint32_t)(int32_t)k * 0x15u + 5u) = 0;
        }
        i++;
    }
}

/* 0xcb984, 110 bytes. Return 1 when a list record sits at the same position as the object's last table entry and cc1ac accepts the pair. */
uint32_t list_has_matching_entry_cb984(ef_addr32 object, ef_addr32 list, uint32_t extra)
{
    int16_t idx = (int16_t)(EF_MISSION_FLIGHT(object, 0)->waypoint_count - 1);
    ef_addr32 rec = EF_U32(list);

    while (rec != 0) {
        const ef_mission_waypoint *ent = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(object, 0), idx);
        if (EF_BASE(rec)->position.x == ent->x && EF_BASE(rec)->position.y == ent->y) {
            if ((uint16_t)guest_fn_cc1ac_x((uint32_t)EF_MISSION(object)->side, (uint32_t)EF_BASE(rec)->side, extra) != 0)
                return 1;
        }
        rec = EF_BASE(rec)->next;
    }
    return 0;
}
