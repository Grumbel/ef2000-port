/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Nodes, slots and records given to a mission. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb54d0, 173 bytes. Compute the clock time that lies RATE steps (scaled by the divisor for the rate S0, ret 4) after the stored time hours at 0x1379a0 and minutes at 0x1379a2: stores hours (wrapped once at 24) at HOURS, the remaining minutes (signed remainder) at MINUTES and 0 at SECONDS. */
void add_time_offset_b54d0(ef_addr32 hours, ef_addr32 minutes, ef_addr32 seconds, int32_t rate, uint32_t rate_code)
{
    int16_t step = (int16_t)divisor_for_rate((int16_t)rate_code);
    int32_t base = g_campaign_minute + (int32_t)g_campaign_hour * 60;
    int32_t total = (int32_t)(int16_t)rate * step + base;
    EF_U16(hours) = (uint16_t)(total / 60);
    if ((int16_t)EF_U16(hours) >= 0x18)
        EF_U16(hours) = (uint16_t)(EF_U16(hours) - 0x18u);
    total = (int32_t)g_campaign_hour * 60 + g_campaign_minute + step * (int32_t)(int16_t)rate;
    EF_U16(minutes) = (uint16_t)(total % 60);
    EF_U16(seconds) = 0u;
}

/* 0xb5640, 142 bytes. (ret 4) Fill the sub-record at [obj+0x20] from the object in edx: find a free slot run (0xb58a8 with start bx and count s0), store the run at +0xe, compute the extent with 0xb54d0, then set the byte +0x18 (cl), clear words +0x16 and +0xc and copy +0x11/+0x15/+0x1d/+0x1f of the object into +0, +4, +8, +0xa. */
void init_slot_record_b5640(uint32_t obj, uint32_t src, uint32_t ecx, uint32_t ebx, uint32_t need)
{
    const ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(obj);
    ef_mission_waypoint *rec;
    uint8_t flag = (uint8_t)ecx;
    EF_MISSION_WAYPOINT(flight, 0)->slot = (int16_t)find_free_slot_run_b58a8(src, (int16_t)ebx, (int16_t)need);
    rec = EF_MISSION_WAYPOINT(flight, 0);
    add_time_offset_b54d0(ef_guest_address(&rec->hour), ef_guest_address(&rec->minute), ef_guest_address(&rec->second), rec->slot, (uint32_t)(int32_t)(int16_t)EF_U16(src + 0x48u));
    EF_MISSION_WAYPOINT(flight, 0)->action = flag;
    EF_MISSION_WAYPOINT(flight, 0)->speed = 0;
    EF_MISSION_WAYPOINT(flight, 0)->height = 0;
    EF_MISSION_WAYPOINT(flight, 0)->x = EF_U32(src + 0x11u);
    EF_MISSION_WAYPOINT(flight, 0)->y = EF_U32(src + 0x15u);
    EF_MISSION_WAYPOINT(flight, 0)->offset_x = EF_S16(src + 0x1du);
    EF_MISSION_WAYPOINT(flight, 0)->offset_y = EF_S16(src + 0x1fu);
}

