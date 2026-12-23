/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Searches over the lists of campaign nodes. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb04e8, 107 bytes. Is record B (EDX) within the range limit of record A (EAX)? Distance of the integer coordinates at +0x11/+0x15 (0xf83d0) is compared with a double picked by A's kind byte +0xb: kinds 0, 2 and 5 use 0x18dddf, kinds 1, 3 and 4 use 0x18ddd7, other kinds always fail. Returns 1 when the distance is below the limit. */
uint32_t in_kind_range_b04e8(ef_addr32 a, ef_addr32 b)
{
    double d = int_distance_2d_f83d0((int32_t)EF_BASE(a)->position.x, (int32_t)EF_BASE(b)->position.x, (int32_t)EF_BASE(a)->position.y, (int32_t)EF_BASE(b)->position.y);
    double lim;
    switch (EF_BASE(a)->side) {
    case 0: case 2: case 5:
        lim = 300.0;
        return d < lim ? 1u : 0u;
    case 1: case 3: case 4:
        lim = 400.0;
        return d < lim ? 1u : 0u;
    default:
        return 0u;
    }
}

/* 0xb0b00, 306 bytes. Count the nodes of the list whose head pointer is at HEAD (links +4) that are of type 0x31 (byte +0xc), pass the filter 0xbfcd8(node, ARG) -> 0xbc7ec, and whose type word (+9) is one of the kind's classes: KIND 0 counts the types 0x11..0x16, 0x18..0x1a, KIND 1 the types 1..6, 8, 9 and 0xb..0xe; any other KIND counts nothing. */
uint32_t count_typed_nodes_b0b00(uint32_t kind, uint32_t head, uint32_t arg)
{
    uint32_t node = EF_U32(head);
    uint32_t count = 0u;
    uint8_t k = (uint8_t)kind;
    while (node != 0u) {
        if (k <= 1u && EF_BASE(node)->type == EF_TARGET_AIRFIELD) {
            uint32_t t;
            if ((guest_fn_bc7ec(guest_fn_bfcd8_x(node, arg)) & 0xffffu) != 0u) {
                t = (uint16_t)EF_BASE(node)->number;
                if (k == 0u) {
                    if ((t >= 0x11u && t <= 0x16u) || (t >= 0x18u && t <= 0x1au))
                        count++;
                } else {
                    if ((t >= 1u && t <= 6u) || t == 8u || t == 9u || (t >= 0xbu && t <= 0xeu))
                        count++;
                }
            }
        }
        node = EF_BASE(node)->next;
    }
    return count;
}

/* 0xb49b4, 288 bytes. Search two linked lists for a type-0x31 node of side GROUP (BL, 0..5) that is negative (0xcc1ac) in the list LIST (ECX), followed by a positive (0xcc22c) type-0x31 node along the second link; returns the word at +9 of the first positive node, or 0. Groups 0, 2 and 5 start from the head pointed to by A (EAX) and walk the outer list by link +4 and the inner by link +0; groups 1, 3 and 4 start from the head pointed to by B (EDX) with the links swapped; other groups return 0. */
uint32_t find_paired_node_b49b4(ef_addr32 a, ef_addr32 b, uint32_t group, ef_addr32 list)
{
    uint8_t g = (uint8_t)group;
    uint32_t outer_off;
    uint32_t inner_off;
    ef_addr32 node;
    ef_addr32 in;
    if (g > 5u)
        return 0u;
    if (g == 0u || g == 2u || g == 5u) {
        node = EF_U32(a);
        outer_off = 4u;
        inner_off = 0u;
    } else {
        node = EF_U32(b);
        outer_off = 0u;
        inner_off = 4u;
    }
    if (node == 0u)
        return 0u;
    while (node != 0u) {
        if (EF_BASE(node)->type == EF_TARGET_AIRFIELD
            && (uint16_t)side_is_hostile(g, EF_BASE(node)->side, list) != 0u) {
            in = EF_U32(node + inner_off);
            if (in == 0u)
                return (uint16_t)EF_BASE(node)->number;
            while (in != 0u) {
                if (EF_BASE(in)->type == EF_TARGET_AIRFIELD
                    && (uint16_t)side_is_friendly(g, EF_BASE(in)->side, list) != 0u)
                    return (uint16_t)EF_BASE(in)->number;
                in = EF_U32(in + inner_off);
            }
            /* ORIGINAL BUG: the outer step reuses the exhausted (null) inner pointer, reading the link at guest address 0 or 4 instead of the outer node's. */
            node = EF_U32(0u + outer_off);
        } else {
            node = EF_U32(node + outer_off);
        }
    }
    return 0u;
}

