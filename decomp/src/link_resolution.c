/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#if defined(EF_DECOMP_HOST_TEST) || defined(EF_DECOMP_NATIVE)
#include "ef_guest_memory.h"
#endif
#include "ef_mem.h"

/* 0x38658, 0x1a bytes. The waypoint after CURRENT, or the first one of ROUTE when
 * CURRENT is zero or the last one: a site drives its route in a circle. */
ef_addr32 next_site_waypoint(int16_t route, ef_addr32 current)
{
    if (current != 0) {
        const ef_site_waypoint *waypoint = EF_SITE_WAYPOINT(current);
        if (waypoint->next != 0) { return waypoint->next; }
    }
    return g_site_routes[route];
}

/* 0x3856c, 0x17 bytes. Send the ground site at ADDRESS to its next waypoint. */
ef_addr32 advance_site_waypoint(ef_addr32 address)
{
    ef_ground_site *site = ef_guest_memory_ptr(address);
    ef_addr32 found = next_site_waypoint(site->route, site->waypoint);
    site->waypoint = found;
    return found;
}

/* 0x8ccec, 90 bytes. Reset a unit's link slots to 0xff. */
void reset_unit_links(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    uint32_t i;

    if (unit == 0)
        return;
    EF_UNIT(unit)->radar_lock = 0xff;
    EF_UNIT(unit)->radar_mode = 1;
    for (i = 0; i < 8; i++)
        EF_U16(unit + 0x12bu + i * 2u) = 0xff;
    EF_UNIT(unit)->radar_candidate = 0xff;
    EF_UNIT(unit)->radar_state = 3;
    EF_UNIT(unit)->radar_index = 8;
    EF_UNIT(unit)->radar_candidate = 0;
}

/* 0x38584, 71 bytes. Take the next free slot index of the 2000-slot table. */
uint32_t new_site_route(void)
{
    uint32_t index = 0;

    if (g_site_route_count < 0x7d0) {
        index = (uint16_t)g_site_route_count;
        EF_U32(0x0019f5b0u + (uint32_t)((int32_t)(int16_t)index * 4)) = 0;
        g_site_route_count = (int16_t)(index + 1u);
        return index;
    }
    ui_report_missing_record(0x00183434u);
    return index;
}

/* 0x8cd48, 46 bytes. Word 0x12db60 = 1; 0x8c0f0(0) returns a signed word in
 * AX; unless it is -1, store it at word 0x1f71d0 and at +0x16 of the object
 * returned by 0x8c0bc(sign-extended AX). */
void select_object_8cd48(void)
{
    int16_t value;
    EF_U16(0x0012db60u) = 1;
    value = (int16_t)allocate_unit_slot_8c0f0(0);
    if ((int32_t)value != -1) {
        ef_addr32 object = indexed_object_direct_slot((int32_t)value);
        g_excluded_object_index = (uint16_t)value;
        EF_UNIT(object)->id = (uint16_t)value;
    }
}