/* 0xb686c, 216 bytes. Fill the slots of the record A (EAX; slot table pointer at +0x13, slot count byte at +0x12, 0x7c byte slots) from the nearest node: walk the node list whose head pointer is at *LISTHEAD (EBX) for a type 0x31 node (+0xc) other than OBJ (EDX) that passes the group test 0xcc22c(OBJ.+0xb, node.+0xb, MASK = ECX) and is closer than 100000.0 by 0xf83d0 (positions at +0x11 and +0x15); the nearest, or OBJ itself when none, then fills every slot: +0x24 gets a copy (0xcc744) of the pointer at node+0xd, +0x28 the 18 bytes at node+0x11. */
void fill_slots_from_nearest_b686c(ef_addr32 rec, ef_addr32 obj, ef_addr32 listhead, uint32_t mask)
{
    ef_addr32 node = EF_U32(listhead);
    ef_addr32 best = 0u;
    double bestd = 100000.0;
    ef_addr32 src;
    int16_t i;
    while (node != 0u) {
        if ((uint16_t)group_flag_positive_cc22c(EF_BASE(obj)->side, EF_BASE(node)->side, mask) != 0u && node != obj &&
            EF_BASE(node)->type == EF_TARGET_AIRFIELD) {
            double d = int_distance_2d_f83d0((int32_t)EF_BASE(obj)->position.x, (int32_t)EF_BASE(node)->position.x,
                                             (int32_t)EF_BASE(obj)->position.y, (int32_t)EF_BASE(node)->position.y);
            if (d < bestd) {
                bestd = d;
                best = node;
            }
        }
        node = EF_BASE(node)->next;
    }
    src = best != 0u ? best : obj;
    for (i = 0; i < EF_MISSION(rec)->flight_count; i++) {
        ef_addr32 name = EF_BASE(src)->name;
        uint32_t copy = name != 0u ? alloc_checked_cc744(name) : 0u;
        ef_mission_flight *flight = EF_MISSION_FLIGHT(rec, i);
        flight->diversion = copy;
        memcpy(&flight->diversion_position, &EF_BASE(src)->position, sizeof flight->diversion_position);
    }
}

/* 0xbb324, 353 bytes. Clear the 0x14-byte record REC and initialise it for event KIND (0..0x24) by calling the matching initialiser (EAX = REC, EDX = ARG byte); kinds without an initialiser (0x18..0x1b, 0x1d, 0x1e, 0x20..0x24) leave it cleared. */
void init_event_record_bb324(uint32_t rec, uint32_t kind, uint32_t arg)
{
    static const uint32_t handlers[0x25] = {
        0xba13cu, 0xba77cu, 0xba6a0u, 0xba580u, 0xba460u, 0xba40cu, 0xbad70u, 0xba804u,
        0xba8dcu, 0xba9c4u, 0xbaa4cu, 0xbaad4u, 0xbab5cu, 0xbabd0u, 0xbac90u, 0xba2c0u,
        0xbae34u, 0xbae4cu, 0xbae78u, 0xbaf24u, 0xbaf48u, 0xbafe4u, 0xbb1acu, 0xbb0acu,
        0u, 0u, 0u, 0u, 0xba3bcu, 0u, 0u, 0xba3e4u, 0u, 0u, 0u, 0u, 0u
    };
    uint32_t fn = 0u;
    fill_bytes_b3fb0(rec, 0u, 0x14u);
    if ((kind & 0xffu) <= 0x24u)
        fn = handlers[kind & 0xffu];
    if (fn != 0u)
        guest_callptr_eaxedx_x(fn, rec, arg & 0xffu);
}

/* 0xbc0dc, 247 bytes. Pick a response code from the 6 x 7 byte table at 0xb9e20: the column follows the difference D of the rating bytes 0x134012[A] - 0x134012[B] (A = EAX, B = DL; bands: <= -12, <= -7, <= -3, below 3, below 7, below 12, else 0..6) and the row is a random number (0xa45b3, 16 bit) modulo 6. */
uint32_t pick_response_bc0dc(uint32_t a, uint32_t b)
{
    uint8_t table[42];
    int16_t d = (int16_t)((uint32_t)EF_U8((a & 0xffu) + 0x00134012u) - (uint32_t)EF_U8((b & 0xffu) + 0x00134012u));
    uint32_t band;
    uint32_t row;
    memcpy(table, ef_guest_memory_ptr(0x000b9e20u), sizeof table);
    if (d <= -12)
        band = 0u;
    else if (d <= -7)
        band = 1u;
    else if (d <= -3)
        band = 2u;
    else if (d < 3)
        band = 3u;
    else if (d < 7)
        band = 4u;
    else if (d < 12)
        band = 5u;
    else
        band = 6u;
    row = (step_generator_a45b3() & 0xffffu) % 6u;
    return table[row * 7u + band];
}