/* 0xb4aec, 306 bytes. Sibling of 0xb49b4 returning a node: for group GROUP (BL, 0..5) walk the list headed by *A (groups 0, 2, 5, links +4) or *B (groups 1, 3, 4, links +0) for a type-0x31 node that is negative (0xcc1ac) in LIST (ECX); a negative node without a follower is returned itself, otherwise the follower chain (outer link walk) is searched for a type-0x31 node of side GROUP, which is returned (0 when the chain ends). Groups 1, 3 and 4 whose first walk finds nothing then look through *A for the first type-0x31 node that is positive (0xcc22c). Returns 0 otherwise. */
ef_addr32 find_group_node_b4aec(ef_addr32 a, ef_addr32 b, uint32_t group, ef_addr32 list)
{
    uint8_t g = (uint8_t)group;
    ef_addr32 node;
    ef_addr32 nxt;
    if (g > 5u)
        return 0u;
    if (g == 0u || g == 2u || g == 5u) {
        for (node = EF_U32(a); node != 0u; node = EF_BASE(node)->next) {
            if (EF_BASE(node)->type != EF_TARGET_AIRFIELD || (uint16_t)side_is_hostile(g, EF_BASE(node)->side, list) == 0u)
                continue;
            if (EF_BASE(node)->previous == 0u)
                return node;
            for (;;) {
                nxt = EF_BASE(node)->previous;
                if (nxt == 0u)
                    return 0u;
                if (EF_BASE(nxt)->side == g && EF_BASE(nxt)->type == EF_TARGET_AIRFIELD)
                    return nxt;
                node = EF_BASE(node)->previous;
            }
        }
        return 0u;
    }
    for (node = EF_U32(b); node != 0u; node = EF_BASE(node)->previous) {
        if (EF_BASE(node)->type != EF_TARGET_AIRFIELD || (uint16_t)side_is_hostile(g, EF_BASE(node)->side, list) == 0u)
            continue;
        if (EF_BASE(node)->next == 0u)
            return node;
        for (;;) {
            nxt = EF_BASE(node)->next;
            if (nxt == 0u)
                return 0u;
            if (EF_BASE(nxt)->side == g && EF_BASE(nxt)->type == EF_TARGET_AIRFIELD)
                return nxt;
            node = EF_BASE(node)->next;
        }
    }
    for (node = EF_U32(a); node != 0u; node = EF_BASE(node)->next) {
        if (EF_BASE(node)->type == EF_TARGET_AIRFIELD && (uint16_t)side_is_friendly(g, EF_BASE(node)->side, list) != 0u)
            return node;
    }
    return 0u;
}

/* 0xb4db0, 151 bytes. Find the first node of type 0x31 whose byte +0xb passes 0xcc1ac for KIND and PARAM. KIND 0, 2 and 5 walk forward from the head pointer at *HEAD_A (next link +4); 1, 3 and 4 walk backward from *HEAD_B (link +0). Returns the node or 0. */
uint32_t find_node_b4db0(uint32_t head_a, uint32_t head_b, uint32_t kind, uint32_t param)
{
    uint32_t node;
    uint32_t link;
    uint8_t k = (uint8_t)kind;
    if (k > 5u)
        return 0u;
    if (k == 0u || k == 2u || k == 5u) {
        node = EF_U32(head_a);
        link = 4u;
    } else {
        node = EF_U32(head_b);
        link = 0u;
    }
    while (node != 0u) {
        if (EF_BASE(node)->type == EF_TARGET_AIRFIELD &&
            ((uint16_t)side_is_hostile(k, EF_BASE(node)->side, param) & 0xffffu) != 0u)
            return node;
        node = EF_U32(node + link);
    }
    return 0u;
}

