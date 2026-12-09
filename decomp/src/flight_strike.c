/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resolve a flight's attacks on target groups and target points, and the
 * fire of the ground defences around it, without flying it. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Flight records of 0xca bytes at *0x19bb58. */
#define FLIGHT(index) (EF_U32(0x0019bb58u) + (uint32_t)(index) * 0xcau)
#define FLIGHT_STATE 0x1au   /* byte */
#define FLIGHT_SIDE 0x1cu    /* word */
#define FLIGHT_TYPE 0x1bu    /* byte */
#define FLIGHT_COUNT 0x4fu   /* byte, aircraft in the flight */
#define FLIGHT_MEMBERS 0x50u /* s16 object indices */
#define FLIGHT_Y 0x61u       /* doubles */
#define FLIGHT_X 0x69u
#define FLIGHT_ALTITUDE 0x71u
#define FLIGHT_WAYPOINTS 0x8au /* pointer to 25-byte waypoints */
#define FLIGHT_WAYPOINT 0x8eu  /* byte, current waypoint */
#define FLIGHT_POINT 0xb5u     /* pointer to the target point */
#define FLIGHT_TARGET 0xb9u  /* s16 target group, 0xff none */
#define FLIGHT_MISSION 0xbbu /* byte */
#define FLIGHT_STORES 0xbcu  /* byte, weapon load */

#define STATE_ATTACK 6u
#define STATE_INBOUND 5u
#define MISSION_STRIKE 1u
#define STORES_NONE 1u
#define STORES_CLUSTER 9u
#define TYPE_SPECIAL 7u
#define NO_TARGET 0xff

/* Target groups of 0x45 bytes at *0x1a14f8 with ten scene node ids. */
#define GROUP_ELEMENTS(group) (EF_U32(0x001a14f8u) + (uint32_t)((int32_t)(group) * 0x45) + 0x28u)
#define GROUP_SIZE 10
#define NODE_FLAGS 0x30u
#define NODE_DESTROYED 0x01u
#define NODE_DAMAGED 0x02u

#define TO_GAME_UNITS EF_F64(0x001817ebu) /* 1 / 2.4384 */
#define STRIKE_DAMAGE 100

/* Object record fields. */
#define OBJECT_FLIGHT 0x28u  /* s16 */
#define OBJECT_ID 0x47u      /* word */
#define OBJECT_PAGE 0x1d4u   /* page index in the top byte */
#define OBJECT_WEAPONS 0x198u /* three bytes per page, weapon type in the third */
#define WEAPON_SPECIAL 8

/* Hit tallies: lists of ids at 0x1a52b0 (8 per list), their lengths at
 * 0x1a53b0, the list count at 0x1a53c0 and a byte counter per position. */
#define TALLY_IDS 0x001a52b0u
#define TALLY_LENGTHS 0x001a53b0u
#define TALLY_LISTS EF_S16(0x001a53c0u)
#define TALLY_HITS 0x0019b966u
#define TALLY_LOSSES 0x0019b960u

#define NO_DEFERRAL EF_U16(0x00126518u)
#define STRIKE_PENDING EF_U8(0x001f9011u)

static void tally_hit(ef_addr32 object, ef_addr32 counters)
{
	int16_t list;
	int16_t n;

	for (list = 0; list < TALLY_LISTS; list++)
		for (n = 0; n < EF_S16(TALLY_LENGTHS + (uint32_t)((int32_t)list * 2)); n++)
			if (EF_U16(TALLY_IDS + (uint32_t)((int32_t)list * 16) + (uint32_t)((int32_t)n * 2)) ==
			    EF_U16(object + OBJECT_ID))
				EF_U8(counters + (uint32_t)(int32_t)n)++;
}

/* 0x16588, 846 bytes. When FLIGHT (EAX) is a strike flight in its attack
 * state with a target group, spread its aircraft over the group's elements
 * that are still intact (an even share each, the last one taking the rest)
 * and let every aircraft hit its element: report its position, damage and
 * flag the element and spend the flight's stores. Unless 0x126518 is set,
 * the check 0x17474 can defer the strike (setting 0x1f9011); QUIET (DL)
 * skips it. */
