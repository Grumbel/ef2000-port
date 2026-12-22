/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The per-frame update of one unit: its death timer, the end of a dying
 * unit and the follow-ups of changed unit flags. */

#include "ef_abi.h"
#include "ef_mem.h"

#define FRAME_STEP EF_U16(0x00127d92u)
#define NETWORK_HOST EF_U8(0x00127da8u)
#define NETWORK_GAME EF_U8(0x00127da9u)
#define LOCAL_SIDE EF_U8(0x001a666bu)
#define CURRENT_INDEX EF_S16(0x001f71cau)
#define FLIGHTS EF_U32(0x0019bb58u)
#define FLIGHT_SIZE 0xcau
#define FLIGHT_ACTIVE 0x20u /* byte */
#define FLIGHT_COUNT 0x4fu  /* byte, members in the slots */
#define FLIGHT_SLOTS 0x50u  /* words, unit index or 0xff */
#define NO_UNIT 0xffu

/* The mission end sequence. */
#define CAMPAIGN_ENDED EF_U8(0x00132ac2u)
#define GAME_MODE EF_U8(0x00125846u)
#define GAME_MODE_CAMPAIGN 1u
#define PILOT_NAME 0x00125828u
#define DEFAULT_PILOT 0x0018a8e8u
#define MISSION_STEP EF_U8(0x00196fe8u)
#define MISSION_PHASE EF_U8(0x00196fe9u)
#define MISSION_PHASE_END 5u
#define MISSION_OVER EF_U16(0x00126516u)
#define MENU_DONE EF_U16(0x00126518u)
#define HARD_TARGETS EF_U8(0x001357c8u)
#define SCENE_ALL 0xff

/* Runtime control words marking the phases of the update. */
#define PHASE_FLAGS 0x7d0u
#define PHASE_TARGETS 0x834u
#define PHASE_DONE 0x898u

#define UNIT_X 0x00u
#define UNIT_Y 0x04u
#define UNIT_Z 0x08u
#define UNIT_ID 0x16u      /* word */
#define UNIT_SIDE 0x18u    /* word, 0xff for neutral and 0xfe for none */
#define UNIT_TIMER 0x22u   /* word, frames left of the death sequence */
#define UNIT_FLAGS 0x24u   /* word */
#define UNIT_FLAGS2 0x26u  /* word */
#define UNIT_FLIGHT 0x28u  /* word */
#define UNIT_SLOT 0x2au    /* byte, slot in the flight */
#define UNIT_WEAPON 0x16cu /* byte */
#define UNIT_TARGET 0x146u /* word */
#define UNIT_BURNS 0x187u  /* byte, explosions left */
#define UNIT_FROZEN 0x18du /* byte */
#define UNIT_ALERT 0x1d5u  /* word */

#define FLAG_DAMAGED 0x02u
#define FLAG_DYING 0x04u
#define FLAG_DEAD 0x08u
#define FLAG_RETIRE 0x10u
#define FLAGS2_HOSTILE 0x20u
#define SIDE_NEUTRAL 0xff
#define SIDE_NONE 0xfe
#define WEAPON_GUN 0x0cu
#define ALERT_FRAMES 10u
#define FIRE_ALERT 0x13u


static int is_local_or_neutral(ef_addr32 unit)
{
	return EF_U16(unit + UNIT_SIDE) == LOCAL_SIDE || EF_S16(unit + UNIT_SIDE) == SIDE_NEUTRAL;
}

static int bit(ef_addr32 unit, uint32_t field, unsigned n)
{
	return (EF_U16(unit + field) >> n) & 1u;
}

