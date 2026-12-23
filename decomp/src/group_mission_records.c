/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Building the slot, path and object records of a group. */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb4fb4, 391 bytes. Prepare the flights of a mission (0x7c bytes each,
 * count at +0x12, array at +0x13) from the target TMPL: give each a 25-byte
 * waypoint of kind 0x0d at the target's position and clear its other fields. */
void init_intercept_flights(ef_addr32 obj, ef_addr32 tmpl)
{
    int16_t i;

    for (i = 0; i < EF_MISSION(obj)->flight_count; i++) {
        ef_mission_waypoint *waypoint;

        EF_MISSION_FLIGHT(obj, i)->waypoint_count = 1;
        EF_MISSION_FLIGHT(obj, i)->speed = 0;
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
        EF_MISSION_FLIGHT(obj, i)->area_kind = 0;
        EF_MISSION_FLIGHT(obj, i)->area_name = 0;
        EF_MISSION_FLIGHT(obj, i)->area.x = 0;
        EF_MISSION_FLIGHT(obj, i)->area.y = 0;
        EF_MISSION_FLIGHT(obj, i)->area.height = 0;
        EF_MISSION_FLIGHT(obj, i)->area.offset_x = 0;
        EF_MISSION_FLIGHT(obj, i)->area.offset_y = 0;
        EF_MISSION_FLIGHT(obj, i)->area.offset_height = 0;
        EF_MISSION_FLIGHT(obj, i)->targets = 0;
        EF_MISSION_FLIGHT(obj, i)->target_family = 0;
        EF_MISSION_FLIGHT(obj, i)->target_mission = 0;
        EF_MISSION_FLIGHT(obj, i)->target_flight = 0;
        EF_MISSION_FLIGHT(obj, i)->reserved_72 = 0;
        EF_MISSION_FLIGHT(obj, i)->attack_route = 0;
    }
}

/* 0xb97a4, 768 bytes. Build the per-slot records for a node found by
 * 0xb55f8: derive the slot size from two random picks into its tables, then
 * for each slot allocate its buffer, initialise the record and copy the
 * leading fields back out of the buffer. */
void build_slot_records_b97a4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg)
{
#define BASE() EF_MISSION(obj)->flights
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
	for (j = 0; EF_MISSION(obj)->flight_count > (int16_t)j; j++) {
		uint32_t rec = (uint32_t)((int32_t)(int16_t)j * 0x7c);
		int32_t w;
		uint32_t e1, e2;
		ef_mission_flight *flight;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count = (int16_t)w20;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->speed = 0;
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
				 (uint32_t)(((int32_t)EF_U32(ebxin + 0x1du)) >> 16), 0u, EF_MISSION(obj)->kind, 0u);
		init_slot_record_b5640(BASE() + rec, edxin, (uint32_t)(int32_t)(int16_t)cxin, 0x10u, EF_MISSION(obj)->flight_count);
		guest_fn_b52bc_x(BASE() + rec, (uint32_t)(int32_t)(int16_t)(EF_U8(BASE() + rec + 2u) == 9u ? 0x19 : 0x23), 0u);
		guest_fn_b5800(BASE() + rec, edxin, EF_MISSION(obj)->flight_count);
		guest_fn_b570c(BASE() + rec, edxin, 2u);
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), 0)->slot, EF_MISSION(obj)->type, 0x10u, (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)EF_MISSION(obj)->number, edxin);
		w = EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count;
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), w - 1)->slot, EF_MISSION(obj)->type, 2u,
			       (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)EF_MISSION(obj)->number, edxin);
		flight = EF_MISSION_FLIGHT_AT(BASE() + rec);
		flight->start.x = EF_MISSION_WAYPOINT(flight, 0)->x;
		flight->start.y = EF_MISSION_WAYPOINT(flight, 0)->y;
		flight->start.height = 0u;
		flight->start.offset_x = EF_MISSION_WAYPOINT(flight, 0)->offset_x;
		flight->start.offset_y = EF_MISSION_WAYPOINT(flight, 0)->offset_y;
		flight->start.offset_height = 0;
	}
#undef BASE
}

/* 0xb9aa4, 450 bytes. As 0xb97a4 for nodes with a single path table: the
 * slot size is twice the first path word plus three, the buffer is tagged
 * 0x18eb14, 0xb8cf8 gets the path for both ends and no source position, and
 * the leading fields are not copied back out of the buffer. */
