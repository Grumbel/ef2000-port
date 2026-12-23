/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#include <string.h>

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define ORBIT_TABLE_A        0x000b4720u /* 6 doubles copied for 0xb59a8 */
#define ORBIT_TABLE_B        0x000b4750u
#define TYPE_RECORD_SIZE     0xe5u
#define TYPE_SPEED           0x00128591u /* double per aircraft type */
#define ROUTE_ALLOC_SIZE     0xc8u
#define ROUTE_ALLOC_MESSAGE  0x0018e9bcu /* "Unable to alloc [%d] for AWACS wproute" */
#define ROUTE_POINT_SIZE     0x19u
#define ROUTE_POINTS         8

/* Group: byte +0xa kind, word +0x10, byte +0x12 flight count, dword +0x13 flights. */
#define GROUP_KIND           0x0au
#define GROUP_WORD_10        0x10u
#define GROUP_COUNT          0x12u
#define GROUP_FLIGHTS        0x13u
#define GROUP_KIND_THEATRE_A 0x0fu
#define GROUP_KIND_THEATRE_B 0x10u
#define GROUP_KIND_THEATRE_C 0x11u
/* Station: word +9 area, byte +0xb variant, position +0x11/+0x15/+0x1d/+0x1f, word +0x48 rate. */
#define STATION_AREA         0x09u
#define STATION_VARIANT      0x0bu
#define STATION_X            0x11u
#define STATION_Y            0x15u
#define STATION_HEADING      0x1du
#define STATION_PITCH        0x1fu
#define STATION_RATE         0x48u
/* Flight record, 0x7c bytes. */
#define FLIGHT_SIZE          0x7cu
#define FLIGHT_SPEED         0x1au
#define FLIGHT_POINTS        0x1cu
#define FLIGHT_MODE          0x1eu
#define FLIGHT_ROUTE         0x20u
#define FLIGHT_FIELD_74      0x74u
/* Route point, 0x19 bytes. */
#define POINT_X              0x00u
#define POINT_Y              0x04u
#define POINT_HEADING        0x08u
#define POINT_PITCH          0x0au
#define POINT_TIME           0x0cu
#define POINT_SLOT           0x0eu
#define POINT_HOUR           0x10u
#define POINT_MINUTE         0x12u
#define POINT_FIELD_14       0x14u
#define POINT_SPEED          0x16u
#define POINT_KIND           0x18u

struct orbit {
	int16_t x;
	int16_t y;
};

/* Theatre B orbit centres per station area: one pair when the coin bit
   is clear, the other when it is set. */
static const struct orbit area_orbits[28][2] = {
	{{174, 14}, {158, 23}}, {{85, 35}, {69, 29}}, {{117, 53}, {110, 47}},
	{{122, 76}, {107, 64}}, {{46, 77}, {53, 81}}, {{73, 139}, {66, 128}},
	{{127, 156}, {115, 149}}, {{204, 260}, {187, 270}}, {{112, 168}, {95, 159}},
	{{165, 235}, {154, 227}}, {{226, 241}, {222, 253}}, {{208, 296}, {194, 292}},
	{{204, 308}, {219, 298}}, {{256, 322}, {248, 331}}, {{301, 316}, {294, 307}},
	{{235, 105}, {243, 112}}, {{258, 171}, {248, 163}}, {{336, 295}, {341, 309}},
	{{340, 275}, {341, 264}}, {{386, 259}, {337, 250}}, {{324, 237}, {332, 250}},
	{{342, 221}, {334, 213}}, {{361, 172}, {358, 164}}, {{271, 106}, {267, 96}},
	{{285, 89}, {278, 81}}, {{331, 115}, {328, 104}}, {{353, 79}, {345, 68}},
	{{211, 28}, {203, 17}},
};

static int32_t random_below_10(void)
{
	return (int32_t)(uint16_t)step_generator_a45b3() % 10;
}

static int random_coin(void)
{
	return (step_generator_a45b3() & 0x20u) != 0;
}

