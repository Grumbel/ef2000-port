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

/* 0x0002e08c  size 0xc9  drafted. Original callers 0x2ce18,
 * 0x2e030 and 0x85420. The x87 computes a rounded initial double limit,
 * then updates it from all seven indexed objects; NaNs are not discarded.
 * Exact x87 exception and extended-precision behavior awaits differential. */
void recompute_grid_limit(int16_t cell)
{
    uint16_t entry;
    ef_flight_group *row;
    uint8_t type;
    double threshold;

    if (cell == 0xff) return;
    row = EF_FLIGHT_GROUP(cell);
    type = row->aircraft;
    {
        const ef_grid_type_record *record = &g_grid_type_records[type];
        long double extended = (long double)record->limit_a +
                               (long double)record->limit_b;
        extended += (long double)record->limit_multiplier *
                    (long double)g_grid_limit_scale;
        threshold = (double)extended;
    }
    for (entry = 0; entry < 7; ++entry) {
        /* The original reloads the row base for every slot. This matters
         * if filtered lookups have stateful side effects. */
        ef_addr32 object = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(cell)->units[entry]);
        if (object != 0) {
            double limit = read_object_limit(object);
            if (!(limit >= threshold)) {
                threshold = limit;
            }
        }
    }
    /* The original reloads the grid base again after the lookups. */
    row = EF_FLIGHT_GROUP(cell);
    row->fuel = threshold;
}
