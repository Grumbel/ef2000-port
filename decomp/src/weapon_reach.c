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

/* The player's aircraft and the weapon at its selected station. */
#define PLAYER_SELECTOR EF_S32(0x001f71c8u) /* unit index in the high word */
#define OBJECT_STATION 0x1d7u               /* signed byte, 0x14 or above for none */
#define OBJECT_STATIONS 0x198u              /* 3-byte entries, weapon type at +3 */
#define STATION_LIMIT 0x14
#define SELECTED_OBJECT EF_U32(0x001a821cu)
#define OBJECT_UNIT 0x16u                   /* s16 */
#define OBJECT_GRID_X 0x00u                 /* int32, 1/256 units of 8 ft */
#define OBJECT_GRID_Y 0x04u
#define OBJECT_GRID_Z 0x08u

/* The distance a missile of weapon type TYPE fired from SHOOTER at its
 * launch speed flies in the weapon's flight time: it accelerates under
 * thrust against drag (density from the shooter's altitude) up to its
 * terminal speed and then coasts at it. */
static double missile_reach(ef_addr32 shooter, ef_addr32 type)
{
	double thrust;
	double density;
	double q;
	double accel;
	double t_full;
	double coast;

	thrust = EF_F64(type + WEAPON_THRUST);
	density = estimate_coefficient_6c1f0(0u, 0u, 0u, 0u, EF_F64(shooter + OBJECT_ALTITUDE));
	q = density * 0.5;
	accel = (thrust - guest_fn_b3fd0(EF_F64(shooter + OBJECT_SPEED)) * q * EF_F64(type + WEAPON_DRAG)) /
	        EF_F64(type + WEAPON_MASS);
	t_full = (guest_fn_a4470(thrust * 2.0 / density / EF_F64(type + WEAPON_DRAG)) - EF_F64(shooter + OBJECT_SPEED)) /
	         accel;
	coast = (EF_F64(type + WEAPON_FLIGHT_TIME) - t_full) * (accel * t_full + EF_F64(shooter + OBJECT_SPEED));
	q = accel * 0.5;
	return guest_fn_b3fd0(t_full) * q + EF_F64(shooter + OBJECT_SPEED) * t_full + coast;
}

/* Where along the line of sight a missile with REACH meets a target that
 * travels TRAVEL at ANGLE to the line of sight: the reach projected onto the
 * line of sight less the target's own motion along it. Fails (returns 0)
 * when the missile does not outrun the target's track. */
static int meeting_distance(double angle, double travel, double reach, double *distance)
{
	double aspect;
	double s;
	double closing;

	aspect = angle;
	if (angle > 1.5707963268)
		aspect = 3.1415926536 - angle;
	if (!(reach > travel))
		return 0;
	s = guest_fn_b45ac(aspect) * travel / reach;
	if (!(1.0 >= s))
		s = 1.0;
	if (!(s >= -1.0))
		s = -1.0;
	closing = travel * guest_fn_b45a2(angle);
	*distance = guest_fn_b45a2(guest_fn_deb1a_x(s)) * reach - closing;
	return 1;
}

/* 0x28b80, 854 bytes. The reach of weapon type WEAPON (DX) fired by unit
 * UNIT (AX) at the unit's target, returned in ST0. Without a target, for
 * the gun and for weapons that are not air-to-air it is the nominal range.
 * Otherwise the missile reach (missile_reach) is set against the target
 * flying straight on during the flight time: when the missile outruns the
 * target's track, the result is the distance along the line of sight at
 * which the missile meets the target. */
double weapon_effective_range_28b80(int16_t unit, int16_t weapon)
{
	ef_addr32 shooter;
	ef_addr32 target;
	ef_addr32 type;
	double result;
	double reach;
	double angle;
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

	reach = missile_reach(shooter, type);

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
	meeting_distance(angle, EF_F64(target + OBJECT_SPEED) * EF_F64(type + WEAPON_FLIGHT_TIME), reach, &result);
	return result;
}

