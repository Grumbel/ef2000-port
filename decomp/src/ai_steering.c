/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_U8(a)  (*(uint8_t *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_U32(a) (*(uint32_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define STATION_ERROR EF_F64(0x001f6f70u)
#define LATERAL_ERROR     EF_F64(0x001f6f78u)
#define LEADER_BANK          EF_F64(0x001f6fd0u)
#define LEADER_SPEED EF_F64(0x001f6fe0u)
#define LEADER_HEADING  EF_F64(0x001f6ff0u)
#define LEADER_PITCH          0x001f7060u          /* double passed by halves */

#define OBJ_Y              0x59
#define OBJ_TYPE           0xe9                /* uint8 aircraft type */
#define OBJ_MODE           0x16c               /* uint8 */
#define OBJ_SUBMODE        0x16e               /* uint8 */
#define OBJ_ROW            0x28                /* int16 world grid row */
#define OBJ_PITCH      0x69                /* double */

#define PITCH_MAX      0.7853981634000001  /* about pi/4, 0x3fe921fb544486e1 */

enum { MODE_REFUEL = 0x10 };

#define GRAVITY 9.81

/* 0x6e3e0, 443 bytes (ret 0x10). Fly the formation position that
   0x6e1c4 worked out relative to the leader. The speed demand is the
   leader's speed plus the station error times GROW_IN when behind or
   GROW_OUT when ahead; towards a tanker it is at least one unit faster than
   the leader, and never above the type's top speed. The heading target is
   the leader's heading plus the lateral error; the leader's bank becomes a
   turn rate tan(bank) * g / speed, 0 for a leader speed <= 1. */
void steer_formation_6e3e0(double grow_out, double grow_in)
{
	uint32_t unit = g_current_object;
	double rate, limit, bank;
	uint32_t bank_bits[2];

	g_ai_height_target = EF_F64(unit + OBJ_Y) + g_ai_formation_height;
	g_speed_demand = LEADER_SPEED;
	rate = STATION_ERROR;
	if (!(0.0 >= rate)) {
		g_speed_demand = rate * grow_in + g_speed_demand;
		if (EF_U8(unit + OBJ_MODE) == MODE_REFUEL) {
			limit = 1.0 + LEADER_SPEED;
			if (!(g_speed_demand >= limit))
				g_speed_demand = limit;
		}
	} else {
		g_speed_demand = rate * grow_out + g_speed_demand;
	}
	g_ai_heading_target = atan2_b4620(LATERAL_ERROR, g_ai_speed * 15.0) + LEADER_HEADING;

	limit = g_ai_type_speeds[EF_U8(g_current_object + OBJ_TYPE)].maximum_speed;
	if (!(g_speed_demand < limit))
		g_speed_demand = limit;
	g_ai_target_range = 2000.0;
	g_ai_turn_gain = 1.0;

	if (1.0 < LEADER_SPEED)
		bank = tan_b45fa(LEADER_BANK) * GRAVITY / LEADER_SPEED;
	else
		bank = 0.0;
	memcpy(bank_bits, &bank, sizeof bank_bits);
	/* 0x6ebe0, 916 bytes (ret 0x28). Turn the current aircraft towards the
   heading target and fly to the height target. Nothing happens below a
   speed of 1. The pitch target is the angle to the height target over
   RANGE; within 3000 of the ground it is held above a terrain limit
   (doubling DAMP_RATE when that limit exceeds the present pitch), then it
   is clamped to +-pi/4. When the lift can carry the weight, the bank target
   follows the heading error within the pitch rate limit and 0.95 of the bank
   at which lift and weight balance; otherwise the wings are levelled and
   the nose goes down. */
	guest_fn_6ebe0_x(0u, 0x40080000u, 0xcccccccdu, 0x3ff4ccccu,
	    bank_bits[0], bank_bits[1], EF_U32(LEADER_PITCH), EF_U32(LEADER_PITCH + 4u),
	    EF_U32(0x001f70a0u), EF_U32(0x001f70a4u));
}

/* 0x6ebe0, 916 bytes (ret 0x28). Limit the chase camera pitch and bank.
   Nothing happens below a bearing of 1. The pitch is the angle to the
   target height minus PITCH_BIAS; above 3000 units below ground it is
   held above a terrain limit (doubling DAMP_RATE when that limit exceeds
   the object's minimum pitch), then it is clamped to +-pi/4. When the
   lift ratio lies inside (-1, 1) the bank target follows the heading
   delta within +-the turn limit and +-0.95 acos(ratio); otherwise the bank
   target is zeroed. */
void steer_ai_aircraft_6ebe0(double damp_rate, double turn_rate,
	double bank_bias, double pitch_bias, double range)
{
	ef_addr32 obj;
	int16_t unit;
	double limit;
	double ratio;
	double bank;

	if (1.0 > g_ai_speed)
		return;
	g_ai_heading_error = wrap_angle_b42f0(g_ai_heading_target - g_ai_heading);
	obj = g_current_object;
	g_ai_height_error = g_ai_height_target - EF_F64(obj + OBJ_Y);
	g_ai_pitch_target = pitch_bias - atan2_b4620(g_ai_height_error, range);
	if (EF_F64(obj + OBJ_Y) > -3000.0) {
		unit = g_current_unit_index;  /* low word at 0x1f71c8 */
		if (EF_U8(obj + OBJ_MODE) == 9 && EF_U8(obj + OBJ_SUBMODE) == 3) {
			if (!(g_ai_height_target >= -130.0))
				limit = terrain_pitch_limit_82478(unit, -100.0);
			else
				limit = -0.175;
		} else if (!(g_ai_ground_ahead + -20.0 >= EF_F64(obj + OBJ_Y))) {
			g_ai_pitch_target = PITCH_MAX;
			limit = 0.0;
			g_ai_heading_error = 0.0;
		} else {
			int16_t row = EF_U16(obj + OBJ_ROW);
			uint16_t secondary = (uint16_t)EF_FLIGHT_GROUP(row)->units[0];
			limit = terrain_pitch_limit_82478(unit,
				(int32_t)unit == (int32_t)secondary ? -200.0 : -50.0);
		}
		if (!(g_ai_pitch_target >= limit)) {
			g_ai_pitch_target = limit;
			if (limit > EF_F64(obj + OBJ_PITCH))
				damp_rate *= 2.0;
		}
	}
	if (g_ai_pitch_target > PITCH_MAX)
		g_ai_pitch_target = PITCH_MAX;
	if (!(g_ai_pitch_target >= -PITCH_MAX))
		g_ai_pitch_target = -PITCH_MAX;

	ratio = (g_ai_mass * 2.0 * GRAVITY)
		/ (((g_ai_speed * (g_ai_air_density * g_ai_speed)) * g_ai_wing_area)
			* g_ai_max_lift_coefficient);
	if (1.0 > abs_double_b427c(ratio)) {
		g_ai_bank_limit = acos_neg_e7df4(ratio) * 0.95;
		bank = sin_b45ac(g_ai_heading_error * 0.5) * g_ai_pitch_rate_limit * g_ai_turn_gain
			+ bank_bias;
		if (bank > g_ai_pitch_rate_limit)
			bank = g_ai_pitch_rate_limit;
		if (!(bank >= -g_ai_pitch_rate_limit))
			bank = -g_ai_pitch_rate_limit;
		g_ai_bank_target = atan2_b4620(bank * g_ai_speed, GRAVITY);
		if (g_ai_bank_target > g_ai_bank_limit)
			g_ai_bank_target = g_ai_bank_limit;
		if (!(g_ai_bank_target >= -g_ai_bank_limit))
			g_ai_bank_target = -g_ai_bank_limit;
		demand_pitch_rate_6e8d8(damp_rate);
	} else {
		g_ai_bank_target = 0.0;
		g_ai_pitch_rate_demand = -g_ai_pitch_rate_limit * (1.0 / 3.0);
	}
	demand_roll_rate_6eaf4(turn_rate);
}

/* 0x6ef74, 450 bytes. Turn towards the heading target like 0x6ebe0 with a
   given pitch target and 0.9 of the balanced bank. */
void steer_ai_at_pitch_6ef74(double pitch, double damp_rate, double turn_rate)
{
	volatile double ratio;
	volatile double lower_limit;
	volatile double zero = 0.0;
	double bank;

	if (1.0 > g_ai_speed)
		return;

	g_ai_pitch_target = pitch;
	g_ai_heading_error = wrap_angle_b42f0(g_ai_heading_target - g_ai_heading);
	ratio = (g_ai_mass * 2.0 * GRAVITY)
		/ (((g_ai_air_density * g_ai_speed) * g_ai_speed) * g_ai_wing_area * g_ai_max_lift_coefficient);
	if (1.0 > abs_double_b427c(ratio))
		g_ai_bank_limit = acos_neg_e7df4(ratio) * 0.9;
	else
		g_ai_bank_limit = 0.0;

	bank = sin_b45ac(g_ai_heading_error * 0.5) * g_ai_pitch_rate_limit * g_ai_turn_gain + zero;
	if (bank > g_ai_pitch_rate_limit)
		bank = g_ai_pitch_rate_limit;
	lower_limit = -g_ai_pitch_rate_limit;
	if (!(bank >= lower_limit))
		bank = lower_limit;

	g_ai_bank_target = atan2_b4620(bank * g_ai_speed, GRAVITY);
	if (g_ai_bank_target > g_ai_bank_limit)
		g_ai_bank_target = g_ai_bank_limit;
	lower_limit = -g_ai_bank_limit;
	if (!(g_ai_bank_target >= lower_limit))
		g_ai_bank_target = lower_limit;

	demand_pitch_rate_6e8d8(damp_rate);
	demand_roll_rate_6eaf4(turn_rate);
}

/* Keep the left operand in the x87 format while a trig call produces
   the right operand. Watcom otherwise spills the left operand as binary64. */
#ifdef __WATCOMC__
typedef struct ai_extended {
	uint8_t bytes[10];
} ai_extended;

static void save_ai_extended(ai_extended *saved, double value);
static double multiply_ai_extended(const ai_extended *saved, double value);
static double divide_ai_extended(const ai_extended *saved, double value);
#pragma aux save_ai_extended = "fstp tbyte ptr ss:[eax]" \
	parm [eax] [8087] modify exact []
#pragma aux multiply_ai_extended = "fld tbyte ptr ss:[eax]" "fxch st(1)" "fmulp st(1),st" \
	parm [eax] [8087] value [8087] modify exact []
#pragma aux divide_ai_extended = "fld tbyte ptr ss:[eax]" "fxch st(1)" "fdivp st(1),st" \
	parm [eax] [8087] value [8087] modify exact []
#else
typedef long double ai_extended;

static void save_ai_extended(ai_extended *saved, long double value)
{
	*saved = value;
}

static long double multiply_ai_extended(const ai_extended *saved, double value)
{
	return *saved * value;
}

static long double divide_ai_extended(const ai_extended *saved, double value)
{
	return *saved / value;
}
#endif

/* 0x6e8d8, 537 bytes. Demand the pitch rate that holds a level turn at the
   present bank and brings the nose to the pitch target, within the pitch
   rate limit. In flight, types that climb without pitching turn the pitch
   target into a climb rate and pitch for speed instead. */
void demand_pitch_rate_6e8d8(double damp_rate)
{
	const ef_motion_object *object = ef_guest_memory_ptr(g_current_object);
	volatile double lower_limit;
	volatile double one = 1.0;
	ai_extended term;

	if (0.0 > object->vertical_alignment) {
		g_ai_pitch_rate_demand = 0.0;
		g_ai_bank_target = 0.0;
		return;
	}

	if (!(one >= g_ai_speed)) {
		save_ai_extended(&term, sin_b45ac(object->roll_angle) * GRAVITY);
		g_ai_pitch_rate_demand = multiply_ai_extended(&term, tan_b45fa(object->roll_angle)) /
		                     g_ai_speed;
	} else {
		g_ai_pitch_rate_demand = 0.0;
	}
	if (0.0 > g_ai_pitch_rate_demand)
		g_ai_pitch_rate_demand = -g_ai_pitch_rate_demand;

	if (object->on_ground == 0 && g_ai_type_speeds[object->class_code].hovers == 1) {
		save_ai_extended(&term, (tan_b45fa(g_ai_pitch_target) * g_ai_speed) * damp_rate);
		g_ai_climb_rate_demand = g_ai_climb_rate_demand -
			divide_ai_extended(&term, cos_b45a2(object->roll_angle));
		g_ai_pitch_target = atan2_b4620(g_ai_speed - g_speed_demand, 100.0);
		if (g_ai_pitch_target > 0.436332313)
			g_ai_pitch_target = 0.436332313;
		lower_limit = -0.1745329252;
		if (!(g_ai_pitch_target >= lower_limit))
			g_ai_pitch_target = lower_limit;
	}

	save_ai_extended(&term, (g_ai_pitch_target - object->pitch_angle) * damp_rate);
	if (g_ai_pitch_target > object->pitch_angle)
		g_ai_pitch_rate_demand = divide_ai_extended(&term, cos_b45a2(object->roll_angle)) +
		                     g_ai_pitch_rate_demand;
	else
		g_ai_pitch_rate_demand = multiply_ai_extended(&term, cos_b45a2(object->roll_angle)) +
		                     g_ai_pitch_rate_demand;
	g_ai_pitch_rate_demand = g_ai_pitch_rate_demand - g_body_rate_q * 0.5;
	if (g_ai_pitch_rate_demand > g_ai_pitch_rate_limit)
		g_ai_pitch_rate_demand = g_ai_pitch_rate_limit;
	lower_limit = -g_ai_pitch_rate_limit * (1.0 / 3.0);
	if (!(g_ai_pitch_rate_demand >= lower_limit))
		g_ai_pitch_rate_demand = lower_limit;
}

static const ef_flight_group *waypoint_grid_cell(const ef_motion_object *object)
{
	return EF_FLIGHT_GROUP(object->world_grid_row);
}

static const ef_waypoint *waypoint_position(const ef_flight_group *cell)
{
	const ef_waypoint *points = ef_guest_memory_ptr(cell->waypoints);
	return &points[cell->waypoint];
}

/* 0x6e59c, 828 bytes. Fly to the group's active waypoint, at the speed that
   arrives on time when the group follows a clock, else at cruise speed.
   Groups of kind 2 and 11 wait for or catch up with their neighbour. */
void fly_to_waypoint_6e59c(void)
{
	const ef_motion_object *object;
	const ef_flight_group *cell;
	const ef_waypoint *point;
	const ef_ai_type_speeds *profile;
	double target[3];
	double threshold;
	volatile double distance_floor;
	int16_t row;

	g_speed_demand = g_ai_cruise_speed;
	if (1.0 > g_ai_speed)
		return;

	object = ef_guest_memory_ptr(g_current_object);
	cell = waypoint_grid_cell(object);
	point = waypoint_position(cell);
	target[0] = point->x * 2.4384;
	target[1] = point->y * 2.4384;
	target[2] = 0.0;
	if (cell->keep_schedule != 0)
		g_speed_demand = object_speed_from_clock(ef_guest_address(object->position),
		                      ef_guest_address(target), ef_guest_address(point->time));
	else
		g_speed_demand = g_ai_cruise_speed;

	object = ef_guest_memory_ptr(g_current_object);
	cell = waypoint_grid_cell(object);
	row = object->world_grid_row;
	if (cell->mission == EF_FLIGHT_MISSION_ESCORT || cell->mission == EF_FLIGHT_MISSION_WILD_WEASEL) {
		threshold = cell->mission == EF_FLIGHT_MISSION_ESCORT ? 7000.0 : 14000.0;
		if (grid_neighbor_distance(row) > threshold) {
			object = ef_guest_memory_ptr(g_current_object);
			if (row_wins_over_neighbour_2bcb8(object->world_grid_row) != 0)
				g_speed_demand *= 0.5;
			else {
				object = ef_guest_memory_ptr(g_current_object);
				g_speed_demand = g_ai_type_speeds[object->class_code].maximum_speed;
			}
		}
	}

	object = ef_guest_memory_ptr(g_current_object);
	profile = &g_ai_type_speeds[object->class_code];
	if (g_speed_demand >= profile->maximum_speed)
		g_speed_demand = profile->maximum_speed;
	distance_floor = g_ai_cruise_speed - 100.0;
	if (!(g_speed_demand > distance_floor))
		g_speed_demand = distance_floor;
	if (0.0 > g_speed_demand)
		g_speed_demand = 0.0;

	cell = waypoint_grid_cell(object);
	if (apply_step_6e390(object->step_level, cell->formation) == 0) {
		object = ef_guest_memory_ptr(g_current_object);
		g_ai_heading_target = atan2_b4620(target[1] - object->position[1],
		                             target[0] - object->position[0]);
		object = ef_guest_memory_ptr(g_current_object);
		point = waypoint_position(waypoint_grid_cell(object));
		g_ai_height_target = point->height;
		g_ai_target_range = distance_2d_b415c(ef_guest_address(object->position),
		                                ef_guest_address(target));
		steer_ai_aircraft_6ebe0(3.0, 1.3, 0.0, 0.0, 1000.0);
	}
}

/* 0x6e390, 77 bytes. Apply the standard step when the request is accepted. */
uint8_t apply_step_6e390(uint8_t a, uint8_t b)
{
    double k;

    if (guest_fn_6e320_w(a, b) == 0)
        return 0;
    k = (EF_U8(g_current_object + 0x16cu) == 0xf) ? 0.05 : 0.2;
    steer_formation_6e3e0(0.2, k);
    return 1;
}

/* 0x6ebbc, 36 bytes. Store the wrapped difference of two angles scaled by a constant. */
void store_scaled_angle_difference_6ebbc(void)
{
    EF_F64(0x001f6f60u) = wrap_angle_b42f0(g_ai_heading_target - g_ai_heading) * 0.5;
}
