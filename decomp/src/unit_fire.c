/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The weapon release of a computer-controlled unit. */

#include "ef_abi.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define UNIT_ID 0x16u      /* word */
#define UNIT_FLIGHT 0x28u  /* word */
#define UNIT_GROUP 0x47u   /* word */
#define UNIT_TYPE 0xe9u    /* byte */
#define UNIT_TARGET 0x146u /* word */
#define UNIT_LINK_MODE 0x12au
#define UNIT_STATIONS 0x19bu /* 3-byte stations, the first byte is the store kind */
#define STATION_SIZE 3u

#define CURRENT_TARGET EF_S16(0x001f71cau)
#define LINK_CHECKED EF_U16(0x00127dc4u)
#define TYPE_LINKED(type) EF_U8(0x00128636u + (uint32_t)(type) * 0xe5u)
#define TYPE_RANGE(type) EF_U32(0x0012863fu + (uint32_t)(type) * 0xe5u) /* kilometres */
#define LINK_AZIMUTH 0.5235987756
#define LINK_ELEVATION 1.0471975512

#define FLIGHTS EF_U32(0x0019bb58u)
#define FLIGHT_SIZE 0xcau
#define FLIGHT_KIND 0x19u   /* byte */
#define FLIGHT_TASK 0x1bu   /* byte */
#define FLIGHT_MISSION 0x1cu /* word */
#define TASK_NONE 0u
#define TASK_STRIKE 9u
#define TASK_ATTACK 0xdu
#define TASK_SEAD 7u

#define PLAYER_MISSION EF_U16(0x00125835u)
#define NETWORK_MODE EF_U8(0x00125839u)
#define GAME_MODE EF_U8(0x00125846u)
#define GAME_MODE_CAMPAIGN_MISSION 3u
#define HARD_TARGETS EF_U8(0x001357c8u)
#define SKILL EF_U8(0x001264e2u)

/* Per group the units to report, one row of 8 words per group. */
#define GROUP_COUNT EF_S16(0x001a53c0u)
#define GROUP_LENGTH(i) EF_S16(0x001a53b0u + (uint32_t)((int32_t)(i) * 2))
#define GROUP_UNIT(i, j) EF_U16(0x001a52b0u + (uint32_t)((int32_t)(i) * 16) + (uint32_t)((int32_t)(j) * 2))
#define BOMBS_DROPPED(j) EF_U8(0x0019b96cu + (uint32_t)(int32_t)(j))
#define MISSILES_FIRED(j) EF_U8(0x0019b966u + (uint32_t)(int32_t)(j))

#define TARGET_RANGE F64(0x001f7000u)  /* metres */
#define TARGET_BEARING F64(0x001f7018u) /* radians off the nose */
#define GUN_RANGE EF_S32(0x0012bd34u)   /* units of 2.4384 metres */

#define NO_SLOT 0x13u
#define FIRE_RANGE 3000.0
#define GUN_CONE_EASY 0.01745329252
#define GUN_CONE_HARD 0.03490658504
#define SKILL_HARD 4u

#define STORE_BOMB 2
#define STORE_RETARDED 3
#define STORE_GUIDED 4
#define STORE_ROCKETS 5
#define STORE_ANTI_RADAR 8

#define EVENT_GUIDED 0x24u
#define EVENT_RETARDED 0x25u
#define EVENT_GUN 0x26u

static int8_t store_kind(ef_addr32 unit, uint8_t slot)
{
	return (int8_t)EF_U8(unit + (uint32_t)slot * STATION_SIZE + UNIT_STATIONS);
}

static void count_releases(ef_addr32 unit, uint32_t counters)
{
	int16_t i;
	int16_t j;

	for (i = 0; i < GROUP_COUNT; i++)
		for (j = 0; j < GROUP_LENGTH(i); j++)
			if (GROUP_UNIT(i, j) == EF_U16(unit + UNIT_GROUP))
				EF_U8(counters + (uint32_t)(int32_t)j)++;
}

static int reports_releases(void)
{
	return NETWORK_MODE == 1u && HARD_TARGETS == 0u;
}

/* 0x294ec, 1025 bytes. Let unit INDEX (AX) fire at its target: note when
 * the player's target is within the link cone of its type, release the
 * store of the slot 0x293b0 picks, raise the events of guided and retarded
 * stores, count bombs and anti-radar missiles of the player's campaign
 * mission, and fall back to the gun when the store may not fire yet but
 * the target is within 3000 metres, near the nose and in gun range. */
