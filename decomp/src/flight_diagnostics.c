/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED diagnostic_waypoint {
    int32_t x;
    int32_t y;
    uint8_t reserved[8];
    int16_t hour;
    int16_t minute;
    int16_t second;
    uint8_t reserved2[2];
    uint8_t action;
} diagnostic_waypoint;

typedef struct EF_PACKED diagnostic_flight {
    uint8_t aircraft;
    uint8_t reserved1[0x18];
    uint8_t performance_type;
    uint8_t mode;
    uint8_t reserved2[5];
    uint8_t status;
    uint8_t reserved3;
    int16_t tagged;
    int16_t intercept;
    uint8_t reserved4;
    double intercept_x;
    double intercept_y;
    uint8_t reserved5[0x2a];
    double position_x;
    double position_y;
    double fuel_argument;
    double fuel_factor;
    uint8_t reserved6[8];
    uint8_t action;
    ef_addr32 waypoints;
    uint8_t waypoint;
    uint8_t waypoint_count;
    uint8_t reserved7;
    double fuel_rate;
    double last_fuel;
    uint8_t reserved8[0x29];
} diagnostic_flight;

EF_STATIC_ASSERT(diagnostic_waypoint_size, sizeof(diagnostic_waypoint) == 0x19);
EF_STATIC_ASSERT(diagnostic_flight_size, sizeof(diagnostic_flight) == 0xca);
EF_STATIC_ASSERT(diagnostic_flight_position, offsetof(diagnostic_flight, position_x) == 0x61);
EF_STATIC_ASSERT(diagnostic_flight_intercept, offsetof(diagnostic_flight, intercept_x) == 0x27);
EF_STATIC_ASSERT(diagnostic_flight_waypoints, offsetof(diagnostic_flight, waypoints) == 0x8a);
EF_STATIC_ASSERT(diagnostic_flight_fuel_rate, offsetof(diagnostic_flight, fuel_rate) == 0x91);

#ifndef EF_DECOMP_NATIVE
extern const char g_flight_debug_status_format[];
extern const char g_flight_debug_position_format[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_flight_debug_mode_format[];
extern const char g_flight_debug_waypoint_format[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_flight_debug_fuel_format[];
extern const char g_flight_debug_intercept_format[];
#endif

/* Original entry uses AX/DL and two callee-popped binary64 values. */
double guest_fn_2ccf0_flight(int16_t index, uint8_t aircraft, double a, double b);
#ifdef __WATCOMC__
#pragma aux guest_fn_2ccf0_flight parm routine [eax] [edx] [] value [8087] modify exact [eax edx]
#endif

static const diagnostic_flight *diagnostic_flight_at(int16_t index)
{
    return ef_guest_memory_ptr(g_world_grid_base + (uint32_t)(index * 0xca));
}

static void draw_flight_diagnostic_line(int16_t x, int16_t y, int offset, ef_addr32 text)
{
    guest_fn_48c90(12, (int32_t)x, (int32_t)(int16_t)(y + offset), text);
}

/* 0x401ac. Render the six rows of the flight diagnostics overlay. */
void draw_flight_diagnostics_401ac(int16_t index, int16_t x, int16_t y)
{
    char buffer[100];
    ef_addr32 text = ef_guest_address(buffer);
    const diagnostic_flight *flight = diagnostic_flight_at(index);
    const diagnostic_waypoint *point;
    int16_t grid_x;
    int16_t grid_y;
    double fuel;

    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_status_format),
                        (int)index, (int)flight->status);
    draw_flight_diagnostic_line(x, y, 8, text);

    grid_y = (int16_t)double_to_scaled_b4250(diagnostic_flight_at(index)->position_y);
    grid_x = (int16_t)double_to_scaled_b4250(diagnostic_flight_at(index)->position_x);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_position_format),
                        (int)grid_x, (int)grid_y);
    draw_flight_diagnostic_line(x, y, 14, text);

    flight = diagnostic_flight_at(index);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_mode_format),
                        (int)flight->mode, (int)flight->aircraft);
    draw_flight_diagnostic_line(x, y, 20, text);

    flight = diagnostic_flight_at(index);
    point = ef_guest_memory_ptr(flight->waypoints + flight->waypoint * 0x19u);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_waypoint_format),
                        (int)flight->action, (int)flight->waypoint, (int)flight->waypoint_count,
                        point->x / 2048, point->y / 2048, (int)point->action,
                        (int)point->hour, (int)point->minute, (int)point->second);
    draw_flight_diagnostic_line(x, y, 26, text);

    flight = diagnostic_flight_at(index);
    fuel = guest_fn_2ccf0_flight(index, flight->performance_type,
                             flight->fuel_argument, flight->fuel_factor);
    flight = diagnostic_flight_at(index);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_fuel_format),
                        flight->last_fuel, flight->fuel_rate, fuel);
    draw_flight_diagnostic_line(x, y, 32, text);

    flight = diagnostic_flight_at(index);
    {
        int16_t tagged = flight->tagged;
        grid_y = (int16_t)double_to_scaled_b4250(flight->intercept_y);
        grid_x = (int16_t)double_to_scaled_b4250(diagnostic_flight_at(index)->intercept_x);
        guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_intercept_format),
                            (int)diagnostic_flight_at(index)->intercept, (int)grid_x,
                            (int)grid_y, (int)tagged);
    }
    draw_flight_diagnostic_line(x, y, 38, text);
}