static void set_orbit(double *x, double *y, double *time, double ox, double oy, int32_t base)
{
	*x = ox;
	*y = oy;
	*time = (double)(base + random_below_10());
}

/* Pick the orbit centre (X, Y) and start time for GROUP over STATION by
   theatre, station variant or area and aircraft TYPE.  Unknown
   combinations leave the values unset (the original reads stale stack). */
static void pick_orbit(ef_addr32 group, ef_addr32 station, uint16_t type, double *x, double *y, double *time)
{
	const struct orbit *o;
	uint8_t variant;
	uint16_t area;

	switch (EF_U8(group + GROUP_KIND)) {
	case GROUP_KIND_THEATRE_A:
		variant = EF_U8(station + STATION_VARIANT);
		if (variant == 0 || variant == 2 || variant == 5) {
			if (type == 0)
				set_orbit(x, y, time, 186.0, 25.0, 75);
			else if (type <= 14)
				set_orbit(x, y, time, 98.0, 54.0, 145);
			else if (type <= 16)
				set_orbit(x, y, time, 255.0, 200.0, 40);
			else
				set_orbit(x, y, time, 329.0, 321.0, 25);
		} else if (variant == 1 || variant == 3 || variant == 4) {
			if (type < 18)
				set_orbit(x, y, time, 376.0, 141.0, 95);
			else if (type <= 22)
				set_orbit(x, y, time, 376.0, 143.0, 115);
			else
				set_orbit(x, y, time, 376.0, 78.0, 105);
		}
		break;
	case GROUP_KIND_THEATRE_B:
		area = EF_U16(station + STATION_AREA);
		if (area < 28) {
			o = &area_orbits[area][random_coin()];
			set_orbit(x, y, time, (double)o->x, (double)o->y, 265);
		}
		break;
	case GROUP_KIND_THEATRE_C:
		if (EF_U8(station + STATION_VARIANT) == 0)
			set_orbit(x, y, time, 76.0, 54.0, 145);
		break;
	}
}

/* Point INDEX (0-based) of FLIGHT's route. */
static ef_addr32 route_point(ef_addr32 flight, int32_t index)
{
	return EF_U32(flight + FLIGHT_ROUTE) + ROUTE_POINT_SIZE * (uint32_t)index;
}

/* 0xb69e4, 4965 bytes. Give each of GROUP's AWACS flights from START on
   an orbit route over STATION: pick the orbit centre and start time,
   allocate and plan the eight-point route with 0xb59a8 (cruise 250 or
   200 by a coin flip), set the type's speed, claim slot runs, stamp the last point with the station
   position and the time from the slot and rate, and set the two table
   entries for the first and last slot. */
