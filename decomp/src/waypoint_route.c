/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#include <string.h>

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define ROUTE_TABLE_A        0x000b4680u /* 8 dwords copied for 0xb59a8 */
#define ROUTE_TABLE_B        0x000b46a0u
#define TYPE_RECORD_SIZE     0xe5u
#define TYPE_SPEED           0x00128591u /* double per aircraft type */
#define SPEED_SCALE          0x0018e94cu /* double */
#define ROUTE_ALLOC_SIZE     0x96u
#define ROUTE_POINT_SIZE     0x19u
#define ROUTE_POINT_SLOTS    0x1f4
#define ROUTE_START_POINTS   4

/* Object: dword +0x13 is the flight record. */
#define OBJECT_FLIGHT        0x13u
/* Flight record. */
#define FLIGHT_ROUTE         0x20u
#define FLIGHT_X             0x08u
#define FLIGHT_Y             0x0cu
#define FLIGHT_TIME          0x10u
#define FLIGHT_HEADING       0x14u
#define FLIGHT_PITCH         0x16u
#define FLIGHT_POINT         0x18u
#define FLIGHT_SLOTS         0x1au
#define FLIGHT_POINTS        0x1cu
#define FLIGHT_MODE          0x1eu
#define FLIGHT_FIELD_74      0x74u
/* Route point, 0x19 bytes. */
#define POINT_X              0x00u
#define POINT_Y              0x04u
#define POINT_HEADING        0x08u
#define POINT_PITCH          0x0au
#define POINT_TIME           0x0cu
#define POINT_ALTITUDE       0x10u
#define POINT_FIELD_12       0x12u
#define POINT_FIELD_14       0x14u
#define POINT_SPEED          0x16u
#define POINT_KIND           0x18u
#define POINT_KIND_LEG       6u
#define POINT_KIND_END       7u

/* 0xb5d8c, 579 bytes. Give OBJECT's flight a fresh autopilot route from
   (X, Y) at time TIME: the route is planned by 0xb59a8 at the type's
   cruise speed, the flight starts at its first point and the four
   start points become legs, the last one ending the route. */
void build_waypoint_route_b5d8c(ef_addr32 object, int16_t x, int16_t y, int16_t time)
{
    uint32_t table_a[8];
    uint32_t table_b[8];
    ef_addr32 flight = EF_U32(object + OBJECT_FLIGHT);
    ef_addr32 route;
    ef_addr32 point;
    int32_t speed;
    int32_t speed_word;
    int16_t i;

    memcpy(table_a, ef_guest_memory_ptr(ROUTE_TABLE_A), sizeof table_a);
    memcpy(table_b, ef_guest_memory_ptr(ROUTE_TABLE_B), sizeof table_b);
    speed = (int32_t)truncate_9d72c(EF_F64(TYPE_SPEED + TYPE_RECORD_SIZE * EF_U8(flight)) * EF_F64(SPEED_SCALE));
    route = guest_fn_cc6c0_x(ROUTE_ALLOC_SIZE, 0x0018e930u); /* "Unable to alloc apm wproute" */
    EF_U32(flight + FLIGHT_ROUTE) = route;

    speed_word = (int16_t)speed;
    guest_fn_b59a8(EF_U32(object + OBJECT_FLIGHT), (int32_t)x, (int32_t)y, 0,
                   0, (uint32_t)(int32_t)time, 0, 0, ef_guest_address(table_a),
                   ef_guest_address(table_b), 4, 1, 5);

    flight = EF_U32(object + OBJECT_FLIGHT);
    route = EF_U32(flight + FLIGHT_ROUTE);
    EF_S32(route + POINT_X) = x;
    EF_S32(route + POINT_Y) = y;
    EF_U16(route + POINT_HEADING) = 0;
    EF_U16(route + POINT_PITCH) = 0;
    EF_U16(route + POINT_TIME) = (uint16_t)time;
    EF_U32(flight + FLIGHT_X) = EF_U32(route + POINT_X);
    EF_U32(flight + FLIGHT_Y) = EF_U32(route + POINT_Y);
    EF_S32(flight + FLIGHT_TIME) = time;
    EF_U16(flight + FLIGHT_HEADING) = EF_U16(route + POINT_HEADING);
    EF_U16(flight + FLIGHT_PITCH) = EF_U16(route + POINT_PITCH);
    EF_U16(flight + FLIGHT_POINT) = 0;
    EF_U16(flight + FLIGHT_SLOTS) = ROUTE_POINT_SLOTS;
    EF_U16(flight + FLIGHT_POINTS) = ROUTE_START_POINTS;
    EF_U16(flight + FLIGHT_MODE) = 1;
    EF_U32(flight + FLIGHT_FIELD_74) = 0;
    EF_U16(route + POINT_ALTITUDE) = (uint16_t)g_campaign_hour;
    EF_U16(route + POINT_FIELD_12) = 0;
    EF_U16(route + POINT_FIELD_14) = 0;

    for (i = 0; i < EF_S16(flight + FLIGHT_POINTS); i++) {
        point = EF_U32(flight + FLIGHT_ROUTE) + ROUTE_POINT_SIZE * (uint32_t)(int32_t)i;
        EF_U8(point + POINT_KIND) = POINT_KIND_LEG;
        EF_U16(point + POINT_SPEED) = (uint16_t)speed_word;
        EF_U16(point + POINT_TIME) = (uint16_t)time;
    }

    /* The last start point closes the route. */
    point = EF_U32(flight + FLIGHT_ROUTE) + ROUTE_POINT_SIZE * (uint32_t)(EF_S16(flight + FLIGHT_POINTS) - 1);
    EF_U16(point + POINT_ALTITUDE) = (uint16_t)((uint16_t)g_campaign_hour + 8u);
    EF_U16(point + POINT_FIELD_12) = 0;
    EF_U16(point + POINT_FIELD_14) = 0;
    EF_U8(point + POINT_KIND) = POINT_KIND_END;
}