/* Count down a burning wreck: random explosions until its burns run out. */
static void burn_down(int16_t index, ef_addr32 unit)
{
	int16_t step;
	int16_t timer = EF_S16(unit + UNIT_TIMER);

	if (timer <= 0) {
		EF_U16(unit + UNIT_TIMER) = 0;
		return;
	}
	step = (int32_t)FRAME_STEP > timer ? timer : (int16_t)FRAME_STEP;
	EF_U16(unit + UNIT_TIMER) = (uint16_t)(EF_S16(unit + UNIT_TIMER) - step);
	if (object_uses_secondary_grid(index) != 0u)
		return;
	if ((EF_U8(unit + UNIT_FLAGS) & FLAG_DYING) != 0u || (EF_U8(unit + UNIT_FLAGS) & FLAG_DAMAGED) == 0u)
		return;
	if (EF_U8(unit + UNIT_FROZEN) != 0u || EF_U8(unit + UNIT_BURNS) == 0u)
		return;
	if (!is_local_or_neutral(unit) || EF_S16(unit + UNIT_TIMER) > 0)
		return;
	if ((int32_t)(uint16_t)half_word_9c960() % 8 != 0)
		place_map_entry_90ac4(index, EF_S32(unit + UNIT_X), EF_S32(unit + UNIT_Y), EF_S32(unit + UNIT_Z));
	if (--EF_U8(unit + UNIT_BURNS) != 0u)
		EF_U16(unit + UNIT_TIMER) = (uint16_t)((int32_t)(uint16_t)half_word_9c960() % 40 + 5);
	else
		EF_U16(unit + UNIT_TIMER) = 0;
}

/* The player's aircraft is gone: end the mission. */
static void end_player_mission(void)
{
	if (NETWORK_GAME != 0u) {
		configure_scene_feature(SCENE_ALL);
		MISSION_PHASE = MISSION_PHASE_END;
		MISSION_OVER = 1u;
		MISSION_STEP = 0;
		start_mission_step_1b70();
		return;
	}
	if (CAMPAIGN_ENDED != 0u)
		return;
	if (GAME_MODE == GAME_MODE_CAMPAIGN && guest_strcmp(PILOT_NAME, DEFAULT_PILOT) != 0) {
		MISSION_OVER = 1u;
		MENU_DONE = 1u;
		return;
	}
	MISSION_PHASE = MISSION_PHASE_END;
	MISSION_STEP = 0;
	start_mission_step_1b70();
	if (MENU_DONE == 0u)
		run_flight_menu_19a80();
	MISSION_OVER = 1u;
}

/* A dying unit whose timer ran out becomes dead and leaves its flight. */
static void finish_dying(int16_t index, ef_addr32 unit)
{
	ef_addr32 slot;
	int16_t flight;

	retire_entries_46128(unit);
	EF_U8(unit + UNIT_FLAGS) = (uint8_t)((EF_U8(unit + UNIT_FLAGS) | FLAG_DEAD) & ~FLAG_DYING);
	transition_indexed_object_state(index, 0u);
	if (is_local_or_neutral(unit) || NETWORK_GAME == 0u) {
		flight = EF_S16(unit + UNIT_FLIGHT);
		slot = FLIGHTS + (uint32_t)(flight * (int32_t)FLIGHT_SIZE) + (uint32_t)EF_U8(unit + UNIT_SLOT) * 2u;
		if ((int32_t)EF_U16(slot + FLIGHT_SLOTS) == (int32_t)index) {
			EF_U16(slot + FLIGHT_SLOTS) = NO_UNIT;
			EF_U8(FLIGHTS + (uint32_t)(EF_S16(unit + UNIT_FLIGHT) * (int32_t)FLIGHT_SIZE) + FLIGHT_COUNT)--;
			compact_slot_list_2b708((uint32_t)(int32_t)EF_S16(unit + UNIT_FLIGHT));
			if (NETWORK_GAME != 0u)
				send_two_word_packet_4f((uint16_t)EF_S16(unit + UNIT_FLIGHT), EF_U16(unit + UNIT_ID));
		}
		if (NETWORK_GAME != 0u)
			send_unit_state_548e0(index);
	}
	if (index == CURRENT_INDEX)
		end_player_mission();
}

/* 0x8d59c, 1283 bytes. The per-frame update of unit INDEX (AX): burn down
 * a wreck, end a dying unit (on the network host by restarting or retiring
 * it), raise the alert of a hostile network unit, track the target of an
 * armed unit and run the follow-up of every flag whose shadow bit changed.
 * The flag-returning note was wrong. */
