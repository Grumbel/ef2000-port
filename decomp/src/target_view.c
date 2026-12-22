/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Player state 2 of the per-frame player update (player_state.c): the
 * view follows the player's target. The camera mode byte selects how the
 * target is framed; without a target only mode 8 keeps this state, every
 * other mode falls back to the state 1 handler 0x6e59c. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define PLAYER_UNIT        g_current_object                            /* 0x1f71bc */
#define PLAYER_SLOT        ((int16_t)EF_U16(0x001f71c8u))
#define PLAYER_TARGET_UNIT EF_U32(0x001f71c0u)

#define UNIT_TARGET        0x146u /* int16 object index, 0xff none */
#define UNIT_CAMERA_MODE   0x16du /* byte */

#define NO_TARGET          0xffu
#define MODE_WITHOUT_TARGET 8u

/* 0x6f15c  size 0x15d  Update the view of player state 2. */
void update_target_view_6f15c(void)
{
	ef_addr32 unit = PLAYER_UNIT;
	uint8_t mode = EF_U8(unit + UNIT_CAMERA_MODE);

	if (EF_U16(unit + UNIT_TARGET) == NO_TARGET && mode != MODE_WITHOUT_TARGET) {
		update_chase_grid_view_6e59c();
		return;
	}

	switch (mode) {
	case 0:
		focus_camera_on_unit_24c40((uint32_t)(int32_t)(int16_t)EF_U16(unit + UNIT_TARGET));
		break;
	case 1:
		select_view_object_24e58((uint32_t)(int32_t)(int16_t)EF_U16(unit + UNIT_TARGET));
		check_contact_254e4();
		break;
	case 2:
		update_steering_24f08();
		check_contact_254e4();
		break;
	case 3:
		camera_follow_target_255f0();
		break;
	case 4:
		run_break_stage_257d0(1);
		break;
	case 5:
		run_break_stage_257d0(0);
		break;
	case 6:
		run_attack_stage_25c98(1);
		break;
	case 7:
		run_attack_stage_25c98(0);
		break;
	case 8:
		update_target_2631c(PLAYER_TARGET_UNIT);
		break;
	}
	update_object_mode_239ac();
	fire_unit_weapons_294ec(PLAYER_SLOT);
}
