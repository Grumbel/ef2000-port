/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Weapon station model parts. An object's 20 store stations are three-byte
 * entries from +0x19b (signed store type, then the remaining count word);
 * when a station runs empty its part of the object's shape page is switched
 * to the empty-pylon variant from the store's 145-byte type record, or
 * hidden (-1). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define OBJECT_PAGE          0x20u  /* int16 shape page */
#define OBJECT_NO_STATIONS   0xe9u  /* nonzero: object type without visible stores */
#define OBJECT_STATIONS      0x19bu /* 20 entries of three bytes */
#define STATION_SIZE         3u

#define STATION_COUNT        20
#define STORE_NONE           20     /* type of an unused station */

/* Store type records, 145 bytes each. */
#define STORE_RECORDS        0x0012bc86u
#define STORE_RECORD_SIZE    145
#define STORE_EMPTY_PART     0x02u  /* page word shown once the station is empty */
#define STORE_HIDE_MIDDLE_A  0x08u  /* either nonzero: stations 8..11 show no part */
#define STORE_HIDE_MIDDLE_B  0x0au
#define STORE_HIDE_LAST      0x0cu  /* nonzero: station 12 shows no part */

#define LAST_PLAIN_STATION   7
#define LAST_MIDDLE_STATION  11
#define LAST_PARTED_STATION  12

#define PART_HIDDEN          0xffffu

static ef_addr32 store_record(int32_t type)
{
	return STORE_RECORDS + (uint32_t)(type * STORE_RECORD_SIZE);
}

/* 0x8f22c  size 0x155  Update the shape part of UNIT's station SLOT after
 * its store ran out. */
void update_station_part_8f22c(int16_t unit, uint8_t slot)
{
	ef_addr32 object = lookup_filtered_indexed_object(unit);
	int16_t page;
	int32_t type;
	ef_addr32 record;
	uint16_t part;

	if (object == 0 || slot >= STATION_COUNT)
		return;
	page = (int16_t)EF_U16(object + OBJECT_PAGE);
	if (EF_U8(object + OBJECT_NO_STATIONS) != 0) {
		set_page_word_e7c50(page, PART_HIDDEN, slot);
		return;
	}
	type = (int8_t)EF_U8(object + OBJECT_STATIONS + (uint32_t)slot * STATION_SIZE);
	if (type == STORE_NONE)
		return;
	record = store_record(type);
	if (slot <= LAST_PLAIN_STATION)
		part = EF_U16(record + STORE_EMPTY_PART);
	else if (slot <= LAST_MIDDLE_STATION)
		part = EF_U16(record + STORE_HIDE_MIDDLE_A) != 0 || EF_U16(record + STORE_HIDE_MIDDLE_B) != 0
			? PART_HIDDEN : EF_U16(record + STORE_EMPTY_PART);
	else if (slot == LAST_PARTED_STATION)
		part = EF_U16(record + STORE_HIDE_LAST) != 0 ? PART_HIDDEN : EF_U16(record + STORE_EMPTY_PART);
	else
		return;
	set_page_word_e7c50(page, part, slot);
}
