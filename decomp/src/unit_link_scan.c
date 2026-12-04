/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    link_scan_remove = 0,
    link_scan_find_existing = 1,
    link_scan_find_empty = 2,
    link_scan_finished = 3,
    link_scan_empty_id = 0xff
};

static void finish_unit_link_scan(ef_unit_link_scan *unit)
{
    unit->slot = EF_UNIT_LINK_SLOTS;
    unit->phase = link_scan_finished;
}

static void start_unit_link_scan(ef_unit_link_scan *unit, int16_t index)
{
    const ef_motion_object *player;
    int32_t range;

    if (unit->phase == link_scan_find_existing) {
        unit->slot = 0;
        unit->phase = link_scan_find_empty;
        return;
    }

    unit->slot = 0;
    unit->candidate = (int16_t)next_unit_6a148((uint32_t)(int32_t)unit->candidate);
    player = ef_guest_memory_ptr(g_current_object);
    range = (int32_t)(g_unit_link_ranges[player->class_code].range * 1000u);
    unit->phase = check_unit_link_candidate_73210(index, unit->candidate, (double)range,
                                                  0.0, 0.0, 0.5235987756, 1.0471975512,
                                                  unit->link_mode);
}

/* 0x73500, 564 bytes. Process one slot of the unit's pending contact scan. */
void scan_unit_contact_links_73500(int16_t index)
{
    ef_addr32 address = lookup_filtered_indexed_object(index);
    ef_unit_link_scan *unit;

    if (address == 0)
        return;
    unit = ef_guest_memory_ptr(address);
    if (unit->slot >= EF_UNIT_LINK_SLOTS)
        start_unit_link_scan(unit, index);

    switch (unit->phase) {
    case link_scan_find_existing:
        if (unit->links[unit->slot] == unit->candidate)
            finish_unit_link_scan(unit);
        else
            ++unit->slot;
        break;
    case link_scan_find_empty:
        if (unit->links[unit->slot] != link_scan_empty_id) {
            ++unit->slot;
            break;
        }
        if (g_unit_link_notice_enabled == 1)
            dispatch_unit_event_46254((uint32_t)(int32_t)index, unit->candidate, 0x80, 0, 0, 0);
        unit->links[unit->slot] = unit->candidate;
        if (unit->kind == 1 || unit->kind == 3 || unit->kind == 4)
            report_contact_73820(index, unit->candidate);
        finish_unit_link_scan(unit);
        break;
    case link_scan_remove:
        if (unit->links[unit->slot] == unit->candidate) {
            dispatch_unit_event_46254((uint32_t)(int32_t)index, unit->candidate, 0x81, 0, 0, 0);
            unit->links[unit->slot] = link_scan_empty_id;
            finish_unit_link_scan(unit);
        } else {
            ++unit->slot;
        }
        break;
    }
}
