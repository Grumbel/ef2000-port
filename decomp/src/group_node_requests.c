/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Requests for the campaign nodes a mission needs. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xbd92c (666 bytes). Try to satisfy every entry (10-byte records at
 * DESC+6, count at DESC+5) of a requirement list against OBJ: for each entry
 * the pattern string (+4) is scanned up to 8 characters or a '%' for the first
 * character whose available amount (OBJ+0x33 minus OBJ+0x37 table) covers the
 * entry's amount (+3) and which 0xbd8c8 accepts; the choice is recorded in two
 * scratch byte tables and charged to OBJ+0x37.  When an entry cannot be met
 * the earlier charges are rolled back and 0 is returned; otherwise the claims
 * are issued through 0xbe208 and 1 is returned.  The early return for an OBJ
 * without +0x32 leaves the upper half of EDX in the result. */
uint32_t reserve_requirements_bd92c(ef_addr32 obj, ef_addr32 desc, ef_addr32 owner, uint16_t cx)
{
    ef_addr32 tableA, tableB;
    int16_t count, i, j;
    uint16_t flag;
    uint16_t claimed;

    if (EF_BASE(obj)->unit_count == 0u)
        return desc & 0xffff0000u;
    count = (int16_t)EF_U8(desc + 5u);
    tableA = guest_fn_cc6c0_x(EF_U8(desc + 5u), 0x0018ec30u);
    tableB = guest_fn_cc6c0_x(EF_U8(desc + 5u), 0x0018ec50u);
    fill_bytes_b3fb0(tableA, 0u, EF_U8(desc + 5u));
    fill_bytes_b3fb0(tableB, 0u, EF_U8(desc + 5u));
    for (i = 0; (int16_t)EF_U8(desc + 5u) > i; i++) {
        ef_addr32 entry = EF_U32(desc + 6u) + (uint32_t)((int32_t)i * 10);

        if (EF_U16(entry) == 0u)
            continue;
        flag = 1u;
        for (j = 0; j < 8 && flag != 0u; j++) {
            uint32_t ch = EF_U8(EF_U32(entry + 4u) + (uint32_t)(int32_t)j);
            uint32_t have, used, need;

            if (ch == 0x25u)
                break;
            have = EF_U8(EF_BASE(obj)->units + ch);
            used = EF_U8(EF_BASE(obj)->units_used + ch);
            need = EF_U8(entry + 3u);
            if ((int32_t)(have - used) < (int32_t)need)
                continue;
            if (nth_match_exists_bd8c8((uint8_t)ch, (int16_t)need, EF_U8(desc), obj, owner) == 0u)
                continue;
            EF_U8(entry + 8u) = (uint8_t)ch;
            EF_U8(tableA + (uint32_t)(int32_t)i) = (uint8_t)ch;
            EF_U8(tableB + (uint32_t)(int32_t)i) = EF_U8(entry + 3u);
            EF_U8(EF_BASE(obj)->units_used + ch) = (uint8_t)(EF_U8(EF_BASE(obj)->units_used + ch) + EF_U8(entry + 3u));
            flag = 0u;
            j++;
            break;
        }
        if (flag != 0u) {
            int16_t k;

            for (k = 0; k < i; k++) {
                if (EF_U16(EF_U32(desc + 6u) + (uint32_t)((int32_t)k * 10)) != 0u) {
                    uint32_t slot = EF_U8(tableA + (uint32_t)(int32_t)k);

                    EF_U8(EF_BASE(obj)->units_used + slot) =
                        (uint8_t)(EF_U8(EF_BASE(obj)->units_used + slot) - EF_U8(tableB + (uint32_t)(int32_t)k));
                }
            }
            if (tableA != 0u)
                guest_fn_cc768(tableA);
            if (tableB != 0u)
                guest_fn_cc768(tableB);
            return 0u;
        }
    }
    claimed = 0u;
    for (i = 0; i < (int16_t)EF_U8(desc + 5u); i++) {
        ef_addr32 entry = EF_U32(desc + 6u) + (uint32_t)((int32_t)i * 10);

        if (EF_U16(entry) != 0u) {
            claim_idle_nodes_be208((uint32_t)(int32_t)EF_BASE(obj)->number, (uint32_t)(int32_t)(int16_t)cx,
                                   (uint32_t)(int32_t)(int16_t)claimed, entry, owner);
            claimed++;
        }
    }
    (void)count;
    if (tableA != 0u)
        guest_fn_cc768(tableA);
    if (tableB != 0u)
        guest_fn_cc768(tableB);
    return 1u;
}

