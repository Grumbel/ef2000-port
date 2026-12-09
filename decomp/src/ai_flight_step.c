/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* One flight-model step of a computer-controlled aircraft: load its state
 * into the shared flight-model globals, run the model and store it back. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FRAME_STEP EF_U16(0x00127d92u)
#define FRAME_SECONDS_PER_STEP 0.02
#define FEET_TO_GRID 0.4101049868766404
#define GRID_TO_METRES 2.4384
#define GRAVITY 9.81
#define NEAR_LOOKAHEAD 200.0
#define FAR_LOOKAHEAD 800.0
#define TERRAIN_PLANE (EF_S32(0x001a35f8u) >> 16)

/* The flight-model state of the current aircraft. */
#define CURRENT_INDEX EF_S16(0x001f71c8u)
#define FRAME_SECONDS 0x001f7188u
#define STEP_SECONDS 0x001a3140u
#define YAW_BIAS 0x001f6f60u
#define SIDE_FORCE 0x001f6f68u
#define DISTANCE 0x001f7100u
#define CLIMB_DEMAND 0x001f70f8u
#define FLOOR_DEMAND 0x001f7088u
#define FLOOR_NONE 0xc0bf4000u /* high dword of -8000.0 */
#define GROUND_NEAR 0x001284dcu
#define GROUND_FAR 0x001284e4u
#define GROUND_LOWEST 0x001284d4u
#define SPEED 0x001f71b0u
#define VELOCITY_X 0x001f7170u
#define VELOCITY_Y 0x001f7178u
#define VELOCITY_Z 0x001f7180u
#define VERTICAL_ACCEL 0x001f6f50u
#define FUEL 0x001f7018u
#define THROTTLE 0x001f71c0u
#define THRUST 0x001f6fa8u
#define GEAR 0x001f71d4u
#define PENDING_ALTITUDE 0x0012850cu
#define RATE_Q 0x001284ccu
#define RATE_P 0x001284c4u
#define RATE_R 0x001f71a8u

/* The aircraft type table, 0xe5 bytes per class. */
#define TYPE(c) (0x00128569u + (uint32_t)(c) * 0xe5u)
#define TYPE_MAX_SPEED 0x30u /* double */
#define TYPE_ENGINE_MODEL 0x38u /* byte, 1: the simple speed response */

/* Where each type double goes in the flight-model globals. */
static const struct {
	uint8_t from;
	ef_addr32 to;
} type_copies[] = {
	{0x5c, 0x00128514u}, {0x64, 0x0012851cu}, {0x00, 0x001f71a0u}, {0x28, 0x001f70d0u},
	{0x20, 0x001f7010u}, {0x10, 0x001284fcu}, {0x18, 0x001f6fa0u}, {0x08, 0x001f7160u},
	{0x44, 0x001f7168u}, {0x4c, 0x001f7190u}, {0x54, 0x001f6fb8u}, {0x3c, 0x001f7158u},
	{0xac, 0x001f6f88u}, {0xa4, 0x001f70b8u},
};

/* Object record fields. */
#define OBJ_THROTTLE 0x1cu /* dword */
#define OBJ_FLAGS 0x24u    /* byte */
#define OBJ_FLAGS_HI 0x25u /* byte */
#define OBJ_Z 0x49u        /* double, feet */
#define OBJ_X 0x51u        /* double */
#define OBJ_YAW 0x61u
#define OBJ_PITCH 0x69u
#define OBJ_ROLL 0x71u
#define OBJ_RATE_Q 0x79u
#define OBJ_RATE_P 0x81u
#define OBJ_RATE_R 0x89u
#define OBJ_SPEED 0x91u
#define OBJ_MATRIX 0xa1u /* 9 doubles, row major */
#define OBJ_CLASS 0xe9u  /* byte */
#define OBJ_GEAR 0x12au  /* byte */
#define OBJ_FUEL 0x148u
#define OBJ_ALTITUDE 0x16fu
#define OBJ_THRUST 0x201u

#define FLAG_ON_GROUND 0x02u
#define FLAG_DYING 0x04u
#define FLAG_HI_TURNING 0x01u

