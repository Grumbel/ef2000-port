/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The heading and bank demand of the current object while it follows its
 * leader. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PI 3.1415926536
#define HALF_PI 1.5707963268

#define CURRENT_INDEX EF_S16(0x001f71c8u) /* index of the current object */
#define HEADING_OFFSET 0x001f70e8u        /* double, added to the own heading */
#define HEADING_ERROR EF_F64(0x001f7090u)
#define LEADER_BEARING EF_F64(0x001f70d8u)
#define BANK_DEMAND EF_F64(0x001f7080u)
#define BANK_LIMIT EF_F64(0x001f70b8u)
#define TURN_RATE EF_F64(0x001f6ff8u)
#define FLIGHT_STATE EF_F64(0x001f6fe8u)
#define SKILL_LEVEL 0x001264e2u /* byte */
#define TICK_STEP 0x00127d92u   /* word */

/* Object record fields. */
#define OBJECT_LEADER 0x146u  /* int16 at the high half of +0x144 */
#define OBJECT_PITCH 0x69u    /* double */
#define OBJECT_HEADING 0x71u  /* double */
#define OBJECT_FORMATION 0x16cu
#define OBJECT_MODE 0x16du
#define OBJECT_MANOEUVRE 0x16eu

/* The original's fcomp/jne test: an unordered (NaN) state counts as 5 too.
 * A plain == 5.0 becomes an integer bit compare. */
static int state_is_five(void)
{
	volatile double five = 5.0;

	return FLIGHT_STATE == five;
}