void build_awacs_routes_b69e4(ef_addr32 group, ef_addr32 station, uint16_t type, int16_t start)
{
	double table_a[6];
	double table_b[6];
	double orbit_x = 0.0, orbit_y = 0.0, orbit_time = 0.0;
	uint32_t time_words[2];
	ef_addr32 flight, route, last, before;
	int32_t tx, ty, speed, rate, run, value;
	int16_t i, points, cruise;

	memcpy(table_a, ef_guest_memory_ptr(ORBIT_TABLE_A), sizeof table_a);
	memcpy(table_b, ef_guest_memory_ptr(ORBIT_TABLE_B), sizeof table_b);
	pick_orbit(group, station, type, &orbit_x, &orbit_y, &orbit_time);
	cruise = random_coin() ? 250 : 200;

	for (i = 0; i < (int16_t)EF_U8(group + GROUP_COUNT); i++) {
		flight = EF_U32(group + GROUP_FLIGHTS) + FLIGHT_SIZE * (uint32_t)(int32_t)i;
		EF_U32(flight + FLIGHT_ROUTE) = guest_fn_cc6c0_3(ROUTE_ALLOC_SIZE, ROUTE_ALLOC_MESSAGE, ROUTE_ALLOC_SIZE);

		ty = (int16_t)(int32_t)truncate_9d72c(orbit_y);
		tx = (int16_t)(int32_t)truncate_9d72c(orbit_x);
		memcpy(time_words, &orbit_time, sizeof time_words);
		guest_fn_b59a8(flight, 0, 0, (uint32_t)tx, (uint32_t)ty, (uint32_t)(int32_t)cruise,
			       time_words[0], time_words[1], ef_guest_address(table_a),
			       ef_guest_address(table_b), 6, 1, 7);

		speed = (int16_t)(int32_t)truncate_9d72c(EF_F64(TYPE_SPEED + TYPE_RECORD_SIZE * EF_U8(flight)) * 1.942);
		EF_U16(flight + FLIGHT_SPEED) =
			(uint16_t)(int32_t)truncate_9d72c(440.0 / (42.0 / ((double)speed * (1.0 / 60.0))));
		EF_U16(flight + FLIGHT_POINTS) = ROUTE_POINTS;
		EF_U16(flight + FLIGHT_MODE) = 0;
		EF_U32(flight + FLIGHT_FIELD_74) = 0;
		init_slot_record_b5640(flight, station, (uint32_t)(int32_t)start, 1, EF_U8(group + GROUP_COUNT));

		rate = (int16_t)divisor_for_rate(EF_S16(station + STATION_RATE));
		run = (int32_t)truncate_9d72c(460.0 / (double)rate);
		points = EF_S16(flight + FLIGHT_POINTS);
		last = route_point(flight, points - 1);
		EF_U16(last + POINT_SLOT) = (uint16_t)find_free_slot_run_b58a8(station,
			(int16_t)(EF_U16(EF_U32(flight + FLIGHT_ROUTE) + POINT_SLOT) + run), EF_U8(group + GROUP_COUNT));

		/* The last point's time: the slot times the rate, in hours and minutes past the route clock. */
		last = route_point(flight, EF_S16(flight + FLIGHT_POINTS) - 1);
		value = rate * EF_S16(last + POINT_SLOT);
		EF_U16(last + POINT_HOUR) = (uint16_t)(int32_t)truncate_9d72c(
			(double)value * (1.0 / 60.0) + (double)g_campaign_hour);
		last = route_point(flight, EF_S16(flight + FLIGHT_POINTS) - 1);
		EF_U16(last + POINT_MINUTE) = (uint16_t)(g_campaign_minute + rate * EF_S16(last + POINT_SLOT) % 60);
		EF_U16(last + POINT_FIELD_14) = 0;
		EF_U8(last + POINT_KIND) = 2;
		EF_U16(last + POINT_SPEED) = 0;
		EF_U16(last + POINT_TIME) = 0;
		EF_U32(last + POINT_X) = EF_U32(station + STATION_X);
		EF_U32(last + POINT_Y) = EF_U32(station + STATION_Y);
		EF_U16(last + POINT_HEADING) = EF_U16(station + STATION_HEADING);
		EF_U16(last + POINT_PITCH) = EF_U16(station + STATION_PITCH);

		/* The point before it starts twelve minutes earlier. */
		points = EF_S16(flight + FLIGHT_POINTS);
		route = EF_U32(flight + FLIGHT_ROUTE);
		last = route + ROUTE_POINT_SIZE * (uint32_t)(points - 1);
		before = route + ROUTE_POINT_SIZE * (uint32_t)(points - 2);
		value = EF_S16(last + POINT_HOUR) * 60 + EF_S16(last + POINT_MINUTE) - 12;
		EF_U16(before + POINT_HOUR) = (uint16_t)(value / 60);
		EF_U16(before + POINT_MINUTE) = (uint16_t)(value % 60);
		EF_U16(before + POINT_FIELD_14) = 0;

		set_table_entry_b4e74(EF_S16(EF_U32(flight + FLIGHT_ROUTE) + POINT_SLOT), EF_U8(group + GROUP_KIND), 1,
			(uint16_t)i, (uint32_t)(int32_t)EF_S16(group + GROUP_WORD_10), station);
		set_table_entry_b4e74(EF_S16(EF_U32(flight + FLIGHT_ROUTE) + ROUTE_POINT_SIZE * 7u + POINT_SLOT),
			EF_U8(group + GROUP_KIND), 2, (uint16_t)i, (uint32_t)(int32_t)EF_S16(group + GROUP_WORD_10), station);
	}
}