void update_unit_frame_8d59c(int16_t index)
{
	ef_addr32 unit;
	uint8_t weapon;

	unit = lookup_filtered_indexed_object(index);
	if (unit == 0u)
		return;
	burn_down(index, unit);

	if (NETWORK_HOST != 0u) {
		if (EF_U16(unit + UNIT_TIMER) == 0u && (EF_U8(unit + UNIT_FLAGS) & FLAG_DYING) != 0u) {
			restart_object_8d11c(index);
			return;
		}
		if ((EF_U8(unit + UNIT_FLAGS) & FLAG_DYING) == 0u && (EF_U8(unit + UNIT_FLAGS) & FLAG_RETIRE) != 0u) {
			retire_unit_8d330(index);
			return;
		}
	} else if (EF_U16(unit + UNIT_TIMER) == 0u && (EF_U8(unit + UNIT_FLAGS) & FLAG_DYING) != 0u) {
		finish_dying(index, unit);
	}

	store_runtime_control_word(PHASE_FLAGS);
	if (NETWORK_GAME != 0u && (EF_U8(unit + UNIT_FLAGS2) & FLAGS2_HOSTILE) != 0u &&
	    EF_U16(unit + UNIT_SIDE) != LOCAL_SIDE && EF_S16(unit + UNIT_SIDE) != SIDE_NEUTRAL &&
	    (HARD_TARGETS == 0u || EF_S16(unit + UNIT_SIDE) != SIDE_NONE)) {
		if (EF_U16(unit + UNIT_ALERT) == 0u)
			EF_U16(unit + UNIT_ALERT) = ALERT_FRAMES;
		fire_object_slot_2a1fc(index, FIRE_ALERT, 0u);
	}

	if ((EF_U8(unit + UNIT_FLAGS) & FLAG_DEAD) != 0u)
		return;
	if (EF_U8(FLIGHTS + (uint32_t)(EF_S16(unit + UNIT_FLIGHT) * (int32_t)FLIGHT_SIZE) + FLIGHT_ACTIVE) == 0u)
		return;
	weapon = EF_U8(unit + UNIT_WEAPON);
	if (weapon != 0u && weapon != WEAPON_GUN && index != CURRENT_INDEX &&
	    ((EF_S16(unit + UNIT_SIDE) == SIDE_NEUTRAL && (EF_U8(unit + UNIT_FLAGS) & FLAG_DYING) == 0u) ||
	     EF_U16(unit + UNIT_SIDE) == LOCAL_SIDE))
		step_ai_flight_6b6c8(index);
	if (index == CURRENT_INDEX)
		sync_selected_view_state_6b608();
	if (EF_U8(unit + UNIT_WEAPON) != 0u)
		propagate_target_record_242b8((uint32_t)(int32_t)index, (uint32_t)(int32_t)EF_S16(unit + UNIT_TARGET));

	store_runtime_control_word(PHASE_TARGETS);
	if (bit(unit, UNIT_FLAGS, 5) != bit(unit, UNIT_FLAGS, 0))
		toggle_flag_8dc40(index);
	if (bit(unit, UNIT_FLAGS, 7) != bit(unit, UNIT_FLAGS, 6))
		toggle_flag_8db20(index);
	if (bit(unit, UNIT_FLAGS, 11) != bit(unit, UNIT_FLAGS, 10))
		toggle_flag_8db80(index);
	if (bit(unit, UNIT_FLAGS, 9) != bit(unit, UNIT_FLAGS, 8))
		toggle_flag_8dbe0(index);
	if (bit(unit, UNIT_FLAGS, 14) != bit(unit, UNIT_FLAGS, 12))
		toggle_flag_8dc94(index);
	if (bit(unit, UNIT_FLAGS2, 0) != bit(unit, UNIT_FLAGS, 15))
		toggle_flag_8dcf4(index);
	if (bit(unit, UNIT_FLAGS2, 3) != bit(unit, UNIT_FLAGS2, 2))
		toggle_flag_8daa0(index);
	store_runtime_control_word(PHASE_DONE);
}
