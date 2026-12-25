/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Weapon slots of an aircraft. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x293b0, 236 bytes. Choose which of the 19 three-byte slots (+0x198 of the unit UNIT, AX) to fire at the range D (double 0x1f7000): a slot qualifies when its type byte (+0x19b, class record of 0x91 bytes at 0x12bc94) has class byte 1, a nonzero count word (+0x19c), a maximum range (dword +0x12bca3 times the double 0x18246c) above D and a minimum range (word +0x12bca1 times the same factor) below D; the qualifying slot with the largest dword wins and its index is returned. Without a winner return 0x13 when D is positive, the double 0x1f70a0 is below the double 0x182464 and the square of the double 0x1f7018 is below 20 squared, else 0x14. */
uint32_t pick_weapon_slot_293b0(uint32_t unit)
{
    ef_addr32 obj = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
    uint32_t best = 0xffu;
    int32_t bestv = 0;
    uint32_t i;
    double factor;
    double range;
    double a;
    double b;
    double c;
    factor = 2.4384;
    for (i = 0u; i < 0x13u; i++) {
        ef_addr32 slot = obj + i * 3u;
        uint32_t k = (uint32_t)((int32_t)EF_U32(slot + 0x198u) >> 24) * 0x91u;
        int32_t maxr;
        range = g_target_route_range;
        if (EF_U8(k + 0x0012bc94u) != 1u || EF_U16(slot + 0x19cu) == 0u)
            continue;
        maxr = (int32_t)EF_U32(k + 0x0012bca3u);
        if (!((double)maxr * factor > range))
            continue;
        if (!((double)(int16_t)EF_U16(k + 0x0012bca1u) * factor < range))
            continue;
        if (bestv < maxr) {
            bestv = maxr;
            best = i;
        }
    }
    if (best != 0xffu)
        return best;
    range = g_target_route_range;
    a = g_ai_target_range;
    b = 3000.0;
    if (!(0.0 < range) || !(a < b))
        return 0x14u;
    c = g_tactical_target_angle;
    return square_double_b3fd0(20.0) > square_double_b3fd0(c) ? 0x13u : 0x14u;
}

/* 0x597d8, 237 bytes. Refresh the weapon readout for the selected object (high word of 0x1f71c8, 0x7489c; nothing if missing): take its current slot (signed byte at +0x1d4 >> 24, 0x14 means none), the slot's type byte (signed word, 0 for none) and the word at the high half of the class dword at class*0x91 + 0x12bc9f (stored to 0x197240), store the rounded value of 0x8a6d4 times the double 0x185e80 in 0x197234, and then: byte 0x12814c == 6 only runs 0x58d04; otherwise type 4 or 0x12 runs 0x58d24 (mode 1), type 5 runs 0x58d04 (mode 2) and anything else 0x58d44 (mode 0), recording the mode in byte 0x1a6d1c. */
void refresh_weapon_readout_597d8(void)
{
    ef_addr32 obj = lookup_filtered_indexed_object(g_watched_unit);
    int32_t slot;
    int16_t type;
    int32_t cls;
    double v;
    double k;
    if (obj == 0u)
        return;
    slot = EF_UNIT(obj)->selected_store;
    if (slot != 0x14)
        type = (int16_t)(int8_t)EF_U8(obj + (uint32_t)slot * 3u + 0x19bu);
    else
        type = 0;
    slot = EF_UNIT(obj)->selected_store;
    cls = (int32_t)EF_U32(obj + (uint32_t)slot * 3u + 0x198u) >> 24;
    EF_U32(0x00197240u) = (uint32_t)((int32_t)EF_U32((uint32_t)cls * 0x91u + 0x0012bc9fu) >> 16);
    v = guest_fn_8a6d4_x();
    k = 0.4101049868766404;
    g_weapon_reach = (uint32_t)(int32_t)truncate_9d72c(v * k);
    if (g_cockpit_mode == 6u) {
        set_mode_limits_4_5();
        return;
    }
    if ((uint16_t)type == 4u || (uint16_t)type == 0x12u) {
        initialize_mode_limits();
        g_tactical_outline_mode = 1u;
    } else if ((uint16_t)type == 5u) {
        set_mode_limits_4_5();
        g_tactical_outline_mode = 2u;
    } else {
        set_mode_limits_8_10();
        g_tactical_outline_mode = 0u;
    }
}