/* 0xb4ee0, 211 bytes. Pick the behaviour class of the object OBJ from its type byte (+2) and store the matching handler table in +0x74. Types 2 and 10 map the code byte at *(+0x51) through 0xba0e4 and use (result - 1): 0 and 6 give 1 (table 0x133a70), 1 gives 1 or, when bit 0x20 of the 0xa45b3 word is set, 3 (0x133e70), 2 gives 3, 4 gives 4 (0x1338ac) when +0x5b is 10 and else 3, 5 gives 2 (0x133c34), and 3 or anything above 6 gives -1 without a table. Type 1 gives 5 (0x133ec0), type 11 gives 4 (0x1338ac), others -1. */
int32_t classify_object_b4ee0(uint32_t obj)
{
    ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(obj);
    uint32_t t = flight->role;
    uint32_t cls;
    int32_t r;
    uint32_t table;
    if (t == 2u || t == 10u) {
        cls = (uint8_t)(map_code_ba0e4(EF_MISSION_TARGET(flight, 0)->kind) - 1u);
        if (cls > 6u)
            return -1;
        switch (cls) {
        case 0: case 6:
            r = 1; table = 0x00133a70u; break;
        case 1:
            if ((step_generator_a45b3() & 0x20u) != 0u) { r = 3; table = 0x00133e70u; }
            else { r = 1; table = 0x00133a70u; }
            break;
        case 2:
            r = 3; table = 0x00133e70u; break;
        case 3:
            return -1;
        case 4:
            if (flight->pylons[6] == 10u) { r = 4; table = 0x001338acu; }
            else { r = 3; table = 0x00133e70u; }
            break;
        default:
            r = 2; table = 0x00133c34u; break;
        }
        flight->attack_route = table;
        return r;
    }
    if (t == 1u) {
        flight->attack_route = 0x00133ec0u;
        return 5;
    }
    if (t == 11u) {
        flight->attack_route = 0x001338acu;
        return 4;
    }
    return -1;
}

/* 0xb9e9c, 164 bytes. Map a (class, selector) pair to a code: the class byte comes from the record at [obj+0x51] through 0xba0e4 (4 when absent), the selector 0..5 picks one of two 7-entry tables (selectors 0, 2, 5 use the first); selector above 5 gives 4, class out of range 0. */
uint8_t class_selector_code_b9e9c(uint32_t obj, uint32_t sel)
{
    static const uint8_t tbl_a[7] = { 0x13, 9, 0x11, 2, 0xa, 8, 0x14 };
    static const uint8_t tbl_b[7] = { 0x17, 0xc, 0x1a, 5, 0xf, 7, 0x18 };
    uint8_t code = 4u;
    uint8_t v;
    uint32_t cls = EF_MISSION_FLIGHT_AT(obj)->targets;
    if (cls != 0u)
        code = map_code_ba0e4(EF_U8(cls));
    sel &= 0xffu;
    if (sel > 5u)
        return 4u;
    v = (uint8_t)(code - 1u);
    if (v > 6u)
        return 0u;
    return (sel == 0u || sel == 2u || sel == 5u) ? tbl_a[v] : tbl_b[v];
}

/* 0xbef2c, 99 bytes. Sum, over up to 8 leading characters of the string returned by 0xfb87c (stopping at '%'), of the difference of two per-character byte tables at OBJ+0x33 and OBJ+0x37. */
int32_t sum_char_table_diff_bef2c(uint32_t a, uint32_t b, uint32_t obj)
{
    uint32_t kind = EF_BASE(obj)->side;
    uint32_t str = alloc_plane_priority_fb87c(a & 0xffu, b & 0xffu, kind);
    uint32_t sum = 0u;
    int16_t i;
    for (i = 0; i < 8; i++) {
        uint32_t c = EF_U8(str + (uint32_t)(int32_t)i);
        uint32_t t1 = EF_BASE(obj)->units;
        uint32_t d;
        if (c == 0x25u)
            break;
        /* ORIGINAL BUG: only the low byte of the table pointer is replaced, so bits 16..31 of the pointer leak into the difference */
        d = (t1 & 0xffff0000u) | EF_U8(t1 + c);
        d -= EF_U8(EF_BASE(obj)->units_used + c);
        sum += d;
    }
    free_checked(str);
    return (int32_t)sum;
}