/* 0xbd7cc, 157 bytes. Try to shrink the counter byte at p+3 by one: the minimum depends on the type byte p+9 (types 1, 2, 10 need more than 2, type 12 more than 3, type 3 never, others more than 1). Returns 1 when it was decremented; EDX is returned unchanged (with DH cleared) in the early case of a high level and an idle type. */
uint32_t shrink_counter_bd7cc(uint32_t p, uint32_t edx)
{
    uint8_t type;
    uint8_t min;
    if (g_network_player_count > 4u) {
        uint8_t t9 = EF_U8(p + 9u);
        if ((t9 == 0u || t9 == 2u) && (edx & 0xffu) == 0u)
            return edx & 0xffff00ffu;
    }
    type = (uint8_t)(EF_U8(p + 9u) - 1u);
    if (type > 0xbu)
        min = 1u;
    else if (type == 0u || type == 1u || type == 9u)
        min = 2u;
    else if (type == 11u)
        min = 3u;
    else if (type == 2u)
        return 0u;
    else
        min = 1u;
    if (EF_U8(p + 3u) > min) {
        EF_U8(p + 3u) = (uint8_t)(EF_U8(p + 3u) - 1u);
        return 1u;
    }
    return 0u;
}

/* 0xbe208, 278 bytes. Assign free nodes to the request record REC (ECX; node count in byte +3, kind byte +8): walk the node list whose head pointer is stored at HEADPTR (stack argument, ret 4) and, for every idle node (word +0x31 equal to OWNER (EAX low 16 bits), bytes +0xb and +0xd zero, byte +0xc equal to the record's kind, word +9 zero) while fewer than the record's count have been taken, mark it busy (word +9 = 1), store the values TARGET (EDX) and VALUE (EBX) and the running index into the first of its four 2-byte link groups whose three words (+0x17, +0x1f, +0x27 high halves) are all -1, write the index to byte +4 of the record at dword +0x4d, and clear words +0x51 and +0x53. */
void claim_idle_nodes_be208(uint32_t owner, uint32_t target, uint32_t value, ef_addr32 rec, ef_addr32 headptr)
{
    ef_addr32 node = EF_U32(headptr);
    uint16_t k = 0u;
    while (node != 0u && (int16_t)EF_U8(rec + 3u) > (int16_t)k) {
        if ((uint16_t)EF_MOBILE(node)->base == (uint16_t)owner
            && EF_MOBILE(node)->kind == EF_MISSION_KIND_PLANE
            && EF_MOBILE(node)->type == EF_U8(rec + 8u)
            && EF_MOBILE(node)->assigned == 0u
            && EF_MOBILE(node)->status == EF_STATUS_OK) {
            uint16_t flag = 1u;
            int16_t i = 0;
            EF_MOBILE(node)->assigned = 1u;
            while ((int32_t)i < 4 && flag != 0u) {
                ef_campaign_mobile *unit = EF_MOBILE(node);
                if (unit->positions[i] == -1 && unit->missions[i] == -1 && unit->flights[i] == -1) {
                    unit->missions[i] = (int16_t)target;
                    unit->positions[i] = (int16_t)k;
                    unit->flights[i] = (int16_t)value;
                    flag = 0u;
                }
                i++;
            }
            EF_PILOT(EF_MOBILE(node)->pilot)->position = (uint8_t)k;
            k++;
            EF_MOBILE(node)->weapon_load = 0;
            EF_MOBILE(node)->reserved_53 = 0u;
        }
        node = EF_MOBILE(node)->next;
    }
}

