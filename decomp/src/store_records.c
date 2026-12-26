/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Stores: their shapes, pylons and the player's selection. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Helper of 0x86110: count the entries of the 0x1a52b0 table (rows of 8 words, row lengths in words at 0x1a53b0, row count word 0x1a53c0) that equal word p+0x47 into the byte counter array at COUNTERS. */
static void count_matching_rows_86110(ef_addr32 p, ef_addr32 counters)
{
    int16_t i;
    int16_t j;
    for (i = 0; i < (int16_t)g_match_group_count; i++) {
        for (j = 0; j < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int32_t)i * 2u); j++) {
            if (EF_U16(0x001a52b0u + (uint32_t)(int32_t)i * 16u + (uint32_t)(int32_t)j * 2u) == EF_U16(p + 0x47u))
                EF_U8(counters + (uint32_t)(int32_t)j) = (uint8_t)(EF_U8(counters + (uint32_t)(int32_t)j) + 1u);
        }
    }
}

#define SLOT_86110(p) ((p) + (uint32_t)((int32_t)EF_U32((p) + 0x1d4u) >> 24) * 3u)
#define KIND_86110(p) ((int32_t)EF_U32(SLOT_86110(p) + 0x198u) >> 24)

/* 0x86110, 1476 bytes. Per-frame update of the player's object (looked up with 0x7489c): when it exists and the flags 0x122c5c/0x1a363a/0x127d42/0x132ac2 are clear and its weapon slot (+0x1d4 >> 24) is not 0x14, find the muzzle position (page row 0x85c90 rotated by the angle words at +0xc/+0xe/+0x10, scaled by 1/0x6900 and added to the position); if the slot's ammo word (+0x19c + 3*slot) is positive create a unit there (0x87db8), report it (0x8f22c, 0x56f0c), use up a round and for kind 1 adjust the ammo and word 0x20f19e. When the target entry matches 0x125835 and state 0x125846 is 3, count hits per kind in 0x19b960/0x19b96c/0x19b966 and send object codes 4a/4b/4c. With the ammo gone pick the next slot (0x8600c, 0x85f78, 0x8bf00); finally 0x86720. */
void update_player_weapon(void)
{
    ef_addr32 p;
    ef_addr32 r;
    ef_flight_group *ent;
    int32_t m[9];
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t a;
    int32_t b;
    int32_t c;
    int32_t idx;
    int32_t kind;
    uint32_t t;
    if (g_local_paused != 0u)
        return;
    p = lookup_filtered_indexed_object(g_watched_unit);
    if (p == 0u || g_flight_frozen != 0u || g_flight_input_blocked != 0u || g_campaign_ended != 0u)
        return;
    idx = EF_UNIT(p)->selected_store;
    if (idx == 0x14) {
        sum_store_weights_86720();
        return;
    }
    x = EF_UNIT(p)->x;
    y = EF_UNIT(p)->y;
    z = EF_UNIT(p)->z;
    r = page_row_85c90((int16_t)idx);
    c = (int16_t)EF_U16(r);
    b = (int16_t)EF_U16(r + 2u);
    a = (int16_t)EF_U16(r + 4u);
    set_identity_matrix(ef_guest_address(m));
    update_scene_angle_first(ef_guest_address(m), EF_UNIT(p)->heading_word);
    update_scene_angle_second(ef_guest_address(m), EF_UNIT(p)->pitch_word);
    update_scene_angle_third(ef_guest_address(m), EF_UNIT(p)->roll_word);
    x += (int32_t)((uint32_t)m[1] * (uint32_t)b + (uint32_t)m[0] * (uint32_t)c + (uint32_t)m[2] * (uint32_t)a) / 0x6900;
    y += (int32_t)((uint32_t)m[4] * (uint32_t)b + (uint32_t)m[3] * (uint32_t)c + (uint32_t)m[5] * (uint32_t)a) / 0x6900;
    z += (int32_t)((uint32_t)m[7] * (uint32_t)b + (uint32_t)m[6] * (uint32_t)c + (uint32_t)m[8] * (uint32_t)a) / 0x6900;
    if ((int16_t)EF_U16(SLOT_86110(p) + 0x19cu) > 0) {
        create_unit_87db8((uint32_t)x, (uint32_t)y, (uint32_t)z,
                         (uint32_t)((int32_t)(int16_t)EF_UNIT(p)->pitch_word),
                         (uint32_t)((int32_t)(int16_t)EF_UNIT(p)->heading_word),
                         (uint32_t)((int32_t)(int16_t)EF_UNIT(p)->roll_word),
                         (uint32_t)g_player_speed, (uint32_t)KIND_86110(p),
                         g_tactical_cursor_lock, p);
        kind = KIND_86110(p);
        if (kind != 9 && kind != 0x14) {
            update_station_part((int16_t)g_watched_unit, (uint8_t)EF_UNIT(p)->selected_store);
            if (g_network_game != 0u)
                guest_fn_56f0c_x(g_watched_unit, (uint8_t)EF_UNIT(p)->selected_store);
        }
        if (EF_U8(0x0012b368u) == 0u)
            EF_U16(SLOT_86110(p) + 0x19cu) = (uint16_t)(EF_U16(SLOT_86110(p) + 0x19cu) - 1u);
        if (KIND_86110(p) == 1) {
            EF_UNIT(p)->flags3 = (uint8_t)(EF_UNIT(p)->flags3 | 0x20u);
            if (g_linked_session == 0u) {
                EF_U16(SLOT_86110(p) + 0x19cu) = (uint16_t)(EF_U16(SLOT_86110(p) + 0x19cu) - 9u);
                if ((int16_t)EF_U16(SLOT_86110(p) + 0x19cu) < 0)
                    EF_U16(SLOT_86110(p) + 0x19cu) = 0u;
            }
            g_player_gun_rounds = EF_U16(SLOT_86110(p) + 0x19cu);
        }
        ent = EF_FLIGHT_GROUP(EF_S16((p) + 0x28u));
        if ((uint16_t)g_player_mission_group == (uint16_t)ent->mission_group && g_frontend_connection_mode == 3u) {
            if (KIND_86110(p) == 6 && ent->mission == EF_FLIGHT_MISSION_WILD_WEASEL) {
                count_matching_rows_86110(p, 0x0019b960u);
                if (g_custom_player_mode == 1u && g_network_host == 0u)
                    send_object_code_4a(EF_UNIT(p)->campaign_unit);
            }
            ent = EF_FLIGHT_GROUP(EF_S16((p) + 0x28u));
            kind = KIND_86110(p);
            if ((ent->mission == EF_FLIGHT_MISSION_HUNT_SUPPORT || ent->mission == EF_FLIGHT_MISSION_PATROL || ent->mission == EF_FLIGHT_MISSION_SCRAMBLE) &&
                kind >= 2 && kind <= 5) {
                count_matching_rows_86110(p, 0x0019b96cu);
                if (g_custom_player_mode == 1u && g_network_host == 0u)
                    send_object_code_4b(EF_UNIT(p)->campaign_unit);
            }
            ent = EF_FLIGHT_GROUP(EF_S16((p) + 0x28u));
            if (ent->mission == EF_FLIGHT_MISSION_BATTLEFIELD && KIND_86110(p) == 8) {
                count_matching_rows_86110(p, 0x0019b966u);
                if (g_custom_player_mode == 1u && g_network_host == 0u)
                    send_object_code_4c(EF_UNIT(p)->campaign_unit);
            }
        }
    }
    if (EF_U16(SLOT_86110(p) + 0x19cu) == 0u) {
        kind = KIND_86110(p);
        t = find_next_slot_8600c(EF_U8(0x0012bc94u + (uint32_t)kind * 0x91u));
        if ((int16_t)t == 0x14) {
            kind = KIND_86110(p);
            t = next_matching_slot_85f78(EF_U8(0x0012bc94u + (uint32_t)kind * 0x91u));
        }
        EF_U16(0x00198424u) = 1u;
        if ((int16_t)t != 0x14)
            set_secondary_object_byte((uint8_t)t);
    }
    sum_store_weights_86720();
}

