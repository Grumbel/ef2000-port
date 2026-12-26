/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Collision tests for the weapon rounds in flight. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define GUIDANCE_NONE 4u

/* Hit kinds passed to the effects. */
#define HIT_OBJECT 1
#define HIT_GROUND 2
#define HIT_SURFACE 3

static void set_query(const ef_projectile *p)
{
	g_projectile_new_x = (uint32_t)(p->last_x >> 8);
	g_projectile_new_y = (uint32_t)(p->last_y >> 8);
	g_projectile_new_z = (uint32_t)(p->last_z >> 8);
	g_projectile_old_x = (uint32_t)(p->x >> 8);
	g_projectile_old_y = (uint32_t)(p->y >> 8);
	g_projectile_old_z = (uint32_t)(p->z >> 8);
	g_projectile_segment[0] = (int16_t)g_projectile_new_x;
	g_projectile_segment[1] = (int16_t)g_projectile_new_y;
	g_projectile_segment[2] = (int16_t)g_projectile_new_z;
	g_projectile_segment[3] = (int16_t)g_projectile_old_x;
	g_projectile_segment[4] = (int16_t)g_projectile_old_y;
	g_projectile_segment[5] = (int16_t)g_projectile_old_z;
}

static void move_to_marker_hit(ef_projectile *p)
{
	if (draw_marker_line_7b7d8() != 0u) {
		p->x = (uint32_t)g_cursor_target_x << 8;
		p->y = (uint32_t)g_cursor_target_y << 8;
		p->z = (uint32_t)g_cursor_target_z << 8;
	}
}

/* 0x888cc, 903 bytes. Test every live round of the local side (flares and
 * chaff excepted) for a hit this frame: against objects (0x8bde8, 0x910f4),
 * the ground or carrier deck (0x7ae88, which also reports the impact over
 * the network), the marker line or, once the round is above height 0, the
 * marker hit point. A hit marks the round done and fires its effects with
 * the kind of the most recent hit (which carries over from round to round);
 * in a network game the round is also sent unless it came from there. */
void update_round_impacts(void)
{
	ef_addr32 round;
	int32_t height;
	int32_t deck;
	int16_t hit;
	uint8_t kind;
	uint8_t target;
	uint8_t type;

	height = g_terrain_plane;
	hit = 0;
	deck = 0;
	if ((uint16_t)g_cloud_layer_enabled != 0u && g_carrier_deck_height > g_player_height) {
		deck = g_cloud_layer_offset + g_carrier_deck_height;
		height = (int16_t)(uint16_t)g_cloud_layer_scenery;
	}

	for (round = EF_PROJECTILE(g_object_list_head)->next; round != g_object_list_end; round = EF_PROJECTILE(round)->next) {
		ef_projectile *p = EF_PROJECTILE(round);
		if (p->player != g_local_player)
			continue;
		if (p->done != 0u)
			continue;
		set_query(p);
		type = p->type;
		if (type == EF_ROUND_CHAFF || type == EF_ROUND_FLARE)
			continue;

		flag_first_hit_887d0();
		set_current_scene_node(p->owner);
		g_hit_was_unguided = g_weapon_type_records[type].guidance != GUIDANCE_NONE;
		pack_runtime_position(EF_UNIT(p->owner)->id, (p->x >> 8), (p->z >> 8),
		                      tfx2_weapon_type_8ac64(type));
		if ((p->flags & EF_ROUND_NO_HITS) == 0u &&
		    (uint16_t)sum_scores_8bde8(round, p->x, p->y,
		                               p->z, type) != 0u) {
			hit = HIT_OBJECT;
			p->done = 1u;
		}
		set_current_scene_node(0u);
		if ((p->flags & EF_ROUND_NO_HITS) == 0u &&
		    hit_map_entry_910f4(round, p->x, p->y,
		                        p->z, type) != 0u) {
			hit = HIT_OBJECT;
			p->done = 1u;
		}

		if (lookup_plane_cell_7ae88((uint32_t)height, (p->x >> 8), (uint32_t)deck,
		                            (p->z >> 8)) != 0u) {
			p->done = 1u;
			if ((p->flags & EF_ROUND_NO_HITS) == 0u) {
				g_impact_cursor = cursor_word_at_2();
				hit = HIT_SURFACE;
				pack_runtime_position(EF_UNIT(p->owner)->id, (p->x >> 8), (p->z >> 8),
				                      tfx2_weapon_type_8ac64(p->type));
				classify_radio_target_8883c(round, ef_guest_address(&kind),
				                            ef_guest_address(&target));
				record_area_result(kind, target);
				if (g_network_game != 0u)
					send_command_packet_55f54(
						(uint32_t)(p->last_x >> 8), (uint32_t)(p->last_y >> 8),
						(uint32_t)(p->last_z >> 8), (uint32_t)(p->x >> 8),
						(uint32_t)(p->y >> 8), (uint32_t)(p->z >> 8), (uint32_t)height,
						(uint32_t)deck, target, kind, (uint32_t)(int32_t)EF_UNIT(p->owner)->id);
			}
		}

		if (p->done == 0u &&
		    lookup_plane_cell_7af60(0u, (p->x >> 8), 0u, (p->z >> 8)) != 0u) {
			move_to_marker_hit(p);
			hit = HIT_GROUND;
			p->done = 1u;
		}
		if (p->done == 0u && p->y >= 0) {
			move_to_marker_hit(p);
			hit = HIT_GROUND;
			p->done = 1u;
		}

		if (p->done != 0u) {
			if ((p->flags & EF_ROUND_NO_HITS) == 0u)
				fire_object_effects_882b0(round, hit);
			if (g_network_game != 0u && (p->flags & EF_ROUND_NO_SEND) == 0u)
				send_record_word_55dec(round);
		}
	}
}