/* 0xbe480, 281 bytes. Build a 0x78-byte record DST from SRC1 (EDX), SRC2 (EBX) and SRC3 (ECX): copy header bytes and 18 bytes from SRC2+0x11, then fill the type-specific part (types 2/10 via 0xbdeec, 1 via 0xbe438, 11, 5/0, others) and finish with 0xbb324(DST+0x55, kind, DST[0]) (ret 4, s0 = extra argument). */
void build_record_be480(ef_addr32 dst, ef_addr32 src1, ef_addr32 src2, ef_addr32 src3, uint32_t s0)
{
	ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(dst);
	uint32_t type, kind, i;
	ef_addr32 t;

	flight->type = EF_U8(src1 + 8u);
	flight->count = EF_U8(src1 + 3u);
	type = EF_U8(src1 + 9u);
	flight->status = 0u;
	flight->role = (uint8_t)type;
	for (i = 0; i < 18u; i++)
		EF_U8(ef_guest_address(&flight->start) + i) = EF_U8(ef_guest_address(&EF_BASE(src2)->position) + i);
	type = flight->role;
	flight->pilots = 0u;
	if (type == 2u || type == 0xau) {
		flight->area_kind = EF_AREA(src3)->type;
		flight->area_name = EF_AREA(src3)->name;
		for (i = 0; i < 18u; i++)
			EF_U8(ef_guest_address(&flight->area) + i) = EF_U8(ef_guest_address(&EF_AREA(src3)->position) + i);
		kind = fill_matches_bdeec(src3, dst, s0, (uint8_t)EF_AREA(src3)->name);
	} else if (type == 1u) {
		flight->area_kind = EF_AREA(src3)->type;
		for (i = 0; i < 18u; i++)
			EF_U8(ef_guest_address(&flight->area) + i) = EF_U8(ef_guest_address(&EF_AREA(src3)->position) + i);
		flight->area_name = EF_AREA(src3)->name;
		flight->targets = 0u;
		flight->attack_route = 0u;
		flight->target_family = 2u;
		t = find_target_be438(EF_AREA(src3)->position.x, EF_AREA(src3)->position.y, s0);
		flight->target_mission = EF_MISSION(t)->number;
		flight->target_flight = 0u;
		kind = 6u;
	} else if (type == 0xbu) {
		flight->area_name = 0u;
		kind = 5u;
		flight->targets = 0u;
	} else {
		if (type == 5u || type == 0u) {
			if (src3 != 0u)
				flight->area_name = EF_AREA(src3)->name;
		} else {
			flight->area_name = 0u;
		}
		flight->targets = 0u;
		kind = 4u;
		flight->attack_route = 0u;
	}
	init_event_record_bb324(ef_guest_address(flight->pylons), flight->type, kind);
}

/* 0xf8c98, 270 bytes. (ret 4) Walk the node list, claim each unclaimed matching node for the next index of the request and record the owner in its first free slot. */
void claim_list_nodes_f8c98(uint32_t key, uint32_t owner, uint32_t slot_value, ef_addr32 request, ef_addr32 list)
{
	ef_addr32 node = EF_U32(list);
	uint16_t idx = 0u;

	while (node != 0u && (int16_t)EF_U8(request + 3u) > (int16_t)idx) {
		if ((uint16_t)EF_MOBILE(node)->base == (uint16_t)key
		    && EF_MOBILE(node)->kind == EF_MISSION_KIND_SHIP
		    && EF_MOBILE(node)->type == EF_U8(request + 8u)
		    && EF_MOBILE(node)->assigned == 0u) {
			uint16_t pending = 1u;
			int16_t i;

			EF_MOBILE(node)->assigned = 1u;
			for (i = 0; i < 4 && pending != 0u; i++) {
				ef_campaign_mobile *unit = EF_MOBILE(node);

				if (unit->positions[i] == -1 && unit->missions[i] == -1 && unit->flights[i] == -1) {
					unit->flights[i] = (int16_t)slot_value;
					unit->positions[i] = (int16_t)idx;
					unit->missions[i] = (int16_t)owner;
					pending = 0u;
				}
			}
			EF_PILOT(EF_MOBILE(node)->pilot)->position = (uint8_t)idx;
			idx++;
			EF_MOBILE(node)->weapon_load = 0;
			EF_MOBILE(node)->reserved_53 = 0u;
		}
		node = EF_MOBILE(node)->next;
	}
}