/* 0x87700, 454 bytes. Load the weapon shapes and pages, then link
 * the projectile pool in reverse order, skipping both sentinels. */
void init_round_tables(void)
{
    int16_t i, count;
    ef_addr32 free_head = 0;

    g_pylon_shape = (uint16_t)load_shape_de864(ef_guest_address(g_pylon_shape_name));
    g_player_gun_rounds = 0x06e0;
    g_override_weapon_stages = 0;
    g_follow_target = 0;
    for (count = 1; g_weapon_type_records[count].name != 0; ++count)
        ;
    start_progress(2, ef_guest_address(g_weapon_progress_text), 1, count - 1);
    for (i = 1; g_weapon_type_records[i].name != 0; ++i) {
        ef_weapon_type *weapon = &g_weapon_type_records[i];
        int j;

        show_progress(2, i);
        weapon->shape = (uint16_t)load_shape_de864(weapon->shape_name);
        weapon->alternate_shapes[2] = 0;
        weapon->alternate_shapes[1] = 0;
        weapon->alternate_shapes[0] = 0;
        weapon->pylon_shape = 0;
        if (weapon->pylon_name != 0)
            weapon->pylon_shape = (uint16_t)load_shape_de864(weapon->pylon_name);
        for (j = 0; j < 3; ++j) {
            if (weapon->alternate_names[j] != 0)
                weapon->alternate_shapes[j] = (uint16_t)load_shape_de864(weapon->alternate_names[j]);
        }
        weapon->page = (int16_t)load_page(weapon->page_name);
    }

    g_object_list_end = ef_guest_address(&g_projectiles[0]);
    g_object_list_head = ef_guest_address(&g_projectiles[1]);
    g_ui_record_head = g_object_list_end;
    g_projectiles[0].next = g_object_list_end;
    g_projectiles[0].prev = g_object_list_end;
    g_projectiles[1].next = g_object_list_end;
    g_projectiles[1].prev = g_object_list_end;
    for (i = 2; i < 500; ++i) {
        g_projectiles[i].next = free_head;
        g_projectiles[i].pool_slot = i;
        free_head = ef_guest_address(&g_projectiles[i]);
    }
    g_round_state_20f198 = 0;
    g_ui_record_cursor = free_head;
}

