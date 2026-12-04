/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_U8(a)  (*(uint8_t *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_U32(a) (*(uint32_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CAM_DISTANCE_RATE EF_F64(0x001f6f70u)
#define CAM_BEARING_Y     EF_F64(0x001f6f78u)
#define CAM_HEIGHT_OFFSET EF_F64(0x001f6f80u)
#define CAM_BANK          EF_F64(0x001f6fd0u)
#define CAM_BASE_DISTANCE EF_F64(0x001f6fe0u)
#define CAM_HEADING_BIAS  EF_F64(0x001f6ff0u)
#define CAM_ROLL          0x001f7060u          /* double passed by halves */
#define CAM_TARGET_HEIGHT EF_F64(0x001f7088u)
#define CAM_FAR_PLANE     EF_F64(0x001f70a0u)
#define CAM_HEIGHT_DELTA  EF_F64(0x001f70a8u)
#define GROUND_HEIGHT     EF_F64(0x001284d4u)

#define OBJ_Y              0x59
#define OBJ_TYPE           0xe9                /* uint8 aircraft type */
#define OBJ_MODE           0x16c               /* uint8 */
#define OBJ_SUBMODE        0x16e               /* uint8 */
#define OBJ_ROW            0x28                /* int16 world grid row */
#define OBJ_MIN_PITCH      0x69                /* double */

#define GRID_ROW_SIZE      0xca
#define GRID_ROW_SECONDARY 0x50                /* uint16 */

#define CAM_PITCH_MAX      0.7853981634000001  /* about pi/4, 0x3fe921fb544486e1 */

enum { MODE_HOVER = 0x10 };

#define GRAVITY 9.81

/* 0x6e3e0, 443 bytes (ret 0x10). Follow the player aircraft with the
   chase camera. GROW_OUT and GROW_IN scale the per-frame distance change
   when the camera rate is negative or positive. The distance restarts at
   the base distance, a hovering aircraft keeps at least one unit beyond
   it, and the aircraft type caps it. The bank term is
   tan(bank) * g / base distance, or 0 for a base distance <= 1. */
void update_chase_camera_6e3e0(double grow_out, double grow_in)
{
	uint32_t unit = g_current_object;
	double rate, limit, bank;
	uint32_t bank_bits[2];

	CAM_TARGET_HEIGHT = EF_F64(unit + OBJ_Y) + CAM_HEIGHT_OFFSET;
	g_chase_distance = CAM_BASE_DISTANCE;
	rate = CAM_DISTANCE_RATE;
	if (!(0.0 >= rate)) {
		g_chase_distance = rate * grow_in + g_chase_distance;
		if (EF_U8(unit + OBJ_MODE) == MODE_HOVER) {
			limit = 1.0 + CAM_BASE_DISTANCE;
			if (!(g_chase_distance >= limit))
				g_chase_distance = limit;
		}
	} else {
		g_chase_distance = rate * grow_out + g_chase_distance;
	}
	g_chase_heading = atan2_b4620(CAM_BEARING_Y, g_chase_forward_speed * 15.0) + CAM_HEADING_BIAS;

	limit = g_chase_pitch_profiles[EF_U8(g_current_object + OBJ_TYPE)].maximum_distance;
	if (!(g_chase_distance < limit))
		g_chase_distance = limit;
	CAM_FAR_PLANE = 2000.0;
	g_chase_shake = 1.0;

	if (1.0 < CAM_BASE_DISTANCE)
		bank = guest_fn_b45fa(CAM_BANK) * GRAVITY / CAM_BASE_DISTANCE;
	else
		bank = 0.0;
	memcpy(bank_bits, &bank, sizeof bank_bits);
	/* 0x6ebe0 takes five doubles as ten stack dwords: 3.0, 1.3, bank,
	   roll, far plane. */
	guest_fn_6ebe0_x(0u, 0x40080000u, 0xcccccccdu, 0x3ff4ccccu,
	    bank_bits[0], bank_bits[1], EF_U32(CAM_ROLL), EF_U32(CAM_ROLL + 4u),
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
void update_camera_pitch_6ebe0(double damp_rate, double turn_rate,
	double bank_bias, double pitch_bias, double range)
{
	ef_addr32 obj;
	int16_t unit;
	double limit;
	double ratio;
	double bank;

	if (1.0 > g_chase_forward_speed)
		return;
	g_chase_heading_delta = wrap_angle_b42f0(g_chase_heading - g_chase_heading_reference);
	obj = g_current_object;
	CAM_HEIGHT_DELTA = CAM_TARGET_HEIGHT - EF_F64(obj + OBJ_Y);
	g_chase_pitch = pitch_bias - atan2_b4620(CAM_HEIGHT_DELTA, range);
	if (EF_F64(obj + OBJ_Y) > -3000.0) {
		unit = (int16_t)g_grid_secondary_selector;  /* low word at 0x1f71c8 */
		if (EF_U8(obj + OBJ_MODE) == 9 && EF_U8(obj + OBJ_SUBMODE) == 3) {
			if (!(CAM_TARGET_HEIGHT >= -130.0))
				limit = guest_fn_82478(unit, -100.0);
			else
				limit = -0.175;
		} else if (!(GROUND_HEIGHT + -20.0 >= EF_F64(obj + OBJ_Y))) {
			g_chase_pitch = CAM_PITCH_MAX;
			limit = 0.0;
			g_chase_heading_delta = 0.0;
		} else {
			int16_t row = EF_U16(obj + OBJ_ROW);
			uint16_t secondary = EF_U16(g_world_grid_base
				+ (int32_t)row * GRID_ROW_SIZE + GRID_ROW_SECONDARY);
			limit = guest_fn_82478(unit,
				(int32_t)unit == (int32_t)secondary ? -200.0 : -50.0);
		}
		if (!(g_chase_pitch >= limit)) {
			g_chase_pitch = limit;
			if (limit > EF_F64(obj + OBJ_MIN_PITCH))
				damp_rate *= 2.0;
		}
	}
	if (g_chase_pitch > CAM_PITCH_MAX)
		g_chase_pitch = CAM_PITCH_MAX;
	if (!(g_chase_pitch >= -CAM_PITCH_MAX))
		g_chase_pitch = -CAM_PITCH_MAX;

	ratio = (g_chase_lift * 2.0 * GRAVITY)
		/ (((g_chase_forward_speed * (g_chase_air_density * g_chase_forward_speed)) * g_chase_mass_scale)
			* g_chase_area_scale);
	if (1.0 > abs_double_b427c(ratio)) {
		g_chase_bank_limit = acos_neg_e7df4(ratio) * 0.95;
		bank = sin_b45ac(g_chase_heading_delta * 0.5) * g_chase_turn_limit * g_chase_shake
			+ bank_bias;
		if (bank > g_chase_turn_limit)
			bank = g_chase_turn_limit;
		if (!(bank >= -g_chase_turn_limit))
			bank = -g_chase_turn_limit;
		g_chase_bank_target = atan2_b4620(bank * g_chase_forward_speed, GRAVITY);
		if (g_chase_bank_target > g_chase_bank_limit)
			g_chase_bank_target = g_chase_bank_limit;
		if (!(g_chase_bank_target >= -g_chase_bank_limit))
			g_chase_bank_target = -g_chase_bank_limit;
		damp_chase_bank_6e8d8(damp_rate);
	} else {
		g_chase_bank_target = 0.0;
		g_chase_bank_angle = -g_chase_turn_limit * (1.0 / 3.0);
	}
	compute_turn_rate_6eaf4(0u, 0u, 0u, 0u, turn_rate);
}

/* 0x6ef74, 450 bytes. Update chase bank from the heading and lift ratio,
   then apply the damping and turn rate supplied by the caller. */
void update_chase_bank_6ef74(double pitch, double damp_rate, double turn_rate)
{
	volatile double ratio;
	volatile double lower_limit;
	volatile double zero = 0.0;
	double bank;

	if (1.0 > g_chase_forward_speed)
		return;

	g_chase_pitch = pitch;
	g_chase_heading_delta = wrap_angle_b42f0(g_chase_heading - g_chase_heading_reference);
	ratio = (g_chase_lift * 2.0 * GRAVITY)
		/ (((g_chase_air_density * g_chase_forward_speed) * g_chase_forward_speed) * g_chase_mass_scale * g_chase_area_scale);
	if (1.0 > abs_double_b427c(ratio))
		g_chase_bank_limit = acos_neg_e7df4(ratio) * 0.9;
	else
		g_chase_bank_limit = 0.0;

	bank = sin_b45ac(g_chase_heading_delta * 0.5) * g_chase_turn_limit * g_chase_shake + zero;
	if (bank > g_chase_turn_limit)
		bank = g_chase_turn_limit;
	lower_limit = -g_chase_turn_limit;
	if (!(bank >= lower_limit))
		bank = lower_limit;

	g_chase_bank_target = atan2_b4620(bank * g_chase_forward_speed, GRAVITY);
	if (g_chase_bank_target > g_chase_bank_limit)
		g_chase_bank_target = g_chase_bank_limit;
	lower_limit = -g_chase_bank_limit;
	if (!(g_chase_bank_target >= lower_limit))
		g_chase_bank_target = lower_limit;

	damp_chase_bank_6e8d8(damp_rate);
	compute_turn_rate_6eaf4(0u, 0u, 0u, 0u, turn_rate);
}

/* Keep the left operand in the x87 format while a trig call produces
   the right operand. Watcom otherwise spills the left operand as binary64. */
#ifdef __WATCOMC__
typedef struct chase_extended {
	uint8_t bytes[10];
} chase_extended;

static void save_chase_extended(chase_extended *saved, double value);
static double multiply_chase_extended(const chase_extended *saved, double value);
static double divide_chase_extended(const chase_extended *saved, double value);
#pragma aux save_chase_extended = "fstp tbyte ptr ss:[eax]" \
	parm [eax] [8087] modify exact []
#pragma aux multiply_chase_extended = "fld tbyte ptr ss:[eax]" "fxch st(1)" "fmulp st(1),st" \
	parm [eax] [8087] value [8087] modify exact []
#pragma aux divide_chase_extended = "fld tbyte ptr ss:[eax]" "fxch st(1)" "fdivp st(1),st" \
	parm [eax] [8087] value [8087] modify exact []
#else
typedef long double chase_extended;

static void save_chase_extended(chase_extended *saved, long double value)
{
	*saved = value;
}

static long double multiply_chase_extended(const chase_extended *saved, double value)
{
	return *saved * value;
}

static long double divide_chase_extended(const chase_extended *saved, double value)
{
	return *saved / value;
}
#endif

/* 0x6e8d8, 537 bytes. Damp bank against the object's pitch and roll.
   Aircraft profiles can also update pitch from the current speed. */
void damp_chase_bank_6e8d8(double damp_rate)
{
	const ef_motion_object *object = ef_guest_memory_ptr(g_current_object);
	volatile double lower_limit;
	volatile double one = 1.0;
	chase_extended term;

	if (0.0 > object->vertical_alignment) {
		g_chase_bank_angle = 0.0;
		g_chase_bank_target = 0.0;
		return;
	}

	if (!(one >= g_chase_forward_speed)) {
		save_chase_extended(&term, sin_b45ac(object->roll_angle) * GRAVITY);
		g_chase_bank_angle = multiply_chase_extended(&term, guest_fn_b45fa(object->roll_angle)) /
		                     g_chase_forward_speed;
	} else {
		g_chase_bank_angle = 0.0;
	}
	if (0.0 > g_chase_bank_angle)
		g_chase_bank_angle = -g_chase_bank_angle;

	if (object->flight_state == 0 && g_chase_pitch_profiles[object->class_code].follow_speed == 1) {
		save_chase_extended(&term, (guest_fn_b45fa(g_chase_pitch) * g_chase_forward_speed) * damp_rate);
		g_chase_speed_pitch_integral = g_chase_speed_pitch_integral -
			divide_chase_extended(&term, cos_b45a2(object->roll_angle));
		g_chase_pitch = atan2_b4620(g_chase_forward_speed - g_chase_distance, 100.0);
		if (g_chase_pitch > 0.436332313)
			g_chase_pitch = 0.436332313;
		lower_limit = -0.1745329252;
		if (!(g_chase_pitch >= lower_limit))
			g_chase_pitch = lower_limit;
	}

	save_chase_extended(&term, (g_chase_pitch - object->minimum_pitch) * damp_rate);
	if (g_chase_pitch > object->minimum_pitch)
		g_chase_bank_angle = divide_chase_extended(&term, cos_b45a2(object->roll_angle)) +
		                     g_chase_bank_angle;
	else
		g_chase_bank_angle = multiply_chase_extended(&term, cos_b45a2(object->roll_angle)) +
		                     g_chase_bank_angle;
	g_chase_bank_angle = g_chase_bank_angle - g_chase_attitude_bias * 0.5;
	if (g_chase_bank_angle > g_chase_turn_limit)
		g_chase_bank_angle = g_chase_turn_limit;
	lower_limit = -g_chase_turn_limit * (1.0 / 3.0);
	if (!(g_chase_bank_angle >= lower_limit))
		g_chase_bank_angle = lower_limit;
}

typedef struct EF_PACKED chase_grid_point {
	int32_t x;
	int32_t y;
	double height;
	int16_t clock[3];
	uint8_t reserved[3];
} chase_grid_point;

EF_STATIC_ASSERT(chase_grid_point_height_off, offsetof(chase_grid_point, height) == 8);
EF_STATIC_ASSERT(chase_grid_point_clock_off, offsetof(chase_grid_point, clock) == 0x10);
EF_STATIC_ASSERT(chase_grid_point_size, sizeof(chase_grid_point) == 25);

static const ef_world_grid_cell *chase_grid_cell(const ef_motion_object *object)
{
	return ef_guest_memory_ptr(g_world_grid_base + (int32_t)object->world_grid_row *
	                           (int32_t)sizeof(ef_world_grid_cell));
}

static const chase_grid_point *chase_grid_position(const ef_world_grid_cell *cell)
{
	const chase_grid_point *points = ef_guest_memory_ptr(cell->clock_base);
	return &points[cell->activity_countdown];
}

/* 0x6e59c, 828 bytes. Follow the active position of the current grid row. */
void update_chase_grid_view_6e59c(void)
{
	const ef_motion_object *object;
	const ef_world_grid_cell *cell;
	const chase_grid_point *point;
	const ef_chase_pitch_profile *profile;
	double target[3];
	double threshold;
	volatile double distance_floor;
	int16_t row;

	g_chase_distance = g_chase_grid_distance;
	if (1.0 > g_chase_forward_speed)
		return;

	object = ef_guest_memory_ptr(g_current_object);
	cell = chase_grid_cell(object);
	point = chase_grid_position(cell);
	target[0] = point->x * 2.4384;
	target[1] = point->y * 2.4384;
	target[2] = 0.0;
	if (cell->use_activity_clock != 0)
		g_chase_distance = object_speed_from_clock((ef_addr32)(uintptr_t)object->position,
		                      (ef_addr32)(uintptr_t)target, (ef_addr32)(uintptr_t)point->clock);
	else
		g_chase_distance = g_chase_grid_distance;

	object = ef_guest_memory_ptr(g_current_object);
	cell = chase_grid_cell(object);
	row = object->world_grid_row;
	if (cell->detail_mode == 2 || cell->detail_mode == 11) {
		threshold = cell->detail_mode == 2 ? 7000.0 : 14000.0;
		if (grid_neighbor_distance(row) > threshold) {
			object = ef_guest_memory_ptr(g_current_object);
			if (row_wins_over_neighbour_2bcb8(object->world_grid_row) != 0)
				g_chase_distance *= 0.5;
			else {
				object = ef_guest_memory_ptr(g_current_object);
				g_chase_distance = g_chase_pitch_profiles[object->class_code].maximum_distance;
			}
		}
	}

	object = ef_guest_memory_ptr(g_current_object);
	profile = &g_chase_pitch_profiles[object->class_code];
	if (g_chase_distance >= profile->maximum_distance)
		g_chase_distance = profile->maximum_distance;
	distance_floor = g_chase_grid_distance - 100.0;
	if (!(g_chase_distance > distance_floor))
		g_chase_distance = distance_floor;
	if (0.0 > g_chase_distance)
		g_chase_distance = 0.0;

	cell = chase_grid_cell(object);
	if (apply_step_6e390(object->step_level, cell->step_mode) == 0) {
		object = ef_guest_memory_ptr(g_current_object);
		g_chase_heading = atan2_b4620(target[1] - object->position[1],
		                             target[0] - object->position[0]);
		object = ef_guest_memory_ptr(g_current_object);
		point = chase_grid_position(chase_grid_cell(object));
		CAM_TARGET_HEIGHT = point->height;
		CAM_FAR_PLANE = distance_2d_b415c((ef_addr32)(uintptr_t)object->position,
		                                (ef_addr32)(uintptr_t)target);
		update_camera_pitch_6ebe0(3.0, 1.3, 0.0, 0.0, 1000.0);
	}
}
