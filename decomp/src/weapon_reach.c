/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* How far a missile launched by an AI unit reaches its current target. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Weapon type records of 0x91 bytes at 0x12bc94. */
#define WEAPON(index) (0x0012bc94u + (uint32_t)(int32_t)(index) * 0x91u)
#define WEAPON_CLASS 0x00u     /* byte, 1 weapon on air target */
#define WEAPON_MASS 0x05u      /* double */
#define WEAPON_RANGE 0x0fu     /* int32, nominal range in units of 8 ft */
#define WEAPON_DRAG 0x29u      /* double, drag area */
#define WEAPON_THRUST 0x39u    /* double */
#define WEAPON_FLIGHT_TIME 0x51u /* double */

#define CLASS_AIR 1u
#define WEAPON_GUN 1

/* Object record fields. */
#define OBJECT_POSITION 0x49u /* three doubles */
#define OBJECT_ALTITUDE 0x59u
#define OBJECT_YAW 0x61u
#define OBJECT_PITCH 0x69u
#define OBJECT_SPEED 0x91u
#define OBJECT_TARGET 0x146u /* s16, 0xff none */

#define NO_TARGET 0xffu

/* 0x28b80, 854 bytes. The reach of weapon type WEAPON (DX) fired by unit
 * UNIT (AX) at the unit's target, returned in ST0. Without a target, for
 * the gun and for weapons that are not air-to-air it is the nominal range.
 * Otherwise the missile accelerates under thrust against drag (density
 * from the shooter's altitude) up to its terminal speed and then coasts at
 * it for the rest of its flight time; the target flies straight on during
 * that time. When the missile outruns the target's track, the result is the
 * distance along the line of sight at which the missile meets the target:
 * the missile's reach projected onto the line of sight less the target's
 * own motion along it. */
double weapon_effective_range_28b80(int16_t unit, int16_t weapon)
{
	ef_addr32 shooter;
	ef_addr32 target;
	ef_addr32 type;
	double result;
	double thrust;
	double density;
	double q;
	double accel;
	double t_full;
	double coast;
	double reach;
	double travel;
	double angle;
	double aspect;
	double s;
	double closing;
	double v[3];
	double dir[3];
	double offset[3];
	double sight[3];
	double cos_pitch;

	type = WEAPON(weapon);
	shooter = lookup_filtered_indexed_object(unit);
	result = (double)EF_S32(type + WEAPON_RANGE) * 2.4384;
	if (EF_U16(shooter + OBJECT_TARGET) == NO_TARGET)
		return result;
	target = lookup_filtered_indexed_object(EF_S16(shooter + OBJECT_TARGET));
	if (target == 0u)
		return result;
	if (EF_U8(type + WEAPON_CLASS) != CLASS_AIR)
		return result;
	if (weapon == WEAPON_GUN)
		return result;

	/* Missile: acceleration at launch speed, time to terminal speed, and
	 * the distance flown in the flight time. */
	thrust = EF_F64(type + WEAPON_THRUST);
	density = estimate_coefficient_6c1f0(0u, 0u, 0u, 0u, EF_F64(shooter + OBJECT_ALTITUDE));
	q = density * 0.5;
	accel = (thrust - guest_fn_b3fd0(EF_F64(shooter + OBJECT_SPEED)) * q * EF_F64(type + WEAPON_DRAG)) /
	        EF_F64(type + WEAPON_MASS);
	t_full = (guest_fn_a4470(thrust * 2.0 / density / EF_F64(type + WEAPON_DRAG)) - EF_F64(shooter + OBJECT_SPEED)) /
	         accel;
	coast = (EF_F64(type + WEAPON_FLIGHT_TIME) - t_full) * (accel * t_full + EF_F64(shooter + OBJECT_SPEED));
	q = accel * 0.5;
	reach = guest_fn_b3fd0(t_full) * q + EF_F64(shooter + OBJECT_SPEED) * t_full + coast;

	/* The target's track during the flight time. */
	cos_pitch = guest_fn_b45a2(EF_F64(target + OBJECT_PITCH));
	v[0] = guest_fn_b45a2(EF_F64(target + OBJECT_YAW)) * EF_F64(target + OBJECT_SPEED) * cos_pitch *
	       EF_F64(type + WEAPON_FLIGHT_TIME);
	v[1] = guest_fn_b45ac(EF_F64(target + OBJECT_YAW)) * EF_F64(target + OBJECT_SPEED) * cos_pitch *
	       EF_F64(type + WEAPON_FLIGHT_TIME);
	v[2] = -guest_fn_b45ac(EF_F64(target + OBJECT_PITCH)) * EF_F64(target + OBJECT_SPEED) *
	       EF_F64(type + WEAPON_FLIGHT_TIME);
	if (!normalize_vector_b4424((ef_addr32)(uintptr_t)dir, (ef_addr32)(uintptr_t)v))
		return result;
	subtract_scene_vectors((ef_addr32)(uintptr_t)offset, shooter + OBJECT_POSITION, target + OBJECT_POSITION);
	if (!normalize_vector_b4424((ef_addr32)(uintptr_t)sight, (ef_addr32)(uintptr_t)offset))
		return result;

	/* Angle between the target's track and the line of sight. */
	angle = angle_between_88ff8((ef_addr32)(uintptr_t)dir, (ef_addr32)(uintptr_t)sight);
	aspect = angle;
	if (angle > 1.5707963268)
		aspect = 3.1415926536 - angle;
	travel = EF_F64(target + OBJECT_SPEED) * EF_F64(type + WEAPON_FLIGHT_TIME);
	if (!(reach > travel))
		return result;
	s = guest_fn_b45ac(aspect) * travel / reach;
	if (!(1.0 >= s))
		s = 1.0;
	if (!(s >= -1.0))
		s = -1.0;
	closing = travel * guest_fn_b45a2(angle);
	return guest_fn_b45a2(guest_fn_deb1a_x(s)) * reach - closing;
}
