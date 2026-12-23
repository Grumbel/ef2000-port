/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Reference records: their stages and events. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1d778, 42 bytes. */
void select_stage_byte_1d778(ef_addr32 object)
{
    uint32_t index = EF_U8(object + 0xa5u);

    EF_U8(object + 0x41u) = EF_U8(EF_U32(object + 0xa1u) + index * 25u + 0x18u);
}

/* 0x1d8a8, 63 bytes. Advance the stage counter for some stage kinds; returns 1 if advanced by 0x1d8e8. */
uint32_t advance_stage_1d8a8(ef_addr32 object)
{
    uint8_t kind = EF_U8(object + 0x41u);
    uint8_t result = 0;

    if (kind < 0xc) {
        if (kind == 1)
            EF_U8(object + 0xa5u) += 1u;
        return 0;
    }
    if (kind != 0xc && kind != 0x10)
        return 0;
    if ((waypoint_near_1d8e8(object) & 0xffu) != 0) {
        result = 1;
        EF_U8(object + 0xa5u) += 1u;
    }
    return result;
}

/* 0x1e0ec, 68 bytes. Look up an event code for a record (position >> 8 as a 3-vector) and dispatch it unless the lookup returns -1. */
void dispatch_record_event_1e0ec(ef_addr32 rec, int16_t value)
{
    int32_t vec[3];
    int16_t code;

    vec[0] = EF_S32(rec + 9u) >> 8;
    vec[1] = EF_S32(rec + 0xdu) >> 8;
    vec[2] = EF_S32(rec + 0x11u) >> 8;
    code = (int16_t)guest_fn_39548_x(rec, 0xf, (int32_t)value);
    if (code != -1)
        dispatch_two_object_events((uint32_t)(uintptr_t)vec, (int32_t)code);
}

/* 0x1e130, 53 bytes. Forget the cached record pointer if it equals record index. */
void forget_record_1e130(int16_t index)
{
    ef_addr32 record = g_reference_records + (uint32_t)((int32_t)index * 171);

    if (record == g_selected_reference_record)
        g_selected_reference_record = 0;
}

/* 0x5437c, 134 bytes. Start every waiting reference record whose time has
 * come and advance the started ones. */
void update_reference_records(void)
{
    int16_t i;

    if ((uint16_t)g_reference_record_count == 0)
        return;
    for (i = 0; i < g_reference_record_count; i++) {
        ef_addr32 record = g_reference_records + (uint32_t)((int32_t)i * 0xab);

        if (EF_U8(record + 0x47u) == 0) {
            if ((reference_clock_reaches(EF_U32(record + 0xa1u) + 0x10u) & 0xffu) != 0) {
                EF_U8(record + 0x48u) = 1;
                advance_reference_record((int32_t)i);
            }
        }
        if (EF_U8(g_reference_records + (uint32_t)((int32_t)i * 0xab) + 0x47u) != 0)
            forget_record_1e130(i);
    }
}

/* 0x1d700, 120 bytes. Advance the reference record INDEX (171 bytes) by its
 * kind, byte +0x41: 0 chooses the stage, 1 starts the flight from its
 * waypoints, 8 integrates the flight, 0x0c and 0x10 integrate it and choose
 * the next stage when one is reached. */
void advance_reference_record(int16_t index)
{
    ef_addr32 record = g_reference_records + (uint32_t)((int32_t)index * 171);
    uint8_t kind = EF_U8(record + 0x41u);
    if (kind == 0) {
        select_stage_byte_1d778(record);
    } else if (kind == 1) {
        advance_stage_1d8a8(record);
        init_autopilot_context(record);
        select_stage_byte_1d778(record);
    } else if (kind == 8) {
        integrate_flight_1d954(record);
    } else if (kind == 0x0c || kind == 0x10) {
        integrate_flight_1d954(record);
        if ((uint8_t)advance_stage_1d8a8(record) != 0)
            select_stage_byte_1d778(record);
    }
}
