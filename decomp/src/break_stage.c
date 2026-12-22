/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The staged break-away of the current object from its target. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_INDEX EF_S16(0x001f71c8u) /* index of the current object */
#define RANGE EF_F64(0x001f70a0u)         /* range to the target */
#define HEADING EF_F64(0x001f70f8u)
#define HEIGHT EF_F64(0x001f7088u)
#define SAVED_SLOT 0x0019b2d0u   /* word */
#define SELECTED_CELL 0x0019bb5eu /* word */

/* Object record fields. */
#define OBJECT_GRID_CELL 0x28u
#define OBJECT_TARGET 0x43u
#define OBJECT_POSITION 0x49u
#define OBJECT_LEADER 0x146u
#define OBJECT_CLOSING 0x150u /* double */
#define OBJECT_SLOT 0x158u
#define OBJECT_DAMAGE 0x15au  /* double */
#define OBJECT_HEADING 0x162u /* double */
#define OBJECT_STAGE 0x16eu

static uint16_t grid_key(ef_addr32 object)
{
	return EF_U16(g_world_grid_base + 0xcau * (uint32_t)(int32_t)EF_S16(object + OBJECT_GRID_CELL) + 0x15u);
}

static void raise_event(int16_t event)
{
	dispatch_indexed_object_event(CURRENT_INDEX, event, 0, 0, 0);
}

/* Event EVENT for the object in the selected cell only. */
static void raise_selected_event(int16_t event)
{
	if (EF_U16(SELECTED_CELL) == EF_U16(g_current_object + OBJECT_GRID_CELL))
		raise_event(event);
}

/* Turn the kept heading by 3/4 pi to the SIDE and keep the height 200
 * below 0x1284d4. */
static void turn_away(uint8_t side)
{
	double limit;

	HEADING = EF_F64(g_current_object + OBJECT_HEADING);
	if (side == 1u)
		HEADING += 2.3561944902;
	if (side == 0u)
		HEADING += -2.3561944902;
	EF_U32(0x001f7088u) = EF_U32(0x001f7030u);
	EF_U32(0x001f708cu) = EF_U32(0x001f7034u);
	limit = g_pursuit_ground_height + -200.0;
	if (HEIGHT > limit)
		HEIGHT = limit;
}

/* 0x257d0, 1207 bytes. Advance the current object's break-away from its
 * target (+0x43) by stage (+0x16e); SIDE (AL) picks the direction. Stage 1
 * announces the break when the target is the selected object (event 0x1c
 * for side 1, else 0x1d) and drops the mode (0x2546c) when the leader is
 * gone or shares the grid key without 0x6aeb4. Stage 2 views the leader,
 * sets the camera distance and keeps the heading; it advances on a closing
 * rate above 0.18 (twice above 0.75, once on a relation). Stage 3 eases the
 * view weight, turns away, starts the camera and syncs the slot on a
 * relation; otherwise it drops the mode once the heading is within 0.35 of
 * 0x1f7130 (event 0x20 in the selected cell). Damage above 0.5 saves the
 * slot and moves on (with event 0x21, or 0x20 and a dropped mode without a
 * relation). Stage 4 restores the slot, turns away again and drops the mode
 * without a relation. */
void run_break_stage_257d0(uint8_t side)
{
	double shake;

	register_view_target_2479c(CURRENT_INDEX, EF_S16(g_current_object + OBJECT_LEADER), 0u);
	switch (EF_U8(g_current_object + OBJECT_STAGE)) {
	case 1: {
		ef_addr32 leader;

		if ((uint16_t)g_watched_unit == EF_U16(g_current_object + OBJECT_TARGET))
			raise_event(side == 1u ? 0x1c : 0x1d);
		leader = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_LEADER));
		if (leader == 0u && choose_fighter_target_6aeb4(CURRENT_INDEX) == 0u)
			update_current_mode_2546c();
		if (leader != 0u && grid_key(leader) == grid_key(g_current_object) && choose_fighter_target_6aeb4(CURRENT_INDEX) == 0u)
			update_current_mode_2546c();
		EF_U8(g_current_object + OBJECT_STAGE)++;
		break;
	}
	case 2:
		select_view_object_24e58((uint32_t)(int32_t)EF_S16(g_current_object + OBJECT_LEADER));
		g_chase_distance = (RANGE * 12.0 * 1e-05 + 0.995) * EF_F64(0x001f6fe0u);
		EF_U32(g_current_object + OBJECT_HEADING) = EF_U32(0x001f70f8u);
		EF_U32(g_current_object + OBJECT_HEADING + 4u) = EF_U32(0x001f70fcu);
		if (!(EF_F64(g_current_object + OBJECT_CLOSING) > 0.18))
			break;
		if (check_current_object_relation() != 0u)
			EF_U8(g_current_object + OBJECT_STAGE)++;
		if (EF_F64(g_current_object + OBJECT_CLOSING) > 0.75)
			EF_U8(g_current_object + OBJECT_STAGE)++;
		break;
	case 3:
		g_pursuit_skill_weight =
		    guest_fn_dcb96_x(-distance_2d_b415c(g_current_object + OBJECT_POSITION, 0x001f7020u) * 0.0025);
		turn_away(side);
		shake = EF_F64(0x001f7058u) * 3.0 + g_pursuit_relative_turn + 1.0;
		g_chase_shake = shake;
		if (0.0 > g_chase_shake)
			g_chase_shake = 3.0;
		update_camera_pitch_6ebe0(2.5, 1.3, 0.0, 0.0, RANGE);
		guest_fn_24f24_x();
		if (check_current_object_relation() != 0u) {
			sync_current_object_slot();
		} else if (!(abs_double_b427c(g_chase_heading_reference - HEADING) >= 0.3490658504)) {
			raise_selected_event(0x20);
			update_current_mode_2546c();
		}
		if (!(EF_F64(g_current_object + OBJECT_DAMAGE) > 0.5))
			break;
		EF_U16(SAVED_SLOT) = EF_U16(g_current_object + OBJECT_SLOT);
		if (check_current_object_relation() == 0u) {
			raise_selected_event(0x20);
			update_current_mode_2546c();
		} else {
			raise_selected_event(0x21);
		}
		EF_U8(g_current_object + OBJECT_STAGE)++;
		break;
	case 4:
		EF_U16(g_current_object + OBJECT_SLOT) = EF_U16(SAVED_SLOT);
		sync_current_object_slot();
		turn_away(side);
		g_chase_shake = 1.0;
		update_camera_pitch_6ebe0(2.5, 1.3, 0.0, 0.0, RANGE);
		guest_fn_24f24_x();
		if (check_current_object_relation() == 0u)
			update_current_mode_2546c();
		break;
	}
}
