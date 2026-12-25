/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Building the slot, path and object records of a group. */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb4fb4, 391 bytes. Prepare the flights of the mission OBJ from the base TMPL: give each a 25-byte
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
        waypoint->x = EF_BASE(tmpl)->position.x;
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->y = EF_BASE(tmpl)->position.y;
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->offset_x = EF_BASE(tmpl)->position.offset_x;
        waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(obj, i), 0);
        waypoint->offset_y = EF_BASE(tmpl)->position.offset_y;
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

/* The guest address of path PATH of route ROUTE of a navigation record. */
static ef_addr32 navigation_path(ef_addr32 navigation, int32_t route, int32_t path)
{
	return ef_guest_address(EF_NAVIGATION_PATH(EF_NAVIGATION_ROUTE(navigation, route), path));
}

/* Set the times of the route of flight INDEX of MISSION, which starts at the
 * base BASE in the slot START, and enter its take-off and landing there. */
static void schedule_supply_flight(ef_addr32 mission, int16_t index, ef_addr32 base, int16_t start)
{
	ef_mission_flight *flight = EF_MISSION_FLIGHT(mission, index);
	ef_addr32 address = ef_guest_address(flight);

	init_slot_record_b5640(address, base, (uint32_t)(int32_t)start, 0x10u, EF_MISSION(mission)->flight_count);
	guest_fn_b52bc_x(address, flight->role == 9u ? 0x19u : 0x23u, 0u);
	guest_fn_b5800(address, base, EF_MISSION(mission)->flight_count);
	guest_fn_b570c(address, base, 2u);
	guest_fn_b4e74(EF_MISSION_WAYPOINT(flight, 0)->slot, EF_MISSION(mission)->type, 0x10u,
	               (uint16_t)index, (uint32_t)EF_MISSION(mission)->number, base);
	guest_fn_b4e74(EF_MISSION_WAYPOINT(flight, flight->waypoint_count - 1)->slot,
	               EF_MISSION(mission)->type, 2u, (uint16_t)index,
	               (uint32_t)EF_MISSION(mission)->number, base);
}

/* 0xb97a4, 768 bytes. Plan the sea supply mission MISSION from the port FROM
 * to the port TO: pick an outbound and a return path from the routes between
 * them in the list NAVIGATION (0xb55f8; without any nothing is done) and give
 * each flight that route and a place in the time table from slot START on. */
void build_slot_records_b97a4(uint32_t mission, uint32_t from, uint32_t to, uint32_t start, uint32_t navigation)
{
	uint32_t node = guest_fn_b55f8(navigation, from, to, EF_TARGET_PORT);
	int32_t out_route, back_route, out_path, back_path;
	const ef_navigation_path *out, *back;
	int16_t count, i;

	if (node == 0u)
		return;
	out_route = (int16_t)guest_fn_b5580(node);
	back_route = (int16_t)guest_fn_b5580(node);
	out_path = (int16_t)guest_fn_b55a4(ef_guest_address(EF_NAVIGATION_ROUTE(node, out_route)));
	back_path = (int16_t)guest_fn_b55a4(ef_guest_address(EF_NAVIGATION_ROUTE(node, back_route)));
	out = EF_NAVIGATION_PATH(EF_NAVIGATION_ROUTE(node, out_route), out_path);
	back = EF_NAVIGATION_PATH(EF_NAVIGATION_ROUTE(node, back_route), back_path);
	count = (int16_t)(out->point_count + back->point_count + 4);
	for (i = 0; i < EF_MISSION(mission)->flight_count; i++) {
		uint32_t size = (uint32_t)(count * (int32_t)sizeof(ef_mission_waypoint));
		const ef_mission_position *target = &EF_BASE(to)->position;
		ef_mission_flight *flight = EF_MISSION_FLIGHT(mission, i);

		flight->waypoint_count = count;
		flight->speed = 0;
		flight->last_waypoint = 0;
		flight->waypoints = guest_fn_cc6c0_q(size, 0x0018eaecu, size, (uint32_t)(int32_t)count);
		guest_fn_b8cf8_x(ef_guest_address(flight), navigation_path(node, out_route, out_path),
		                 navigation_path(node, back_route, back_path), target->x, target->y,
		                 (uint32_t)(int32_t)target->offset_x, (uint32_t)(int32_t)target->offset_y,
		                 0u, EF_MISSION(mission)->kind, 0u);
		schedule_supply_flight(mission, i, from, (int16_t)start);
		flight->start.x = EF_MISSION_WAYPOINT(flight, 0)->x;
		flight->start.y = EF_MISSION_WAYPOINT(flight, 0)->y;
		flight->start.height = 0u;
		flight->start.offset_x = EF_MISSION_WAYPOINT(flight, 0)->offset_x;
		flight->start.offset_y = EF_MISSION_WAYPOINT(flight, 0)->offset_y;
		flight->start.offset_height = 0;
	}
}

/* 0xb9aa4, 450 bytes. As 0xb97a4 for a sea kill mission: every flight goes
 * out and back along the first path, there is no end point and the start of
 * the flights is left alone. */
void build_path_slot_records_b9aa4(uint32_t mission, uint32_t from, uint32_t to, uint32_t start, uint32_t navigation)
{
	uint32_t node = guest_fn_b55f8(navigation, from, to, EF_TARGET_PORT);
	int16_t count, i;

	if (node == 0u)
		return;
	count = (int16_t)(EF_NAVIGATION_PATH(EF_NAVIGATION_ROUTE(node, 0), 0)->point_count * 2 + 3);
	for (i = 0; i < EF_MISSION(mission)->flight_count; i++) {
		uint32_t size = (uint32_t)(count * (int32_t)sizeof(ef_mission_waypoint));
		ef_mission_flight *flight = EF_MISSION_FLIGHT(mission, i);
		uint32_t path;

		flight->waypoint_count = count;
		flight->speed = 0;
		flight->last_waypoint = 0;
		flight->waypoints = guest_fn_cc6c0_q(size, 0x0018eb14u, size, (uint32_t)(int32_t)count);
		path = navigation_path(node, 0, 0);
		guest_fn_b8cf8_x(ef_guest_address(flight), path, path, 0u, 0u, 0u, 0u, 0u, EF_MISSION(mission)->kind, 0u);
		schedule_supply_flight(mission, i, from, (int16_t)start);
	}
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
    uint8_t load;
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
        load = EF_LOAD_AIR;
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
                load = EF_LOAD_ANTI_RADAR;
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
                load = load_kind_for_target(EF_MISSION_TARGET(entry, 0)->kind);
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
                load = EF_LOAD_SEA;
        }

        entry = EF_MISSION_FLIGHT(group, i);
        load_plane_pylons(ef_guest_address(entry->pylons), entry->type, load);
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