/* Original 0xbed1c (415 bytes): walk the linked list at *list and, for every
 * node matching `kind`/`ctx` that is pending, create one record per table
 * entry (0xfbad8 / 0xbdd64) and, when a matching node exists, count it on the
 * node and hand it to 0xbe59c with a random pick in [0, n-2].  Returns the last
 * 0xbe59c result or `value` (six stack arguments, callee cleans up). */
uint16_t scan_list_bed1c(ef_addr32 list, uint16_t value, uint8_t kind, uint32_t ctx,
                         uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
	uint32_t cur;
	uint32_t table;

	cur = EF_U32(list);
	table = find_node_by_byte_b(kind, ctx);
	while (cur != 0) {
		if ((uint16_t)group_flag_negative_cc1ac(kind, EF_AREA(cur)->side, ctx) != 0 &&
		    (uint16_t)record_pending_becf8(cur) != 0 && table != 0) {
			int32_t i = 0;

			for (;;) {
				uint32_t tp = EF_U32(table + 0x18u) +
				              (uint32_t)((int32_t)(int16_t)scan_code_to_function_key_beb20(EF_AREA(cur)->type) * 2);
				uint32_t esi;
				uint32_t ebp;
				int32_t i16;

				if ((int16_t)i >= EF_S16(tp))
					break;
				esi = guest_fn_fbad8_x(cur, kind, a2, 0, 0);
				i16 = (int32_t)(int16_t)value;
				ebp = find_contact_bdd64(esi, a0, a1, EF_AREA(cur)->position.x, EF_AREA(cur)->position.y,
				                       (int16_t)i16, a4, ctx, a2);
				if (ebp != 0 &&
				    (uint16_t)find_node_matching_cc51c(EF_BASE(ebp)->side, ctx, EF_U8(esi + 1u)) != 0) {
					int32_t n;
					int32_t pick;

					EF_AREA(cur)->mission_count = (uint8_t)(EF_AREA(cur)->mission_count + 1);
					n = EF_BASE(ebp)->slot_count;
					pick = (int32_t)(uint16_t)step_generator_a45b3() % (n - 1);
					value = create_request_mission_be59c(esi, cur, 0, ebp, (uint32_t)i16, 0, 1, a2, a3, a5, a4, a0, a1,
					                       (uint32_t)(int32_t)(int16_t)pick, ctx);
				}
				free_entry_array_b16c0(esi);
				i++;
			}
		}
		cur = EF_AREA(cur)->next;
	}
	return value;
}

/* Original 0xbf81c (356 bytes). Walk the node list LIST and, for every
 * type-0x31 node with a pending state (+0x4e high word 1, +0x32 > 4) that
 * passes the mode-K filter (K = low byte of P8), build a slot record via
 * 0xfc0ec and run the 0xbdbf8 / 0xbe59c request pair for it; the record is
 * freed again. Returns the running 16-bit accumulator ACC. */
uint16_t process_pending_nodes_bf81c(uint16_t acc, ef_addr32 list, uint32_t p3, uint32_t p4,
                                     uint32_t p5, uint32_t p6, uint32_t p7, uint32_t p8, uint32_t p9)
{
    ef_addr32 node, rec;
    uint8_t k = (uint8_t)p8;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_BASE(node)->type == EF_TARGET_AIRFIELD && EF_BASE(node)->active == 1 &&
            EF_BASE(node)->unit_count > 4) {
            uint16_t ok = 1;

            if (k < 0x10u) {
                if (k == 0xfu) {
                    if ((uint16_t)records_differ_bf9d4(node) == 0u)
                        ok = 0;
                }
            } else if (k == 0x10u) {
                if ((uint16_t)records_differ_bf980(node) == 0u)
                    ok = 0;
                else if ((int16_t)EF_BASE(node)->stance != 2)
                    ok = 0;
            } else if (k == 0x11u) {
                if (EF_BASE(node)->side != 0u)
                    ok = 0;
                else if ((uint16_t)linked_records_differ(node) == 0u)
                    ok = 0;
            }
            if (ok != 0u && (uint16_t)find_node_matching_cc51c(EF_BASE(node)->side, p9, k) != 0u) {
                int32_t acc32;

                rec = create_slot_record_fc0ec(EF_BASE(node)->side, k);
                acc32 = (int16_t)acc;
                if ((uint16_t)fit_slot_record_bdbf8(rec, node, (int16_t)acc32, p6, p9) != 0u)
                    acc = create_request_mission_be59c(rec, 0u, 0u, node, (uint32_t)acc32, 0u, 1u, p4, p5, p7, p6, list, p3, 0u, p9);
                free_entry_array_b16c0(rec);
            }
        }
        node = EF_BASE(node)->next;
    }
    return acc;
}