/* 0x84e3c, 289 bytes. The position of a waypoint of the unit's flight, in map
 * units: y to OUT[0], x to OUT[1]. For a target each member of the flight has
 * its own aiming point: the cell of the target (+0xb5) and an offset. */
void waypoint_position_84e3c(ef_addr32 out, uint32_t unit, uint32_t waypoint)
{
    ef_addr32 object = lookup_filtered_indexed_object((int16_t)unit);
    int32_t index;
    const ef_waypoint *point;
    ef_addr32 target;
    uint32_t member;

    if (object == 0u)
        return;
    index = EF_S16(object + 0x28u);
    if (EF_FLIGHT_GROUP(index)->waypoints == 0u)
        guest_callptr3_x(g_gui_error_hook, 0x00189bf8u, (uint32_t)(int32_t)(int16_t)unit, (uint32_t)index);
    point = (const ef_waypoint *)ef_guest_memory_ptr(EF_FLIGHT_GROUP(index)->waypoints) + (waypoint & 0xffu);
    EF_S32(out) = point->y;
    EF_S32(out + 4u) = point->x;
    if (point->kind != 5u)
        return;
    member = EF_U8(object + 0x2au);
    target = EF_U32(ef_guest_address(EF_FLIGHT_GROUP(index)) + 0xb5u);
    EF_S32(out + 4u) = EF_S16(target) * 2048 + 1024 + EF_S16(target + member * 6u + 0x18u);
    EF_S32(out) = EF_S16(target + 2u) * 2048 + 1024 + EF_S16(target + member * 6u + 0x1au);
}

/* 0x84ff0, 180 bytes. Fill one 25-byte entry of a unit's table (stack arguments). */
void fill_unit_entry_84ff0(int16_t unit, ef_addr32 position,
                           uint32_t stack_a, uint32_t stack_b, uint32_t stack_index, uint32_t stack_flag,
                           ef_addr32 stack_words)
{
    ef_flight_group *owner = EF_FLIGHT_GROUP(unit);
    uint32_t offset = (stack_index & 0xffu) * 25u;
    ef_addr32 entry;

    entry = owner->waypoints + offset;
    EF_U32(entry) = EF_U32(position);
    EF_U32(owner->waypoints + offset + 4u) = EF_U32(position + 4u);
    EF_U32(owner->waypoints + offset + 8u) = stack_a;
    EF_U32(owner->waypoints + offset + 0xcu) = stack_b;
    EF_U8(owner->waypoints + offset + 0x18u) = (uint8_t)stack_flag;
    EF_U16(owner->waypoints + offset + 0x10u) = EF_U16(stack_words);
    EF_U16(owner->waypoints + offset + 0x12u) = EF_U16(stack_words + 2u);
    EF_U16(owner->waypoints + offset + 0x14u) = EF_U16(stack_words + 4u);
    EF_U16(owner->waypoints + offset + 0x16u) = EF_U16(stack_words + 6u);
}

/* 0x850a4, 157 bytes. Allocate a unit's table of 25-byte entries. */
void alloc_unit_entries_850a4(int16_t unit, uint8_t count)
{
    ef_flight_group *owner;
    ef_addr32 table;

    if (g_group_table == 0)
        guest_fatal_arg(0x00189c40u, (uint32_t)(int32_t)unit);
    if (g_route_roster == 0)
        guest_fatal_arg(0x00189c60u, (uint32_t)(int32_t)unit);
    table = guest_callptr_eax_ret_x(g_allocation_callback, (uint32_t)count * 25u);
    EF_FLIGHT_GROUP(unit)->waypoints = table;
    if (table == 0)
        guest_fatal_arg(0x00189c84u, (uint32_t)(int32_t)unit);
    owner = EF_FLIGHT_GROUP(unit);
    owner->waypoint = 0;
    owner->waypoint_count = count;
}

