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

/* 0xb4ee0, 211 bytes. Choose how a flight attacks and return the number of
 * the way: 1 (0x133a70), 2 (0x133c34, against radar), 3 (0x133e70), 4
 * (0x1338ac, with Sea Eagles or in role 11) or 5 (0x133ec0, wild weasel).
 * Flights without an attack get -1 and keep their route. Rockets are used in
 * way 3 half of the time, in way 1 otherwise. */
int32_t classify_object_b4ee0(uint32_t obj)
{
    ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(obj);
    uint32_t role = flight->role;

    if (role == 2u || role == 10u) {
        switch (load_kind_for_target(EF_MISSION_TARGET(flight, 0)->kind)) {
        case EF_LOAD_ROCKETS:
            if ((step_generator_a45b3() & 0x20u) != 0u) {
                flight->attack_route = 0x00133e70u;
                return 3;
            }
            /* fall through */
        case EF_LOAD_BOMBS:
        case EF_LOAD_RUNWAY:
            flight->attack_route = 0x00133a70u;
            return 1;
        case EF_LOAD_SEA:
            if (flight->pylons[6] == EF_WEAPON_SEA_EAGLE) {
                flight->attack_route = 0x001338acu;
                return 4;
            }
            /* fall through */
        case EF_LOAD_GUIDED_BOMBS:
            flight->attack_route = 0x00133e70u;
            return 3;
        case EF_LOAD_ANTI_RADAR:
            flight->attack_route = 0x00133c34u;
            return 2;
        default:
            return -1;
        }
    }
    if (role == 1u) {
        flight->attack_route = 0x00133ec0u;
        return 5;
    }
    if (role == 11u) {
        flight->attack_route = 0x001338acu;
        return 4;
    }
    return -1;
}

/* 0xb9e9c, 164 bytes. The weapon that the briefing names for a flight of
 * SIDE, by the kind of load for its first target, or for the air without a
 * target. Sides above 5 always get the S225.
 * ORIGINAL BUG: the eastern sides get the Kilter against vehicles and the
 * Archer against radar; the Kilter is their anti-radar missile. */
uint8_t main_weapon_of_flight(uint32_t flight, uint32_t side)
{
    static const uint8_t western[EF_LOAD_KINDS] = {
        EF_WEAPON_NONE, EF_WEAPON_MK_83, EF_WEAPON_MAVERICK, EF_WEAPON_GBU_16,
        EF_WEAPON_ASRAAM, EF_WEAPON_SEA_EAGLE, EF_WEAPON_ALARM, EF_WEAPON_DURANDAL
    };
    static const uint8_t eastern[EF_LOAD_KINDS] = {
        EF_WEAPON_NONE, EF_WEAPON_FAB_500, EF_WEAPON_KILTER, EF_WEAPON_KAB_500,
        EF_WEAPON_APHID, EF_WEAPON_MOSKIT, EF_WEAPON_ARCHER, EF_WEAPON_FAB_250_HD
    };
    uint8_t load = EF_LOAD_AIR;
    uint32_t targets = EF_MISSION_FLIGHT_AT(flight)->targets;

    if (targets != 0u)
        load = load_kind_for_target(EF_MISSION_TARGET(EF_MISSION_FLIGHT_AT(flight), 0)->kind);
    side &= 0xffu;
    if (side > 5u)
        return EF_WEAPON_S225;
    if (load >= EF_LOAD_KINDS)
        return EF_WEAPON_NONE;
    return (side == 0u || side == 2u || side == 5u) ? western[load] : eastern[load];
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

/* 0xcaea0, 296 bytes. Move the units of LIST to where the COUNT flight reports
 * at REPORTS leave their flights. Of the four flights that a unit is planned
 * for the last one counts. */
void move_units_to_flights(ef_addr32 list, ef_addr32 reports, uint32_t count)
{
    ef_addr32 address;
    int16_t i;
    int j;

    for (address = EF_U32(list); address != 0u; address = EF_MOBILE(address)->next) {
        ef_campaign_mobile *unit = EF_MOBILE(address);

        for (i = 0; i < (int16_t)count; i++) {
            const ef_flight_report *report = EF_FLIGHT_REPORT_AT(reports, i);

            for (j = 3; j >= 0; j--) {
                if (unit->missions[j] != report->mission || unit->flights[j] != report->flight)
                    continue;
                if (unit->position.x != report->position.x || unit->position.y != report->position.y) {
                    unit->position = report->position;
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