/* 0x8f07c, 377 bytes: show the stores of UNIT on its 20 pylons. Unless the
 * unit is hidden (+0x24 bit 3), every pylon is first cleared to -1 and then,
 * if it is loaded (count word +0x19c) with a real store (type byte +0x19b
 * not 0, 1 or 0x14), set to that store's shape. Pylons 8-12 prefer the
 * alternative shapes (8-9 the first, 10-11 the second, 12 the third) and
 * pylons beyond 12 stay empty, except on units flagged +0xe9, which always
 * use the main shape. Nothing is written while tactical actions are
 * disabled. The pylon selection was a CS-prefixed jump table. */
void set_pylon_shapes_8f07c(ef_addr32 unit)
{
	int16_t i;

	if (unit == 0 || (EF_UNIT(unit)->flags & EF_UNIT_FREE) != 0)
		return;
	for (i = 0; i < 20; ++i) {
		const ef_unit_store *pylon = &EF_UNIT(unit)->stores[i];
		int32_t type;
		const ef_weapon_type *store;
		uint16_t shape;

		if (g_flight_world_active != 0)
			set_page_word_e7c50(EF_UNIT(unit)->page, 0xffffu, i);
		if (pylon->count == 0)
			continue;
		type = (int8_t)pylon->weapon;
		if (type == 0 || type == 1 || type == 0x14 || g_flight_world_active == 0)
			continue;
		store = &g_weapon_type_records[type];
		shape = store->shape;
		if (EF_UNIT(unit)->aircraft == 0) {
			switch (i) {
			case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
				break;
			case 8: case 9:
				if (store->alternate_shapes[0] != 0)
					shape = store->alternate_shapes[0];
				break;
			case 10: case 11:
				if (store->alternate_shapes[1] != 0)
					shape = store->alternate_shapes[1];
				break;
			case 12:
				if (store->alternate_shapes[2] != 0)
					shape = store->alternate_shapes[2];
				break;
			default:
				continue;
			}
		}
		set_page_word_e7c50(EF_UNIT(unit)->page, shape, i);
	}
}

/* 0x86720, 146 bytes. Sum the mass and the drag of the stores on the player's aircraft. */
void sum_store_weights_86720(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    uint8_t i;

    if (unit == 0)
        return;
    g_player_store_mass = 0.0;
    g_player_store_drag = 0.0;
    for (i = 0; i < 0x14; i++) {
        const ef_unit_store *slot = &EF_UNIT(unit)->stores[i];
        const ef_weapon_type *weapon = &g_weapon_type_records[(int8_t)slot->weapon];
        double w = (double)slot->count;

        g_player_store_mass = w * weapon->mass + g_player_store_mass;
        g_player_store_drag = (double)(w * (double)weapon->drag) + g_player_store_drag;
    }
}