/* 0x68a60, 401 bytes. Assign slot EAX (signed) of the three-byte slot table at 0x1f6ef1 (kind byte +3, word +4) to the mode byte of word 0x1f6f4a and attach it with value EDX (signed) through 0xe7c50. With word 0x1f6f4a clear both the slot and its partner (word at 0x1282e4 + 2 * slot) are marked with byte 0x1f6f4a, their words cleared and both detached (0xe7c50 with -1). Otherwise the slot is skipped when a special slot exists (0x6a090) and its kind is 0x22; else it is marked with the byte and word 1 and attached; the partner is then treated the same way (skipped for kind 0x22 when a special slot exists) and, after the partner is attached, 0x68a2c runs when the byte at 0x12bc97 + 145 * high half of dword 0x1f6f48 equals 3. */
void assign_slot_68a60(int32_t slot, int32_t value)
{
	int32_t k = (int16_t)slot, j, unit = (int32_t)g_object_pair_root_packed >> 16;
	int32_t v = (int16_t)value;

	j = (int32_t)EF_U32(0x001282e2u + (uint32_t)(k * 2)) >> 16;
	if ((uint16_t)g_current_weapon == 0u) {
		EF_U8(0x001f6ef4u + (uint32_t)(k * 3)) = EF_U8(0x001f6f4au);
		EF_U8(0x001f6ef4u + (uint32_t)(j * 3)) = EF_U8(0x001f6f4au);
		EF_U16(0x001f6ef5u + (uint32_t)(k * 3)) = 0u;
		EF_U16(0x001f6ef5u + (uint32_t)(j * 3)) = 0u;
		set_page_word_e7c50(unit, -1, (uint32_t)k);
		set_page_word_e7c50(unit, -1, (uint32_t)j);
		return;
	}
	if (any_special_slot_6a090() != 0u && ((int32_t)EF_U32(0x001f6ef1u + (uint32_t)(k * 3)) >> 24) == 0x22)
		return;
	EF_U8(0x001f6ef4u + (uint32_t)(k * 3)) = EF_U8(0x001f6f4au);
	EF_U16(0x001f6ef5u + (uint32_t)(k * 3)) = 1u;
	set_page_word_e7c50(unit, v, (uint32_t)k);
	if (any_special_slot_6a090() != 0u && ((int32_t)EF_U32(0x001f6ef1u + (uint32_t)(j * 3)) >> 24) == 0x22)
		return;
	EF_U8(0x001f6ef4u + (uint32_t)(j * 3)) = EF_U8(0x001f6f4au);
	EF_U16(0x001f6ef5u + (uint32_t)(j * 3)) = 1u;
	set_page_word_e7c50(unit, v, (uint32_t)j);
	if (EF_U8(0x0012bc97u + (uint32_t)(g_current_weapon * 145)) == 3u)
		request_68a2c();
}

/* 0x6f6b8, 160 bytes. For the unit's 20 three-byte slot records (+0x198: type word area, +0x19b: kind byte) find the slot of rank-2 weapon type with the lowest class (1, 2, 3 by kind byte - 6, 0xff for others) and return its kind byte; 0 when no slot qualifies or the unit is unknown. */
uint8_t best_slot_kind_6f6b8(uint32_t unit)
{
    static const uint8_t cls[23] = { 1, 1, 1, 3, 1, 1, 2, 2, 1, 3, 0xff, 0xff, 0xff, 0xff, 3, 1, 1, 2, 1, 1, 1, 3, 1 };
    ef_addr32 obj = lookup_filtered_indexed_object((int16_t)unit);
    uint8_t best = 0xffu;
    uint8_t result = 0u;
    int16_t i;
    if (obj == 0u)
        return 0u;
    for (i = 0; i < 20; i++) {
        uint32_t rec = obj + (uint32_t)((int32_t)i * 3);
        int32_t type;
        uint8_t kind;
        uint8_t c;
        if (EF_U16(rec + 0x19cu) == 0u)
            continue;
        type = (int32_t)(int8_t)EF_U8(rec + 0x19bu);
        if (EF_U8(0x0012bc94u + (uint32_t)(type * 0x91)) != 2u)
            continue;
        kind = EF_U8(rec + 0x19bu);
        c = (uint8_t)(kind - 6u);
        c = c > 0x16u ? 0xffu : cls[c];
        if (c < best) {
            best = c;
            result = EF_U8(rec + 0x19bu);
        }
    }
    return result;
}

