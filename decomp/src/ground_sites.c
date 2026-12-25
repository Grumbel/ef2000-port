/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The ground sites: how their units drive, their routes and their table. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* The unit that UNIT keeps its place to: the first one of its site or the one in
 * front of it. */
static const ef_scene_node *unit_ahead(const ef_ground_site *site, const ef_scene_node *unit)
{
	if (g_scene_formation_slots[site->formation][unit->place].placement == 0u)
		return EF_SCENE_NODE(lookup_scene_node(site->units[0]));
	return EF_SCENE_NODE(lookup_scene_node(site->units[unit->place - 1]));
}

/* The way UNIT still has to its place, at most 0x3fff on each axis. */
static void set_steer_offset(const ef_scene_node *unit)
{
	g_steer_offset_z = unit->place_offset[2] - unit->position[2];
	g_steer_offset_x = unit->place_offset[0] - unit->position[0];
	if (g_steer_offset_z > 0x3fff)
		g_steer_offset_z = 0x3fff;
	if (g_steer_offset_z < -0x3fff)
		g_steer_offset_z = -0x3fff;
	if (g_steer_offset_x > 0x3fff)
		g_steer_offset_x = 0x3fff;
	if (g_steer_offset_x < -0x3fff)
		g_steer_offset_x = -0x3fff;
}

#define SINE(angle)   (int32_t)EF_S16(0x00141e08u + ((uint32_t)(angle) >> 3) * 2u)
#define COSINE(angle) (int32_t)EF_S16(0x00142e08u + ((uint32_t)(angle) >> 3) * 2u)

/* 0x26744, 539 bytes. Turn the ground unit REC: the first one of a site towards
 * the point 0x19b388/0x19b390, the others towards their place in the formation.
 * The turn grows with the difference of the headings and the turn rate of the
 * type. It is a quarter as strong when it leads away from the heading of the
 * unit ahead, and none at all for vehicles, and for ships in their place, that stop
 * at a timed waypoint. */
void steer_ground_unit(ef_addr32 rec)
{
	ef_scene_node *unit = EF_SCENE_NODE(rec);
	const ef_scene_node *ahead = unit_ahead(EF_GROUND_SITE(unit->site), unit);
	int32_t rate = EF_GROUND_UNIT_TYPE(unit->type)->turn_rate;
	int32_t dx = (EF_S32(0x0019b388u) - unit->position[0]) >> 8;
	int32_t dz = (EF_S32(0x0019b390u) - unit->position[2]) >> 8;
	int32_t turn, across, angle;
	int16_t change;
	uint32_t before, after;

	if (unit->place == 0u) {
		angle = (int16_t)angle_of_b3b1c((uint32_t)(int32_t)(int16_t)dx, (uint32_t)(int32_t)(int16_t)dz);
	} else {
		set_steer_offset(unit);
		across = (COSINE(ahead->heading) * g_steer_offset_x - SINE(ahead->heading) * g_steer_offset_z) >> 15;
		if (across > 0x3fff)
			across = 0x3fff;
		if (across < -0x3fff)
			across = -0x3fff;
		angle = (int32_t)(uint16_t)((uint16_t)angle_of_b3b1c((uint32_t)across, 0x3fffu) + ahead->heading);
	}
	change = (int16_t)(uint16_t)((uint16_t)angle - unit->heading);
	turn = ((int32_t)change * rate) / 0x7fff;
	change = (int16_t)(unit->heading + (uint32_t)turn);
	before = abs_a28f2((int32_t)(int16_t)unit->heading - (int32_t)(int16_t)ahead->heading);
	after = abs_a28f2((int32_t)change - (int32_t)(int16_t)ahead->heading);
	if ((int32_t)before < (int32_t)after)
		turn = turn / 4;
	if (EF_SITE_WAYPOINT(((ef_ground_site *)ef_guest_memory_ptr(unit->site_record))->waypoint)->timed != 0u) {
		if (unit->type < EF_SITE_SHIPS ||
		    (g_steer_offset_x < 0xa && g_steer_offset_z < 0xa))
			turn = 0;
	}
	unit->turn = (int16_t)turn;
	unit->heading = (uint16_t)(unit->heading + (uint16_t)(turn * (int32_t)g_simulation_tick_step));
}

/* 0x26960, 483 bytes. Drive the ground unit REC: a vehicle that stops at a timed
 * waypoint slows down, the first unit of a site speeds up to three fifths of
 * the top speed of its type, and the others go as fast as the unit ahead, faster
 * when they are behind their place and slower when they are past it. */