/* 0xbfa58, 212 bytes. Walk the list whose head pointer is at HEAD (next at +4); for each node of type 0x31 (byte +0xc) with sign word +0x4e equal to 1 and count byte +0x32 above 4, create a slot record (0xfc0ec), and if fit_slot_record_bdbf8 accepts it call 0xbe59c with the node and the arguments, replacing VALUE with its result; the slot record is then freed (0xb16c0). Returns VALUE. */
uint16_t scan_nodes_bfa58(uint16_t value, ef_addr32 head, uint32_t arg_b, uint32_t arg_c, uint32_t s1, uint32_t s2, uint32_t s3)
{
    uint32_t node = EF_U32(head);

    while (node != 0u) {
        if (EF_BASE(node)->type == EF_TARGET_AIRFIELD && EF_BASE(node)->active == 1 &&
            EF_BASE(node)->unit_count > 4u) {
            int32_t hi = (int32_t)(int16_t)value;
            uint32_t rec = create_slot_record_fc0ec(EF_BASE(node)->side, 1u);

            if ((uint16_t)fit_slot_record_bdbf8(rec, node, (int16_t)hi, s2, s3) != 0u)
                value = create_request_mission_be59c(rec, 0u, 0u, node, (uint32_t)hi, 0u, 1u, arg_c, s1, 0u, s2, head, arg_b, 0u, s3);
            free_entry_array_b16c0(rec);
        }
        node = EF_BASE(node)->next;
    }
    return value;
}

/* 0xbfb88, 336 bytes. Test whether the record OBJ (byte +0xb is its side, dwords +0xf/+0x13 and +0x11/+0x15 two positions, the high words of the first pair index a cell) falls inside a box: a base size (12 or 36 wide, 12 or 24 high, depending on the side) is shifted by the bytes 0x1a364b (when 0x1a364c is set; scaled by 1/3 above 0x46 or below 0x1e) and 0x1264e2 (9 - value), in opposite directions for the two sides. HEAD (EBX) is the cell list for 0xbfb2c and B (EDX) for 0xfba6c. Returns 1 when the cell count exceeds the box width and the match count is below its height. */
uint32_t position_in_box_bfb88(ef_addr32 obj, ef_addr32 b, ef_addr32 head)
{
    int32_t width = 0xc;
    int32_t height = 0xc;
    int32_t shift;
    int32_t half;
    int32_t extra;
    int16_t cells;
    int16_t matches;
    uint32_t first_side = (uint32_t)EF_BASE(obj)->side;

    if (first_side != 1u) {
        width = 0x24;
        height = 0x18;
    }
    if (g_performance_display != 0u) {
        int32_t level = (int32_t)g_performance_value;

        shift = 0;
        if (level >= 0x46)
            shift = (level - 0x46) / 3;
        level = (int32_t)g_performance_value;
        if (level <= 0x1e)
            shift = -(0x1e - level) / 3;
        half = (int32_t)(int16_t)shift;
        half = half / 2;
        if (EF_BASE(obj)->side != 1u) {
            width -= shift;
            height = (int32_t)(int16_t)height - half;
        } else {
            width += shift;
            height = (int32_t)(int16_t)height + half;
        }
    }
    extra = 9 - (int32_t)g_combat_skill_level;
    half = extra / 2;
    if (EF_BASE(obj)->side != 1u) {
        width -= extra;
        height = (int32_t)(int16_t)height - half;
    } else {
        width += extra;
        height = (int32_t)(int16_t)height + half;
    }
    cells = (int16_t)count_records_at_cell_bfb2c((int16_t)EF_BASE(obj)->position.x,
                                                 (int16_t)EF_BASE(obj)->position.y, head);
    matches = (int16_t)count_matching_entries_fba6c(EF_BASE(obj)->position.x, EF_BASE(obj)->position.y, b);
    return (int16_t)width > cells && matches < (int16_t)height;
}

/* Original 0xc0624 (377 bytes). For every node of LIST whose group flag (read
 * with GROUP/HEAD through 0xcc1ac) is negative and whose type byte (+0xa)
 * equals TYPE and whose record (+0x13) holds two values in 16..384, create a
 * slot record (0xfbad8; its selector byte is 9 for type 0xe, 0x17 for type
 * 0x16 and otherwise an untouched stack byte, modelled as 0), and if 0xbdd64
 * finds a match run the 0xbe59c request with it, replacing VALUE with its
 * result; the slot record is then freed (0xb16c0). Returns VALUE. */