/* CAP and AWACS use the same eight-point layout with different orbit shapes. */
static double cap_base_heading(uint8_t region, int16_t area)
{
	switch (region) {
	case 0:
		if (area < 10)
			return 30.0;
		return area < 13 ? 185.0 : 270.0;
	case 1:
		if (area < 12)
			return 60.0;
		if (area < 15)
			return 10.0;
		if (area < 17)
			return 350.0;
		return area < 22 ? 315.0 : 330.0;
	case 4:
		return 320.0;
	case 5:
		return 350.0;
	default:
		/* Regions 2 and 3 set zero. Other values have no heading
		 * assignment in the original and are outside the region table. */
		return 0.0;
	}
}

static int16_t cap_random_offset(int16_t base, int negative)
{
	int offset = (int)(uint16_t)step_generator_a45b3() % 5 + 10 + base;

	return (int16_t)(negative ? -offset : offset);
}

static void stamp_cap_recovery(ef_addr32 flight, ef_addr32 station, int16_t rate,
                               uint8_t flight_count)
{
	int32_t interval = (int32_t)truncate_9d72c(g_cap_slot_interval / (double)rate);
	ef_addr32 last = route_point(flight, EF_S16(flight + FLIGHT_POINTS) - 1);
	ef_addr32 preceding;
	int32_t slot_minutes;

	EF_U16(last + POINT_SLOT) = (uint16_t)find_free_slot_run_b58a8(station,
		(int16_t)(EF_S16(route_point(flight, 0) + POINT_SLOT) + interval),
		flight_count);
	slot_minutes = EF_S16(last + POINT_SLOT) * rate;
	EF_U16(last + POINT_HOUR) = (uint16_t)(int32_t)truncate_9d72c(
		(double)slot_minutes * g_cap_minutes_to_hours + (double)g_campaign_hour);
	EF_U16(last + POINT_MINUTE) = (uint16_t)(slot_minutes % 60 + g_campaign_minute);
	EF_U16(last + POINT_FIELD_14) = 0u;
	EF_U8(last + POINT_KIND) = 2u;
	EF_U16(last + POINT_SPEED) = 0u;
	EF_U16(last + POINT_TIME) = 0u;
	EF_U32(last + POINT_X) = EF_U32(station + STATION_X);
	EF_U32(last + POINT_Y) = EF_U32(station + STATION_Y);
	EF_U16(last + POINT_HEADING) = EF_U16(station + STATION_HEADING);
	EF_U16(last + POINT_PITCH) = EF_U16(station + STATION_PITCH);

	preceding = route_point(flight, EF_S16(flight + FLIGHT_POINTS) - 2);
	slot_minutes = EF_S16(last + POINT_HOUR) * 60 + EF_S16(last + POINT_MINUTE) - 12;
	EF_U16(preceding + POINT_HOUR) = (uint16_t)(slot_minutes / 60);
	EF_U16(preceding + POINT_MINUTE) = (uint16_t)(slot_minutes % 60);
	EF_U16(preceding + POINT_FIELD_14) = 0u;
}

/* 0xb5fe8, 2179 bytes. Choose the CAP orbit for the first flight,
 * allocate and build its waypoints, then reserve the departure and
 * recovery station slots. */