void resolve_flight_strike_16588(uint32_t flight, uint8_t quiet)
{
	ef_addr32 record;
	ef_addr32 object;
	ef_addr32 node;
	int16_t target;
	int16_t element;
	int16_t elements[GROUP_SIZE];
	int32_t count;
	int32_t share;
	int32_t left;
	int32_t current;
	int32_t i;
	int32_t k;
	int32_t x;
	int32_t z;
	uint8_t aircraft;
	uint8_t stores;
	ef_addr32 page;

	record = FLIGHT(flight);
	target = EF_S16(record + FLIGHT_TARGET);
	if (target == NO_TARGET)
		return;
	if (EF_U8(record + FLIGHT_MISSION) != MISSION_STRIKE)
		return;
	if (EF_U8(record + FLIGHT_STATE) != STATE_ATTACK)
		return;
	if (NO_DEFERRAL == 0u && (uint16_t)call_2dba4_17474((int16_t)flight) != 0u) {
		STRIKE_PENDING = 1u;
		return;
	}
	if (quiet != 0u)
		return;

	set_record_state_2b0b4((uint32_t)(int32_t)(int16_t)flight, 1u);
	count = 0;
	for (k = 0; k < GROUP_SIZE; k++) {
		element = EF_S16(GROUP_ELEMENTS(target) + (uint32_t)(k * 2));
		if (element == 0)
			continue;
		node = lookup_scene_node(element);
		if ((EF_U8(node + NODE_FLAGS) & NODE_DESTROYED) != 0u)
			continue;
		if ((EF_U8(node + NODE_FLAGS) & NODE_DAMAGED) != 0u)
			continue;
		elements[count++] = element;
	}
	if (count == 0)
		return;

	aircraft = EF_U8(record + FLIGHT_COUNT);
	share = (int32_t)aircraft / count;
	if (share == 0)
		share = 1;
	left = share;
	current = 0;
	for (i = 0; (int32_t)aircraft > i; i++) {
		element = elements[current];
		if (--left == 0) {
			left = share;
			if (++current >= count)
				current--;
		}
		if (element == 0)
			continue;

		object = lookup_filtered_indexed_object(EF_S16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(i * 2)));
		record = FLIGHT(flight);
		x = (int32_t)truncate_9d72c(EF_F64(record + FLIGHT_X) * TO_GAME_UNITS);
		z = (int32_t)truncate_9d72c(TO_GAME_UNITS * EF_F64(record + FLIGHT_Y));
		refresh_grid_category((int16_t)flight);
		stores = EF_U8(FLIGHT(flight) + FLIGHT_STORES);
		if (stores == STORES_NONE)
			continue;

		pack_runtime_position(EF_S16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(i * 2)), x, z,
		                      tfx2_weapon_type_8ac64(stores));
		apply_slot_result_90124(element, STRIKE_DAMAGE,
		                        tfx2_weapon_type_8ac64(EF_U8(FLIGHT(flight) + FLIGHT_STORES)));
		flag_object_and_forward(element);
		if (object == 0u)
			continue;

		if (EF_U8(FLIGHT(EF_S16(object + OBJECT_FLIGHT)) + FLIGHT_TYPE) == TYPE_SPECIAL) {
			page = object + (uint32_t)((EF_S32(object + OBJECT_PAGE) >> 24) * 3);
			if ((EF_S32(page + OBJECT_WEAPONS) >> 24) == WEAPON_SPECIAL)
				tally_hit(object, TALLY_HITS);
		}
		stores = EF_U8(FLIGHT(flight) + FLIGHT_STORES);
		count_down_slots_16d60(object, stores, stores == STORES_CLUSTER ? 6 : 1);
	}
}

