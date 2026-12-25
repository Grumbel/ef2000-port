/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Questions about a unit's kind, state and target. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x16984, 45 bytes. Is the unit alive and not of kind 0xc? */
uint32_t unit_active_16984(uint32_t index)
{
    ef_flight_group *unit = EF_FLIGHT_GROUP(index);

    return unit->count != 0 && unit->mode != EF_MODE_IN_HANGAR;
}

/* 0x16a04, 56 bytes. */
uint32_t unit_kind1_with_target_16a04(uint32_t index)
{
    ef_flight_group *unit;

    if ((unit_active_16984(index) & 0xffffu) == 0)
        return 0;
    unit = EF_FLIGHT_GROUP(index);
    return unit->mission == EF_FLIGHT_MISSION_STRIKE && unit->target_points != 0;
}

/* 0x16a3c, 55 bytes. */
uint32_t unit_kind_6_or_7_16a3c(uint32_t index)
{
    uint8_t kind = EF_FLIGHT_GROUP(index)->mission;

    if ((unit_active_16984(index) & 0xffffu) == 0)
        return 0;
    return kind == EF_FLIGHT_MISSION_CLOSE_SUPPORT || kind == EF_FLIGHT_MISSION_BATTLEFIELD;
}

/* 0x16a74, 64 bytes. */
uint32_t unit_kind_b_or_flag_16a74(uint32_t index)
{
    if ((unit_active_16984(index) & 0xffffu) == 0)
        return 0;
    if (EF_FLIGHT_GROUP(index)->mission == EF_FLIGHT_MISSION_WILD_WEASEL)
        return 1;
    return ((uint16_t)find_special_slot_173c4(index) & 0xffffu) != 0;
}

/* 0x174c8, 47 bytes. Does the unit's target differ from value and the unit's kind allow it? */
uint32_t unit_target_differs_174c8(uint32_t index, int32_t value)
{
    if ((uint16_t)EF_FLIGHT_GROUP(index)->side == value)
        return 0;
    return unit_kind_allows_174f8(index) != 0;
}

/* 0x174f8, 62 bytes. Is the unit's kind not one of 0, 7, 9, 0xa, 0xb, 0xc? */
uint32_t unit_kind_allows_174f8(uint32_t index)
{
    uint8_t kind = EF_FLIGHT_GROUP(index)->mode;

    return !(kind == EF_MODE_IN_HANGAR || kind == EF_MODE_WAIT_FOR_RUNWAY || kind == EF_MODE_TAXI || kind == EF_MODE_TAKE_OFF || kind == EF_MODE_LAND || kind == EF_MODE_NONE);
}

/* 0x1b52c, 42 bytes. */
uint32_t selected_unit_visible_1b52c(void)
{
    int32_t id = g_view_target_unit;
    ef_addr32 unit;

    if (id == 0xff)
        return 0;
    unit = lookup_filtered_indexed_object(id);
    if (unit == 0 || (EF_UNIT(unit)->flags & EF_UNIT_FREE) != 0)
        return 0;
    return 1;
}

/* 0x2db64, 63 bytes. Whether network player SLOT flies in flight ID. */
uint32_t network_player_in_flight(int16_t id, uint32_t slot)
{
    ef_addr32 unit;

    if (id == 0xff)
        return 0;
    slot &= 0xffu;
    unit = lookup_filtered_indexed_object(EF_S16(0x001a5c30u + slot * 27u));
    return unit != 0 && EF_U16(unit + 0x28u) == (uint16_t)id;
}

/* 0x7556c, 90 bytes. Return the pointer or value associated with the unit's slot. */
uint32_t unit_slot_value_7556c(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    uint8_t slot;

    if (unit == 0)
        return 0;
    if ((uint16_t)g_active_group == (uint16_t)EF_UNIT(unit)->flight) {
        if (unit + 0x2bu != 0)
            return EF_UNIT(unit)->name_entry;
        slot = EF_UNIT(unit)->member;
    } else {
        slot = EF_UNIT(unit)->member;
    }
    if (slot == 0)
        return 0;
    return (uint32_t)slot * 8u - 8u + 0x00126a44u + 4u;
}

/* 0x169b4, 79 bytes. */
uint32_t unit_in_state_169b4(int32_t index)
{
    uint8_t state = EF_FLIGHT_GROUP(index)->mission;
    if ((uint16_t)unit_active_16984(index) == 0)
        return 0;
    if (state == EF_FLIGHT_MISSION_PATROL)
        return 1;
    return state == EF_FLIGHT_MISSION_SCRAMBLE || state == EF_FLIGHT_MISSION_ESCORT || state == EF_FLIGHT_MISSION_SEARCH_AND_DESTROY || state == EF_FLIGHT_MISSION_WILD_WEASEL || state == EF_FLIGHT_MISSION_ECM_ESCORT || state == EF_FLIGHT_MISSION_HUNT_SUPPORT;
}

/* 0x16ab4, 87 bytes. Whether a ground site has units with weapons against aircraft. */
uint32_t site_can_engage_flights(uint32_t index)
{
    const ef_ground_site *site = EF_GROUND_SITE(index);
    uint8_t type;
    if (site->active == 0)
        return 0;
    type = site->type;
    if (type == 8 || type == 0x0e || type == 0x11 || type == 0x16 || type == 0x17 || type == 0x1a)
        return 1;
    return type >= 0x21 && type <= 0x25;
}
