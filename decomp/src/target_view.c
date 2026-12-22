/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* State 2 of an AI aircraft (player_state.c), air combat: the stage byte
 * selects how the target is fought. Without a target only stage 8 keeps
 * this state, every other stage flies to the waypoint (0x6e59c). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define CURRENT_UNIT        g_current_object                            /* 0x1f71bc */
#define CURRENT_INDEX        ((int16_t)EF_U16(0x001f71c8u))

#define UNIT_TARGET        0x146u /* int16 object index, 0xff none */
#define UNIT_COMBAT_STAGE  0x16du /* byte */

#define NO_TARGET          0xffu
#define STAGE_WITHOUT_TARGET 8u

/* 0x6f15c, 349 bytes. Run the air combat stage of the current aircraft. */
void run_air_combat_6f15c(void)
{
	ef_addr32 unit = CURRENT_UNIT;
	uint8_t mode = EF_U8(unit + UNIT_COMBAT_STAGE);

	if (EF_U16(unit + UNIT_TARGET) == NO_TARGET && mode != STAGE_WITHOUT_TARGET) {
		fly_to_waypoint_6e59c();
		return;
	}

	switch (mode) {
	case 0:
		steer_to_unit_24c40((uint32_t)(int32_t)(int16_t)EF_U16(unit + UNIT_TARGET));
		break;
	case 1:
		pursue_object_24e58((uint32_t)(int32_t)(int16_t)EF_U16(unit + UNIT_TARGET));
		check_contact_254e4();
		break;
	case 2:
		update_steering_24f08();
		check_contact_254e4();
		break;
	case 3:
		evade_target_255f0();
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
		update_target_2631c(g_current_object_target);
		break;
	}
	update_object_mode_239ac();
	fire_unit_weapons_294ec(CURRENT_INDEX);
}