/* 0x85d00, 369 bytes. Select the next weapon slot of the selected unit (signed word 0x1f71ca) whose weapon class byte (0x12bc94 + 0x91 * type) equals TAG (AL). The current slot is the signed byte at unit +0x1d7 (0x14 = none: the slot becomes 0x13 and 0x14 is returned); slots 0..0x13 are tried cyclically after it (slot 0x13 stores TAG in byte 0x12bd25 and is returned immediately). A slot qualifies when its count word (+0x19c) is non-zero, no earlier slot holds the same type with a count, its type differs from the current slot's and is not 0x21 or 0x22. Returns the slot number in BX, or 0x14 when the search wrapped round to the current slot. */
uint32_t next_weapon_slot_85d00(uint32_t tag)
{
	uint32_t unit = lookup_filtered_indexed_object(g_watched_unit);
	int32_t cur = (int32_t)EF_UNIT(unit)->selected_store;
	int16_t bx = (int16_t)cur;
	int16_t cursel, ax;
	uint32_t edx, ebp;
	int32_t type;
	uint8_t ch;

	if (EF_UNIT(unit)->selected_store == 0x14) {
		EF_UNIT(unit)->selected_store = 0x13u;
		return 0x14u;
	}
	cursel = (int16_t)(int8_t)EF_U8(unit + (uint32_t)(EF_UNIT(unit)->selected_store * 3) + 0x19bu);
	for (;;) {
		bx = (int16_t)(bx + 1);
		if ((int32_t)bx >= 0x14)
			bx = 0;
		if ((int32_t)bx == 0x13) {
			EF_U8(0x0012bd25u) = (uint8_t)tag;
			return (uint32_t)(uint16_t)bx;
		}
		if (bx == (int16_t)EF_UNIT(unit)->selected_store)
			return 0x14u;
		ch = 0u;
		for (ax = 0; ax < bx; ax++) {
			uint32_t e = unit + (uint32_t)((int32_t)ax * 3);
			if (EF_U8(e + 0x19bu) == EF_U8(unit + (uint32_t)((int32_t)bx * 3) + 0x19bu) && EF_U16(e + 0x19cu) != 0u)
				ch = 1u;
		}
		edx = unit + (uint32_t)((int32_t)bx * 3);
		type = (int32_t)EF_U32(edx + 0x198u) >> 24;
		ebp = (uint32_t)(type * 0x91);
		if (EF_U8(ebp + 0x0012bc94u) != (uint8_t)tag)
			continue;
		if (EF_U16(edx + 0x19cu) == 0u)
			continue;
		if (ch != 0u)
			continue;
		if ((int16_t)(int8_t)EF_U8(edx + 0x19bu) == cursel)
			continue;
		if (type == 0x21 || type == 0x22)
			continue;
		if (bx != (int16_t)EF_UNIT(unit)->selected_store && (uint8_t)tag == EF_U8(ebp + 0x0012bc94u) && EF_U16(edx + 0x19cu) != 0u)
			return (uint32_t)(uint16_t)bx;
		return 0x14u;
	}
}