void build_cap_route_b5fe8(ef_addr32 group, ef_addr32 station, int32_t start_slot)
{
	double shape_x[6];
	double shape_y[6];
	int16_t sector = g_cap_orbit_sector;
	int16_t offset = (int16_t)((sector / 4) * 10);
	double heading;
	int16_t centre_x;
	int16_t centre_y;
	int16_t cruise;
	ef_addr32 flight;
	ef_addr32 waypoints;
	uint8_t flight_count;
	int16_t speed;
	int16_t rate;
	int first_negative;
	int second_negative;

	memcpy(shape_x, g_cap_orbit_shape_x, sizeof shape_x);
	memcpy(shape_y, g_cap_orbit_shape_y, sizeof shape_y);
	heading = cap_base_heading(EF_U8(station + STATION_VARIANT),
		EF_S16(station + STATION_AREA)) + (double)(sector * 90 +
		(sector >= 4 && sector < 8 ? 45 : 0));
	heading = (double)(((int32_t)truncate_9d72c(heading) + random_below_10()) % 360);

	first_negative = heading > 0.0 && heading <= g_cap_quadrant_limits[1];
	second_negative = heading > g_cap_quadrant_limits[0] &&
		heading <= g_cap_quadrant_limits[2];
	centre_x = cap_random_offset(offset, first_negative);
	centre_y = cap_random_offset(offset, second_negative);
	cruise = random_coin() ? 120 : 90;

	waypoints = guest_fn_cc6c0_3(ROUTE_ALLOC_SIZE, ef_guest_address(g_cap_route_error),
		ROUTE_ALLOC_SIZE);
	flight = EF_U32(group + GROUP_FLIGHTS);
	EF_U32(flight + FLIGHT_ROUTE) = waypoints;
	plan_orbit_route_b59a8(flight, EF_S16(station + STATION_X), EF_S16(station + STATION_Y),
		centre_x, centre_y, cruise, heading, ef_guest_address(shape_x),
		ef_guest_address(shape_y), 6, 1, 7);

	flight = EF_U32(group + GROUP_FLIGHTS);
	speed = (int16_t)(int32_t)truncate_9d72c(
		EF_F64(TYPE_SPEED + TYPE_RECORD_SIZE * EF_U8(flight)) * g_cap_speed_to_knots);
	EF_U16(flight + FLIGHT_SPEED) = (uint16_t)(int32_t)truncate_9d72c(
		g_cap_speed_scale / (g_cap_speed_divisor / ((double)speed * g_cap_minutes_to_hours)));
	EF_U16(flight + FLIGHT_POINTS) = ROUTE_POINTS;
	EF_U16(flight + FLIGHT_MODE) = 0u;
	EF_U32(flight + FLIGHT_FIELD_74) = 0u;
	flight_count = EF_U8(group + GROUP_COUNT);
	guest_fn_b5640(flight, station, (uint32_t)(int32_t)(int16_t)start_slot, 1u,
		flight_count);
	rate = (int16_t)divisor_for_rate(EF_S16(station + STATION_RATE));
	stamp_cap_recovery(flight, station, rate, EF_U8(group + GROUP_COUNT));

	set_table_entry_b4e74(EF_S16(route_point(flight, 0) + POINT_SLOT),
		EF_U8(group + GROUP_KIND), 1, 0, (uint32_t)(int32_t)EF_S16(group + GROUP_WORD_10), station);
	flight = EF_U32(group + GROUP_FLIGHTS);
	set_table_entry_b4e74(EF_S16(route_point(flight, 7) + POINT_SLOT),
		EF_U8(group + GROUP_KIND), 2, 0, (uint32_t)(int32_t)EF_S16(group + GROUP_WORD_10), station);
}

/* 0x85b70, 63 bytes. Forget the AWACS and JSTARS aircraft of the three sides
 * and reset their route state. */
void reset_awacs_state(void)
{
    EF_U8(0x001fcc60u) = 0;
    EF_U8(0x001fcc61u) = 1;
    g_tactical_awacs_by_side[0] = 0;
    g_tactical_awacs_by_side[1] = 0;
    g_tactical_awacs_by_side[2] = 0;
    g_tactical_jstars_by_side[0] = 0;
    g_tactical_jstars_by_side[1] = 0;
    g_tactical_jstars_by_side[2] = 0;
    EF_U8(0x001fcc62u) = 2;
}