void drive_ground_unit(ef_addr32 rec)
{
	ef_scene_node *unit = EF_SCENE_NODE(rec);
	const ef_ground_site *site = ef_guest_memory_ptr(unit->site_record);
	const ef_scene_node *ahead = unit_ahead(site, unit);
	int32_t top = EF_GROUND_UNIT_TYPE(unit->type)->speed;
	int32_t ticks = (int32_t)g_simulation_tick_step;
	int32_t change, behind;

	if (EF_SITE_WAYPOINT(((ef_ground_site *)ef_guest_memory_ptr(unit->site_record))->waypoint)->timed != 0u && unit->type < EF_SITE_SHIPS) {
		unit->speed -= (ticks * top) / 100;
		if (unit->speed < 0)
			unit->speed = 0;
	} else if (unit->place == 0u) {
		unit->speed += (ticks * top) / 100;
		if (top * 3 / 5 < unit->speed)
			unit->speed = top * 3 / 5;
	} else {
		set_steer_offset(unit);
		behind = (SINE(ahead->heading) * g_steer_offset_x + COSINE(ahead->heading) * g_steer_offset_z) >> 15;
		change = behind / 64;
		if (change > top)
			change = top;
		if (change < -top)
			change = -top;
		unit->speed = ahead->speed + change;
		if (top < unit->speed)
			unit->speed = top;
		if (unit->speed < 0)
			unit->speed = 0;
	}
	advance_position_cef3c(rec, ef_guest_address(&unit->pitch), (uint32_t)((int32_t)g_simulation_tick_step * unit->speed));
}

/* 0x3739c, 250 bytes. Move the units of ground site NUMBER up to the places in
 * front of them that are free or whose unit is gone. The tenth unit never moves. */
void close_up_site_units(int32_t number)
{
    ef_ground_site *site = EF_GROUND_SITE((int16_t)number);
    int32_t k;
    for (k = 0; k < EF_SITE_UNITS - 1; k++) {
        ef_addr32 unit;
        int32_t j;
        if (site->units[k] != 0) {
            unit = lookup_scene_node(site->units[k]);
            if (unit != 0u && (EF_SCENE_NODE(unit)->flags & EF_SCENE_NODE_GONE) == 0u)
                continue;
        }
        j = k + 1;
        while (site->units[j] == 0 && j < EF_SITE_UNITS - 1)
            j++;
        if (j < EF_SITE_UNITS - 1) {
            site->units[k] = site->units[j];
            unit = lookup_scene_node(site->units[k]);
            if (unit != 0u)
                EF_SCENE_NODE(unit)->place = (uint8_t)k;
            site->units[j] = 0;
        }
    }
}

/* 0x381a0, 225 bytes. Put ground site INDEX where its first unit is. When the
 * unit is at the waypoint, the site goes to the next one, but from a timed one
 * only once its time is over (-1 for never). */
void follow_leading_unit(uint32_t index)
{
    ef_ground_site *site = EF_GROUND_SITE((int16_t)index);
    ef_addr32 node = guest_lookup_object_8ffe8(site->units[0]);
    const ef_scene_node *unit;
    const ef_site_waypoint *waypoint;
    int32_t dx, dy, dz, d2;
    if (node == 0u)
        return;
    unit = EF_SCENE_NODE(node);
    site->position_y = unit->position[0] >> 8;
    site->position_height = unit->position[1] >> 8;
    site->position_x = unit->position[2] >> 8;
    if (site->waypoint == 0u)
        return;
    waypoint = EF_SITE_WAYPOINT(site->waypoint);
    dx = (unit->position[0] >> 8) - waypoint->y;
    dy = (unit->position[1] >> 8) - waypoint->height;
    dz = (unit->position[2] >> 8) - waypoint->x;
    if ((int32_t)abs_a28f2(dx) < 0x8000 && (int32_t)abs_a28f2(dy) < 0x8000 && (int32_t)abs_a28f2(dz) < 0x8000)
        d2 = dx * dx + dy * dy + dz * dz;
    else
        d2 = 0x7fffffff;
    if (d2 > 0x800)
        return;
    if (waypoint->timed == 1u &&
        (waypoint->leave_time == -1 || waypoint->leave_time > g_site_clock))
        return;
    advance_site_waypoint(ef_guest_address(site));
}

