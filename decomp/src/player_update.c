/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The per-frame update of the player's unit from the flight model
 * (0x72944). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_SLOT          EF_S16(0x001f71cau)
#define LAST_PLAYER_SLOT     EF_U16(0x001f71c8u)
#define PLAYER_UNIT          EF_U32(0x001f71bcu)
#define FRAME_TICKS          EF_U16(0x00127d92u)
#define FRAME_SECONDS        EF_F64(0x001f7188u)
#define TICK_SECONDS         EF_F64(0x00186a99u)  /* 0.02 */
#define UNIT_TYPES           EF_U32(0x0019bb58u)
#define UNIT_TYPE_SIZE       0xcau
#define PLAYER_TYPE          EF_S16(0x0019bb5eu)
#define SHOWN_ID             EF_U16(0x001a8236u)
#define COOLDOWN             EF_S16(0x0012665au)

/* Flight model state copied into the player's globals. */
#define FM_GEAR_DOWN         EF_U8(0x00126528u)
#define FM_BRAKES            EF_U8(0x001a362cu)
#define FM_MOTION         0x001a2fc0u  /* double */
#define FM_FLAG_3631           EF_U8(0x001a3631u)
#define FM_AIRBORNE          EF_U8(0x001a3634u)
#define FM_VALUE_30A0             EF_F64(0x001a30a0u)
#define FM_AIRSPEED          0x001a3078u  /* double */
#define FM_VALUE_3100            EF_F64(0x001a3100u)
#define FM_VECTORS          0x001a2f30u  /* three doubles */
#define FM_VALUE_2F18          0x001a2f18u  /* double */
#define FM_VALUE_2F10          EF_F64(0x001a2f10u)
#define FM_VALUE_2F20           0x001a2f20u  /* double */
#define FM_VALUE_2FE0          EF_F64(0x001a2fe0u)
#define GROUND_LEVEL         EF_F64(0x0012847cu)

#define PLAYER_AIRSPEED      0x001f71b0u
#define PLAYER_VECTORS      0x001f7170u
#define PLAYER_VALUE_84CC      0x001284ccu
#define PLAYER_VALUE_84C4      EF_F64(0x001284c4u)
#define PLAYER_VALUE_71A8       0x001f71a8u
#define PLAYER_VALUE_6F50        EF_F64(0x001f6f50u)
#define PLAYER_WORD_1C       EF_U32(0x001f71c0u)
#define PLAYER_TARGET        0x001f7018u  /* two dwords */
#define LANDED               EF_U16(0x001f71d2u)

#define UNIT_ID_LOW          0x28u   /* word */
#define UNIT_ID_HIGH         0x2au   /* byte */
#define UNIT_WORD_1C         0x1cu
#define UNIT_FLAGS           0x24u
#define UNIT_GEAR_DOWN       0x40u
#define UNIT_FLAGS2          0x25u
#define UNIT_MOVING         0x01u
#define UNIT_BRAKES          0x04u
#define UNIT_FLAG_3631         0x10u
#define UNIT_TYPE            0x28u   /* int16, index into the type table */
#define UNIT_TARGET_POS      0x49u
#define UNIT_HEIGHT          0x59u   /* double */
#define UNIT_TARGET_SLOT     0x146u  /* word */
#define UNIT_TARGETS         0x148u  /* two dwords */
#define UNIT_VALUE_150            0x150u  /* double */
#define UNIT_STATE           0x16cu
#define UNIT_SUBSTATE        0x16du
#define UNIT_VALUE_177           0x177u  /* double */
#define UNIT_LINK            0x188u  /* int16 */
#define UNIT_LINK_SET        0x18au
#define UNIT_AIRBORNE        0x18du
#define UNIT_TAKEOFF         0x20au

#define TYPE_KIND            0x1au
#define TYPE_TARGET_SLOT     0xb9u   /* int16 */
#define TYPE_HAS_TARGET      0xbbu
#define TYPE_TARGET_KIND     0x1bu

#define SOUND_GEAR           0x5e
#define SOUND_MOVING           0x5d
#define SOUND_LOW            0x5b

#define SLOW_SPEED           2.0
#define FLYING_SPEED         20.0

