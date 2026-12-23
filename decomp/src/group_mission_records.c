/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Building the slot, path and object records of a group. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb4fb4, 391 bytes. Prepare the flights of a mission (0x7c bytes each,
 * count at +0x12, array at +0x13) from the target TMPL: give each a 25-byte
 * waypoint of kind 0x0d at the target's position and clear its other fields. */
void init_intercept_flights(ef_addr32 obj, ef_addr32 tmpl)
{
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(obj + 0x12u); i++) {
        uint32_t off = (uint32_t)((int32_t)i * 0x7c);
        ef_mission_waypoint *waypoint;

        EF_MISSION_FLIGHT(obj, i)->waypoint_count = 1;
        EF_MISSION_FLIGHT(obj, i)->reserved_1a = 0;
        EF_MISSION_FLIGHT(obj, i)->last_waypoint = 0;
        EF_MISSION_FLIGHT(obj, i)->waypoints = guest_alloc_fmt_cc6c0(0x19u, 0x0018e8d0u, 0x19u);
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->x = EF_U32(tmpl + 0x11u);
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->y = EF_U32(tmpl + 0x15u);
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->offset_x = EF_S16(tmpl + 0x1du);
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->offset_y = EF_S16(tmpl + 0x1fu);
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->height = 0;
        waypoint->slot = 0;
        waypoint->hour = 0;
        waypoint->minute = 0;
        waypoint->second = 0;
        waypoint->speed = 0;
        waypoint->action = EF_ACTION_STANDBY;
        EF_U8(EF_U32(obj + 0x13u) + off + 0x3au) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x3bu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x3fu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x43u) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x47u) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x4bu) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x4du) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x4fu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x51u) = 0;
        EF_U8(EF_U32(obj + 0x13u) + off + 0x6du) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x6eu) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x70u) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x72u) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x74u) = 0;
    }
}

/* 0xb97a4, 768 bytes. Build the per-slot records for a node found by
 * 0xb55f8: derive the slot size from two random picks into its tables, then
 * for each slot allocate its buffer, initialise the record and copy the
 * leading fields back out of the buffer. */