/* 0xc02ec, 197 bytes. For every index J below the count of list LIST (EDX, 0xbc5d0, signed word) and each of the kinds 0xf, 0x10 and 0x11, find the node (0xcc51c) and, if present, fold it into the running value with fold_slot_nodes_c03b4 (EAX = running value, EDX = kind, EBX = J, ECX = LIST, stack: B, C, S0..S3 with B = EBX and C = ECX of this call). Returns the final running value (starts as AX = A). */
uint32_t fold_list_kinds_c02ec(uint32_t a, uint32_t list, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3)
{
    uint16_t cur = (uint16_t)a;
    int16_t count = (int16_t)guest_fn_bc5d0_x(list);
    int16_t j;
    for (j = 0; j < count; j++) {
        int16_t k;
        for (k = 0; k < 3; k++) {
            uint32_t kind = k == 0 ? 0xfu : (k == 1 ? 0x10u : 0x11u);
            if ((uint16_t)side_plans_mission_type((uint32_t)(int32_t)j, list, kind) != 0u)
                cur = fold_slot_nodes_c03b4((int16_t)cur, (uint8_t)kind, (uint8_t)j, list, b, c, s0, s1, s2, s3);
        }
    }
    return cur;
}

/* 0xc0534, 240 bytes. Twin of 0xc02ec for the kinds 0xe and 0x16: for the first two indices J (0 and 1) of the list LIST (EDX, count by 0xbc5d0) try the two kinds in turn (starting with 0xe, the kind byte toggles on every attempt), find the node (0xcc51c) and fold it into the running value with 0xc0624 (EAX = running value, EDX = kind, EBX = J, ECX = LIST, stack: B, C, S0..S3). Returns the final running value (starts as AX = A). */
uint32_t fold_list_kinds_c0534(uint32_t a, uint32_t list, uint32_t b, uint32_t c, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3)
{
    uint16_t cur = (uint16_t)a;
    uint8_t type = 0x16u;
    int16_t count = (int16_t)guest_fn_bc5d0_x(list);
    int16_t j;
    for (j = 0; j < count; j++) {
        int16_t k;
        if (j != 0 && j != 1)
            continue;
        for (k = 0; k < 2; k++) {
            uint32_t kind;
            type = type == 0xeu ? 0x16u : 0xeu;
            kind = type;
            if ((uint16_t)side_plans_mission_type((uint32_t)(int32_t)j, list, kind) != 0u)
                cur = (uint16_t)guest_fn_c0624_x((int32_t)(int16_t)cur, kind, (uint32_t)(uint8_t)j, list, b, c, s0, s1, s2, s3);
        }
    }
    return cur;
}

