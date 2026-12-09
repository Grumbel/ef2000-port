/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Collision tests for the weapon rounds in flight. */

#include "ef_abi.h"
#include "ef_mem.h"

/* Rounds form a list linked through +0x34 from the head record at *0x20f160
 * up to the sentinel *0x20f164. */
#define ROUND_HEAD EF_U32(0x0020f160u)
#define ROUND_END EF_U32(0x0020f164u)

#define ROUND_X 0x00u /* 24.8 fixed point position */
#define ROUND_Y 0x04u
#define ROUND_Z 0x08u
#define ROUND_TYPE 0x18u /* byte, weapon type */
#define ROUND_LAST_X 0x1au /* position of the previous frame */
#define ROUND_LAST_Y 0x1eu
#define ROUND_LAST_Z 0x22u
#define ROUND_NEXT 0x34u
#define ROUND_DONE 0x42u  /* byte, set once the round hit something */
#define ROUND_OWNER 0x4bu /* the firing object */
#define ROUND_SIDE 0x50u  /* byte */
#define ROUND_FLAGS 0x67u /* byte */
#define ROUND_FLAG_REMOTE 0x01u
#define ROUND_FLAG_NO_HITS 0x02u

#define OWNER_HEADING 0x14u /* word in the high half */

#define TYPE_FLARE 0x1fu
#define TYPE_CHAFF 0x20u

#define WEAPON_GUIDANCE(type) EF_U8(0x0012bc97u + (uint32_t)(type) * 0x91u)
#define GUIDANCE_NONE 4u

#define LOCAL_SIDE EF_U8(0x001a666bu)
#define UNGUIDED_HIT EF_U8(0x00197c2fu)
#define NETWORK_GAME EF_U8(0x00127da9u)
#define IMPACT_CURSOR EF_U16(0x001a6634u)

/* The ground, or the deck of the carrier when one is in play. */
#define GROUND_HEIGHT EF_U16(0x001a35fau)
#define CARRIER_ACTIVE EF_U16(0x00425bc8u)
#define CARRIER_HEIGHT EF_U16(0x00425bc2u)
#define CARRIER_BASE EF_S16(0x00425baau)
#define CARRIER_DECK EF_S16(0x00425bd0u)
#define VIEW_Y EF_S32(0x001a5bf0u)

/* The terrain line query in progress. */
#define QUERY_FROM_X 0x00420910u
#define QUERY_FROM_Y 0x00420904u
#define QUERY_FROM_Z 0x00420918u
#define QUERY_TO_X 0x00420914u
#define QUERY_TO_Y 0x00420908u
#define QUERY_TO_Z 0x0042091cu
#define QUERY_WORDS 0x00420930u /* from x, y, z, to x, y, z as words */

/* Where the ground hit of the marker line lies. */
#define HIT_X EF_U32(0x001f8eb0u)
#define HIT_Y EF_U32(0x001f8eacu)
#define HIT_Z EF_U32(0x001f8ea8u)

/* Hit kinds passed to the effects. */
#define HIT_OBJECT 1
#define HIT_GROUND 2
#define HIT_SURFACE 3

#define POS(round, field) (EF_S32((round) + (field)) >> 8)

static void set_query(ef_addr32 round)
{
	EF_U32(QUERY_FROM_X) = (uint32_t)POS(round, ROUND_LAST_X);
	EF_U32(QUERY_FROM_Y) = (uint32_t)POS(round, ROUND_LAST_Y);
	EF_U32(QUERY_FROM_Z) = (uint32_t)POS(round, ROUND_LAST_Z);
	EF_U32(QUERY_TO_X) = (uint32_t)POS(round, ROUND_X);
	EF_U32(QUERY_TO_Y) = (uint32_t)POS(round, ROUND_Y);
	EF_U32(QUERY_TO_Z) = (uint32_t)POS(round, ROUND_Z);
	EF_U16(QUERY_WORDS) = (uint16_t)EF_U32(QUERY_FROM_X);
	EF_U16(QUERY_WORDS + 2u) = (uint16_t)EF_U32(QUERY_FROM_Y);
	EF_U16(QUERY_WORDS + 4u) = (uint16_t)EF_U32(QUERY_FROM_Z);
	EF_U16(QUERY_WORDS + 6u) = (uint16_t)EF_U32(QUERY_TO_X);
	EF_U16(QUERY_WORDS + 8u) = (uint16_t)EF_U32(QUERY_TO_Y);
	EF_U16(QUERY_WORDS + 10u) = (uint16_t)EF_U32(QUERY_TO_Z);
}

static int16_t owner_heading(ef_addr32 round)
{
	return (int16_t)(EF_S32(EF_U32(round + ROUND_OWNER) + OWNER_HEADING) >> 16);
}

static void move_to_marker_hit(ef_addr32 round)
{
	if (draw_marker_line_7b7d8() != 0u) {
		EF_U32(round + ROUND_X) = HIT_X << 8;
		EF_U32(round + ROUND_Y) = HIT_Y << 8;
		EF_U32(round + ROUND_Z) = HIT_Z << 8;
	}
}

