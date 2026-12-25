/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Firing a weapon slot of a unit. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x298f0, 491 bytes. Fire request for the selected weapon slot of unit `id`: refuse while the line-of-sight check fails, fire the slot, announce it and update the per-weapon-class counters. Returns 1 when the request was accepted. */
uint8_t object_fire_request_298f0(int16_t id, uint8_t slot)
{
	ef_addr32 obj, ebxv;
	ef_flight_group *rec;
	int32_t idx, s, j;

	obj = lookup_filtered_indexed_object(id);
	if (obj == 0u)
		return 0;
	if (EF_UNIT(obj)->mode == EF_MODE_ATTACK_SITE) {
		ebxv = guest_lookup_object_8ffe8(EF_UNIT(obj)->ground_target);
		if (request_los_66cd4(EF_UNIT(g_current_object)->ground_target, g_current_object) != 0u)
			return 0;
	} else {
		ebxv = obj + 0x1e8u;
	}
	EF_UNIT(obj)->selected_store = query_indexed_object_feature(id, slot);
	idx = EF_UNIT(obj)->selected_store;
	if (idx == 0x14)
		return 0;
	if (weapon_usable_291fc(EF_U8(obj + 0x19bu + (uint32_t)idx * 3u)) == 0u)
		return 0;
	if (EF_UNIT(obj)->selected_store < 0x13) {
		fire_object_slot_2a1fc(id, (uint8_t)EF_UNIT(obj)->selected_store, ebxv);
		draw_object_entries_46168((uint32_t)(int32_t)id, 0x61u, 0u, 0u, 0u);
	}
	if (EF_UNIT(obj)->selected_store == 0x13)
		fire_object_slot_2a1fc(id, (uint8_t)EF_UNIT(obj)->selected_store, 0u);
	rec = EF_FLIGHT_GROUP(EF_UNIT(obj)->flight);
	idx = EF_UNIT(obj)->selected_store;
	if ((uint16_t)g_player_mission_group == (uint16_t)rec->mission_group && g_frontend_connection_mode == 3u &&
	    (EF_S32(obj + 0x198u + (uint32_t)idx * 3u) >> 24) == 6 && rec->mission == EF_FLIGHT_MISSION_WILD_WEASEL) {
		for (s = 0; s < g_match_group_count; s++) {
			for (j = 0; j < EF_S16(0x001a53b0u + (uint32_t)s * 2u); j++) {
				if ((uint16_t)EF_UNIT(obj)->campaign_unit == EF_U16(0x001a52b0u + (uint32_t)s * 16u + (uint32_t)j * 2u))
					EF_U8(0x0019b960u + (uint32_t)j)++;
			}
		}
		if (g_custom_player_mode == 1u && g_network_host == 0u)
			send_object_code_4a(EF_UNIT(obj)->campaign_unit);
	}
	return 1;
}

/* 0x2a1fc, 668 bytes. Fire one round of the weapon slot of unit `id`: advance the muzzle position by the page-row offset rotated by the unit's angles, spawn the projectile(s) through 0x87db8, and when the slot runs dry notify the unit. */
void fire_object_slot_2a1fc(int16_t id, uint8_t slot, uint32_t arg)
{
	int32_t m[9];
	int32_t pos[3];
	ef_addr32 mp = ef_guest_address(m);
	ef_addr32 obj, ent, row;
	int32_t cx, di, bx, k;
	int16_t n;
	int32_t lim;

	obj = lookup_filtered_indexed_object(id);
	if (obj == 0u || slot == 0x14u)
		return;
	ent = obj + (uint32_t)slot * 3u;
	if (EF_U16(ent + 0x19cu) == 0u)
		return;
	if ((EF_S32(ent + 0x198u) >> 24) == 1)
		EF_UNIT(obj)->flags3 |= 0x20u;
	pos[0] = EF_UNIT(obj)->x;
	pos[1] = EF_UNIT(obj)->y;
	pos[2] = EF_UNIT(obj)->z;
	row = page_row_85c90((int16_t)EF_UNIT(obj)->selected_store);
	cx = EF_S16(row);
	di = EF_S16(row + 2u);
	bx = EF_S16(row + 4u);
	set_identity_matrix(mp);
	update_scene_angle_first(mp, EF_UNIT(obj)->heading_word);
	update_scene_angle_second(mp, EF_UNIT(obj)->pitch_word);
	update_scene_angle_third(mp, EF_UNIT(obj)->roll_word);
	pos[0] += (int32_t)((uint32_t)m[1] * (uint32_t)di + (uint32_t)m[0] * (uint32_t)cx + (uint32_t)m[2] * (uint32_t)bx) / 0x6900;
	pos[1] += (int32_t)((uint32_t)m[4] * (uint32_t)di + (uint32_t)m[3] * (uint32_t)cx + (uint32_t)m[5] * (uint32_t)bx) / 0x6900;
	pos[2] += (int32_t)((uint32_t)m[7] * (uint32_t)di + (uint32_t)m[6] * (uint32_t)cx + (uint32_t)m[8] * (uint32_t)bx) / 0x6900;
	k = EF_S32(ent + 0x198u) >> 24;
	if (k == 9 || k == 0x14) {
		n = 0;
		for (;;) {
			lim = EF_S32(ent + 0x19au) >> 16;
			if (lim >= 8)
				lim = 8;
			if ((int32_t)n >= lim)
				break;
			create_unit_87db8((uint32_t)pos[0], (uint32_t)pos[1], (uint32_t)pos[2], (uint32_t)((int32_t)(int16_t)EF_UNIT(obj)->pitch_word),
			                 (uint32_t)((int32_t)(int16_t)EF_UNIT(obj)->heading_word), 0u, (uint32_t)(EF_UNIT(obj)->speed_word >> 16),
			                 (uint32_t)(EF_S32(ent + 0x198u) >> 24), arg, obj);
			n = (int16_t)(n + 1);
			EF_U16(ent + 0x19cu) = (uint16_t)(EF_U16(ent + 0x19cu) - 1u);
		}
	} else {
		create_unit_87db8((uint32_t)pos[0], (uint32_t)pos[1], (uint32_t)pos[2], (uint32_t)((int32_t)(int16_t)EF_UNIT(obj)->pitch_word),
		                 (uint32_t)((int32_t)(int16_t)EF_UNIT(obj)->heading_word), 0u, (uint32_t)(EF_UNIT(obj)->speed_word >> 16),
		                 (uint32_t)k, arg, obj);
		EF_U16(ent + 0x19cu) = (uint16_t)(EF_U16(ent + 0x19cu) - 1u);
	}
	if (EF_U16(ent + 0x19cu) != 0u)
		return;
	k = EF_S32(ent + 0x198u) >> 24;
	if (k == 9 || k == 0x14)
		return;
	update_station_part((int16_t)id, (uint8_t)slot);
	if (g_network_game != 0u)
		send_object_state_packet(id, slot);
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x29adc, 55 bytes. Two scaled components from a record's rotation words. */
void scaled_rotation_29adc(ef_addr32 record, ef_addr32 out1, ef_addr32 out2)
{
    double k1 = 3.1415926536;
    double k2 = (1.0 / 32768.0);
    int32_t v = -(EF_S32(record + 0xau) >> 16);

    EF_F64(out1) = (double)v * k1 * k2;
    EF_F64(out2) = (double)EF_S16(record + 0xeu) * k1 * k2;
}