/* Waypoints: x, y as int32 in units of 8 ft and the kind at +0x18. */
#define WAYPOINT(record, index) (EF_U32((record) + FLIGHT_WAYPOINTS) + (uint32_t)((int32_t)(index) * 25))
#define WAYPOINT_KIND 0x18u
#define WAYPOINT_TARGET 5u
#define FEET_8 EF_F64(0x001817dbu) /* 2.4384 */
#define STRIKE_RANGE EF_F64(0x001817e3u) /* 20000.0 */

/* Target point: grid cell z, x words, then one 6-byte aim offset (z, x)
 * per aircraft at +0x18. */
#define POINT_CELL_Z 0x00u
#define POINT_CELL_X 0x02u
#define POINT_AIM 0x18u
#define CELL_CENTRE(cell) (((int32_t)(cell) * 2 + 1) << 10)

#define CRATERS_ENABLED EF_U8(0x00125847u)
#define STRIKE_CHANCE 0x10u

/* The terrain line query in progress. */
#define QUERY_FROM_X 0x00420910u
#define QUERY_FROM_Y 0x00420904u
#define QUERY_FROM_Z 0x00420918u
#define QUERY_TO_X 0x00420914u
#define QUERY_TO_Y 0x00420908u
#define QUERY_TO_Z 0x0042091cu
#define QUERY_WORDS 0x00420930u /* from x, y, z, to x, y, z as words */
#define QUERY_TOP (-8000)
#define QUERY_BOTTOM 1

static void set_vertical_query(int32_t x, int32_t z)
{
	EF_U32(QUERY_FROM_X) = (uint32_t)x;
	EF_U32(QUERY_FROM_Z) = (uint32_t)z;
	EF_U32(QUERY_TO_X) = (uint32_t)x;
	EF_U32(QUERY_TO_Z) = (uint32_t)z;
	EF_U16(QUERY_WORDS) = (uint16_t)x;
	EF_U16(QUERY_WORDS + 4u) = (uint16_t)z;
	EF_U16(QUERY_WORDS + 6u) = (uint16_t)x;
	EF_U32(QUERY_FROM_Y) = (uint32_t)QUERY_TOP;
	EF_U32(QUERY_TO_Y) = (uint32_t)QUERY_BOTTOM;
	EF_U16(QUERY_WORDS + 8u) = (uint16_t)QUERY_BOTTOM;
	EF_U16(QUERY_WORDS + 2u) = (uint16_t)QUERY_TOP;
	EF_U16(QUERY_WORDS + 10u) = (uint16_t)z;
}

/* Sound level of an impact of the given strength (51..100). */
static int32_t impact_level(int16_t strength)
{
	if (strength >= 80)
		return 1;
	if (strength > 40)
		return 2;
	if (strength > 5)
		return 3;
	return 4;
}

/* 0x161d4, 947 bytes. When the current waypoint of FLIGHT (EAX) is its
 * target and the flight is within 20000 m of it, let the flight bomb its
 * target point: unless 0x126518 is set the check 0x17474 can defer this
 * (setting 0x1f9011) and QUIET (DL) skips it. The flight leaves the
 * inbound state, the target waypoint advances the grid clock, and on a
 * successful roll every aircraft that still exists hits its aim offset
 * with a random strength of 51..100: a crater where the ground is hit (when
 * craters are enabled), the reported position and an impact sound. The
 * flight's missile slots are cleared afterwards. Away from a target
 * waypoint an inbound flight just leaves the inbound state. */