void build_path_slot_records_b9aa4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg)
{
#define BASE() EF_MISSION(obj)->flights
	uint32_t node;
	uint16_t size, j;
	node = guest_fn_b55f8(arg, edxin, ebxin, 0x49u);
	if (node == 0u)
		return;
	size = (uint16_t)(EF_U16(EF_U32(EF_U32(node + 0x20u) + 6u)) * 2u + 3u);
	for (j = 0; EF_MISSION(obj)->flight_count > (int16_t)j; j++) {
		uint32_t rec = (uint32_t)((int32_t)(int16_t)j * 0x7c);
		uint32_t path;
		int32_t w = (int16_t)size;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count = (int16_t)size;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->speed = 0;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->last_waypoint = 0;
		EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoints = guest_fn_cc6c0_q((uint32_t)(w * 0x19), 0x0018eb14u, (uint32_t)(w * 0x19), (uint32_t)w);
		path = EF_U32(EF_U32(node + 0x20u) + 6u);
		guest_fn_b8cf8_x(BASE() + rec, path, path, 0u, 0u, 0u, 0u, 0u, EF_MISSION(obj)->kind, 0u);
		init_slot_record_b5640(BASE() + rec, edxin, (uint32_t)(int32_t)(int16_t)cxin, 0x10u, EF_MISSION(obj)->flight_count);
		guest_fn_b52bc_x(BASE() + rec, (uint32_t)(int32_t)(int16_t)(EF_U8(BASE() + rec + 2u) == 9u ? 0x19 : 0x23), 0u);
		guest_fn_b5800(BASE() + rec, edxin, EF_MISSION(obj)->flight_count);
		guest_fn_b570c(BASE() + rec, edxin, 2u);
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), 0)->slot, EF_MISSION(obj)->type, 0x10u, (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)EF_MISSION(obj)->number, edxin);
		w = EF_MISSION_FLIGHT_AT(BASE() + rec)->waypoint_count;
		guest_fn_b4e74(EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(BASE() + rec), w - 1)->slot, EF_MISSION(obj)->type, 2u,
			       (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)EF_MISSION(obj)->number, edxin);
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
                              (uint32_t)EF_BASE(g_planner_airbase)->slot_count);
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
    ef_addr32 group = guest_fn_cc6c0_x((uint32_t)sizeof(ef_mission), 0x0018ed58u);
    ef_mission_flight *entry;
    ef_addr32 sel;
    ef_addr32 target;
    uint8_t type;
    uint8_t cls;
    int16_t i;
    int16_t j;

    g_campaign_launch_group = group;
    EF_MISSION(group)->kind = EF_MISSION_KIND_PLANE;
    EF_MISSION(group)->type = (uint8_t)g_target_type;
    EF_MISSION(group)->side = 0;
    EF_MISSION(group)->status = 0;
    EF_MISSION(group)->reserved_d = 0;
    EF_MISSION(group)->base = EF_BASE(g_planner_airbase)->number;
    EF_MISSION(group)->number = (int16_t)id;
    EF_MISSION(group)->has_awacs = (uint16_t)list_has_matching_node(list, 0, EF_MISSION_AWACS_PATROL);
    EF_MISSION(group)->has_jstars = (uint16_t)list_has_matching_node(list, 0, EF_MISSION_JSTARS_PATROL);
    EF_MISSION(group)->flight_count = g_campaign_launch_group_count;
    EF_MISSION(group)->flights = guest_fn_cc6c0_x((uint32_t)EF_MISSION(group)->flight_count * (uint32_t)sizeof(ef_mission_flight), 0x0018ed6cu);

    for (i = 0; i < EF_MISSION(group)->flight_count; ++i) {
        entry = EF_MISSION_FLIGHT(group, i);
        type = EF_U8(GROUP_SLOT_TYPE + i);
        entry->type = EF_U8(GROUP_SLOT_KIND + i);
        entry->count = EF_U8(GROUP_SLOT_COUNT + i);
        entry->role = type;
        if (g_assignment_target_record != 0u && entry->role == 2u)
            entry->role = 3;
        entry->status = 0;
        memset(entry->reserved_4, 0, sizeof entry->reserved_4);
        entry->start.x = (uint16_t)g_route_slot_x[0];
        entry->start.y = (uint16_t)g_route_slot_y[0];
        entry->start.height = 0;
        entry->start.offset_x = 0;
        entry->start.offset_y = 0;
        entry->start.offset_height = 0;
        entry->speed = 1;
        entry->waypoint_count = g_route_point_count;
        entry->last_waypoint = 0;
        entry->waypoints = build_object_records_b9c68(type, entry->role, (uint8_t)i);
        fill_slots_from_nearest_b686c(group, g_planner_airbase, nearest_list, mask);

        sel = g_assignment_selected_record;
        entry = EF_MISSION_FLIGHT(group, i);
        type = EF_U8(GROUP_SLOT_TYPE + i);
        cls = 4;
        if (sel != 0u) {
            switch (type) {
            case 0:
                entry->area_name = strdup_fc354(EF_AREA(sel)->name);
                entry = EF_MISSION_FLIGHT(group, i);
                entry->targets = 0;
                entry->attack_route = 0;
                break;
            case 1:
                entry->area_kind = EF_AREA(sel)->type;
                entry->area_name = strdup_fc354(EF_AREA(sel)->name);
                entry = EF_MISSION_FLIGHT(group, i);
                copy_bytes_c1438(ef_guest_address(&entry->area), ef_guest_address(&EF_AREA(g_assignment_selected_record)->position), (uint32_t)sizeof entry->area);
                entry->targets = 0;
                entry->attack_route = 0;
                entry->target_family = 2;
                sel = g_assignment_selected_record;
                target = find_target_be438(EF_AREA(sel)->position.x, EF_AREA(sel)->position.y, list);
                entry = EF_MISSION_FLIGHT(group, i);
                entry->target_mission = target != 0u ? EF_U16(target + 0x10u) : 0u;
                entry->target_flight = 0;
                cls = 6;
                break;
            case 2:
                entry->area_kind = EF_AREA(sel)->type;
                entry->area_name = strdup_fc354(EF_AREA(sel)->name);
                entry = EF_MISSION_FLIGHT(group, i);
                copy_bytes_c1438(ef_guest_address(&entry->area), ef_guest_address(&EF_AREA(g_assignment_selected_record)->position), (uint32_t)sizeof entry->area);
                entry->targets = guest_fn_cc6c0_z((uint32_t)entry->count * (uint32_t)sizeof(ef_mission_target), 0x0018ed80u,
                                                         entry->count);
                for (j = 0;; ++j) {
                    entry = EF_MISSION_FLIGHT(group, i);
                    if (j >= (int16_t)entry->count)
                        break;
                    copy_bytes_c1438(ef_guest_address(EF_MISSION_TARGET(entry, j)),
                                     ef_guest_address(EF_AREA_PART(g_assignment_selected_record,
                                         EF_U8(GROUP_SLOT_ROWS + (uint32_t)(int32_t)i * 4u + (uint32_t)(int32_t)j))),
                                     (uint32_t)sizeof(ef_mission_target));
                }
                cls = map_code_ba0e4(EF_MISSION_TARGET(entry, 0)->kind);
                break;
            default:
                break;
            }
        } else {
            target = g_assignment_target_record;
            entry->target_family = EF_U8(target + 0x09u);
            entry->target_mission = EF_U16(target + 0x10u);
            entry->target_flight = 0;
            entry->area_name = 0;
            entry->targets = 0;
            entry->attack_route = 0;
            if (type == 0x0bu && EF_U8(target + 0x09u) == 1u)
                cls = 5;
        }

        entry = EF_MISSION_FLIGHT(group, i);
        init_event_record_bb324(ef_guest_address(entry->pylons), entry->type, cls);
        entry = EF_MISSION_FLIGHT(group, i);
        entry->reserved_72 = entry->count;
        if (entry->role != 0u
            && (g_assignment_selected_record != 0u || entry->role == 0x0bu))
            classify_object_b4ee0(ef_guest_address(entry));
        collect_list_entries_c193c(ef_guest_address(EF_MISSION_FLIGHT(group, i)), collect_list,
                                   EF_BASE(g_planner_airbase)->position.x,
                                   EF_BASE(g_planner_airbase)->position.y);
    }
    list_insert_head(group, list, tail);
    g_player_mission_flight = EF_U8(0x001a57a1u);
    g_player_mission_group = (uint16_t)EF_MISSION(group)->number;
    g_player_mission_target = EF_U8(0x001a5791u);
    return id + 1u;
}