/* 0x1d7a4, 159 bytes. Initialise an autopilot context from its waypoint table. */
void init_autopilot_context_1d7a4(ef_addr32 context)
{
    ef_addr32 table = EF_U32(context + 0xa1u);
    double scale = 2.4384;

    EF_F64(context + 0x51u) = (double)EF_S32(table + 4u) * scale;
    table = EF_U32(context + 0xa1u);
    EF_U32(context + 0x61u) = 0;
    EF_U32(context + 0x65u) = 0xbff00000u;
    EF_U32(context + 0x91u) = 0;
    EF_U32(context + 0x95u) = 0x40490000u;
    EF_U32(context + 0x79u) = 0;
    EF_U32(context + 0x7du) = 0x4075e000u;
    EF_U32(context + 0x69u) = 0x47ae147bu;
    EF_U32(context + 0x6du) = 0x3fb47ae1u;
    EF_F64(context + 0x59u) = (double)EF_S32(table) * scale;
    EF_U32(context + 0x99u) = 0;
    EF_U32(context + 0x9du) = 0x3ff00000u;
    EF_F64(context + 0x81u) = report_waypoint_offset_1d844(context);
    EF_U32(context + 0x89u) = 0;
    g_selected_reference_record = context;
    EF_U32(context + 0x8du) = 0;
}

/* 0x1d844, 100 bytes. Return the helper result for the scaled offset of the current waypoint (ST0). */
double report_waypoint_offset_1d844(ef_addr32 context)
{
    ef_addr32 entry = EF_U32(context + 0xa1u) + (uint32_t)EF_U8(context + 0xa5u) * 25u;
    double scale = 2.4384;
    double a = (double)EF_S32(entry + 4u) * scale - EF_F64(context + 0x51u);
    double b = (double)EF_S32(entry) * scale - EF_F64(context + 0x59u);

    return atan2_b4620(b, a);
}

/* 0x1d8e8, 106 bytes. True when the current waypoint is within the limit on either axis. */
uint8_t waypoint_near_1d8e8(ef_addr32 context)
{
    ef_addr32 entry = EF_U32(context + 0xa1u) + (uint32_t)EF_U8(context + 0xa5u) * 25u;
    double scale = 2.4384;
    double x = (double)EF_S32(entry + 4u) * scale - EF_F64(context + 0x51u);
    double y = (double)EF_S32(entry) * scale - EF_F64(context + 0x59u);
    double limit = 200.0;

    if (x < 0)
        x = -x;
    if (x < limit)
        return 1;
    if (y < 0)
        y = -y;
    return !(y >= limit);
}

/* 0x84f60, 144 bytes. The height of a waypoint of the unit's flight: metres,
 * up is negative, 0.0 when it has none or the unit is missing. */
double waypoint_height_84f60(int16_t unit, uint8_t waypoint)
{
    ef_addr32 object = lookup_filtered_indexed_object(unit);
    const ef_waypoint *waypoints;

    if (object == 0)
        return 0.0;
    if (EF_FLIGHT_GROUP(EF_S16(object + 0x28u))->waypoints == 0)
        guest_report_parser_enum_error(0x00189c1cu, (uint32_t)(int32_t)unit,
                                       (uint32_t)(int32_t)EF_S16(object + 0x28u));
    waypoints = ef_guest_memory_ptr(EF_FLIGHT_GROUP(EF_S16(object + 0x28u))->waypoints);
    return waypoints[waypoint].height;
}

static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/* 0x85144, 0x25 bytes. Whether a waypoint has a time: hour, minute
 * and second are -1 when it has none. */
uint8_t waypoint_has_time(ef_addr32 time)
{
    const uint8_t *p = (const uint8_t *)ef_guest_memory_ptr(time);
    return read_word(p) != 0xffffu || read_word(p + 2) != 0xffffu ||
           read_word(p + 4) != 0xffffu;
}

/* 0x85358, 0x26 bytes. Send a flight back to the previous waypoint. */
void step_waypoint_back(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    if (flight->waypoint != 0) { --flight->waypoint; }
}

/* 0x85380, 104 bytes. Go back over the patrol points (kind 2) before the
 * current waypoint, to the first one of a patrol loop. */
void back_to_patrol_start_85380(uint32_t index)
{
    for (;;) {
        const ef_flight_group *flight = EF_FLIGHT_GROUP((int16_t)index);
        const ef_waypoint *waypoints = ef_guest_memory_ptr(flight->waypoints);

        if (flight->waypoint == 0u)
            break;
        if (waypoints[flight->waypoint - 1].kind != 2u)
            break;
        step_waypoint_back((int16_t)index);
    }
}

/* 0x85400, 31 bytes. Send a flight to its last waypoint. */
void go_to_last_waypoint(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    flight->waypoint = (uint8_t)(flight->waypoint_count - 1u);
}
