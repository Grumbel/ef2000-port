/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Groups of the mission planner. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x49bdc, 245 bytes. Rebuild the group tables from the list node reached by following the next links (+4) of P up to the word 0x125835 times: collect the class byte (+0x4e) of the units named in the group's roster (byte +0x12 entries at 0x1fcb40[group * 0x11] + 1) into the word table 0x1a53b0, run 0x49cd4, and then for every group copy each unit's slot word (+0x50) into 0x1a5330 and the matching unit's word +0x47 into 0x1a52b0 (rows of 16 bytes). */
void rebuild_group_tables_49bdc(uint32_t p)
{
    int16_t n = (int16_t)(uint16_t)g_player_mission_group;
    int16_t i;
    int16_t j;
    int16_t groups;
    int16_t cnt = 0;
    if (p != 0u) {
        while (cnt < n) {
            p = EF_MISSION(p)->next;
            cnt++;
            if (p == 0u)
                break;
        }
    }
    cnt = 0;
    for (i = 0; i < EF_MISSION(p)->flight_count; i++) {
        uint32_t roster = g_mission_groups + (uint32_t)((int32_t)(int16_t)(uint16_t)g_player_mission_group * 0x11);
        int16_t unit = (int16_t)EF_U16(roster + (uint32_t)(int32_t)i * 2u + 1u);
        ef_flight_group *rec = EF_FLIGHT_GROUP(unit);
        EF_U16(0x001a53b0u + (uint32_t)(int32_t)cnt * 2u) = rec->start_count;
        cnt++;
    }
    copy_row_words_49cd4(p);
    groups = (int16_t)g_match_group_count;
    for (i = 0; i < groups; i++) {
        for (j = 0; j < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int32_t)i * 2u); j++) {
            int16_t k = (int16_t)EF_U16(0x001a5280u + (uint32_t)(int32_t)i * 2u);
            const ef_flight_group *rec = EF_FLIGHT_GROUP(k);
            uint32_t off = (uint32_t)(int32_t)j * 2u + (uint32_t)(int32_t)i * 16u;
            uint32_t u;
            EF_U16(0x001a5330u + off) = (uint16_t)rec->units[j];
            u = lookup_filtered_indexed_object((int16_t)EF_U16(0x001a5330u + off));
            EF_U16(0x001a52b0u + off) = (uint16_t)EF_UNIT(u)->campaign_unit;
        }
        groups = (int16_t)g_match_group_count;
    }
}

/* 0x49e00, 294 bytes. Rebuild the word map at 0x1a5290. In mode 1 (byte 0x125849) clear 0x20 bytes, then for each of the (word 0x1357b0) entries store its 1-based number at the slot given by the sum of the first B[0x19bbf2+i] words of 0x1a53b0 plus B[0x19bbfa+i]. Otherwise walk the record list 0x137960 (node selected by the high word of 0x125833): for each group, a flagged group (byte at P[0x13] + 0x7c * group) is zero filled for W[0x1a53b0+2*group] slots, an unflagged group is filled with the running number 1, 2, ... (zero once it exceeds word 0x1357b0). Registers are preserved. */
void rebuild_word_map_49e00(void)
{
	int16_t si, cx, ax, dx, bx;
	int32_t acc, n;
	ef_addr32 p;

	if (g_reference_copy_mode == 1u) {
		fill_bytes_b3fb0(0x001a5290u, 0u, 0x20u);
		n = g_tactical_lookup_count;
		si = 0;
		if (n <= 0)
			return;
		do {
			acc = 0;
			ax = 0;
			while (ax < (int16_t)EF_U8(0x0019bbf2u + (uint32_t)(int32_t)si)) {
				acc += EF_U16(0x001a53b0u + (uint32_t)(int32_t)ax * 2u);
				ax++;
			}
			acc += EF_U8(0x0019bbfau + (uint32_t)(int32_t)si);
			dx = (int16_t)acc;
			EF_U16(0x001a5290u + (uint32_t)(int32_t)dx * 2u) = (uint16_t)(si + 1);
			si++;
		} while (si < g_tactical_lookup_count);
		return;
	}
	p = list_nth(ef_guest_address(&g_campaign_groups), (uint32_t)g_player_mission_group);
	ax = 0;
	cx = 0;
	bx = 1;
	for (;;) {
		if (EF_MISSION_FLIGHT(p, cx)->type != 0u) {
			dx = 0;
			while (dx < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int32_t)cx * 2u)) {
				EF_U16(0x001a5290u + (uint32_t)(int32_t)ax * 2u) = 0u;
				ax++;
				dx++;
			}
			cx++;
			continue;
		}
		if (cx >= EF_MISSION(p)->flight_count)
			return;
		dx = 0;
		while (dx < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int32_t)cx * 2u)) {
			if (bx > g_tactical_lookup_count) {
				EF_U16(0x001a5290u + (uint32_t)(int32_t)ax * 2u) = 0u;
				ax++;
			} else {
				EF_U16(0x001a5290u + (uint32_t)(int32_t)ax * 2u) = (uint16_t)bx;
				ax++;
				bx++;
			}
			dx++;
		}
		cx++;
		if (cx >= EF_MISSION(p)->flight_count)
			return;
	}
}