/* 0x8ca24, 194 bytes. Initialise the 20 three-byte weapon slots of the unit REC from the loadout record INDEX (202-byte entries at dword 0x19bb58, slot types at +0xa1): each slot's word +0x19c is 1, 0 for type 0 and 0x13 for types 9 and 0x14, and its type byte +0x19b is copied. Then set the unit's word +0x1d5 to 0 or 0x6e0 depending on its class byte (+0xe9 minus 0x18: 0..3 and 8..12 give 0, everything else 0x6e0), byte +0x1d4 = 1, words +0x1d8/+0x1da = 0x96 and refresh the unit (0x8f07c). */
void init_weapon_slots(uint32_t rec, uint32_t index)
{
    uint32_t i;
    uint32_t cls;
    for (i = 0u; (int16_t)i < 0x14; i++) {
        uint32_t slot = i * 3u + rec;
        uint8_t type = EF_FLIGHT_GROUP((int16_t)index)->loadout[i];
        EF_U16(slot + 0x19cu) = 1u;
        EF_U8(slot + 0x19bu) = type;
        if (type == 0u)
            EF_U16(slot + 0x19cu) = 0u;
        else if (type == 9u || type == 0x14u)
            EF_U16(slot + 0x19cu) = 0x13u;
    }
    cls = (uint8_t)(EF_UNIT(rec)->aircraft - 0x18u);
    if (cls <= 0xcu && (cls < 4u || cls >= 8u))
        EF_UNIT(rec)->stores[EF_UNIT_GUN].count = 0u;
    else
        EF_UNIT(rec)->stores[EF_UNIT_GUN].count = 0x6e0u;
    EF_UNIT(rec)->stores[EF_UNIT_GUN].weapon = 1u;
    EF_UNIT(rec)->chaff = 0x96u;
    EF_UNIT(rec)->flares = 0x96u;
    set_pylon_shapes_8f07c(rec);
}

/* 0x8cae8, 120 bytes. Give OBJECT the 20 stores chosen on the loadout page
 * (0x1f6ef4), a full gun and station 1. */
void load_chosen_weapons(ef_addr32 object)
{
    int16_t i;

    for (i = 0; i < 0x14; i++) {
        uint32_t offset = (uint32_t)((int32_t)i * 3);
        ef_addr32 slot = object + offset;

        EF_U8(slot + 0x19bu) = EF_U8(offset + 0x001f6ef4u);
        EF_U16(slot + 0x19cu) = EF_U16(offset + 0x001f6ef5u);
        if (((int32_t)EF_U32(slot + 0x198u) >> 24) == 9)
            EF_U16(slot + 0x19cu) = 0x13;
    }
    EF_UNIT(object)->stores[EF_UNIT_GUN].count = 0x6e0;
    EF_UNIT(object)->stores[EF_UNIT_GUN].weapon = 1;
    EF_UNIT(object)->chaff = 0x96;
    EF_UNIT(object)->flares = 0x96;
    set_pylon_shapes_8f07c(object);
}

/* 0x8557c, 73 bytes. Return 0 when the owner has no weight of the class implied by its type byte (+0x1b: filter 1 for types 0-2, 9, 13; filter 2 for 6, 7, 10, 11), else 1. */
uint32_t owner_has_weight_8557c(uint32_t owner)
{
    int16_t o = (int16_t)owner;
    uint32_t type = EF_FLIGHT_GROUP(o)->mission;
    uint8_t filter;
    switch (type) {
    case EF_FLIGHT_MISSION_PATROL: case EF_FLIGHT_MISSION_STRIKE: case EF_FLIGHT_MISSION_ESCORT: case EF_FLIGHT_MISSION_HUNT_SUPPORT: case EF_FLIGHT_MISSION_SCRAMBLE: filter = 1u; break;
    case EF_FLIGHT_MISSION_CLOSE_SUPPORT: case EF_FLIGHT_MISSION_BATTLEFIELD: case EF_FLIGHT_MISSION_SEARCH_AND_DESTROY: case EF_FLIGHT_MISSION_WILD_WEASEL: filter = 2u; break;
    default: return 1u;
    }
    if ((uint16_t)sum_owner_weights_2af78(o, filter) == 0u)
        return 0u;
    return 1u;
}

/* 0x85cf8, 8 bytes. */
void set_mode_85cf8(void)
{
    EF_U8(0x001a3646u) = 3;
}

/* 0x86920, 0x47 bytes. Five indices all become one; four independent
 * counters are zeroed. Original EAX ends at 5. */
uint32_t reset_ui_panel_selection(void)
{
    unsigned i;
    g_probe_sample_index = g_probe_sample_count = 0;
    g_probe_trail_index = g_probe_flight_time = 0;
    for (i = 0; i < 5; ++i) { g_probe_flight_times[i] = 1; }
    return 5;
}