/* 0xca874, 391 bytes. Reset the entries of the list whose head pointer is stored at HEAD1 (EAX; next link +4) except those of state 7 (byte +0xd). With word 0x137992 set an entry is first cleared (state 0, byte +0x15 = 100, word +9 = 0). Word +9 is cleared; when words 0x137994 and 0x137992 are both zero the second list at HEAD2 (EDX) is searched: for every entry of mode 0 or 1 (byte +9) and kind other than 0x1b..0x1d (byte +0xa), each sub-record (0x7c bytes at dword +0x13, count byte +0x12) with a zero byte +3 lists word ids (dword +0x78, count byte +1); when one equals the entry's word +0x13 the entry's word +9 is set to 1. Then the three 4-byte fields at +0x29, +0x19, +0x21 are filled with 0xff (0xb3fb0), word +0x31 = 0xffff, words +0x51 and +0x53 = 0, the linked record at dword +0x4d gets byte +9 = 0, and unless the state is 1 or 2 it is reset to 0 (kept when 7) and byte +0x15 set to 100. */
void reset_list_entries_ca874(ef_addr32 head1, ef_addr32 head2)
{
	uint32_t node = EF_U32(head1);
	uint32_t p, ptr, rec;
	const ef_mission_flight *flight;
	uint32_t st;
	int16_t i;
	int32_t ax;

	while (node != 0u) {
		if (EF_MOBILE(node)->status != EF_STATUS_RESERVED) {
			if (g_campaign_conflict != 0u) {
				EF_MOBILE(node)->status = EF_STATUS_OK;
				EF_MOBILE(node)->health = 100;
				EF_MOBILE(node)->assigned = 0u;
			}
			EF_MOBILE(node)->assigned = 0u;
			if (g_campaign_load_mode == 0u && g_campaign_conflict == 0u) {
				p = EF_U32(head2);
				while (p != 0u) {
					if ((EF_MISSION(p)->kind == EF_MISSION_KIND_PLANE || EF_MISSION(p)->kind == EF_MISSION_KIND_SHIP) &&
					    EF_MISSION(p)->type != EF_MISSION_ANTI_PLAYER_AA && EF_MISSION(p)->type != EF_MISSION_ANTI_PLAYER_SA && EF_MISSION(p)->type != EF_MISSION_ANTI_PLAYER_SAS) {
						for (i = 0; (int32_t)i < EF_MISSION(p)->flight_count; i++) {
							flight = EF_MISSION_FLIGHT(p, i);
							if (flight->status != 0u)
								continue;
							for (ax = 0; ax < (int32_t)flight->count; ax++) {
								ptr = flight->unit_numbers;
								if (EF_MOBILE(node)->number == EF_U16(ptr + (uint32_t)(ax * 2)))
									EF_MOBILE(node)->assigned = 1u;
							}
						}
					}
					p = EF_MISSION(p)->next;
				}
			}
			fill_bytes_b3fb0(ef_guest_address(EF_MOBILE(node)->positions), 0xffffffffu, 4u);
			fill_bytes_b3fb0(ef_guest_address(EF_MOBILE(node)->missions), 0xffffffffu, 4u);
			fill_bytes_b3fb0(ef_guest_address(EF_MOBILE(node)->flights), 0xffffffffu, 4u);
			EF_MOBILE(node)->base = -1;
			EF_MOBILE(node)->weapon_load = 0;
			rec = EF_MOBILE(node)->pilot;
			EF_MOBILE(node)->reserved_53 = 0u;
			if (rec != 0u)
				EF_U8(rec + 9u) = 0u;
			st = EF_MOBILE(node)->status;
			if (st != 1u && st != 2u) {
				if (st != 7u)
					EF_MOBILE(node)->status = EF_STATUS_OK;
				EF_MOBILE(node)->health = 100;
			}
		}
		node = EF_MOBILE(node)->next;
	}
}

/* 0xcaea0, 296 bytes. Refresh the cached 18-byte blocks of a node list from a table of COUNT (EBX, signed 16 bits) 0x1b-byte entries at TABLE (EDX): for every node of the list whose head pointer is stored at HEADPTR (EAX) and every entry, test the word pairs (node +0x1f/+0x27, +0x1d/+0x25, +0x1b/+0x23, +0x19/+0x21) against the entry words +3/+5 in that order; the first pair that matches and whose cached block at node +0x3b differs from the entry's block at +9 gets the block copied over, matching blocks leave it alone and the search continues. */
void refresh_node_blocks_caea0(ef_addr32 headptr, ef_addr32 table, uint32_t count)
{
    ef_addr32 node = EF_U32(headptr);
    int16_t i;
    int j;
    uint32_t n;
    for (; node != 0u; node = EF_MOBILE(node)->next) {
        for (i = 0; (int16_t)count > 0 && i < (int16_t)count; i++) {
            ef_addr32 e = table + (uint32_t)((int32_t)i * 0x1b);
            for (j = 3; j >= 0; j--) {
                if (EF_MOBILE(node)->missions[j] != EF_S16(e + 3u) || EF_MOBILE(node)->flights[j] != EF_S16(e + 5u))
                    continue;
                if (EF_MOBILE(node)->position.x != EF_U32(e + 9u) || EF_MOBILE(node)->position.y != EF_U32(e + 0xdu)) {
                    for (n = 0u; n < 18u; n++)
                        EF_U8(ef_guest_address(&EF_MOBILE(node)->position) + n) = EF_U8(e + 9u + n);
                    break;
                }
            }
        }
    }
}

/* 0xcb6fc, 235 bytes. From the fourth day on, make NATO and Sweden friends
 * when both are enemies of Russia, neutral to each other and NATO has less
 * than seven bases (0xb0954 over the list BASES); Sweden and Russia stay
 * enemies. */
