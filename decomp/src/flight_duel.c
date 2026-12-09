/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* An air-to-air engagement between two flights of the campaign map. */

#include "ef_abi.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FLIGHT(index) (EF_U32(0x0019bb58u) + (uint32_t)(index) * 0xcau)
#define FLIGHT_CLASS 0x19u  /* byte, aircraft class */
#define FLIGHT_STATE 0x1au  /* byte, 0 when inactive */
#define FLIGHT_TYPE 0x1bu   /* byte */
#define FLIGHT_COUNT 0x4fu  /* byte, aircraft in the flight */
#define FLIGHT_Y 0x61u      /* doubles */
#define FLIGHT_X 0x69u
#define FLIGHT_ALTITUDE 0x71u

#define TYPE_NONE 0u
#define TYPE_FIGHTER 9u
#define TYPE_INTERCEPTOR 0xdu

/* The distance between the pair, left by the range test 0x16b0c. */
#define RANGE F32(0x00197df0u)
#define TO_GAME_UNITS F64(0x001817fbu) /* 1 / 2.4384 */
#define NETWORK_GAME EF_U8(0x00127da9u)

#define OBJECT_FLIGHT 0x28u   /* s16 */
#define OBJECT_ID 0x47u       /* word */
#define OBJECT_PAGE 0x1d4u    /* page index in the top byte */
#define OBJECT_WEAPONS 0x198u /* three bytes per page, weapon type in the third */

/* Lists of object ids whose losses are counted per list position. */
#define TALLY_IDS 0x001a52b0u
#define TALLY_LENGTHS 0x001a53b0u
#define TALLY_LISTS EF_S16(0x001a53c0u)
#define TALLY_LOSSES 0x0019b96cu

#define KIND_MISSILE 1u
#define MISSILE_SHOTS 25
#define KILL_OUTCOME 1
#define KILL_DAMAGE 100

static void tally_loss(ef_addr32 object)
{
	int16_t list;
	int16_t n;

	for (list = 0; list < TALLY_LISTS; list++)
		for (n = 0; n < EF_S16(TALLY_LENGTHS + (uint32_t)((int32_t)list * 2)); n++)
			if (EF_U16(TALLY_IDS + (uint32_t)((int32_t)list * 16) + (uint32_t)((int32_t)n * 2)) ==
			    EF_U16(object + OBJECT_ID))
				EF_U8(TALLY_LOSSES + (uint32_t)(int32_t)n)++;
}

/* Fire the best weapon of aircraft ID: spend its rounds and count the loss
 * of an armed fighter. Returns whether the shot scores a kill. */
static int fire(uint32_t kind, uint16_t id, uint16_t response, uint8_t *weapon)
{
	ef_addr32 object;
	ef_addr32 page;
	int32_t store;
	int kill;
	uint8_t type;

	object = lookup_filtered_indexed_object((int16_t)id);
	*weapon = tfx2_weapon_type_8ac64((int32_t)kind);
	kill = (uint16_t)roll_code_chance_bbf1c(*weapon) != 0u;
	count_down_slots_16d60(object, (uint8_t)kind,
	                       kind == KIND_MISSILE ? (int16_t)(response * MISSILE_SHOTS) : (int16_t)response);
	type = EF_U8(FLIGHT(EF_S16(object + OBJECT_FLIGHT)) + FLIGHT_TYPE);
	if (type != TYPE_FIGHTER && type != TYPE_NONE && type != TYPE_INTERCEPTOR)
		return kill;
	page = object + (uint32_t)((EF_S32(object + OBJECT_PAGE) >> 24) * 3);
	store = EF_S32(page + OBJECT_WEAPONS) >> 24;
	if (store == 2 || store == 3 || store == 4 || store == 5)
		tally_loss(object);
	return kill;
}

static int32_t game_units(double value)
{
	return (int32_t)truncate_9d72c(truncate_9d72c(value) * TO_GAME_UNITS);
}

/* Shoot down an aircraft of flight VICTIM with the weapon WEAPON of
 * aircraft ID. */
static void kill(uint32_t victim, uint16_t id, uint8_t weapon)
{
	int32_t x;
	int32_t z;
	int16_t lost;

	x = game_units(F64(FLIGHT(victim) + FLIGHT_X));
	(void)game_units(F64(FLIGHT(victim) + FLIGHT_ALTITUDE));
	z = game_units(F64(FLIGHT(victim) + FLIGHT_Y));
	lost = (int16_t)release_pending_item_172b4(victim);
	pack_runtime_position((int16_t)id, x, z, weapon);
	record_combat_result_10750(lost, KILL_OUTCOME, KILL_DAMAGE);
	if (NETWORK_GAME != 0u)
		send_packet_2b(lost, KILL_OUTCOME, KILL_DAMAGE);
}

/* 0x16e60, 1105 bytes. Resolve an engagement between flights A (EAX) and
 * B (EDX): inactive flights count as empty. When both have aircraft and
 * 0xbc0dc gives a response for their classes, each side whose best weapon
 * (0x16bac) reaches the range at 0x197df0 fires it (missiles use 25 times
 * the response in rounds) and may shoot down an aircraft of the other. */
void resolve_flight_duel_16e60(uint32_t a, uint32_t b)
{
	uint32_t kind;
	uint16_t id_a;
	uint16_t id_b;
	uint16_t response;
	uint8_t weapon_a;
	uint8_t weapon_b;
	int kill_a;
	int kill_b;

	kill_b = 0;
	kill_a = 0;
	if (EF_U8(FLIGHT(a) + FLIGHT_STATE) == 0u)
		EF_U8(FLIGHT(a) + FLIGHT_COUNT) = 0;
	if (EF_U8(FLIGHT(b) + FLIGHT_STATE) == 0u)
		EF_U8(FLIGHT(b) + FLIGHT_COUNT) = 0;
	if (EF_U8(FLIGHT(a) + FLIGHT_COUNT) == 0u || EF_U8(FLIGHT(b) + FLIGHT_COUNT) == 0u)
		return;
	response = (uint16_t)pick_response_bc0dc(EF_U8(FLIGHT(a) + FLIGHT_CLASS), EF_U8(FLIGHT(b) + FLIGHT_CLASS));
	if (response == 0u)
		return;

	if (pick_best_weapon_16bac((int32_t)a, (ef_addr32)(uintptr_t)&kind, (ef_addr32)(uintptr_t)&id_a) >= RANGE)
		kill_a = fire(kind, id_a, response, &weapon_a);
	if (pick_best_weapon_16bac((int32_t)b, (ef_addr32)(uintptr_t)&kind, (ef_addr32)(uintptr_t)&id_b) >= RANGE)
		kill_b = fire(kind, id_b, response, &weapon_b);

	if (kill_a)
		kill(b, id_a, weapon_a);
	if (kill_b)
		kill(a, id_b, weapon_b);
}