/* 0x888cc, 903 bytes. Test every live round of the local side (flares and
 * chaff excepted) for a hit this frame: against objects (0x8bde8, 0x910f4),
 * the ground or carrier deck (0x7ae88, which also reports the impact over
 * the network), the marker line or, once the round is above height 0, the
 * marker hit point. A hit marks the round done and fires its effects with
 * the kind of the most recent hit (which carries over from round to round);
 * in a network game the round is also sent unless it came from there. */
void update_round_impacts_888cc(void)
{
	ef_addr32 round;
	int32_t height;
	int32_t deck;
	int16_t hit;
	uint8_t kind;
	uint8_t target;
	uint8_t type;

	height = (int16_t)GROUND_HEIGHT;
	hit = 0;
	deck = 0;
	if (CARRIER_ACTIVE != 0u && CARRIER_DECK > VIEW_Y) {
		deck = CARRIER_BASE + CARRIER_DECK;
		height = (int16_t)CARRIER_HEIGHT;
	}

	for (round = EF_U32(ROUND_HEAD + ROUND_NEXT); round != ROUND_END; round = EF_U32(round + ROUND_NEXT)) {
		if (EF_U8(round + ROUND_SIDE) != LOCAL_SIDE)
			continue;
		if (EF_U8(round + ROUND_DONE) != 0u)
			continue;
		set_query(round);
		type = EF_U8(round + ROUND_TYPE);
		if (type == TYPE_CHAFF || type == TYPE_FLARE)
			continue;

		flag_first_hit_887d0();
		set_global_8bde0(EF_U32(round + ROUND_OWNER));
		UNGUIDED_HIT = WEAPON_GUIDANCE(type) != GUIDANCE_NONE;
		pack_runtime_position(owner_heading(round), POS(round, ROUND_X), POS(round, ROUND_Z),
		                      tfx2_weapon_type_8ac64(type));
		if ((EF_U8(round + ROUND_FLAGS) & ROUND_FLAG_NO_HITS) == 0u &&
		    (uint16_t)sum_scores_8bde8(round, EF_U32(round + ROUND_X), EF_U32(round + ROUND_Y),
		                               EF_U32(round + ROUND_Z), type) != 0u) {
			hit = HIT_OBJECT;
			EF_U8(round + ROUND_DONE) = 1u;
		}
		set_global_8bde0(0u);
		if ((EF_U8(round + ROUND_FLAGS) & ROUND_FLAG_NO_HITS) == 0u &&
		    hit_map_entry_910f4(round, EF_S32(round + ROUND_X), EF_U32(round + ROUND_Y),
		                        EF_S32(round + ROUND_Z), type) != 0u) {
			hit = HIT_OBJECT;
			EF_U8(round + ROUND_DONE) = 1u;
		}

		if (lookup_plane_cell_7ae88((uint32_t)height, POS(round, ROUND_X), (uint32_t)deck,
		                            POS(round, ROUND_Z)) != 0u) {
			EF_U8(round + ROUND_DONE) = 1u;
			if ((EF_U8(round + ROUND_FLAGS) & ROUND_FLAG_NO_HITS) == 0u) {
				IMPACT_CURSOR = cursor_word_at_2();
				hit = HIT_SURFACE;
				pack_runtime_position(owner_heading(round), POS(round, ROUND_X), POS(round, ROUND_Z),
				                      tfx2_weapon_type_8ac64(EF_U8(round + ROUND_TYPE)));
				classify_radio_target_8883c(round, (ef_addr32)(uintptr_t)&kind,
				                            (ef_addr32)(uintptr_t)&target);
				record_ground_result_110ec(kind, target);
				if (NETWORK_GAME != 0u)
					send_command_packet_55f54(
						(uint32_t)POS(round, ROUND_LAST_X), (uint32_t)POS(round, ROUND_LAST_Y),
						(uint32_t)POS(round, ROUND_LAST_Z), (uint32_t)POS(round, ROUND_X),
						(uint32_t)POS(round, ROUND_Y), (uint32_t)POS(round, ROUND_Z), (uint32_t)height,
						(uint32_t)deck, target, kind, (uint32_t)(int32_t)owner_heading(round));
			}
		}

		if (EF_U8(round + ROUND_DONE) == 0u &&
		    lookup_plane_cell_7af60(0u, POS(round, ROUND_X), 0u, POS(round, ROUND_Z)) != 0u) {
			move_to_marker_hit(round);
			hit = HIT_GROUND;
			EF_U8(round + ROUND_DONE) = 1u;
		}
		if (EF_U8(round + ROUND_DONE) == 0u && EF_S32(round + ROUND_Y) >= 0) {
			move_to_marker_hit(round);
			hit = HIT_GROUND;
			EF_U8(round + ROUND_DONE) = 1u;
		}

		if (EF_U8(round + ROUND_DONE) != 0u) {
			if ((EF_U8(round + ROUND_FLAGS) & ROUND_FLAG_NO_HITS) == 0u)
				fire_object_effects_882b0(round, hit);
			if (NETWORK_GAME != 0u && (EF_U8(round + ROUND_FLAGS) & ROUND_FLAG_REMOTE) == 0u)
				send_record_word_55dec(round);
		}
	}
}
