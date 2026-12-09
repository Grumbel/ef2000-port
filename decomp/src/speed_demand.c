/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The speed demand of the current AI object for its flight state. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_OBJECT EF_U32(0x001f71bcu) /* guest pointer */
#define CURRENT_INDEX EF_S16(0x001f71c8u)  /* high word of 0x1f71c6 */
#define FLIGHT_STATE 0x001f6fe8u           /* double */
#define CRUISE_SPEED EF_F64(0x001f6fe0u)
#define ALTITUDE EF_F64(0x001f70a0u)
#define TARGET_RANGE EF_F64(0x001f7000u)
#define MINIMUM_SPEED 0x001f7010u /* double */
#define SPEED_DEMAND 0x001f7100u  /* double, output */
#define DEFAULT_SPEED 0x001284ecu /* double */
#define THROTTLE_DECAY EF_F64(0x001f7068u)
#define THROTTLE_LEVEL EF_F64(0x001f70e0u)

/* Per-type records of 0xe5 bytes; +0x128599 is the type's top speed. */
#define TYPE_TOP_SPEED(type) (0x00128599u + (uint32_t)(type) * 0xe5u)

/* Object record fields (bytes). */
#define OBJECT_TYPE 0xe9u
#define OBJECT_MODE 0x16du
#define OBJECT_MANOEUVRE 0x16eu

#define SLOT_NONE 0x13u /* pick_weapon_slot_293b0: no usable weapon */

static void copy_f64(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

/* The original tests the state with fcomp/jne: an unordered (NaN) state
 * matches every value. A plain == becomes an integer bit compare. */
static int state_is(double value)
{
	volatile double state = EF_F64(FLIGHT_STATE);

	return state == value;
}

static void use_top_speed(ef_addr32 object)
{
	copy_f64(SPEED_DEMAND, TYPE_TOP_SPEED(EF_U8(object + OBJECT_TYPE)));
}

/* 0x24f24, body 0x23e14..0x24073. Set the speed demand 0x1f7100 of the
 * current object from its flight state: state 4 climbs with a speed that
 * grows with the altitude above 824 (247.2 when it has no usable weapon),
 * capped at the type's top speed; state 5 (in modes 1 and 2) attacks at the
 * type's top speed or half the cruise speed depending on the target range
 * and manoeuvre; states 2, 3, 1 and every other state 5 use the default
 * speed. The demand never drops below the minimum speed 0x1f7010. */
void update_speed_demand_24f24(void)
{
	ef_addr32 object;
	double base;
	uint8_t manoeuvre;

	if (state_is(4.0)) {
		if ((uint8_t)pick_weapon_slot_293b0((uint32_t)(int32_t)CURRENT_INDEX) == SLOT_NONE)
			base = 247.2;
		else
			base = 824.0;
		object = CURRENT_OBJECT;
		EF_F64(SPEED_DEMAND) = ((ALTITUDE - base) * 12.0 + 1.0) * CRUISE_SPEED;
		if (EF_F64(SPEED_DEMAND) > EF_F64(TYPE_TOP_SPEED(EF_U8(object + OBJECT_TYPE))))
			use_top_speed(object);
	}
	if (state_is(5.0)) {
		object = CURRENT_OBJECT;
		if (EF_U8(object + OBJECT_MODE) != 2u && EF_U8(object + OBJECT_MODE) != 1u) {
			copy_f64(SPEED_DEMAND, DEFAULT_SPEED);
		} else {
			manoeuvre = EF_U8(object + OBJECT_MANOEUVRE);
			if (manoeuvre == 1u || manoeuvre == 5u) {
				if (manoeuvre > 4u)
					use_top_speed(object);
				else if (TARGET_RANGE > 500.0 || !(TARGET_RANGE >= 100.0))
					EF_F64(SPEED_DEMAND) = CRUISE_SPEED * 0.5;
				else
					use_top_speed(object);
			} else if (TARGET_RANGE > 500.0) {
				EF_F64(SPEED_DEMAND) = CRUISE_SPEED * 0.5;
			} else if (TARGET_RANGE > 100.0) {
				copy_f64(SPEED_DEMAND, DEFAULT_SPEED);
			} else if (EF_U8(object + OBJECT_MANOEUVRE) <= 4u) {
				EF_F64(SPEED_DEMAND) = CRUISE_SPEED * 0.5;
			} else {
				use_top_speed(object);
			}
		}
	}
	if (state_is(2.0))
		copy_f64(SPEED_DEMAND, DEFAULT_SPEED);
	if (state_is(3.0))
		copy_f64(SPEED_DEMAND, DEFAULT_SPEED);
	if (EF_U32(FLIGHT_STATE + 4u) == 0x3ff00000u && EF_U32(FLIGHT_STATE) == 0u)
		copy_f64(SPEED_DEMAND, DEFAULT_SPEED);
	if (EF_F64(SPEED_DEMAND) < EF_F64(MINIMUM_SPEED))
		copy_f64(SPEED_DEMAND, MINIMUM_SPEED);
}

/* 0x24f08, 28 bytes, falls through into 0x24f24. Update the bank demand,
 * decay the throttle level 0x1f70e0 by the factor 1 - 0x1f7068 and set the
 * speed demand. */
void update_steering_24f08(void)
{
	update_bank_demand_24f94();
	THROTTLE_LEVEL = (1.0 - THROTTLE_DECAY) * THROTTLE_LEVEL;
	update_speed_demand_24f24();
}
