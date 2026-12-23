/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

/* Object +0x177 is an unaligned IEEE-754 double. Access its representation
 * bytewise so this source does not require a runtime memcpy helper. */
static double read_object_limit(ef_addr32 object_ptr)
{
    const uint8_t *object = (const uint8_t *)ef_guest_memory_ptr(object_ptr);
    union { uint8_t bytes[8]; double value; } number;
    uint16_t i;
    for (i = 0; i < 8; ++i) number.bytes[i] = object[0x177 + i];
    return number.value;
}

/* 0x2e08c. Set the fuel of a flight to that of its unit with the least, but
 * no more than its aircraft carry with one centreline and two wing tanks. */
void update_flight_fuel(int16_t index)
{
    uint16_t entry;
    ef_flight_group *flight;
    uint8_t type;
    double fuel;

    if (index == 0xff) return;
    flight = EF_FLIGHT_GROUP(index);
    type = flight->aircraft;
    {
        const ef_fuel_capacity *record = &g_fuel_capacities[type];
        long double extended = (long double)record->internal_fuel +
                               (long double)record->centreline_tank;
        extended += (long double)record->wing_tank *
                    (long double)g_wing_tank_count;
        fuel = (double)extended;
    }
    for (entry = 0; entry < 7; ++entry) {
        /* The original reloads the flight base for every slot. This matters
         * if filtered lookups have stateful side effects. */
        ef_addr32 object = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(index)->units[entry]);
        if (object != 0) {
            double unit_fuel = read_object_limit(object);
            if (!(unit_fuel >= fuel)) {
                fuel = unit_fuel;
            }
        }
    }
    /* The original reloads the table base again after the lookups. */
    flight = EF_FLIGHT_GROUP(index);
    flight->fuel = fuel;
}