void fire_unit_weapons_294ec(int16_t index)
{
	ef_addr32 unit;
	ef_addr32 target;
	ef_addr32 flight;
	uint8_t slot;
	uint8_t task;
	int8_t kind;
	double cone;

	unit = lookup_filtered_indexed_object(index);
	if (unit == 0u)
		return;
	target = lookup_filtered_indexed_object(EF_S16(unit + UNIT_TARGET));
	if (target == 0u)
		return;

	if (CURRENT_TARGET >= 0 && EF_U16(unit + UNIT_TARGET) == (uint16_t)CURRENT_TARGET &&
	    TYPE_LINKED(EF_U8(unit + UNIT_TYPE)) != 0u &&
	    check_unit_link_candidate_73210(EF_S16(unit + UNIT_ID), CURRENT_TARGET,
	                                    (double)(int32_t)(TYPE_RANGE(EF_U8(unit + UNIT_TYPE)) * 1000u), 0.0, 0.0,
	                                    LINK_AZIMUTH, LINK_ELEVATION, EF_U8(unit + UNIT_LINK_MODE)) != 0u)
		LINK_CHECKED = 1u;

	slot = (uint8_t)pick_weapon_slot_293b0((uint32_t)(int32_t)index);
	if (slot < NO_SLOT) {
		if (should_fire_weapon_28ed8((uint8_t)store_kind(unit, slot)) == 0u) {
			if (0.0 >= TARGET_RANGE || TARGET_RANGE >= FIRE_RANGE)
				return;
			slot = NO_SLOT;
		} else {
			fire_object_slot_2a1fc(index, slot, target);
			if (store_kind(unit, slot) == STORE_GUIDED)
				draw_object_entries_46168((uint32_t)(int32_t)index, EVENT_GUIDED, 0u, 0u, 0u);
			if (store_kind(unit, slot) == STORE_RETARDED)
				draw_object_entries_46168((uint32_t)(int32_t)index, EVENT_RETARDED, 0u, 0u, 0u);
			flight = FLIGHTS + (uint32_t)(EF_S16(unit + UNIT_FLIGHT) * (int32_t)FLIGHT_SIZE);
			if (PLAYER_MISSION == EF_U16(flight + FLIGHT_MISSION) && GAME_MODE == GAME_MODE_CAMPAIGN_MISSION) {
				task = EF_U8(flight + FLIGHT_TASK);
				kind = store_kind(unit, slot);
				if ((task == TASK_STRIKE || task == TASK_NONE || task == TASK_ATTACK) &&
				    (kind == STORE_BOMB || kind == STORE_RETARDED || kind == STORE_GUIDED || kind == STORE_ROCKETS)) {
					count_releases(unit, 0x0019b96cu);
					if (reports_releases())
						send_object_code_4b(EF_S16(unit + UNIT_GROUP));
				}
				if (EF_U8(FLIGHTS + (uint32_t)(EF_S16(unit + UNIT_FLIGHT) * (int32_t)FLIGHT_SIZE) + FLIGHT_TASK) ==
				        TASK_SEAD &&
				    store_kind(unit, slot) == STORE_ANTI_RADAR) {
					count_releases(unit, 0x0019b966u);
					if (reports_releases())
						send_object_code_4c(EF_S16(unit + UNIT_GROUP));
				}
			}
		}
	}

	if (slot != NO_SLOT)
		return;
	cone = SKILL < SKILL_HARD ? GUN_CONE_EASY : GUN_CONE_HARD;
	if (abs_double_b427c(TARGET_BEARING) >= cone)
		return;
	if (object_kind_is_eligible(
		    EF_U8(FLIGHTS + (uint32_t)(EF_S16(unit + UNIT_FLIGHT) * (int32_t)FLIGHT_SIZE) + FLIGHT_KIND)) == 0u)
		return;
	if (!((double)GUN_RANGE * 2.4384 >= TARGET_RANGE))
		return;
	fire_object_slot_2a1fc(index, NO_SLOT, 0u);
	draw_object_entries_46168((uint32_t)(int32_t)index, EVENT_GUN, 0u, 0u, 0u);
}
