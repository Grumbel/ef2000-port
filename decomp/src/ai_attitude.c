/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The attitude integration of the current (AI) aircraft. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PI 3.1415926536
#define HALF_PI 1.5707963268
#define TWO_PI 6.2831853072
#define GRAVITY 9.81
#define PITCH_LIMIT 1.5692255304732  /* just short of vertical */
#define PITCH_LIMIT_TYPE4 0.3659955441444
#define SLOW_SPEED 50.0

/* The body rates: pitch (Q), roll (P) and yaw (R), and the Euler angle
 * rates they give. */
#define RATE_Q EF_F64(0x001284ccu)
#define RATE_P EF_F64(0x001284c4u)
#define RATE_R EF_F64(0x001f71a8u)
#define YAW_RATE EF_F64(0x001f7148u)
#define PITCH_RATE EF_F64(0x001f7150u)
#define ROLL_RATE EF_F64(0x001f7198u)
#define RATE_P_SIGN EF_U8(0x001284cbu) /* sign byte of RATE_P */

/* The demands the body rates follow with a lag. */
#define PITCH_DEMAND g_chase_bank_angle /* 0x1f70e0, limited here */
#define ROLL_DEMAND EF_F64(0x001f7080u)
#define AIRBRAKE EF_F64(0x001f6fb0u)
#define YAW_BIAS EF_F64(0x001f6f60u)
#define LAG_LEVEL EF_U8(0x001a3647u)
#define CURRENT_INDEX EF_S16(0x001f71c8u)

#define TYPE_AIRBRAKE(c) EF_U8(0x001285a2u + (uint32_t)(c) * 0xe5u)
#define TYPE_YAW_BIAS(c) EF_U8(0x001285a1u + (uint32_t)(c) * 0xe5u)
#define TYPE_KIND(c) EF_U8(0x00128568u + (uint32_t)(c) * 0xe5u)
#define KIND_LOW_PITCH 4u

/* Object record fields. */
#define OBJECT_FLAGS 0x24u     /* byte */
#define OBJECT_FLAGS_HI 0x25u  /* byte, 0x80: airbrake out */
#define OBJECT_YAW 0x61u       /* double */
#define OBJECT_PITCH 0x69u     /* double */
#define OBJECT_ROLL 0x71u      /* double */
#define OBJECT_LOAD 0xd9u      /* double, in g */
#define OBJECT_CLASS 0xe9u     /* byte */
#define OBJECT_WEAPON 0x16cu   /* byte */
#define OBJECT_AIRBRAKE 0x17fu /* double */
#define OBJECT_PLAYER_SIDE 0x19au /* byte */

#define FLAG_DAMAGED 0x02u
#define FLAG_DYING 0x04u
#define AIRBRAKE_OUT 0x80u
#define WEAPON_7 7u
#define WEAPON_11 0x0bu

static void wrap(ef_addr32 angle)
{
	if (EF_F64(angle) > PI)
		EF_F64(angle) = EF_F64(angle) + -TWO_PI;
	if (!(EF_F64(angle) > -PI))
		EF_F64(angle) = EF_F64(angle) + TWO_PI;
}

static void limit_pitch(ef_addr32 object)
{
	if (EF_F64(object + OBJECT_PITCH) > PITCH_LIMIT)
		EF_F64(object + OBJECT_PITCH) = PITCH_LIMIT;
	if (!(EF_F64(object + OBJECT_PITCH) >= -PITCH_LIMIT))
		EF_F64(object + OBJECT_PITCH) = -PITCH_LIMIT;
}

/* 0x71cb8, 1188 bytes. Advance the attitude of the current aircraft by one
 * frame: track the airbrake, let the pitch and roll rates follow their
 * demands with the lag (2 * 0x1a3647 + 1) * 0.3 s (a damaged or dying
 * aircraft has no pitch rate; a damaged one noses down and rolls away
 * instead), take the yaw rate from the load factor and speed, convert the
 * body rates into Euler angle rates, integrate them, fold the pitch over
 * the vertical, wrap yaw and roll and rebuild the rotation matrix
 * (0x7215c). */