void resolve_waypoint_strike_161d4(uint32_t flight, uint8_t quiet)
{
	ef_addr32 record;
	ef_addr32 aim;
	ef_addr32 object;
	double point[3];
	int16_t cell_z;
	int16_t cell_x;
	int16_t strength;
	int32_t base_x;
	int32_t base_z;
	int32_t x;
	int32_t z;
	int32_t count;
	int32_t i;
	uint8_t waypoint;

	record = FLIGHT(flight);
	cell_x = EF_S16(EF_U32(record + FLIGHT_POINT) + POINT_CELL_X);
	cell_z = EF_S16(EF_U32(record + FLIGHT_POINT) + POINT_CELL_Z);
	waypoint = EF_U8(record + FLIGHT_WAYPOINT);
	if (EF_U8(WAYPOINT(record, waypoint) + WAYPOINT_KIND) != WAYPOINT_TARGET) {
		if (EF_U8(record + FLIGHT_STATE) == STATE_INBOUND)
			set_record_state_2b0b4((uint32_t)(int32_t)(int16_t)flight, 1u);
		return;
	}
	if (NO_DEFERRAL == 0u && (uint16_t)call_2dba4_17474((int16_t)flight) != 0u) {
		STRIKE_PENDING = 1u;
		return;
	}
	if (quiet != 0u)
		return;

	record = FLIGHT(flight);
	point[0] = (double)EF_S32(WAYPOINT(record, waypoint)) * FEET_8;
	point[1] = FEET_8 * (double)EF_S32(WAYPOINT(record, waypoint) + 4u);
	point[2] = 0.0;
	if (distance_2d_b415c(record + FLIGHT_Y, (ef_addr32)(uintptr_t)point) >= STRIKE_RANGE)
		return;

	if (EF_U8(FLIGHT(flight) + FLIGHT_STATE) == STATE_INBOUND)
		set_record_state_2b0b4((uint32_t)(int32_t)(int16_t)flight, 1u);
	if (EF_U8(WAYPOINT(FLIGHT(flight), waypoint) + WAYPOINT_KIND) == WAYPOINT_TARGET)
		advance_grid_clock_point_8516c((int16_t)flight);

	base_x = CELL_CENTRE(cell_x);
	base_z = CELL_CENTRE(cell_z);
	count = EF_U8(FLIGHT(flight) + FLIGHT_COUNT);
	if ((uint16_t)roll_code_chance_bbf1c(STRIKE_CHANCE) != 0u) {
		for (i = 0; i < count; i++) {
			strength = (int16_t)((int32_t)(uint16_t)half_word_9c960() % 50 + 51);
			object = lookup_filtered_indexed_object(
				EF_S16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(i * 2)));
			if (object == 0u)
				continue;
			aim = EF_U32(FLIGHT(flight) + FLIGHT_POINT) + (uint32_t)(i * 6);
			x = EF_S16(aim + POINT_AIM + 2u) + base_x;
			z = EF_S16(aim + POINT_AIM) + base_z;
			if (CRATERS_ENABLED != 0u) {
				set_vertical_query(x, z);
				if (lookup_plane_cell_7ae88(0u, x, 0u, z) != 0u) {
					add_progress_cd2e8((uint32_t)(int32_t)strength);
					select_page_layout_9dfc0((int16_t)read_plane_cell(0, cell_x, cell_z), 0u, 0u, 0u);
				}
			}
			refresh_grid_category((int16_t)flight);
			pack_runtime_position(EF_S16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(i * 2)), x, z,
			                      tfx2_weapon_type_8ac64(EF_U8(FLIGHT(flight) + FLIGHT_STORES)));
			record_ground_result_110ec((uint32_t)impact_level(strength), (uint32_t)(int32_t)strength);
		}
	}
	clear_missile_slots_16c7c(flight);
}

/* Target groups: position dwords, the site type and two s16 owners. */
#define GROUP(index) (EF_U32(0x001a14f8u) + (uint32_t)((int32_t)(index) * 0x45))
#define GROUP_COUNT EF_S16(0x001a1506u)
#define GROUP_X 0x07u
#define GROUP_ALTITUDE 0x0bu
#define GROUP_Z 0x0fu
#define GROUP_SITE 0x1cu      /* byte */
#define GROUP_OWNER 0x1du     /* s16 */
#define GROUP_CAMPAIGN_OWNER 0x1fu /* s16 */
#define GROUP_LIST 0x28u      /* ten scene node ids */
#define GROUP_LIST_LAST 10
#define SKIPPED_GROUP 0xff