uint16_t process_group_nodes_c0624(uint16_t value, uint8_t type, uint8_t group, ef_addr32 head,
                                   uint32_t p0, uint32_t p1, ef_addr32 list, uint32_t p3,
                                   uint32_t p4, uint32_t p5)
{
    ef_addr32 node = EF_U32(list);
    uint8_t sel = 0;

    while (node != 0u) {
        if ((uint16_t)group_flag_negative_cc1ac(group, EF_MISSION(node)->side, head) != 0u &&
            EF_MISSION(node)->type == type) {
            const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, 0);
            int32_t a = (int32_t)flight->start.x;
            int32_t b = (int32_t)flight->start.y;

            if (a > 0xf && a < 0x181 && b > 0xf && b < 0x181) {
                int16_t count = 0;

                while (count < 1) {
                    ef_addr32 rec, hit;
                    int32_t val;

                    if (type == 0xeu)
                        sel = 9;
                    else if (type == 0x16u)
                        sel = 0x17;
                    rec = guest_fn_fbad8_x(0u, group, list, node, sel);
                    val = (int32_t)(int16_t)value;
                    hit = find_contact_bdd64(rec, p0, p1, (int32_t)a, (int32_t)b, (int16_t)val, p4, head, list);
                    if (hit != 0u)
                        value = create_request_mission_be59c(rec, 0u, node, hit, (uint32_t)val, 0u, 1u, list, p3, p5, p4, p0, p1, 0u, head);
                    free_entry_array_b16c0(rec);
                    count++;
                }
            }
        }
        node = EF_MISSION(node)->next;
    }
    return value;
}

/* 0xc1034, 142 bytes. For each index 0..count-1 of the object list LIST (count from 0xbc5d0), when a node of kind 0x19 exists for that index (0xcc51c) the running value (EDI, initially DI) is replaced by the result of 0xc1210, called with the sign-extended running value, the index byte, BP and LIST in registers and ARG4 plus five stack arguments. Returns the running value. */
uint32_t loop_objects_c1034(int32_t di, uint32_t bp, ef_addr32 list, uint32_t arg4, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5)
{
    uint32_t value = (uint32_t)di;
    int16_t count = (int16_t)guest_fn_bc5d0_x(list);
    int16_t i;

    for (i = 0; i < count; i++) {
        if ((uint16_t)find_node_matching_cc51c((uint32_t)(int32_t)i, list, 0x19u) != 0u)
            value = create_group_requests_c1210((int16_t)value, (uint8_t)i, bp, list, arg4, s1, s2, s3, s4, s5);
    }
    return value;
}

/* 0xbeebc, 109 bytes. Run 0xbed1c once for every entry of a list (count from 0xbc5d0), passing the index as a byte in EBX and forwarding the other arguments; returns the last result, or the second argument when the list is empty (five stack arguments, callee cleans up). */
uint32_t for_each_entry_beebc(ef_addr32 a, int16_t arg2, ef_addr32 list, ef_addr32 arg4, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4)
{
    int16_t count = (int16_t)list_count(list);
    int16_t i = 0;
    uint32_t result = (uint32_t)(int32_t)arg2;

    if (count > 0) {
        do {
            result = guest_fn_bed1c_x(a, (uint32_t)(int32_t)arg2, (uint8_t)i, list, arg4, s0, s1, s2, s3, s4);
            i++;
        } while (i < count);
    }
    return result;
}

/* 0xbf980, 82 bytes. Do the records at +0x33 and +0x37 differ in the bytes at +0x20 or +0x21? */
uint32_t records_differ_bf980(ef_addr32 object)
{
    ef_addr32 first = EF_BASE(object)->units;
    ef_addr32 second = EF_BASE(object)->units_used;
    if (EF_U8(first + 0x20u) != 0 && EF_U8(first + 0x20u) != EF_U8(second + 0x20u))
        return 1;
    first = EF_BASE(object)->units;
    if (EF_U8(first + 0x21u) != 0 && EF_U8(first + 0x21u) != EF_U8(EF_BASE(object)->units_used + 0x21u))
        return 1;
    return 0;
}

/* 0xbf9d4, 82 bytes. As 0xbf980 for the bytes at +0x23 and +0x24. */
uint32_t records_differ_bf9d4(ef_addr32 object)
{
    ef_addr32 first = EF_BASE(object)->units;
    ef_addr32 second = EF_BASE(object)->units_used;
    if (EF_U8(first + 0x23u) != 0 && EF_U8(first + 0x23u) != EF_U8(second + 0x23u))
        return 1;
    first = EF_BASE(object)->units;
    if (EF_U8(first + 0x24u) != 0 && EF_U8(first + 0x24u) != EF_U8(EF_BASE(object)->units_used + 0x24u))
        return 1;
    return 0;
}
