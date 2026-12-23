/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

/* 0x2bab0, 48 bytes. Angle from POINT to a flight. */
double bearing_to_flight(ef_addr32 point, int16_t index)
{
    const double *p = ef_guest_memory_ptr(point);
    const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    volatile double dx = flight->position[0] - p[0];
    volatile double dy = flight->position[1] - p[1];

    return atan2_b4620(dy, dx);
}

/* 0x2bae0, 91 bytes. Flat distance from POINT to a flight in kilometres. */
double distance_to_flight_km(ef_addr32 point, int16_t index)
{
    const double *p = ef_guest_memory_ptr(point);
    const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    volatile double a[3];
    volatile double b[3];

    a[0] = p[0] * g_flight_distance_scale;
    a[1] = p[1] * g_flight_distance_scale;
    a[2] = p[2] * g_flight_distance_scale;
    b[0] = flight->position[0] * g_flight_distance_scale;
    b[1] = flight->position[1] * g_flight_distance_scale;
    b[2] = flight->position[2] * g_flight_distance_scale;
    return distance_2d_b415c(ef_guest_address(a), ef_guest_address(b));
}
