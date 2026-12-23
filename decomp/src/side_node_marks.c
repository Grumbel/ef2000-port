/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* A side that is not at war yet joins it when it is attacked: every combat
 * result (0x36 bytes each) against one of its units or target areas turns
 * its stance to attack and may make the attacker's side its enemy. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Combat results, 0x36 bytes each. */
#define RECORD_SIZE      0x36
#define RECORD_KIND      0x10u  /* word */
#define RECORD_AREA      0x12u  /* int16 index of the target area hit, kind 3 */
#define RECORD_VICTIM    0x1au  /* int16 number of the unit hit, kinds 0..2 */
#define RECORD_WORD_A    0x30u  /* int16, -1 unused */
#define RECORD_WORD_B    0x32u  /* int16, -1 unused */
#define RECORD_ATTACKER  0x34u  /* int16 number of the attacking unit, -1 unused */
#define RECORD_UNUSED    (-1)

#define KIND_LAST_UNIT   2
#define KIND_AREA        3

static int16_t record_word(ef_addr32 record, uint32_t offset)
{
	return (int16_t)EF_U16(record + offset);
}

/* Whether SIDE makes the side OTHER its enemy when attacked by it. The
 * Baltic states and Denmark never do. */
static int side_strikes_back(uint8_t side, uint8_t other)
{
	switch (side) {
	case EF_SIDE_NATO:
		return other != EF_SIDE_SWEDISH && other != EF_SIDE_FINNISH;
	case EF_SIDE_RUSSIAN:
		return other != EF_SIDE_FINNISH;
	case EF_SIDE_SWEDISH:
		return other != EF_SIDE_NATO && other != EF_SIDE_FINNISH;
	case EF_SIDE_FINNISH:
		return other != EF_SIDE_NATO && other != EF_SIDE_RUSSIAN && other != EF_SIDE_SWEDISH;
	default:
		return 0;
	}
}

/* 0xcb800, 385 bytes. Go through the COUNT combat results at RECORDS for each
 * side of the list SIDES that is not at war yet. The units are looked up in
 * the list MOBILES, the areas in the list AREAS. */
void turn_attacked_sides_hostile(ef_addr32 sides, ef_addr32 mobiles, ef_addr32 areas,
		ef_addr32 records, int32_t count)
{
	ef_addr32 node;
	/* Not reset per record or side: a record whose victim cannot be
	 * checked keeps the previous verdict, as in the original. */
	int same_side = 0;

	for (node = EF_U32(sides); node != 0; node = EF_SIDE(node)->next) {
		ef_campaign_side *side = EF_SIDE(node);
		int16_t i;

		if (side->stance == EF_STANCE_ATTACK)
			continue;
		for (i = 0; i < count; i++) {
			ef_addr32 record = records + (uint32_t)((int32_t)i * RECORD_SIZE);
			ef_addr32 attacker;
			uint16_t kind;

			if (record_word(record, RECORD_WORD_A) == RECORD_UNUSED
					|| record_word(record, RECORD_WORD_B) == RECORD_UNUSED
					|| record_word(record, RECORD_ATTACKER) == RECORD_UNUSED)
				continue;
			attacker = find_node_by_word_cb5f8((uint16_t)record_word(record, RECORD_ATTACKER), mobiles);
			kind = EF_U16(record + RECORD_KIND);
			if (kind <= KIND_LAST_UNIT) {
				ef_addr32 victim = find_node_by_word_cb5f8((uint16_t)record_word(record, RECORD_VICTIM), mobiles);

				if (victim != 0)
					same_side = EF_MOBILE(victim)->side == side->side;
			} else if (kind == KIND_AREA) {
				ef_addr32 area = list_nth(areas, (uint32_t)(int32_t)record_word(record, RECORD_AREA));

				same_side = EF_AREA(area)->side == side->side;
			}
			if (attacker == 0 || !same_side)
				continue;
			side->stance = EF_STANCE_ATTACK;
			if (side_strikes_back(side->side, EF_MOBILE(attacker)->side)) {
				EF_U8(side->relation_timers + EF_MOBILE(attacker)->side) = 1;
				EF_U8(side->relations + EF_MOBILE(attacker)->side) = (uint8_t)EF_RELATION_ENEMY;
			}
		}
	}
}
