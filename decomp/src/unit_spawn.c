/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define UNIT_TABLE EF_U32(0x19bb58u)  /* 0xca-byte unit records */
#define UNIT_COUNT 0x19bb5cu          /* word, next free unit */
#define UNIT_CAPACITY 0x19bb54u       /* dword */
#define UNIT_SIZE 0xcau
#define CALLSIGN_FORMAT 0x1824dcu     /* "%s%d" */
#define START_ALTITUDE 0x128156u      /* word */
#define SLOT_TABLES 0x1972e0u         /* 34-byte records, slot array pointer at +0x16 */

/* Per side class: callsign name table (8-byte entries, name pointer
   first), how many names it cycles through, and the per-name counters. */
static void name_unit(ef_addr32 unit, int32_t n, uint16_t side_class)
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
	guest_sprintf_a4342(unit + 1u, CALLSIGN_FORMAT, EF_U32(names + (uint32_t)k * 8u), (uint32_t)number);
}

uint32_t create_unit_2ab54(uint8_t aircraft, uint8_t side_class, uint8_t side_kind, uint8_t flight_kind,
	uint8_t start_kind, uint8_t tag, uint8_t mission_class, ef_addr32 loadout, int16_t index, ef_addr32 block,
	ef_addr32 pos, uint32_t unused_b, uint32_t unused_c, uint8_t entry_count, uint8_t side_kind2,
	ef_addr32 slot_recs, ef_addr32 slot_table)
{
	int32_t n = EF_S16(UNIT_COUNT);
	ef_addr32 unit;
	uint8_t slot;
	int i;

	(void)unused_b;
	(void)unused_c;
	if (n >= EF_S32(UNIT_CAPACITY))
		return 0xff;
	EF_U16(UNIT_COUNT) = (uint16_t)(EF_U16(UNIT_COUNT) + (n == 0xfe ? 2 : 1));
	unit = UNIT_TABLE + (uint32_t)n * UNIT_SIZE;
	EF_U16(unit + 0x1eu) = (uint16_t)index;
	EF_U8(unit + 0x5fu) = tag;
	alloc_unit_entries_850a4((int16_t)n, entry_count);

	unit = UNIT_TABLE + (uint32_t)n * UNIT_SIZE;
	EF_U16(unit + 0x15u) = side_class;
	EF_U8(unit + 0x8eu) = 0;
	EF_U16(unit + 0x17u) = side_kind;
	EF_U8(unit + 0x20u) = 1;
	name_unit(unit, n, EF_U16(unit + 0x15u));

	unit = UNIT_TABLE + (uint32_t)n * UNIT_SIZE;
	EF_U8(unit) = 0;
	EF_U8(unit + 0x19u) = flight_kind;
	EF_U8(unit + 0x1au) = start_kind;
	if (start_kind == 10) {
		slot = find_free_slot_825c(tag);
		if (slot != 0xff) {
			ef_addr32 slots = EF_U32(EF_U32(SLOT_TABLES) + (uint32_t)tag * 34u + 0x16u) + (uint32_t)slot * 56u;

			EF_U16(slots + 0x20u) = (uint16_t)n;
			EF_U8(slots + 0x25u) = 0;
			EF_U8(slots + 0x26u) = 1;
		}
	}

	unit = UNIT_TABLE + (uint32_t)n * UNIT_SIZE;
	EF_U8(unit + 0x90u) = (start_kind == 12 || start_kind == 10) ? 0xff : 2;
	EF_U32(unit + 0x61u) = EF_U32(pos);
	EF_U32(unit + 0x65u) = EF_U32(pos + 4u);
	EF_U32(unit + 0x69u) = EF_U32(pos + 8u);
	EF_U32(unit + 0x6du) = EF_U32(pos + 12u);
	EF_F64(unit + 0x71u) = EF_F64(pos + 16u);
	EF_F64(unit + 0x99u) = 10000.0;
	EF_U8(unit + 0x4au) = 0;
	EF_F64(unit + 0x79u) = 100.0;
	EF_F64(unit + 0x81u) = 0.0;
	EF_U8(unit + 0x49u) = 1;
	EF_U8(unit + 0x21u) = 0;
	EF_U16(unit + 0x22u) = 0xff;
	EF_U16(unit + 0x24u) = 0xff;
	EF_U8(unit + 0x26u) = 0xff;
	EF_U16(unit + 0xb9u) = 0xff;
	EF_U8(unit + 0xbbu) = 0xff;
	for (i = 0; i < 6; ++i)
		EF_U32(unit + 0x27u + (uint32_t)i * 4u) = 0;
	EF_U8(unit + 0x5eu) = 0;
	EF_F64(unit + 0x91u) = (double)EF_S16(START_ALTITUDE);
	EF_U8(unit + 0x1bu) = mission_class;
	for (i = 0; i < 20; ++i)
		EF_U8(unit + 0xa1u + (uint32_t)i) = EF_U8(loadout + (uint32_t)i);
	for (i = 0; i < 7; ++i)
		EF_U16(unit + 0x50u + (uint32_t)i * 2u) = 0xff;
	populate_slots_2aa34((uint32_t)(int32_t)(int16_t)n, aircraft, side_kind2, slot_recs, slot_table);

	unit = UNIT_TABLE + (uint32_t)n * UNIT_SIZE;
	EF_U32(unit + 0xbdu) = 0;
	EF_U8(unit + 0xc9u) = 0;
	EF_U32(unit + 0xb5u) = block;
	EF_U8(unit + 0x4eu) = aircraft;
	return (uint32_t)n;
}
