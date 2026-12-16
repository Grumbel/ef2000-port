/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    STATION_COUNT = 20,
    OBJECT_STATION_TYPE = 0x19b,   /* 3-byte stations: type, then a count word */
    OBJECT_STATION_COUNT = 0x19c,
    OBJECT_SELECTED_STATION = 0x1d7,
    WEAPON_RECORD_SIZE = 0x91,
    SKIPPED_TYPE_A = 0x21,
    SKIPPED_TYPE_B = 0x22
};

static int8_t station_type(ef_addr32 object, int16_t station)
{
    return (int8_t)EF_U8(object + OBJECT_STATION_TYPE + (uint32_t)(station * 3));
}

static uint16_t station_count(ef_addr32 object, int16_t station)
{
    return EF_U16(object + OBJECT_STATION_COUNT + (uint32_t)(station * 3));
}

static uint8_t weapon_category(int8_t type)
{
    return EF_U8(0x0012bc97u + (uint32_t)(type * WEAPON_RECORD_SIZE));
}

/* 0x85e74. Find the next loaded station after the player's selected one
 * that carries a different weapon of CATEGORY; STATION_COUNT if none. */
int16_t next_station_of_category(uint8_t category)
{
    ef_addr32 object = lookup_filtered_indexed_object(g_watched_unit);
    int16_t selected;
    int16_t station;
    int16_t selected_type;
    int8_t type;

    if ((int8_t)EF_U8(object + OBJECT_SELECTED_STATION) >= STATION_COUNT)
        EF_U8(object + OBJECT_SELECTED_STATION) = 0;
    selected = (int8_t)EF_U8(object + OBJECT_SELECTED_STATION);
    if (selected == STATION_COUNT)
        return STATION_COUNT;
    selected_type = station_type(object, selected);

    station = selected;
    for (;;) {
        station++;
        if (station >= STATION_COUNT)
            station = 0;
        if (station == (int8_t)EF_U8(object + OBJECT_SELECTED_STATION))
            break;
        type = station_type(object, station);
        if (weapon_category(type) != category || station_count(object, station) == 0)
            continue;
        if (type == selected_type || type == SKIPPED_TYPE_A || type == SKIPPED_TYPE_B)
            continue;
        break;
    }
    if (weapon_category(station_type(object, station)) == category
        && station_count(object, station) != 0)
        return station;
    return STATION_COUNT;
}