static void copy_f64(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

/* The bank demand of weaving manoeuvre N (1..8, the halves repeat), from
 * the own heading H: 1 banks by H/pi (pi/H past a right angle), 2 does the
 * same for the reverse heading, 3 and 4 bank towards the quarter turns. */
static double weave_bank(uint8_t manoeuvre, double heading)
{
	switch ((manoeuvre - 1u) & 3u) {
	case 0:
		if (!(abs_double_b427c(heading) >= HALF_PI))
			return heading * 0.3183098861827565;
		return PI / heading;
	case 1:
		if (!(abs_double_b427c(heading) >= HALF_PI))
			return wrap_angle_b42f0(heading + PI) * 0.3183098861827565;
		return PI / wrap_angle_b42f0(heading + PI);
	case 2:
		return wrap_angle_b42f0(heading + HALF_PI) * 0.3183098861827565;
	default:
		return wrap_angle_b42f0(heading + -HALF_PI) * 0.3183098861827565;
	}
}

/* 0x24f94, 1159 bytes. Register the view on the leader (+0x146; in mode 8
 * on the excluded object instead) and, when the leader exists, steer the
 * current object after it. The heading error 0x1f7090 starts from the
 * offset 0x1f70e8 (with no offset the target heading is the leader's)
 * corrected by the attitude angle; a formation member (+0x16c == 1) of a
 * strong view weight turns round when the leader is behind it. Slow turns
 * scale the error, very slow ones aim at the leader's heading. A steep
 * pitch (+0x69) selects mode 2 (nose up) or 1 (nose down). Skilled pilots
 * (0x1264e2 > 5) in mode 2 while 0x1f6fe8 is 5 fly a random weave
 * (+0x16e) that ends at random, everybody else banks with the heading
 * error and the rate 0x1f7078. The bank angle 0x1f70e0 follows the turn
 * limit and the demand 0x1f7080 is clamped to +-0x1f70b8. */
void update_bank_demand_24f94(void)
{
	ef_addr32 leader;
	uint8_t mode;
	uint16_t roll;
	double low;

	if (EF_U8(g_current_object + OBJECT_MODE) == 8u)
		register_view_target_2479c(CURRENT_INDEX, g_excluded_object_index, 3u);
	else
		register_view_target_2479c(CURRENT_INDEX, EF_S16(g_current_object + OBJECT_LEADER), 1u);
	leader = lookup_indexed_object(EF_S16(g_current_object + OBJECT_LEADER));
	if (leader == 0u)
		return;

	HEADING_ERROR = EF_F64(HEADING_OFFSET);
	if ((EF_U32(HEADING_OFFSET + 4u) & 0x7fffffffu) == 0u && EF_U32(HEADING_OFFSET) == 0u)
		copy_f64(0x001f7110u, leader + OBJECT_HEADING);
	else
		g_chase_bank_target = EF_F64(HEADING_OFFSET) + EF_F64(g_current_object + OBJECT_HEADING);
	g_chase_bank_target = g_chase_bank_target - atan2_b4620(EF_F64(0x001f71a8u), g_chase_attitude_bias);
	LEADER_BEARING = wrap_angle_b42f0(g_chase_bank_target - EF_F64(leader + OBJECT_HEADING));
	if (abs_double_b427c(LEADER_BEARING) > HALF_PI && g_pursuit_skill_weight > 0.3 &&
	    EF_U8(g_current_object + OBJECT_FORMATION) == 1u) {
		LEADER_BEARING = PI - LEADER_BEARING;
		g_chase_bank_target = EF_F64(leader + OBJECT_HEADING) + LEADER_BEARING;
		HEADING_ERROR = g_chase_bank_target - EF_F64(g_current_object + OBJECT_HEADING);
	}
	HEADING_ERROR = wrap_angle_b42f0(HEADING_ERROR);
	if (!(TURN_RATE >= 0.1745329252)) {
		HEADING_ERROR = TURN_RATE * 5.729577951289617 * HEADING_ERROR;
		if (!(TURN_RATE >= 0.03490658504))
			HEADING_ERROR = EF_F64(leader + OBJECT_HEADING) - EF_F64(g_current_object + OBJECT_HEADING);
	}

	if (EF_F64(g_current_object + OBJECT_PITCH) > 1.55334303428)
		EF_U8(g_current_object + OBJECT_MODE) = 2u;
	else if (!(EF_F64(g_current_object + OBJECT_PITCH) >= -1.55334303428))
		EF_U8(g_current_object + OBJECT_MODE) = 1u;

	mode = EF_U8(g_current_object + OBJECT_MODE);
	if (mode != 8u && state_is_five() && (int32_t)EF_U8(SKILL_LEVEL) > 5 && mode == 2u) {
		if (EF_U8(g_current_object + OBJECT_MANOEUVRE) == 0u)
			EF_U8(g_current_object + OBJECT_MANOEUVRE) =
			    (uint8_t)((int32_t)(uint16_t)half_word_9c960() % 8 + 1);
		if ((uint8_t)(EF_U8(g_current_object + OBJECT_MANOEUVRE) - 1u) <= 7u)
			BANK_DEMAND = -weave_bank(EF_U8(g_current_object + OBJECT_MANOEUVRE),
			                          EF_F64(g_current_object + OBJECT_HEADING)) *
			              BANK_LIMIT;
		if (EF_U8(g_current_object + OBJECT_MANOEUVRE) != 0u) {
			roll = (uint16_t)half_word_9c960();
			if ((int32_t)roll % (300 / (int32_t)EF_U16(TICK_STEP)) == 0)
				EF_U8(g_current_object + OBJECT_MANOEUVRE) = 0u;
		}
	} else {
		if (mode == 2u)
			EF_U8(g_current_object + OBJECT_MANOEUVRE) = 0u;
		BANK_DEMAND = (HEADING_ERROR * 8.0 * 0.3183098861827565 +
		               EF_F64(0x001f7078u) * 5.0 * 0.07957747154568912) *
		              BANK_LIMIT;
	}

	if (state_is_five())
		copy_f64(0x001f70e0u, 0x001f7138u);
	else
		g_chase_bank_angle = g_pursuit_vertical_angle * 1.273239544731026 * 8.0 * g_chase_turn_limit * g_chase_shake;
	if (BANK_DEMAND > BANK_LIMIT)
		copy_f64(0x001f7080u, 0x001f70b8u);
	low = -BANK_LIMIT;
	if (!(BANK_DEMAND >= low))
		BANK_DEMAND = low;
}