static void copy8(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

static void play_unit_sound(uint32_t sound)
{
	draw_object_entries_46168((uint32_t)(int32_t)(int16_t)LAST_PLAYER_SLOT, sound, 0, 0, 0);
}

static void set_flag(ef_addr32 at, uint8_t bit, int on)
{
	if (on)
		EF_U8(at) |= bit;
	else
		EF_U8(at) &= (uint8_t)~bit;
}

static uint8_t type_kind(int16_t type)
{
	return EF_U8(UNIT_TYPES + (uint32_t)((int32_t)type * (int32_t)UNIT_TYPE_SIZE) + TYPE_KIND);
}

/* Airborne: move between the landing, rolling and flying states by the
 * airspeed. */
static void update_airborne_state(ef_addr32 pu)
{
	double speed = EF_F64(PLAYER_AIRSPEED);

	switch (EF_U8(pu + UNIT_STATE)) {
	case 10:
		if (speed > SLOW_SPEED) {
			transition_indexed_object_state(PLAYER_SLOT, 0x0b);
			EF_U8(PLAYER_UNIT + UNIT_TAKEOFF) = 1;
		}
		if (FM_FLAG_3631 != 0u)
			fire_idle_action_1851c();
		break;
	case 11:
		if (speed < SLOW_SPEED)
			transition_indexed_object_state(PLAYER_SLOT, 0x0a);
		if (speed > FLYING_SPEED)
			transition_indexed_object_state(PLAYER_SLOT, 0x07);
		if (FM_FLAG_3631 != 0u)
			fire_idle_action_1851c();
		break;
	case 7:
	case 9:
		if (speed < FLYING_SPEED) {
			transition_indexed_object_state(PLAYER_SLOT, 0x0b);
			EF_U8(PLAYER_UNIT + UNIT_TAKEOFF) = 1;
		}
		break;
	default:
		if (speed < SLOW_SPEED) {
			transition_indexed_object_state(PLAYER_SLOT, 0x0a);
		} else if (speed < FLYING_SPEED) {
			transition_indexed_object_state(PLAYER_SLOT, 0x0b);
			EF_U8(PLAYER_UNIT + UNIT_TAKEOFF) = 1;
		}
		break;
	}
}

/* Is the unit's type target out of reach (or missing)? */
static int target_lost(ef_addr32 pu)
{
	ef_addr32 type = UNIT_TYPES + (uint32_t)((int32_t)EF_S16(pu + UNIT_TYPE) * (int32_t)UNIT_TYPE_SIZE);
	int16_t target;

	if (EF_U8(type + TYPE_HAS_TARGET) != 1u)
		return 1;
	target = EF_S16(type + TYPE_TARGET_SLOT);
	if (target == 0xff)
		return 1;
	if (EF_U8(type + TYPE_TARGET_KIND) != 0x0bu)
		return 0;
	return scaled_pair_distance_37bc8(pu + UNIT_TARGET_POS, target) > 30000.0;
}

/* On the ground: leave the ground states when their condition ends. */
static void update_ground_state(ef_addr32 pu)
{
	int lost = 0;

	switch (EF_U8(pu + UNIT_STATE)) {
	case 1:
		if (type_kind(PLAYER_TYPE) == 2u)
			transition_indexed_object_state(PLAYER_SLOT, 0x02);
		return;
	case 2:
		if (EF_F64(pu + UNIT_VALUE_150) > 0.3)
			EF_U8(pu + UNIT_SUBSTATE) = 2;
		lost = type_kind(PLAYER_TYPE) != 2u;
		break;
	case 6:
		lost = target_lost(pu);
		break;
	case 7:
	case 10:
	case 11:
	case 12:
		lost = -GROUND_LEVEL > EF_F64(PLAYER_UNIT + UNIT_HEIGHT);
		break;
	case 14:
		if (EF_U8(pu + UNIT_LINK_SET) == 0u) {
			lost = 1;
			break;
		}
		if ((EF_U8(pu + UNIT_FLAGS2) & UNIT_BRAKES) == 0u || FM_VALUE_2FE0 < 0.7)
			reset_unit_slot_775f0((uint32_t)(int32_t)EF_S16(PLAYER_UNIT + UNIT_LINK), (uint32_t)(int32_t)PLAYER_SLOT);
		return;
	case 16:
		check_link_contact_772d0(EF_S16(pu + UNIT_LINK), PLAYER_SLOT);
		return;
	default:
		return;
	}
	if (lost)
		transition_indexed_object_state(PLAYER_SLOT, 0x01);
}

/* 0x72944, 1571 bytes. Copy the flight model's state into the player's
 * unit and globals: the frame time, the gear, brake, motion and 0x1a3631
 * flags (with the gear and motion sounds as they come on), the 0x1a30a0
 * value, the airborne flag, the airspeed and the other flight model
 * values, the unit's targets and the shown target slot (linking a new
 * target). Then count down the cooldown by the frame ticks and step the
 * unit's state machine: airborne by airspeed, on the ground by its
 * state's own condition. Finally run the slot's follow-up 0x74fb4. */
void update_player_unit_72944(void)
{
	ef_addr32 unit = lookup_filtered_indexed_object(PLAYER_SLOT);
	ef_addr32 pu;
	int16_t slot;
	int16_t cooldown;

	if (unit == 0u)
		return;
	LAST_PLAYER_SLOT = (uint16_t)PLAYER_SLOT;
	FRAME_SECONDS = (double)(int32_t)(uint32_t)FRAME_TICKS * TICK_SECONDS;
	PLAYER_UNIT = unit;

	if (FM_GEAR_DOWN != 0u) {
		if ((EF_U8(unit + UNIT_FLAGS) & UNIT_GEAR_DOWN) == 0u && EF_U8(unit + UNIT_STATE) == 9u)
			play_unit_sound(SOUND_GEAR);
		EF_U8(PLAYER_UNIT + UNIT_FLAGS) |= UNIT_GEAR_DOWN;
	} else {
		EF_U8(unit + UNIT_FLAGS) &= (uint8_t)~UNIT_GEAR_DOWN;
	}
	set_flag(PLAYER_UNIT + UNIT_FLAGS2, UNIT_BRAKES, FM_BRAKES != 0u);
	if (abs_double_b427c(EF_F64(FM_MOTION)) > 0.01) {
		pu = PLAYER_UNIT;
		if ((EF_U8(pu + UNIT_FLAGS2) & UNIT_MOVING) == 0u && EF_U8(pu + UNIT_STATE) == 9u)
			play_unit_sound(SOUND_MOVING);
		EF_U8(PLAYER_UNIT + UNIT_FLAGS2) |= UNIT_MOVING;
	} else {
		EF_U8(PLAYER_UNIT + UNIT_FLAGS2) &= (uint8_t)~UNIT_MOVING;
	}
	set_flag(PLAYER_UNIT + UNIT_FLAGS2, UNIT_FLAG_3631, FM_FLAG_3631 != 0u);

	pu = PLAYER_UNIT;
	EF_F64(pu + UNIT_VALUE_177) = FM_VALUE_30A0;
	if (FM_AIRBORNE != 0u) {
		EF_U8(pu + UNIT_AIRBORNE) = 1;
	} else {
		EF_U8(pu + UNIT_AIRBORNE) = 0;
		LANDED = 1;
	}
	pu = PLAYER_UNIT;
	if (EF_U8(pu + UNIT_AIRBORNE) == 0u && EF_U8(pu + UNIT_STATE) == 7u &&
	    -GROUND_LEVEL > EF_F64(pu + UNIT_HEIGHT))
		play_unit_sound(SOUND_LOW);

	slot = PLAYER_SLOT;
	pu = PLAYER_UNIT;
	PLAYER_VALUE_6F50 = FM_VALUE_3100;
	EF_U8(pu + UNIT_ID_HIGH) = EF_U8(unit + UNIT_ID_HIGH);
	copy8(PLAYER_AIRSPEED, FM_AIRSPEED);
	copy8(PLAYER_VECTORS, FM_VECTORS);
	copy8(PLAYER_VECTORS + 8u, FM_VECTORS + 8u);
	EF_U16(pu + UNIT_ID_LOW) = EF_U16(unit + UNIT_ID_LOW);
	copy8(PLAYER_VECTORS + 16u, FM_VECTORS + 16u);
	copy8(PLAYER_VALUE_84CC, FM_VALUE_2F18);
	PLAYER_WORD_1C = EF_U32(unit + UNIT_WORD_1C);
	PLAYER_VALUE_84C4 = FM_VALUE_2F10;
	copy8(PLAYER_VALUE_71A8, FM_VALUE_2F20);
	copy8(PLAYER_TARGET, unit + UNIT_TARGETS);

	if (SHOWN_ID != (uint16_t)slot && lookup_filtered_indexed_object((int16_t)SHOWN_ID) != 0u)
		EF_U16(PLAYER_UNIT + UNIT_TARGET_SLOT) = SHOWN_ID;
	pu = PLAYER_UNIT;
	/* The zero-extended slot word against the sign-extended player slot. */
	if ((EF_U16(pu + UNIT_TARGET_SLOT) != (uint16_t)PLAYER_SLOT || PLAYER_SLOT < 0) &&
	    lookup_filtered_indexed_object(EF_S16(pu + UNIT_TARGET_SLOT)) != 0u)
		guest_fn_2479c_x(PLAYER_SLOT, EF_S16(PLAYER_UNIT + UNIT_TARGET_SLOT), 0u);
	clear_unit_flag_73d1c(PLAYER_SLOT);

	cooldown = (int16_t)(COOLDOWN - (int16_t)FRAME_TICKS);
	COOLDOWN = cooldown;
	if (cooldown < 0)
		COOLDOWN = 0;

	pu = PLAYER_UNIT;
	if (EF_U8(pu + UNIT_AIRBORNE) != 0u)
		update_airborne_state(pu);
	else
		update_ground_state(pu);
	guest_fn_74fb4(PLAYER_SLOT);
}

static double player_height_response(const ef_motion_object *object, double scale)
{
    volatile double height = -object->position[2] * scale;
    double response = 1.0 - pow_b3fec(height, 3.0);

    if (response < 0.0)
        return 0.0;
    if (!(response <= 1.0))
        return 1.0;
    return response;
}

#ifdef __WATCOMC__
/* Keep the exponential and pitch delta in x87 precision until the store. */
static void blend_player_pitch(double *filtered, const double *target, double decay);
#pragma aux blend_player_pitch = \
    "fld1" "fsubrp st(1),st" \
    "fld qword ptr [edx]" "fsub qword ptr [eax]" "fxch st(1)" \
    "fmulp st(1),st" "fadd qword ptr [eax]" "fstp qword ptr [eax]" \
    parm [eax] [edx] [8087] modify exact []
#endif

static void filter_player_pitch_response(ef_motion_object *object, double damping)
{
    if (g_player_class_pitch_filter[(uint32_t)object->class_code * 229u] != 0) {
        double exponent = -g_player_frame_seconds * damping;

#ifdef __WATCOMC__
        blend_player_pitch(&object->filtered_pitch_response, &g_chase_speed_pitch_integral,
                           guest_fn_dcb96_x(exponent));
#else
        object->filtered_pitch_response += (1.0 - guest_fn_dcb96_x(exponent)) *
            (g_chase_speed_pitch_integral - object->filtered_pitch_response);
#endif
    }
}

/* 0x6cc5c, 675 bytes. Apply the player's speed response, damping and drag. */
void update_player_speed_response_6cc5c(void)
{
    ef_motion_object *object = ef_guest_memory_ptr(g_current_object);
    double height_response = player_height_response(object, g_player_height_response_scale);

    if (g_chase_forward_speed + g_player_speed_bias_threshold > g_chase_distance) {
        g_player_speed_bias += g_chase_air_density * g_player_speed_bias_density_scale *
                               g_chase_forward_speed * g_chase_forward_speed *
                               g_player_speed_bias_gain;
        object->motion_flags |= 1u;
    }

    g_player_speed_response += (g_chase_distance - g_chase_forward_speed) *
        g_player_speed_response_gain * g_player_speed_response_limit * height_response -
        (g_player_speed_response - g_player_speed_bias) * g_player_speed_damping;
    object->current_limit += g_player_current_limit_step;
    if (g_player_speed_response < 0.0)
        g_player_speed_response = 0.0;
    if (!(g_player_speed_response_limit * height_response >= g_player_speed_response)) {
        double limit = (g_player_speed_response_limit + g_player_speed_response_reserve) *
                       height_response;
        g_player_response_limited = 1.0;
        if (g_player_speed_response > limit)
            g_player_speed_response = limit;
    }

    g_chase_forward_speed += ((g_player_speed_response - g_player_speed_bias) / g_chase_lift +
        object->forward_acceleration * g_player_acceleration_scale) * g_player_frame_seconds;
    filter_player_pitch_response(object, g_player_pitch_response_damping);

    if (object->flight_state != 0) {
        g_chase_forward_speed -= g_player_frame_seconds * g_player_base_speed_drag;
        if (!(g_chase_distance >= g_chase_forward_speed)) {
            g_chase_forward_speed -= (g_player_speed_drag / g_chase_lift) * g_player_frame_seconds;
            if ((object->motion_flags & 0x20u) != 0)
                object->motion_flags |= 0x10u;
        }
    }

    if (g_chase_forward_speed < 0.0)
        g_chase_forward_speed = 0.0;
    if (g_chase_forward_speed > g_player_forward_speed_limit)
        g_chase_forward_speed = 200.0;
}

static void limit_standard_speed_response(const ef_motion_object *object, double height_response)
{
    if (g_player_speed_response < 0.0)
        g_player_speed_response = 0.0;
    if (!(g_player_speed_response_limit * height_response >= g_player_speed_response)) {
        if (object->reserve_damage[0] > 40 || object->reserve_damage[1] > 40) {
            g_player_response_limited = 0.0;
            g_player_speed_response = g_player_speed_response_limit * height_response;
        } else {
            volatile double limit = (g_player_speed_response_limit + g_player_speed_response_reserve) *
                                    height_response;
            g_player_response_limited = 1.0;
            if (g_player_speed_response > limit)
                g_player_speed_response = limit;
        }
    }

    if (object->propulsion_damage[0] > 80 || object->propulsion_damage[1] > 80) {
        volatile double limit = g_player_speed_response_limit * height_response *
                                g_player_damaged_speed_response_factor;
        g_player_response_limited = 0.0;
        if (g_player_speed_response > limit)
            g_player_speed_response = limit;
        if (object->propulsion_damage[0] > 80 && object->propulsion_damage[1] > 80)
            g_player_speed_response = 0.0;
    }
}

static void apply_standard_speed_drag(ef_motion_object *object)
{
    if (object->flight_state == 0)
        return;

    g_chase_forward_speed -= g_player_frame_seconds * g_player_standard_base_speed_drag;
    if (g_chase_distance >= g_chase_forward_speed) {
        if (!(g_chase_forward_speed >= g_player_drag_flag_clear_speed))
            object->motion_flags &= (uint8_t)~0x10u;
    } else {
        double speed = g_chase_forward_speed -
                       (g_player_speed_drag / g_chase_lift) * g_player_frame_seconds;
        g_chase_forward_speed = speed;
        if (speed > g_player_drag_flag_set_speed &&
            g_chase_forward_speed + g_player_drag_flag_demand_offset > g_chase_distance &&
            (object->motion_flags & 0x20u) != 0)
            object->motion_flags |= 0x10u;
    }
}

/* 0x6cf00, 1044 bytes. Update standard speed response and its damage limits. */
void update_player_speed_response_6cf00(void)
{
    ef_motion_object *object = ef_guest_memory_ptr(g_current_object);
    double height_response = player_height_response(object, g_player_standard_height_response_scale);
    volatile double consumption;

    object = ef_guest_memory_ptr(g_current_object);
    if (object->flight_state == 0 && !(g_chase_distance >= g_player_minimum_ground_speed_demand))
        g_chase_distance = g_player_minimum_ground_speed_demand;

    if (g_chase_forward_speed + g_player_standard_speed_bias_threshold > g_chase_distance) {
        g_player_speed_bias += g_chase_air_density * g_player_standard_speed_bias_density_scale *
                               g_chase_forward_speed * g_chase_forward_speed *
                               g_player_standard_speed_bias_gain;
        object->motion_flags |= 1u;
    }

    g_player_speed_response += (g_chase_distance - g_chase_forward_speed) *
        g_player_standard_speed_response_gain * g_player_speed_response_limit * height_response -
        (g_player_speed_response - g_player_speed_bias) * g_player_standard_speed_damping;
    limit_standard_speed_response(object, height_response);

    consumption = g_player_speed_response * g_player_current_limit_response_scale;
    g_current_object = (ef_addr32)(uintptr_t)object;
    object->current_limit -= (consumption / pow_b3fec(10.0, 6.0)) * g_player_frame_seconds;
    object = ef_guest_memory_ptr(g_current_object);
    if (object->current_limit < 0.0)
        object->current_limit = 0.0;

    g_chase_forward_speed += ((g_player_speed_response - g_player_speed_bias) / g_chase_lift +
        object->forward_acceleration * g_player_standard_acceleration_scale) * g_player_frame_seconds;
    filter_player_pitch_response(object, g_player_standard_pitch_response_damping);
    apply_standard_speed_drag(object);

    if (g_chase_forward_speed < 0.0)
        g_chase_forward_speed = 0.0;
    g_current_object = (ef_addr32)(uintptr_t)object;
}