/* Site types of 0xa4 bytes at 0x12380c with their weapon type. */
#define SITE_WEAPON(site) EF_U8(0x0012380cu + (uint32_t)(site) * 0xa4u + 0x0eu)
#define WEAPON_RANGE(type) EF_S32(0x0012bc94u + (uint32_t)(type) * 0x91u + 0x0fu)

#define TO_UNITS EF_F64(0x001817cbu) /* 1 / 2.4384 */
#define LOWEST_ALTITUDE (-1250)
#define SEARCH_RANGE 0x591a
#define FLIGHT_SLOTS 7
#define NO_MEMBER 0xffu
#define KILL_DAMAGE 100
#define CAMPAIGN_MODE 3u
#define TYPE_RECON 0x0bu
#define NO_AIRCRAFT 0xffu
#define LOSS_COUNT 1
#define LOSS_DAMAGE 100

#define GAME_MODE EF_U8(0x00125846u)
#define PLAYER_SIDE EF_U16(0x00125835u)
#define NETWORK_GAME EF_U8(0x00127da9u)
#define ERROR_HOOK EF_U32(0x00132a74u)
#define NOT_ENOUGH_UNITS 0x00181790u /* "combat: v_KillGBased: Not enough units found ..." */

static int32_t distance_to(int32_t from, int32_t to)
{
	return (int32_t)abs_cf94a(from - to);
}

/* First nonzero element of GROUP's list; complains once past its end. */
static int16_t first_element(ef_addr32 group)
{
	int32_t k;
	int16_t element;

	k = 0;
	element = EF_S16(group + GROUP_LIST);
	while (element == 0) {
		k++;
		if (k > GROUP_LIST_LAST)
			guest_callptr1_x(ERROR_HOOK, NOT_ENOUGH_UNITS);
		element = EF_S16(group + GROUP_LIST + (uint32_t)(k * 2));
	}
	return element;
}

/* Is GROUP hostile to FLIGHT and still has units to fight with? */
static uint8_t group_engages(uint32_t flight, ef_addr32 group, int16_t index)
{
	if (GAME_MODE == CAMPAIGN_MODE) {
		if (!(uint8_t)cell_blocked_17480(flight, EF_S16(group + GROUP_CAMPAIGN_OWNER)))
			return 0;
	} else {
		if (!(uint8_t)unit_target_differs_174c8(flight, EF_S16(group + GROUP_OWNER)))
			return 0;
	}
	return count_live_38674(index) > 0;
}

/* 0x15b7c, 1206 bytes. Fight out the encounters of FLIGHT (EAX) with the
 * target groups around it (unless it flies below -1250): each group within
 * 0x591a units on the ground, of the right kind (0x16ab4), hostile and with
 * live units whose site weapon reaches the flight engages it. Unless
 * 0x126518 is set the check 0x17474 can defer this (setting 0x1f9011);
 * QUIET (DL) skips it. An attacking flight (0x16a74) lets each member with
 * a weapon fire on the group while it has units left, killing the first
 * element on a successful roll and spending its stores (counting recon
 * losses in campaign mode); then the group's weapon fires back and on a
 * successful roll the flight loses an aircraft (all of them when none is
 * left to release), reported over the network, and the group spends its
 * charge. */