/* 0x385cc, 140 bytes. (ret 8) Append a waypoint to ROUTE. */
void add_site_waypoint(uint32_t route, uint32_t timed, uint32_t y, uint32_t height, uint32_t x, uint32_t leave_time)
{
    ef_addr32 address;
    ef_addr32 last;
    ef_site_waypoint *waypoint;
    if ((int16_t)route >= g_site_route_count) {
        guest_callptr1_x(g_gui_error_hook, 0x00183464u);
        return;
    }
    address = guest_callptr_eax_ret_x(g_allocation_callback, sizeof(ef_site_waypoint));
    waypoint = EF_SITE_WAYPOINT(address);
    last = g_site_routes[(int16_t)route];
    if (last != 0u) {
        while (EF_SITE_WAYPOINT(last)->next != 0u)
            last = EF_SITE_WAYPOINT(last)->next;
        EF_SITE_WAYPOINT(last)->next = address;
    } else {
        g_site_routes[(int16_t)route] = address;
    }
    waypoint->previous = last;
    waypoint->next = 0u;
    waypoint->y = (int32_t)y;
    waypoint->height = (int32_t)height;
    waypoint->timed = (uint8_t)timed;
    waypoint->x = (int32_t)x;
    waypoint->leave_time = (int32_t)leave_time;
}

/* 0x39874, 227 bytes. Proximity level of the point (X = EAX word, Y = EDX word signed, Z = EBX word) to the reference position (dwords 0x19e5b5, 0x19e5b9, 0x19e5bd, each >> 8): take the largest axis distance (capped at 250), turn it into a percentage 100*(250-d)/250 (low byte, capped at 100) and raise the maximum in word 0x12651c to it. */
void update_proximity_39874(uint32_t x, uint32_t y, uint32_t z)
{
    uint32_t rx = (uint32_t)((int32_t)(uint32_t)g_key_view_eye[0] >> 8);
    uint32_t ry = (uint32_t)((int32_t)(uint32_t)g_key_view_eye[1] >> 8);
    uint32_t rz = (uint32_t)((int32_t)(uint32_t)g_key_view_eye[2] >> 8);
    uint32_t best = abs_a28f2((int32_t)((x & 0xffffu) - (rx & 0xffffu)));
    int32_t e, q;
    uint8_t al;
    if ((int32_t)abs_a28f2((int32_t)(int16_t)y - (int32_t)(ry & 0xffffu)) > (int32_t)(int16_t)best)
        best = abs_a28f2((int32_t)(int16_t)y - (int32_t)(ry & 0xffffu));
    if ((int32_t)abs_a28f2((int32_t)((z & 0xffffu) - (rz & 0xffffu))) > (int32_t)(int16_t)best)
        best = abs_a28f2((int32_t)((z & 0xffffu) - (rz & 0xffffu)));
    if ((int32_t)(int16_t)best > 0xfa)
        best = 0xfau;
    e = 0xfa - (int32_t)(int16_t)best;
    q = (e * 100) / 0xfa;
    al = (uint8_t)q;
    if (al > 0x64u)
        al = 0x64u;
    if ((int16_t)al > g_proximity_flash_level)
        g_proximity_flash_level = al;
}

/* 0x39cb4, 238 bytes. Distance between the player unit (word 0x1f71ca) and the unit named by 0x1a823e, from the position longs (+0, +4, +8) scaled by >> 8; any axis difference above 0x444 (or a negative sum) saturates the squared distance at 0x123210. Stores 100 * sqrt / 0x444 as a word at OUT_PCT and asks 0x86968 to fill the two-word result at OUT; when it declines both words become 0xffff. */
void compute_unit_distance_39cb4(uint32_t out, uint32_t out_pct)
{
    uint32_t a = lookup_filtered_indexed_object(g_watched_unit);
    uint32_t b = lookup_filtered_indexed_object(g_target_unit);
    int32_t dx;
    int32_t dy;
    int32_t dz;
    int32_t d2;
    int32_t root;
    if (a == 0u || b == 0u)
        return;
    dx = (int32_t)((uint32_t)EF_UNIT(a)->x - (uint32_t)EF_UNIT(b)->x) >> 8;
    dy = (int32_t)((uint32_t)EF_UNIT(a)->z - (uint32_t)EF_UNIT(b)->z) >> 8;
    dz = (int32_t)((uint32_t)EF_UNIT(a)->y - (uint32_t)EF_UNIT(b)->y) >> 8;
    if (dx > 0x444 || dy > 0x444 || dz > 0x444)
        d2 = 0x123210;
    else
        d2 = dy * dy + dx * dx + dz * dz;
    if (d2 > 0x123210 || d2 < 0)
        d2 = 0x123210;
    root = (int32_t)(uint16_t)guest_square_root_of(d2);
    EF_U16(out_pct) = (uint16_t)((root * 100) / 0x444);
    if (d2 > 0x123210 || d2 < 0)
        d2 = 0x123210;
    if (project_gun_impact_86968(d2, out) == 0u) {
        EF_U16(out) = 0xffffu;
        EF_U16(out + 2u) = 0xffffu;
    }
}

