/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Engine spool-up and thrust of the player's flight model. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define TIME_STEP 0x004330d0u
#define THROTTLE 0x004327c0u     /* demanded spool */
#define SPOOL 0x004327e0u        /* engine spool, follows the throttle */
#define THRUST 0x004327a0u
#define WET_THRUST 0x00432798u   /* thrust in engine mode 2 */
#define MAX_DRY_THRUST 0x00432770u
#define REHEAT_THRUST 0x004327b8u
#define REHEAT_LEVEL 0x004327f8u
#define ALTITUDE_RATIO 0x00432270u
#define ALTITUDE_SCALE 0x004327a8u
#define ALTITUDE_EXPONENT 0x004327d0u
#define ENGINE_LEFT 0x00432800u  /* per-engine output */
#define ENGINE_RIGHT 0x00432810u
#define SPEED 0x00432200u
#define ENGINE_MODE 0x0043398fu  /* byte */
#define REHEAT_ON 0x00433990u    /* byte */
#define VECTORED 0x0043398du     /* byte, thrust vectoring */

/* Thrust force and moment outputs. */
#define FORCE_X 0x004329a0u
#define FORCE_Z 0x004329b0u
#define MOMENT_PITCH 0x00432978u
#define MOMENT_YAW 0x00432980u
#define MOMENT_ROLL 0x00432988u

/* 0x119be0, 813 bytes. Spool the engine towards the throttle at 1.6 per
 * second and derive the thrust: in engine mode 1 the dry thrust grows with
 * the square of the spool between 0.6 and 0.9 and linearly above it, plus
 * the reheat thrust when reheat is on, reduced by pow(0x432270 / 0x4327a8,
 * 0x4327d0) for altitude; in mode 2 it follows the spool above 0.6 and the
 * ratio 0x432da0 / 0x432da8, divided by 1 + speed (a fortieth below speed
 * 39). The thrust (never negative) is scaled by the two engines' output
 * and, vectored by the two nozzle angles 0x432768 and 0x4327f0 or straight
 * ahead, becomes the force and the moments about the arms 0x432778..88. */
void update_engine_thrust_119be0(void)
{
	double ratio;
	double thrust;
	double output;
	double sin_a;
	double sin_b;
	double side;

	EF_F64(SPOOL) = (EF_F64(THROTTLE) - EF_F64(SPOOL)) * (EF_F64(TIME_STEP) * 1.6) + EF_F64(SPOOL);
	if (EF_U8(ENGINE_MODE) == 1u) {
		if (EF_F64(SPOOL) >= 0.6 && !(EF_F64(SPOOL) > 0.9))
			EF_F64(THRUST) =
			    guest_fn_b3fd0((EF_F64(SPOOL) + -0.6) * 3.333333333333333) * (EF_F64(MAX_DRY_THRUST) * 0.5);
		else if (EF_F64(SPOOL) > 0.9)
			EF_F64(THRUST) = ((EF_F64(SPOOL) + -0.9) * 10.0 + 1.0) * (EF_F64(MAX_DRY_THRUST) * 0.5);
		else
			EF_F64(THRUST) = 0.0;
		if (EF_U8(REHEAT_ON) != 0u)
			EF_F64(THRUST) = EF_F64(REHEAT_THRUST) * EF_F64(REHEAT_LEVEL) + EF_F64(THRUST);
		EF_F64(THRUST) =
		    (1.0 - pow_b3fec(EF_F64(ALTITUDE_RATIO) / EF_F64(ALTITUDE_SCALE), EF_F64(ALTITUDE_EXPONENT))) *
		    EF_F64(THRUST);
	}
	if (EF_U8(ENGINE_MODE) == 2u) {
		if (EF_F64(SPOOL) >= 0.6) {
			ratio = g_control_dynamic_pressure / EF_F64(0x00432da8u);
			EF_F64(WET_THRUST) = (ratio - (1.0 - ratio) * 0.13245033112582782) *
			                     ((EF_F64(SPOOL) + -0.6) * 2.5 * EF_F64(0x004327c8u));
		} else {
			EF_F64(WET_THRUST) = 0.0;
		}
		thrust = EF_F64(WET_THRUST) * 2.0 * EF_F64(0x004327b0u);
		EF_F64(THRUST) = thrust / (1.0 + EF_F64(SPEED));
		if (!(EF_F64(SPEED) >= 39.0))
			EF_F64(THRUST) = thrust * 0.025;
	}
	if (0.0 > EF_F64(THRUST))
		EF_F64(THRUST) = 0.0;

	output = EF_F64(ENGINE_LEFT) + EF_F64(ENGINE_RIGHT);
	EF_F64(THRUST) = EF_F64(THRUST) * output * 0.5;
	thrust = EF_F64(THRUST);
	if (EF_U8(VECTORED) != 0u) {
		sin_a = guest_fn_b45ac(EF_F64(0x00432768u));
		sin_b = guest_fn_b45ac(EF_F64(0x004327f0u));
		EF_F64(FORCE_X) =
		    (guest_fn_b45a2(EF_F64(0x00432768u)) + guest_fn_b45a2(EF_F64(0x004327f0u))) * thrust * 0.5;
		side = (sin_a + sin_b) * -thrust;
		EF_F64(FORCE_Z) = side * 0.5;
		EF_F64(MOMENT_PITCH) = thrust * (sin_a - sin_b) * EF_F64(0x00432780u) * 0.5;
		EF_F64(MOMENT_YAW) = side * EF_F64(0x00432778u) * 0.5;
	} else {
		EF_F64(FORCE_X) = thrust;
		thrust = thrust * 0.5;
		EF_F64(MOMENT_YAW) = thrust * EF_F64(0x00432788u) * output;
		EF_F64(MOMENT_ROLL) = thrust * EF_F64(0x00432780u) * (EF_F64(ENGINE_LEFT) - EF_F64(ENGINE_RIGHT));
	}
}