/* 0xfb954, 254 bytes. Allocate a 4-byte route record (tag 0x1935bc) and fill it from the class A, sub-class B and slot C: class 0xe with B = 9 gives {12, 11, 17, 17}; class 0xe with B = 0 gives {3, 5, 9, 17} for slots 0, 2, 5 and {6, 4, 7, 8} for slots 1, 3, 4; classes 0x15..0x17 with B = 2 give {0, 1, 17, 17} (slots 0, 2, 5) or {4, 2, 17, 17}, and with B = 0 give {3, 5, 9, 17} or {7, 6, 7, 8}. Any other combination leaves the record untouched. Returns the record. */
uint32_t make_route_record_fb954(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t rec = guest_alloc_fmt_cc6c0(4u, 0x001935bcu);
    uint8_t cls = (uint8_t)a;
    uint8_t sub = (uint8_t)b;
    uint8_t slot = (uint8_t)c;
    int even = (slot == 0u || slot == 2u || slot == 5u);
    uint32_t v = 0u;
    int set = 0;
    if (cls == 0x0eu) {
        if (sub != 0u) {
            if (sub == 9u) { v = 0x1111060cu | 0u; set = 2; }
        } else if (slot <= 5u) {
            set = 1;
            v = even ? 0x11090503u : 0x08070406u;
        }
    } else if (cls >= 0x15u && cls <= 0x17u) {
        if (sub != 0u) {
            if (sub == 2u && slot <= 5u) {
                set = 1;
                v = even ? 0x11110100u : 0x11110204u;
            }
        } else if (slot <= 5u) {
            set = 1;
            v = even ? 0x11090503u : 0x08070607u;
        }
    }
    if (set == 2)
        v = 0x11110b0cu;
    if (set != 0) {
        EF_U8(rec) = (uint8_t)v;
        EF_U8(rec + 1u) = (uint8_t)(v >> 8);
        EF_U8(rec + 2u) = (uint8_t)(v >> 16);
        EF_U8(rec + 3u) = (uint8_t)(v >> 24);
    }
    return rec;
}

/* 0xfc0ec, 250 bytes. Allocate the slot-set record for the pair (A = AL, B = DL): a 10-byte header (a at +0, b at +1, the slot count from 0xfc050 at +2, +3 and +5, the 10-byte slot array pointer at +6; allocated through 0xcc6c0 with the tags 0x193614 and 0x193630) and fill every slot: word +0 = 1, byte +9 the mapped mode (0xfc08c), bytes +3/+2 the slot count for the variant A (0xfb1a0 with divisor 0 and list 0) and dword +4 the plane priority list from 0xfb87c (class B, the slot mode, variant A). Returns the record. */
ef_addr32 create_slot_record_fc0ec(uint32_t a, uint32_t b)
{
    uint8_t av = (uint8_t)a;
    uint8_t bv = (uint8_t)b;
    ef_addr32 rec = guest_fn_cc6c0_x(0xau, 0x00193614u);
    ef_addr32 arr;
    uint32_t n;
    int16_t i;
    uint32_t off;
    EF_U8(rec + 1u) = bv;
    EF_U8(rec) = av;
    n = classify_kind_fc050(bv);
    EF_U8(rec + 5u) = (uint8_t)n;
    EF_U8(rec + 2u) = (uint8_t)n;
    EF_U8(rec + 3u) = (uint8_t)n;
    arr = guest_fn_cc6c0_x((n & 0xffu) * 10u, 0x00193630u);
    EF_U32(rec + 6u) = arr;
    for (i = 0; (int16_t)EF_U8(rec + 5u) > i; i++) {
        off = (uint32_t)((int32_t)i * 10);
        EF_U16(EF_U32(rec + 6u) + off) = 1u;
        EF_U8(EF_U32(rec + 6u) + off + 9u) = (uint8_t)map_mode_fc08c(EF_U8(rec + 1u), 0u);
        EF_U8(EF_U32(rec + 6u) + off + 3u) = (uint8_t)select_slot_count_by_variant_fb1a0(
            EF_U8(EF_U32(rec + 6u) + off + 9u), EF_U8(rec + 1u), EF_U8(rec), 0u, 0u);
        EF_U8(EF_U32(rec + 6u) + off + 2u) = EF_U8(EF_U32(rec + 6u) + off + 3u);
        EF_U32(EF_U32(rec + 6u) + off + 4u) = alloc_plane_priority_fb87c(
            EF_U8(rec + 1u), EF_U8(EF_U32(rec + 6u) + off + 9u), av);
    }
    return rec;
}