void resolve_ground_engagement_15b7c(uint32_t flight, uint8_t quiet)
{
	ef_addr32 group;
	ef_addr32 object;
	ef_addr32 wing;
	int32_t altitude;
	int32_t x;
	int32_t z;
	int32_t group_x;
	int32_t group_z;
	int32_t dx;
	int32_t dy;
	int32_t dz;
	int32_t range;
	int32_t index;
	int32_t j;
	int32_t k;
	int32_t shots;
	int32_t attacking;
	int16_t element;
	uint16_t member;
	uint16_t kind;
	uint16_t lost;
	uint8_t site_weapon;
	uint8_t type;

	altitude = (int32_t)truncate_9d72c(EF_F64(FLIGHT(flight) + FLIGHT_ALTITUDE) * TO_UNITS);
	if (altitude < LOWEST_ALTITUDE)
		return;
	x = (int32_t)truncate_9d72c(EF_F64(FLIGHT(flight) + FLIGHT_X) * TO_UNITS);
	z = (int32_t)truncate_9d72c(TO_UNITS * EF_F64(FLIGHT(flight) + FLIGHT_Y));
	index = -1;
	attacking = (int16_t)unit_kind_b_or_flag_16a74(flight);

	for (j = 0; GROUP_COUNT > j; j += (j == SKIPPED_GROUP) + 1) {
		index++;
		group = GROUP(index);
		group_x = EF_S32(group + GROUP_X);
		dx = distance_to(group_x, x);
		if (dx > SEARCH_RANGE)
			continue;
		group_z = EF_S32(group + GROUP_Z);
		dz = distance_to(group_z, z);
		if (dz > SEARCH_RANGE)
			continue;
		if ((uint16_t)record_kind_matches_16ab4((uint32_t)index) == 0u)
			continue;
		if (!group_engages(flight, group, (int16_t)index))
			continue;

		group = GROUP(index);
		dy = distance_to(EF_S32(group + GROUP_ALTITUDE), altitude);
		site_weapon = SITE_WEAPON(EF_U8(group + GROUP_SITE));
		range = WEAPON_RANGE(site_weapon);
		if (dx >= range || dy >= range || dz >= range)
			continue;
		if (dy * dy + dx * dx + dz * dz >= range * range)
			continue;

		if (NO_DEFERRAL == 0u && (uint16_t)call_2dba4_17474((int16_t)flight) != 0u) {
			STRIKE_PENDING = 1u;
			return;
		}
		if (quiet != 0u)
			return;

		if (attacking != 0) {
			shots = count_live_38674((int16_t)index);
			for (k = 0; k < FLIGHT_SLOTS && shots != 0; k++) {
				member = EF_U16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(k * 2));
				if (member == NO_MEMBER)
					continue;
				kind = (uint16_t)find_slot_kind_17434((int16_t)member);
				if (kind == 0u)
					continue;
				type = tfx2_weapon_type_8ac64((int16_t)kind);
				if ((uint16_t)roll_code_chance_bbf1c(type) != 0u) {
					element = first_element(GROUP(index));
					pack_runtime_position((int16_t)member, group_x, group_z, type);
					apply_slot_result_90124(element, KILL_DAMAGE, type);
					shots--;
				}
				object = lookup_filtered_indexed_object((int16_t)member);
				if (object == 0u)
					continue;
				count_down_slots_16d60(object, (uint8_t)kind, 1);
				wing = FLIGHT(EF_S16(object + OBJECT_FLIGHT));
				if (PLAYER_SIDE == EF_U16(wing + FLIGHT_SIDE) && GAME_MODE == CAMPAIGN_MODE &&
				    EF_U8(wing + FLIGHT_TYPE) == TYPE_RECON)
					tally_hit(object, TALLY_LOSSES);
			}
		}

		type = tfx2_weapon_type_8ac64(site_weapon);
		if (count_live_38674((int16_t)index) == 0)
			continue;
		if ((uint16_t)roll_code_chance_bbf1c(type) == 0u)
			continue;
		lost = (uint16_t)release_pending_item_172b4(flight);
		if (lost == NO_AIRCRAFT)
			EF_U8(FLIGHT(flight) + FLIGHT_COUNT) = 0u;
		pack_runtime_position(-1, x, z, type);
		record_combat_result_10750((int16_t)lost, LOSS_COUNT, LOSS_DAMAGE);
		if (NETWORK_GAME != 0u)
			send_packet_2b((int16_t)lost, LOSS_COUNT, LOSS_DAMAGE);
		take_charge_17538((int16_t)index);
	}
}