void ally_nato_with_sweden(uint32_t sides, uint32_t bases)
{
    uint32_t node = EF_U32(sides);

    while (node != 0u) {
        if (EF_SIDE(node)->side == EF_SIDE_NATO &&
            (uint16_t)side_is_hostile(EF_SIDE_NATO, EF_SIDE_RUSSIAN, sides) != 0u &&
            (uint16_t)side_is_hostile(EF_SIDE_SWEDISH, EF_SIDE_RUSSIAN, sides) != 0u &&
            (uint16_t)side_is_neutral(EF_SIDE_NATO, EF_SIDE_SWEDISH, sides) != 0u &&
            (uint16_t)side_is_neutral(EF_SIDE_SWEDISH, EF_SIDE_NATO, sides) != 0u &&
            g_campaign_day > 2 &&
            (int16_t)count_positive_filtered_node_matches(EF_SIDE_NATO, bases, sides) < 7) {
            make_side_friendly(EF_SIDE_NATO, EF_SIDE_SWEDISH, sides);
            make_side_friendly(EF_SIDE_SWEDISH, EF_SIDE_NATO, sides);
            make_side_hostile(EF_SIDE_SWEDISH, EF_SIDE_RUSSIAN, sides);
            make_side_hostile(EF_SIDE_RUSSIAN, EF_SIDE_SWEDISH, sides);
        }
        node = EF_SIDE(node)->next;
    }
}

/* 0xe6848, 326 bytes. Reorder the payload (bytes +9..+0x33) of the list whose head pointer is *HEAD_PTR (link +4) so that the node types (byte +0xb) follow the word array ORDER[0..COUNT-1]: the leading nodes of type KEY are skipped, then for each wanted type the first later node of that type is swapped into the current position. ORIGINAL BUG: when the current position already holds the wanted type it is not advanced, so later matches are swapped into the same node. */
void sort_nodes_by_order_e6848(uint32_t order, uint32_t count, uint32_t head_ptr, uint32_t key)
{
    uint32_t cur = EF_U32(head_ptr);
    int16_t i;
    int16_t n = (int16_t)count;
    key &= 0xffu;
    if (EF_AREA(cur)->type == key) {
        do {
            cur = EF_AREA(cur)->next;
        } while (EF_AREA(cur)->type == key);
    }
    for (i = 0; n > 0; ) {
        uint32_t a = cur;
        while (a != 0u) {
            if (EF_AREA(a)->type == EF_U16(order + (uint32_t)(int32_t)i * 2u) && a != cur) {
                uint32_t k;
                for (k = offsetof(ef_campaign_target_area, side); k < offsetof(ef_campaign_target_area, supply_used); k++) {
                    uint8_t t = EF_U8(cur + k);
                    EF_U8(cur + k) = EF_U8(a + k);
                    EF_U8(a + k) = t;
                }
                cur = EF_AREA(cur)->next;
            }
            a = EF_AREA(a)->next;
        }
        i++;
        if (!(i < n))
            break;
    }
}

/* 0xb0c34, 102 bytes (ret 4). Nonzero when no node matches the kind filter
 * while the typed node count is not negative, or when more than 3/4 of the
 * matching entries are listed. */
uint16_t first_goal_met_b0c34(uint8_t kind, ef_addr32 list, ef_addr32 head, ef_addr32 listp, uint32_t arg)
{
    uint16_t matches = (uint16_t)count_filtered_node_matches(kind, head, list);
    int16_t typed = (int16_t)count_typed_nodes_b0b00(kind, head, arg);
    double ratio = match_ratio_b0718(kind, list, listp);

    if (matches == 0 && typed >= 0)
        return 1;
    return ratio > 0.75;
}

/* 0xb0c9c, 95 bytes. Nonzero when at least 12 nodes match the kind filter
 * or more than 95% of the matching entries pass the second predicate. The
 * positive match count is computed and discarded, as in the original. */
uint16_t second_goal_met_b0c9c(uint8_t kind, ef_addr32 list, ef_addr32 head, ef_addr32 listp)
{
    int16_t matches = (int16_t)count_filtered_node_matches(kind, head, list);
    double ratio;

    count_positive_filtered_node_matches(kind, head, list);
    ratio = match_ratio_b07b4(kind, list, listp);
    if (matches >= 12)
        return 1;
    return ratio > 0.95;
}