void build_slot_records_b97a4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg)
{
#define BASE() EF_U32(obj + 0x13u)
	uint32_t node, arr, pa, pb;
	int32_t ra, rb, r1, r2;
	uint16_t w20, j;
	node = guest_fn_b55f8(arg, edxin, ebxin, 0x49u);
	if (node == 0u)
		return;
	ra = (int16_t)guest_fn_b5580(node);
	rb = (int16_t)guest_fn_b5580(node);
	r1 = (int16_t)guest_fn_b55a4(EF_U32(node + 0x20u) + (uint32_t)(ra * 10));
	r2 = (int16_t)guest_fn_b55a4(EF_U32(node + 0x20u) + (uint32_t)(rb * 10));
	arr = EF_U32(node + 0x20u);
	pa = (uint32_t)(r1 * 6) + EF_U32(arr + (uint32_t)(ra * 10) + 6u);
	pb = (uint32_t)(r2 * 6) + EF_U32(arr + (uint32_t)(rb * 10) + 6u);
	w20 = (uint16_t)(EF_U16(pa) + EF_U16(pb) + 4u);
	for (j = 0; (int32_t)EF_U8(obj + 0x12u) > (int16_t)j; j++) {
		uint32_t rec = (uint32_t)((int32_t)(int16_t)j * 0x7c);
		int32_t w;
		uint32_t e1, e2;
		ef_mission_flight *flight;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count = (int16_t)w20;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->reserved_1a = 0;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->last_waypoint = 0;
		w = (int16_t)w20;
		{
			uint32_t t = guest_fn_cc6c0_q((uint32_t)(w * 0x19), 0x0018eaecu, (uint32_t)(w * 0x19), (uint32_t)w);
			EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoints = t;
		}
		e1 = EF_U32(EF_U32(node + 0x20u) + (uint32_t)(rb * 10) + 6u) + (uint32_t)(r2 * 6);
		e2 = EF_U32(EF_U32(node + 0x20u) + (uint32_t)(ra * 10) + 6u) + (uint32_t)(r1 * 6);
		guest_fn_b8cf8_x(BASE() + rec, e2, e1, EF_U32(ebxin + 0x11u),
				 EF_U32(ebxin + 0x15u), (uint32_t)(((int32_t)EF_U32(ebxin + 0x1bu)) >> 16),
				 (uint32_t)(((int32_t)EF_U32(ebxin + 0x1du)) >> 16), 0u, EF_U8(obj + 9u), 0u);
		init_slot_record_b5640(BASE() + rec, edxin, (uint32_t)(int32_t)(int16_t)cxin, 0x10u, EF_U8(obj + 0x12u));
		guest_fn_b52bc_x(BASE() + rec, (uint32_t)(int32_t)(int16_t)(EF_U8(BASE() + rec + 2u) == 9u ? 0x19 : 0x23), 0u);
		guest_fn_b5800(BASE() + rec, edxin, EF_U8(obj + 0x12u));
		guest_fn_b570c(BASE() + rec, edxin, 2u);
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), 0)->slot, EF_U8(obj + 0xau), 0x10u, (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
		w = EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count;
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), w - 1)->slot, EF_U8(obj + 0xau), 2u,
			       (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
		flight = EF_MISSION_FLIGHT_AT(BASE() + rec);
		flight->x = EF_MISSION_WAYPOINT(flight, 0)->x;
		flight->y = EF_MISSION_WAYPOINT(flight, 0)->y;
		flight->reserved_10 = 0u;
		flight->offset_x = EF_MISSION_WAYPOINT(flight, 0)->offset_x;
		flight->offset_y = EF_MISSION_WAYPOINT(flight, 0)->offset_y;
		flight->reserved_18 = 0;
	}
#undef BASE
}

/* 0xb9aa4, 450 bytes. As 0xb97a4 for nodes with a single path table: the
 * slot size is twice the first path word plus three, the buffer is tagged
 * 0x18eb14, 0xb8cf8 gets the path for both ends and no source position, and
 * the leading fields are not copied back out of the buffer. */
void build_path_slot_records_b9aa4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg)
{
#define BASE() EF_U32(obj + 0x13u)
	uint32_t node;
	uint16_t size, j;
	node = guest_fn_b55f8(arg, edxin, ebxin, 0x49u);
	if (node == 0u)
		return;
	size = (uint16_t)(EF_U16(EF_U32(EF_U32(node + 0x20u) + 6u)) * 2u + 3u);
	for (j = 0; (int32_t)EF_U8(obj + 0x12u) > (int16_t)j; j++) {
		uint32_t rec = (uint32_t)((int32_t)(int16_t)j * 0x7c);
		uint32_t path;
		int32_t w = (int16_t)size;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count = (int16_t)size;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->reserved_1a = 0;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->last_waypoint = 0;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoints = guest_fn_cc6c0_q((uint32_t)(w * 0x19), 0x0018eb14u, (uint32_t)(w * 0x19), (uint32_t)w);
		path = EF_U32(EF_U32(node + 0x20u) + 6u);
		guest_fn_b8cf8_x(BASE() + rec, path, path, 0u, 0u, 0u, 0u, 0u, EF_U8(obj + 9u), 0u);
		init_slot_record_b5640(BASE() + rec, edxin, (uint32_t)(int32_t)(int16_t)cxin, 0x10u, EF_U8(obj + 0x12u));
		guest_fn_b52bc_x(BASE() + rec, (uint32_t)(int32_t)(int16_t)(EF_U8(BASE() + rec + 2u) == 9u ? 0x19 : 0x23), 0u);
		guest_fn_b5800(BASE() + rec, edxin, EF_U8(obj + 0x12u));
		guest_fn_b570c(BASE() + rec, edxin, 2u);
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), 0)->slot, EF_U8(obj + 0xau), 0x10u, (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
		w = EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count;
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), w - 1)->slot, EF_U8(obj + 0xau), 2u,
			       (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
	}