void integrate_ai_attitude_71cb8(void)
{
	ef_addr32 object;
	double lag;
	double low;
	double blend;
	double s;
	double c;
	double sec;
	double t;
	double qs;
	double rc;
	double dt;
	uint8_t weapon;

	object = g_current_object;
	if (TYPE_AIRBRAKE(EF_U8(object + OBJECT_CLASS)) != 0u) {
		EF_F64(object + OBJECT_AIRBRAKE) = AIRBRAKE * 0.5;
		if (EF_F64(object + OBJECT_AIRBRAKE) > 0.6)
			EF_U8(object + OBJECT_FLAGS_HI) |= AIRBRAKE_OUT;
		if (!(EF_F64(object + OBJECT_AIRBRAKE) >= 0.4))
			EF_U8(object + OBJECT_FLAGS_HI) &= (uint8_t)~AIRBRAKE_OUT;
	}

	if ((EF_U8(object + OBJECT_FLAGS) & FLAG_DYING) == 0u && (EF_U8(object + OBJECT_FLAGS) & FLAG_DAMAGED) == 0u) {
		lag = ((double)LAG_LEVEL * 2.0 + 1.0) * 0.3;
		if (PITCH_DEMAND > g_chase_turn_limit)
			PITCH_DEMAND = g_chase_turn_limit;
		low = -g_chase_turn_limit * 0.3333333333333333;
		if (!(PITCH_DEMAND >= low))
			PITCH_DEMAND = low;
		blend = 1.0 - guest_fn_dcb96_x(-g_player_frame_seconds * (1.0 / lag));
		RATE_Q = (PITCH_DEMAND - RATE_Q) * blend + RATE_Q;
		RATE_P = (ROLL_DEMAND - RATE_P) * blend + RATE_P;
	} else {
		EF_U32(0x001284ccu) = 0;
		EF_U32(0x001284d0u) = 0;
	}

	if (g_chase_forward_speed > SLOW_SPEED)
		RATE_R = EF_F64(object + OBJECT_LOAD) * GRAVITY / g_chase_forward_speed;
	else
		RATE_R = EF_F64(object + OBJECT_LOAD) * GRAVITY * 0.02;

	if ((EF_U8(object + OBJECT_FLAGS) & FLAG_DAMAGED) != 0u) {
		RATE_Q = (-EF_F64(object + OBJECT_PITCH) + -HALF_PI) * 0.05;
		RATE_P = (0.2 - EF_F64(object + OBJECT_PITCH) * 2.0 * 0.3183098861827565) * 2.7;
		if (EF_U8(object + OBJECT_CLASS) == 0u && EF_U8(object + OBJECT_PLAYER_SIDE) == 0u)
			RATE_P_SIGN ^= 0x80u;
	}
	weapon = EF_U8(object + OBJECT_WEAPON);
	if (weapon == WEAPON_11 || weapon == WEAPON_7 || TYPE_YAW_BIAS(EF_U8(object + OBJECT_CLASS)) != 0u)
		RATE_R = YAW_BIAS + RATE_R;

	/* The original also has a 0.5230751768244 limit behind a test of a
	 * function address, which is never taken. */
	if (TYPE_KIND(EF_U8(object + OBJECT_CLASS)) == KIND_LOW_PITCH) {
		if (EF_F64(object + OBJECT_PITCH) > PITCH_LIMIT_TYPE4)
			EF_F64(object + OBJECT_PITCH) = PITCH_LIMIT_TYPE4;
	} else if (EF_F64(object + OBJECT_PITCH) > PITCH_LIMIT) {
		EF_F64(object + OBJECT_PITCH) = PITCH_LIMIT;
	}
	if (!(EF_F64(object + OBJECT_PITCH) >= -PITCH_LIMIT))
		EF_F64(object + OBJECT_PITCH) = -PITCH_LIMIT;

	s = guest_fn_b45ac(EF_F64(object + OBJECT_ROLL));
	c = guest_fn_b45a2(EF_F64(object + OBJECT_ROLL));
	qs = RATE_Q * s;
	sec = 1.0 / guest_fn_b45a2(EF_F64(object + OBJECT_PITCH));
	rc = RATE_R * c;
	YAW_RATE = qs * sec + rc * sec;
	PITCH_RATE = RATE_Q * c - RATE_R * s;
	t = guest_fn_b45fa(EF_F64(object + OBJECT_PITCH));
	ROLL_RATE = qs * t + RATE_P + rc * t;

	dt = g_player_frame_seconds;
	EF_F64(object + OBJECT_YAW) = YAW_RATE * dt + EF_F64(object + OBJECT_YAW);
	EF_F64(object + OBJECT_PITCH) = PITCH_RATE * dt + EF_F64(object + OBJECT_PITCH);
	EF_F64(object + OBJECT_ROLL) = dt * ROLL_RATE + EF_F64(object + OBJECT_ROLL);

	/* Over the vertical: fold the pitch back and turn yaw and roll around. */
	if (EF_F64(object + OBJECT_PITCH) > HALF_PI) {
		EF_F64(object + OBJECT_PITCH) = PI - EF_F64(object + OBJECT_PITCH);
		EF_F64(object + OBJECT_ROLL) = EF_F64(object + OBJECT_ROLL) + PI;
		EF_F64(object + OBJECT_YAW) = PI + EF_F64(object + OBJECT_YAW);
	}
	if (!(EF_F64(object + OBJECT_PITCH) > -HALF_PI)) {
		EF_F64(object + OBJECT_PITCH) = -PI - EF_F64(object + OBJECT_PITCH);
		EF_F64(object + OBJECT_ROLL) = EF_F64(object + OBJECT_ROLL) + PI;
		EF_F64(object + OBJECT_YAW) = PI + EF_F64(object + OBJECT_YAW);
	}
	wrap(object + OBJECT_YAW);
	wrap(object + OBJECT_ROLL);
	limit_pitch(object);

	g_current_object = object;
	unit_rotation_matrix_7215c(CURRENT_INDEX);
}