/* 0xbd2f4, 79 bytes. Instantiate every valid record of a list into a destination list, numbering them; returns the count. */
uint32_t instantiate_list_records_bd2f4(ef_addr32 list, uint32_t arg_b, uint32_t dest_head, uint32_t dest_tail, uint32_t extra)
{
    ef_addr32 rec = EF_U32(list);
    uint16_t n = 0;

    while (rec != 0) {
        if ((uint16_t)guest_fn_bcc2c_x(rec) != 0) {
            ef_addr32 made = guest_fn_bcf44_x(rec, arg_b, extra);
            EF_U16(made + 9u) = n;
            list_insert_head(made, dest_head, dest_tail);
            n++;
        }
        rec = EF_AREA(rec)->next;
    }
    return n;
}

/* 0xbe3f4, 68 bytes. For each flag-less record of the first list copy the id of every record of the second list that shares its position. */
void copy_ids_of_colocated_records_be3f4(ef_addr32 first_list, ef_addr32 second_list)
{
    ef_addr32 rec = EF_U32(first_list);

    while (rec != 0) {
        if (EF_MOBILE(rec)->status == EF_STATUS_OK) {
            ef_addr32 other = EF_U32(second_list);
            while (other != 0) {
                if ((uint16_t)records_share_position(other, rec) != 0)
                    EF_MOBILE(rec)->base = EF_BASE(other)->number;
                other = EF_BASE(other)->next;
            }
        }
        rec = EF_MOBILE(rec)->next;
    }
}

/* 0xbe77c, 104 bytes. Find the record whose id matches the object's and move its entries' weights from field 0x23 to field 0x25. */
void transfer_entry_weights_be77c(ef_addr32 object, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);
    int16_t pending = 1;

    while (rec != 0 && pending != 0) {
        if (EF_BASE(rec)->number == EF_MISSION(object)->base) {
            int16_t i = 0;
            while (i < EF_MISSION(object)->flight_count) {
                uint8_t w = EF_MISSION_FLIGHT(object, i)->count;
                EF_BASE(rec)->supply = (int16_t)(EF_BASE(rec)->supply - w);
                EF_BASE(rec)->supply_used = (int16_t)(EF_BASE(rec)->supply_used + w);
                i++;
            }
            pending = 0;
        }
        rec = EF_BASE(rec)->next;
    }
}

/* 0xbd344, 61 bytes. Is there a kind-0x10 entry in the list matching the id at ref+9? */
uint32_t find_kind10_bd344(ef_addr32 ref, ef_addr32 list)
{
    ef_addr32 p;

    for (p = EF_U32(list); p != 0; p = EF_MISSION(p)->next) {
        if (EF_MISSION(p)->type == EF_MISSION_REFUELLER_PATROL && (uint16_t)EF_MISSION(p)->base == EF_U16(ref + 9u) &&
            EF_MISSION_FLIGHT(p, 0)->last_waypoint == 0)
            return 1;
    }
    return 0;
}

/* 0xbd490, 78 bytes. */
uint32_t slot_type_is_special_bd490(uint8_t type, uint8_t flag)
{
    if (type == 2 || type == 3 || type == 4 || type == 0x0c || type == 6 || type == 7 || type == 8 || type == 9)
        return 1;
    return g_network_player_count > 4 && type == 0 && flag == 0;
}

/* 0xfba54, 24 bytes. 0xfba6c(dword +0x16, dword +0x1a) with EBX = EAX. */
uint32_t call_fba6c(uint32_t first, ef_addr32 record)
{
    uint32_t second = EF_U32(record + 0x1au);
    uint32_t value = EF_U32(record + 0x16u);
    return count_matching_entries_fba6c(value, second, first);
}