#undef BASE
}

/* 0xb9c68, 426 bytes. Allocate COUNT (byte 0x1a55a0) 25-byte records, fill each from the parallel tables at 0x1a55a2/0x1a55d6/0x1a560a/0x1a5672 (and a time offset from add_time_offset_b54d0), mirror x/y into the 5-byte table at 0x1a4aa1, register the first record in the table entry, and return the records. */
ef_addr32 build_object_records_b9c68(uint8_t mode, uint8_t slot, uint8_t flag)
{
    uint32_t count = g_route_point_count;
    ef_addr32 buf;
    int16_t i;
    uint32_t edx2;

    buf = guest_fn_cc6c0_z(count * 25u, 0x0018eb3cu, 0x19u);
    g_war_marker_count = (uint16_t)g_route_point_count;
    for (i = 0; i < (int16_t)g_route_point_count; i++) {
        ef_mission_waypoint *rec = (ef_mission_waypoint *)ef_guest_memory_ptr(buf) + i;
        uint16_t x = EF_U16(0x001a55a2u + (uint32_t)i * 2u);
        uint16_t y = EF_U16(0x001a55d6u + (uint32_t)i * 2u);
        uint32_t v0 = 0u, v4 = 0u, v8 = 0u;

        rec->x = x;
        rec->y = y;
        EF_U16(0x001a4aa1u + (uint32_t)i * 5u) = x;
        EF_U16(0x001a4aa3u + (uint32_t)i * 5u) = (uint16_t)(0x190u - y);
        rec->height = EF_S16(0x001a560au + (uint32_t)i * 4u);
        rec->speed = (int16_t)g_route_speed;
        if (slot == 3u) {
            rec->action = EF_ACTION_NONE;
        } else if (mode == 1u || mode == 0u || mode == 0xbu) {
            uint8_t t = EF_U8(0x001a5672u + (uint32_t)i);

            rec->action = (t == EF_ACTION_STRIKE_TARGET || t == EF_ACTION_INGRESS) ? EF_ACTION_NONE : t;
        } else {
            rec->action = EF_U8(0x001a5672u + (uint32_t)i);
        }
        add_time_offset_b54d0(ef_guest_address(&v0), ef_guest_address(&v8),
                              ef_guest_address(&v4),
                              EF_S32(0x001a5718u + (uint32_t)flag * 2u) >> 16,
                              (uint32_t)(EF_S32(g_planner_airbase + 0x46u) >> 16));
        rec->hour = (int16_t)v0;
        rec->second = 0;
        rec->minute = (int16_t)v8;
        rec->slot = EF_S16(0x001a5712u + (uint32_t)flag * 2u);
    }
    edx2 = g_campaign_launch_group;
    set_table_entry_b4e74(((ef_mission_waypoint *)ef_guest_memory_ptr(buf))->slot, EF_U8(edx2 + 0xau), 1u, 0u,
                          (uint32_t)(EF_S32(edx2 + 0xeu) >> 16), g_planner_airbase);
    return buf;
}

/* Group records built by 0xc1438: a 0x1b-byte header with COUNT (+0x12)
 * 0x7c-byte slot entries at the pointer +0x13. */
#define GROUP_COUNT(g)       EF_U8((g) + 0x12u)
#define GROUP_ENTRY(g, i)    (EF_U32((g) + 0x13u) + (uint32_t)(int32_t)(i) * 0x7cu)
#define GROUP_SLOT_KIND      0x001a57c5u /* bytes per slot */
#define GROUP_SLOT_COUNT     0x001a5536u /* bytes per slot */
#define GROUP_SLOT_TYPE      0x001a57b1u /* bytes per slot */
#define GROUP_SLOT_ROWS      0x001a57b5u /* four row indices per slot */