static void copy_double(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

static double matrix(ef_addr32 object, int i)
{
	return F64(object + OBJ_MATRIX + (uint32_t)i * 8u);
}

/* The negated terrain clearance LOOKAHEAD feet ahead along the heading. */
static void ground_ahead(ef_addr32 object, double lookahead, ef_addr32 out)
{
	int32_t x;
	int32_t z;
	int32_t height;

	x = (int32_t)truncate_9d72c((matrix(object, 3) * lookahead + F64(object + OBJ_X)) * FEET_TO_GRID);
	z = (int32_t)truncate_9d72c((matrix(object, 0) * lookahead + F64(object + OBJ_Z)) * FEET_TO_GRID);
	height = -(int32_t)cell_distance_at_7b16c((uint32_t)TERRAIN_PLANE, x, z);
	F64(out) = (double)height * GRID_TO_METRES;
}

/* Rebuild the direction matrix from yaw, pitch and roll. */
static void build_matrix(ef_addr32 object)
{
	double cos_yaw;
	double sin_yaw;
	double cos_roll;
	double sin_roll;
	double cos_pitch;
	double sin_pitch;
	double t;

	cos_yaw = guest_fn_b45a2(F64(object + OBJ_YAW));
	sin_yaw = guest_fn_b45ac(F64(object + OBJ_YAW));
	cos_roll = guest_fn_b45a2(F64(object + OBJ_ROLL));
	sin_roll = guest_fn_b45ac(F64(object + OBJ_ROLL));
	cos_pitch = guest_fn_b45a2(F64(object + OBJ_PITCH));
	sin_pitch = guest_fn_b45ac(F64(object + OBJ_PITCH));

	F64(object + OBJ_MATRIX) = cos_yaw * cos_pitch;
	t = cos_yaw * sin_pitch;
	F64(object + OBJ_MATRIX + 0x08u) = t * sin_roll - sin_yaw * cos_roll;
	F64(object + OBJ_MATRIX + 0x10u) = t * cos_roll + sin_yaw * sin_roll;
	F64(object + OBJ_MATRIX + 0x18u) = sin_yaw * cos_pitch;
	t = sin_yaw * sin_pitch;
	F64(object + OBJ_MATRIX + 0x20u) = t * sin_roll + cos_yaw * cos_roll;
	F64(object + OBJ_MATRIX + 0x28u) = t * cos_roll - cos_yaw * sin_roll;
	F64(object + OBJ_MATRIX + 0x30u) = -sin_pitch;
	F64(object + OBJ_MATRIX + 0x38u) = cos_pitch * sin_roll;
	F64(object + OBJ_MATRIX + 0x40u) = cos_pitch * cos_roll;
}

/* 0x6b6c8, 1472 bytes. Run one flight-model step for the aircraft INDEX
 * (AX): make it the current object, set the frame time, the terrain
 * clearance 200 and 800 feet ahead (the lower one is kept), the type
 * constants and the object's speed, fuel, throttle and rates, rebuild its
 * direction matrix and velocity. A dying aircraft only integrates; one on
 * the ground only accelerates along its pitch up to the type's top speed;
 * otherwise the camera, player hand-over, state machine, lift and drag and
 * the type's speed response run. Then the attitude is integrated, the
 * damage advanced and the state stored back into the object. */
void step_ai_flight_6b6c8(int16_t index)
{
	ef_addr32 object;
	ef_addr32 type;
	unsigned i;
	uint8_t flags;

	object = guest_fn_7489c(index);
	if (object == 0u)
		return;
	g_current_object = object;
	CURRENT_INDEX = index;
	EF_U32(SIDE_FORCE) = 0;
	EF_U32(SIDE_FORCE + 4u) = 0;
	EF_U32(YAW_BIAS) = 0;
	EF_U32(YAW_BIAS + 4u) = 0;
	F64(STEP_SECONDS) = F64(FRAME_SECONDS) = (double)(int32_t)FRAME_STEP * FRAME_SECONDS_PER_STEP;
	if (0.0 > F64(DISTANCE)) {
		EF_U32(DISTANCE) = 0;
		EF_U32(DISTANCE + 4u) = 0;
	}

	EF_U32(CLIMB_DEMAND) = 0;
	EF_U32(CLIMB_DEMAND + 4u) = 0;
	EF_U32(FLOOR_DEMAND) = 0;
	EF_U32(FLOOR_DEMAND + 4u) = FLOOR_NONE;
	ground_ahead(object, NEAR_LOOKAHEAD, GROUND_NEAR);
	ground_ahead(object, FAR_LOOKAHEAD, GROUND_FAR);
	if (!(F64(GROUND_FAR) >= F64(GROUND_NEAR)))
		copy_double(GROUND_LOWEST, GROUND_FAR);
	else
		copy_double(GROUND_LOWEST, GROUND_NEAR);

	type = TYPE(EF_U8(object + OBJ_CLASS));
	for (i = 0; i < sizeof type_copies / sizeof type_copies[0]; i++)
		copy_double(type_copies[i].to, type + type_copies[i].from);

	F64(FUEL) = F64(object + OBJ_FUEL);
	EF_U32(THROTTLE) = EF_U32(object + OBJ_THROTTLE);
	copy_double(THRUST, object + OBJ_THRUST);
	copy_double(SPEED, object + OBJ_SPEED);
	EF_U8(GEAR) = EF_U8(object + OBJ_GEAR);
	F64(PENDING_ALTITUDE) = F64(object + OBJ_ALTITUDE);
	EF_U8(object + OBJ_FLAGS_HI) &= (uint8_t)~FLAG_HI_TURNING;
	build_matrix(object);

	copy_double(RATE_Q, object + OBJ_RATE_Q);
	copy_double(RATE_P, object + OBJ_RATE_P);
	copy_double(RATE_R, object + OBJ_RATE_R);
	F64(VELOCITY_X) = matrix(object, 0) * F64(SPEED);
	F64(VELOCITY_Y) = matrix(object, 3) * F64(SPEED);
	F64(VELOCITY_Z) = matrix(object, 6) * F64(SPEED);
	EF_U32(VERTICAL_ACCEL) = 0;
	EF_U32(VERTICAL_ACCEL + 4u) = 0;

	flags = EF_U8(object + OBJ_FLAGS);
	if ((flags & FLAG_DYING) == 0u) {
		if ((flags & FLAG_ON_GROUND) != 0u) {
			F64(SPEED) = matrix(object, 6) * GRAVITY * F64(FRAME_SECONDS) + F64(SPEED);
			if (F64(SPEED) > F64(type + TYPE_MAX_SPEED))
				copy_double(SPEED, type + TYPE_MAX_SPEED);
		} else {
			update_camera_state_6bd88();
			notify_player_unit_6c3d0();
			step_player_unit_6c488();
			update_lift_and_drag_6c92c();
			if (EF_U8(TYPE(EF_U8(g_current_object + OBJ_CLASS)) + TYPE_ENGINE_MODEL) == 1u)
				update_player_speed_response_6cc5c();
			else
				update_player_speed_response_6cf00();
		}
	}
	integrate_ai_attitude_71cb8();
	progress_damage_74fb4(CURRENT_INDEX);
	copy_view_state_6b620((uint32_t)(int32_t)CURRENT_INDEX);
	g_current_object = 0;
}
