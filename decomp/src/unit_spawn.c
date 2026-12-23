/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CALLSIGN_FORMAT 0x1824dcu     /* "%s%d" */

/* Per side class: callsign name table (8-byte entries, name pointer
   first), how many names it cycles through, and the per-name counters. */
static void name_unit(ef_flight_group *unit, int32_t n, uint16_t side_class)
{
	ef_addr32 names, counters;
	int32_t k;
	uint8_t number;

	switch (side_class) {
	case 0:
		k = n % 6 + 1;
		names = 0x126758u;
		counters = 0x19bb6eu;
		break;
	case 1:
		k = n % 8 + 1;
		names = 0x126790u;
		counters = 0x19bb60u;
		break;
	case 2:
		k = n % 4 + 1;
		names = 0x126820u;
		counters = 0x19bb69u;
		break;
	default:
		return;
	}
	number = EF_U8(counters + k);
	EF_U8(counters + k) = (uint8_t)(number + 1);
	guest_sprintf_a4342(ef_guest_address(unit->name), CALLSIGN_FORMAT, EF_U32(names + (uint32_t)k * 8u), (uint32_t)number);
}

uint32_t create_unit_2ab54(uint8_t aircraft, uint8_t side_class, uint8_t side_kind, uint8_t flight_kind,
	uint8_t start_kind, uint8_t tag, uint8_t mission_class, ef_addr32 loadout, int16_t index, ef_addr32 block,
	ef_addr32 pos, uint32_t unused_b, uint32_t unused_c, uint8_t entry_count, uint8_t side_kind2,
	ef_addr32 slot_recs, ef_addr32 slot_table)
{
	int32_t n = g_flight_count;
	ef_flight_group *unit;
	uint8_t slot;
	int i;

	(void)unused_b;
	(void)unused_c;
	if (n >= g_flight_capacity)
		return 0xff;
	g_flight_count = (uint16_t)((uint16_t)g_flight_count + (n == 0xfe ? 2 : 1));
	unit = EF_FLIGHT_GROUP(n);
	unit->mission_flight = (uint16_t)index;
	unit->base = tag;
	alloc_unit_entries_850a4((int16_t)n, entry_count);

	unit = EF_FLIGHT_GROUP(n);
	unit->side = side_class;
	unit->waypoint = 0;
	unit->allegiance = side_kind;
	unit->active = 1;
	name_unit(unit, n, (uint16_t)unit->side);

	unit = EF_FLIGHT_GROUP(n);
	unit->owner = 0;
	unit->aircraft = flight_kind;
	unit->mode = start_kind;
	if (start_kind == 10) {
		slot = find_free_slot_825c(tag);
		if (slot != 0xff) {
			ef_addr32 slots = EF_U32(g_route_roster + (uint32_t)tag * 34u + 0x16u) + (uint32_t)slot * 56u;

			EF_U16(slots + 0x20u) = (uint16_t)n;
			EF_U8(slots + 0x25u) = 0;
			EF_U8(slots + 0x26u) = 1;
		}
	}

	unit = EF_FLIGHT_GROUP(n);
	unit->departure = (start_kind == 12 || start_kind == 10) ? 0xff : 2;
	unit->position[0] = EF_F64(pos);
	unit->position[1] = EF_F64(pos + 8u);
	unit->position[2] = EF_F64(pos + 16u);
	unit->fuel = 10000.0;
	unit->ecm_on = 0;
	unit->speed = 100.0;
	unit->heading = 0.0;
	unit->radar_on = 1;
	unit->detected = 0;
	unit->intercepted_by = 0xff;
	unit->intercept_target = 0xff;
	unit->intercept_kind = EF_TARGET_NONE;
	unit->target = 0xff;
	unit->target_kind = EF_TARGET_NONE;
	for (i = 0; i < 3; ++i)
		unit->intercept_position[i] = 0.0;
	unit->formation = 0;
	unit->last_fuel = (double)g_start_fuel;
	unit->mission = mission_class;
	for (i = 0; i < 20; ++i)
		unit->loadout[i] = EF_U8(loadout + (uint32_t)i);
	for (i = 0; i < 7; ++i)
		unit->units[i] = 0xff;
	populate_slots_2aa34((uint32_t)(int32_t)(int16_t)n, aircraft, side_kind2, slot_recs, slot_table);

	unit = EF_FLIGHT_GROUP(n);
	unit->attack_route = 0;
	unit->unknown_c9 = 0;
	unit->target_points = block;
	unit->start_count = aircraft;
	return (uint32_t)n;
}