/* 0x8a6d4, 1241 bytes. The reach of the weapon at the player's selected
 * station against the selected object, returned in ST0, as 0x28b80
 * computes it; 0 without a player aircraft or station. The target
 * position comes from the object's grid coordinates (z, x, y order of the
 * scene vectors) and the reach is checked only when the selected object is
 * still the live unit record. */
double player_weapon_range_8a6d4(void)
{
	ef_addr32 shooter;
	ef_addr32 target;
	ef_addr32 type;
	double result;
	double reach;
	double angle;
	double position[3];
	double shooter_pos[3];
	double v[3];
	double dir[3];
	double offset[3];
	double sight[3];
	double cos_pitch;
	double sin_pitch;
	double cos_yaw;
	double sin_yaw;
	int8_t station;
	int8_t weapon;

	result = 0.0;
	shooter = lookup_filtered_indexed_object((int16_t)(PLAYER_SELECTOR >> 16));
	if (shooter == 0u)
		return result;
	station = (int8_t)EF_U8(shooter + OBJECT_STATION);
	if (station >= STATION_LIMIT)
		return result;
	weapon = (int8_t)EF_U8(shooter + OBJECT_STATIONS + (uint32_t)((int32_t)station * 3) + 3u);
	type = WEAPON(weapon);
	result = (double)EF_S32(type + WEAPON_RANGE) * 2.4384;
	target = SELECTED_OBJECT;
	if (target == 0u)
		return result;
	if (lookup_filtered_indexed_object(EF_S16(target + OBJECT_UNIT)) != SELECTED_OBJECT)
		return result;
	if (EF_U8(type + WEAPON_CLASS) != CLASS_AIR || weapon == WEAPON_GUN)
		return result;

	shooter_pos[0] = EF_F64(shooter + OBJECT_POSITION);
	shooter_pos[1] = EF_F64(shooter + OBJECT_POSITION + 8u);
	shooter_pos[2] = EF_F64(shooter + OBJECT_POSITION + 16u);
	reach = missile_reach(shooter, type);

	position[0] = (double)EF_S32(target + OBJECT_GRID_Z) * 2.4384 * (1.0 / 256.0);
	position[1] = (double)EF_S32(target + OBJECT_GRID_X) * 2.4384 * (1.0 / 256.0);
	position[2] = (double)EF_S32(target + OBJECT_GRID_Y) * 2.4384 * (1.0 / 256.0);

	/* The target's track during the flight time. */
	cos_pitch = guest_fn_b45a2(EF_F64(target + OBJECT_PITCH));
	sin_pitch = guest_fn_b45ac(EF_F64(target + OBJECT_PITCH));
	cos_yaw = guest_fn_b45a2(EF_F64(target + OBJECT_YAW));
	sin_yaw = guest_fn_b45ac(EF_F64(target + OBJECT_YAW));
	v[0] = cos_yaw * EF_F64(target + OBJECT_SPEED) * cos_pitch * EF_F64(type + WEAPON_FLIGHT_TIME);
	v[1] = sin_yaw * EF_F64(target + OBJECT_SPEED) * cos_pitch * EF_F64(type + WEAPON_FLIGHT_TIME);
	v[2] = -sin_pitch * EF_F64(target + OBJECT_SPEED) * EF_F64(type + WEAPON_FLIGHT_TIME);
	if (!normalize_vector_b4424((ef_addr32)(uintptr_t)dir, (ef_addr32)(uintptr_t)v))
		return result;
	subtract_scene_vectors((ef_addr32)(uintptr_t)offset, (ef_addr32)(uintptr_t)shooter_pos,
	                       (ef_addr32)(uintptr_t)position);
	if (!normalize_vector_b4424((ef_addr32)(uintptr_t)sight, (ef_addr32)(uintptr_t)offset))
		return result;

	angle = angle_between_88ff8((ef_addr32)(uintptr_t)dir, (ef_addr32)(uintptr_t)sight);
	meeting_distance(angle, EF_F64(target + OBJECT_SPEED) * EF_F64(type + WEAPON_FLIGHT_TIME), reach, &result);
	return result;
}