static void copy_bytes_c1438(ef_addr32 dst, ef_addr32 src, uint32_t count)
{
    while (count--)
        EF_U8(dst++) = EF_U8(src++);
}

/* 0xc1438, 1284 bytes, two stack arguments (callee pops): build the group
 * record for the selected object (pointer 0x1a550a) with one entry per
 * slot 0..(byte 0x1a5535)-1, insert it into the list LIST/TAIL and return
 * ID + 1. Each entry takes its kind, count and type from the slot tables,
 * the first route point, its object records (0xb9c68), and, depending on
 * the selected map entry (0x1a54f6) and the slot type, a name copy, the
 * entry's 0x15-byte rows or a target lookup (0xbe438); then the event
 * record at +0x55 is set up and the matching list entries are collected. */
uint32_t build_group_record_c1438(ef_addr32 list, ef_addr32 tail, ef_addr32 collect_list,
                                  ef_addr32 nearest_list, uint32_t mask, uint32_t id)
{
    ef_addr32 group = guest_fn_cc6c0_x(0x1bu, 0x0018ed58u);
    ef_addr32 entry;
    ef_addr32 sel;
    ef_addr32 target;
    uint8_t type;
    uint8_t cls;
    int16_t i;
    int16_t j;

    g_campaign_launch_group = group;
    EF_U8(group + 0x09u) = 0;
    EF_U8(group + 0x0au) = (uint8_t)g_target_type;
    EF_U8(group + 0x0bu) = 0;
    EF_U8(group + 0x0cu) = 0;
    EF_U8(group + 0x0du) = 0;
    EF_U16(group + 0x0eu) = EF_U16(g_planner_airbase + 0x09u);
    EF_U16(group + 0x10u) = (uint16_t)id;
    EF_U16(group + 0x17u) = (uint16_t)list_has_matching_node(list, 0, 0x0fu);
    EF_U16(group + 0x19u) = (uint16_t)list_has_matching_node(list, 0, 0x11u);
    GROUP_COUNT(group) = g_campaign_launch_group_count;
    EF_U32(group + 0x13u) = guest_fn_cc6c0_x((uint32_t)GROUP_COUNT(group) * 0x7cu, 0x0018ed6cu);

    for (i = 0; i < (int16_t)GROUP_COUNT(group); ++i) {
        entry = GROUP_ENTRY(group, i);
        type = EF_U8(GROUP_SLOT_TYPE + i);
        EF_U8(entry) = EF_U8(GROUP_SLOT_KIND + i);
        EF_U8(entry + 1u) = EF_U8(GROUP_SLOT_COUNT + i);
        EF_U8(entry + 2u) = type;
        if (g_assignment_target_record != 0u && EF_U8(entry + 2u) == 2u)
            EF_U8(entry + 2u) = 3;
        EF_U8(entry + 0x03u) = 0;
        EF_U32(entry + 0x04u) = 0;
        EF_U32(entry + 0x08u) = (uint16_t)g_route_slot_x[0];
        EF_U32(entry + 0x0cu) = (uint16_t)g_route_slot_y[0];
        EF_U32(entry + 0x10u) = 0;
        EF_U16(entry + 0x14u) = 0;
        EF_U16(entry + 0x16u) = 0;
        EF_U16(entry + 0x18u) = 0;
        EF_U16(entry + 0x1au) = 1;
        EF_U16(entry + 0x1cu) = g_route_point_count;
        EF_U16(entry + 0x1eu) = 0;
        EF_U32(entry + 0x20u) = build_object_records_b9c68(type, EF_U8(entry + 2u), (uint8_t)i);
        fill_slots_from_nearest_b686c(group, g_planner_airbase, nearest_list, mask);

        sel = g_assignment_selected_record;
        entry = GROUP_ENTRY(group, i);
        type = EF_U8(GROUP_SLOT_TYPE + i);
        cls = 4;
        if (sel != 0u) {
            switch (type) {
            case 0:
                EF_U32(entry + 0x3bu) = strdup_fc354(EF_U32(sel + 0x0cu));
                entry = GROUP_ENTRY(group, i);
                EF_U32(entry + 0x51u) = 0;
                EF_U32(entry + 0x74u) = 0;
                break;
            case 1:
                EF_U8(entry + 0x3au) = EF_U8(sel + 0x0bu);
                EF_U32(entry + 0x3bu) = strdup_fc354(EF_U32(sel + 0x0cu));
                entry = GROUP_ENTRY(group, i);
                copy_bytes_c1438(entry + 0x3fu, g_assignment_selected_record + 0x16u, 18u);
                EF_U32(entry + 0x51u) = 0;
                EF_U32(entry + 0x74u) = 0;
                EF_U8(entry + 0x6du) = 2;
                sel = g_assignment_selected_record;
                target = find_target_be438(EF_U32(sel + 0x16u), EF_U32(sel + 0x1au), list);
                entry = GROUP_ENTRY(group, i);
                EF_U16(entry + 0x6eu) = target != 0u ? EF_U16(target + 0x10u) : 0u;
                EF_U16(entry + 0x70u) = 0;
                cls = 6;
                break;
            case 2:
                EF_U8(entry + 0x3au) = EF_U8(sel + 0x0bu);
                EF_U32(entry + 0x3bu) = strdup_fc354(EF_U32(sel + 0x0cu));
                entry = GROUP_ENTRY(group, i);
                copy_bytes_c1438(entry + 0x3fu, g_assignment_selected_record + 0x16u, 18u);
                EF_U32(entry + 0x51u) = guest_fn_cc6c0_z((uint32_t)EF_U8(entry + 1u) * 0x15u, 0x0018ed80u,
                                                         EF_U8(entry + 1u));
                for (j = 0;; ++j) {
                    entry = GROUP_ENTRY(group, i);
                    if (j >= (int16_t)EF_U8(entry + 1u))
                        break;
                    copy_bytes_c1438(EF_U32(entry + 0x51u) + (uint32_t)(int32_t)j * 0x15u,
                                     EF_U32(g_assignment_selected_record + 0x2cu)
                                         + (uint32_t)EF_U8(GROUP_SLOT_ROWS + (uint32_t)(int32_t)i * 4u + (uint32_t)(int32_t)j) * 0x15u,
                                     0x15u);
                }
                cls = map_code_ba0e4(EF_U8(EF_U32(entry + 0x51u)));
                break;
            default:
                break;
            }
        } else {
            target = g_assignment_target_record;
            EF_U8(entry + 0x6du) = EF_U8(target + 0x09u);
            EF_U16(entry + 0x6eu) = EF_U16(target + 0x10u);
            EF_U16(entry + 0x70u) = 0;
            EF_U32(entry + 0x3bu) = 0;
            EF_U32(entry + 0x51u) = 0;
            EF_U32(entry + 0x74u) = 0;
            if (type == 0x0bu && EF_U8(target + 0x09u) == 1u)
                cls = 5;
        }

        entry = GROUP_ENTRY(group, i);
        init_event_record_bb324(entry + 0x55u, EF_U8(entry), cls);
        entry = GROUP_ENTRY(group, i);
        EF_U16(entry + 0x72u) = EF_U8(entry + 1u);
        if (EF_U8(entry + 2u) != 0u
            && (g_assignment_selected_record != 0u || EF_U8(entry + 2u) == 0x0bu))
            classify_object_b4ee0(entry);
        collect_list_entries_c193c(GROUP_ENTRY(group, i), collect_list,
                                   EF_U32(g_planner_airbase + 0x11u),
                                   EF_U32(g_planner_airbase + 0x15u));
    }
    list_insert_head(group, list, tail);
    g_player_mission_flight = EF_U8(0x001a57a1u);
    g_player_mission_group = EF_U16(group + 0x10u);
    g_player_mission_target = EF_U8(0x001a5791u);
    return id + 1u;
}
