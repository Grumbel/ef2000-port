/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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

static void draw_flight_diagnostic_line(int16_t x, int16_t y, int offset, ef_addr32 text)
{
    guest_fn_48c90(12, (int32_t)x, (int32_t)(int16_t)(y + offset), text);
}

/* 0x401ac. Render the six rows of the flight diagnostics overlay. */
void draw_flight_diagnostics_401ac(int16_t index, int16_t x, int16_t y)
{
    char buffer[100];
    ef_addr32 text = ef_guest_address(buffer);
    const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    const ef_waypoint *point;
    int16_t grid_x;
    int16_t grid_y;
    double fuel;

    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_status_format),
                        (int)index, (int)flight->active);
    draw_flight_diagnostic_line(x, y, 8, text);

    grid_y = (int16_t)double_to_scaled_b4250(EF_FLIGHT_GROUP(index)->position[1]);
    grid_x = (int16_t)double_to_scaled_b4250(EF_FLIGHT_GROUP(index)->position[0]);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_position_format),
                        (int)grid_x, (int)grid_y);
    draw_flight_diagnostic_line(x, y, 14, text);

    flight = EF_FLIGHT_GROUP(index);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_mode_format),
                        (int)flight->mode, (int)flight->owner);
    draw_flight_diagnostic_line(x, y, 20, text);

    flight = EF_FLIGHT_GROUP(index);
    point = ef_guest_memory_ptr(flight->waypoints + flight->waypoint * 0x19u);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_waypoint_format),
                        (int)flight->keep_schedule, (int)flight->waypoint, (int)flight->waypoint_count,
                        point->x / 2048, point->y / 2048, (int)point->kind,
                        (int)point->time[0], (int)point->time[1], (int)point->time[2]);
    draw_flight_diagnostic_line(x, y, 26, text);

    flight = EF_FLIGHT_GROUP(index);
    fuel = guest_fn_2ccf0_flight(index, flight->aircraft,
                             flight->position[2], flight->speed);
    flight = EF_FLIGHT_GROUP(index);
    guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_fuel_format),
                        flight->fuel, flight->last_fuel, fuel);
    draw_flight_diagnostic_line(x, y, 32, text);

    flight = EF_FLIGHT_GROUP(index);
    {
        int16_t tagged = flight->intercepted_by;
        grid_y = (int16_t)double_to_scaled_b4250(flight->intercept_position[1]);
        grid_x = (int16_t)double_to_scaled_b4250(EF_FLIGHT_GROUP(index)->intercept_position[0]);
        guest_sprintf_a4342(text, ef_guest_address(g_flight_debug_intercept_format),
                            (int)EF_FLIGHT_GROUP(index)->intercept_target, (int)grid_x,
                            (int)grid_y, (int)tagged);
    }
    draw_flight_diagnostic_line(x, y, 38, text);
}