/* 0x3a148, 288 bytes. Let flight A look for ground sites, one at each call: a
 * site of another side that nobody goes for is offered to the close support
 * flights (0x39edc) if the map gives its place to another side than its own;
 * for one that a flight goes for see 0x3a000. One time in 100 nothing happens,
 * except in the campaign. */
void look_for_ground_site(int32_t a)
{
    int16_t ia = (int16_t)a;
    ef_flight_group *flight = EF_FLIGHT_GROUP(ia);
    uint32_t unit = lookup_filtered_indexed_object(flight->units[0]);
    uint32_t cursor;
    const ef_ground_site *site;
    int16_t index;
    if (unit == 0u || (uint16_t)g_ground_site_count == 0u)
        return;
    if ((half_word_9c960() & 0xffffu) % 100u == 0u && g_frontend_connection_mode != 3u)
        return;
    cursor = g_slot_pointer_table + (uint32_t)EF_UNIT(unit)->tanker_row * 4u;
    EF_U16(cursor)++;
    if (g_ground_site_count <= EF_S16(cursor))
        EF_U16(cursor) = 0u;
    index = EF_S16(cursor);
    site = EF_GROUND_SITE(index);
    if (site->active == 0u)
        return;
    if (flight->side == site->side)
        return;
    if (site->intercepted_by == 0xffu) {
        if ((guest_fn_3a268_x((uint32_t)(int32_t)index) & 0xffu) != 0u)
            call_close_support((uint32_t)(int32_t)ia, (uint32_t)(int32_t)index);
    } else {
        report_intercepted_site(ia, index);
    }
}

/* 0x266f8, 74 bytes. Drive a ground unit and run its turrets. */
void step_ground_unit(ef_addr32 object)
{
    uint8_t i;

    steer_ground_unit(object);
    drive_ground_unit(object);
    for (i = 0; i < EF_GROUND_UNIT_TYPE(EF_SCENE_NODE(object)->type)->turret_count; i++) {
        ((ef_scene_child *)ef_guest_memory_ptr(EF_SCENE_NODE(object)->turrets))[i].flags &= 0xfbu;
        update_scene_weapon(EF_SCENE_NODE(object)->number, i);
    }
}

/* 0x37b44, 129 bytes. The last ground site in the map cell (X, Y), or 0xff. The
 * original compares Y with the height of the site. */
uint32_t find_site_at_map_cell(int16_t x, int16_t y)
{
    uint32_t found = 0xff;
    int16_t i;

    for (i = 0; i < g_ground_site_count; i++) {
        const ef_ground_site *site = EF_GROUND_SITE(i);

        if (site->position_y / 2048 == (int32_t)x && site->position_height / 2048 == (int32_t)y)
            found = (uint32_t)(int32_t)i;
    }
    return found;
}

/* Call the original allocator stored at 0x12dd9c. */
static uint32_t allocate_level_memory(uint32_t bytes, uint32_t flags)
{
    return guest_callptr_eax_ret_x(g_allocation_callback, bytes);
}

/* 0x372d4, 53 bytes. Allocate the table for COUNT ground sites and one more. */
void alloc_ground_sites(int16_t count)
{
    int32_t total = (int32_t)count + 1;
    uint32_t bytes = (uint32_t)total * (uint32_t)sizeof(ef_ground_site);

    g_ground_site_limit = total;
    g_ground_sites = allocate_level_memory(bytes, 0);
    guest_fn_b3fb0(g_ground_sites, 0, bytes);
    g_ground_site_count = 0;
}

/* 0x3730c, 141 bytes. Take the next record of the table and link it to the one
 * before. */
uint32_t take_ground_site(void)
{
    int16_t index;

    if (g_ground_site_count >= g_ground_site_limit)
        return 0;
    if (g_ground_sites == 0)
        ui_report_missing_record(0x00183334u);
    index = (int16_t)g_ground_site_count;
    EF_GROUND_SITE(index)->next = 0;
    if (index > 0)
        EF_GROUND_SITE(index - 1)->next = ef_guest_address(EF_GROUND_SITE(index));
    g_ground_site_count = (int16_t)(index + 1);
    return (uint16_t)index;
}

/* 0x3a268, 94 bytes. Whether the map gives the place of a ground site to
 * another side than the site's own. */
uint32_t site_side_differs_from_map(uint32_t index)
{
    const ef_ground_site *site = EF_GROUND_SITE((int16_t)index);
    int16_t pt[2];
    uint32_t cell;
    pt[0] = (int16_t)(site->position_x / 2048);
    pt[1] = (int16_t)(site->position_y / 2048);
    cell = guest_fn_85bc8_x((uint32_t)(uintptr_t)pt) & 0xffu;
    return cell != (uint16_t)site->side;
}