/* 0x49fd4, 237 bytes. For every member I (byte +0x12 of the group record P = EAX) look up the object index in the row table at 0x1fcb40 (rows of 0x11 bytes selected by the signed word +0x10 of P, words from byte offset 1): objects of type 0, 7 or 9 (byte +0x1b of the 0xca-byte records at 0x19bb58) receive the word and byte read from the same table at the position given by the member entry (0x7c-byte entries at dword +0x13 of P, signed words +0x6e / +0x70) into their fields +0xb9 and +0xbb; all other objects get 0xff in both. */
void assign_group_slots_49fd4(uint32_t p)
{
    uint8_t i;
    if (EF_MISSION(p)->flight_count == 0u)
        return;
    i = 0u;
    do {
        uint32_t row = g_mission_groups + (uint32_t)((int32_t)EF_MISSION(p)->number * 0x11);
        uint16_t w = EF_U16(row + (uint32_t)i * 2u + 1u);
        int32_t obj = (int16_t)w;
        uint8_t type = EF_FLIGHT_GROUP(obj)->mission;
        ef_flight_group *orec;
        if (type == EF_FLIGHT_MISSION_PATROL || type == EF_FLIGHT_MISSION_BATTLEFIELD || type == EF_FLIGHT_MISSION_HUNT_SUPPORT) {
            const ef_mission_flight *flight = EF_MISSION_FLIGHT(p, i);
            uint32_t r0 = g_mission_groups + (uint32_t)((int32_t)flight->target_mission * 0x11)
                        + (uint32_t)((int32_t)flight->target_flight * 2);
            orec = EF_FLIGHT_GROUP(obj);
            orec->target = EF_U16(r0 + 1u);
            orec->target_kind = EF_U8(g_mission_groups + (uint32_t)((int32_t)flight->target_mission * 0x11));
        } else {
            orec = EF_FLIGHT_GROUP(obj);
            orec->target = 0xffu;
            orec->target_kind = EF_TARGET_NONE;
        }
        i++;
    } while (i < EF_MISSION(p)->flight_count);
}

/* 0x4d5f0, 100 bytes. */
void set_ranges_4d5f0(void)
{
    guest_fn_9e0c4(EF_S16(0x001a53d2u), 0, 0, 0);
    guest_fn_9e0c4(EF_S16(0x001a53d6u), 0x007a1200u, 0, 0xff676980u);
    guest_fn_9e0c4(EF_S16(0x001a53d4u), 0xfff85ee0u, 0, 0x00e4e1c0u);
    guest_fn_9e0c4(EF_S16(0x001a53d0u), 0x003d0900u, 0, 0xfe363c80u);
}

/* 0x4d8f4, 0x2a bytes. The original stores indices 0..15 (not 1..16). */
void reset_tactical_slots(void)
{
    unsigned i;
    for (i = 0; i < 16; ++i) { g_tactical_slots[i] = 0xff; }
    if (g_tactical_reset_mode == 0) { g_planner_flight_cursor = 0; }
}
