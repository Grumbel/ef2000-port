/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>
#ifndef __WATCOMC__
#include <math.h>
#endif

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED timed_route_point {
    uint32_t x;
    uint32_t y;
    uint8_t reserved[8];
    int16_t hour;
    int16_t minute;
    int16_t second;
    uint8_t reserved2[2];
    uint8_t action;
} timed_route_point;

typedef struct EF_PACKED timed_route {
    uint8_t reserved[0x1c];
    int16_t count;
    uint16_t reserved2;
    ef_addr32 points;
} timed_route;

EF_STATIC_ASSERT(timed_point_size, sizeof(timed_route_point) == 0x19);
EF_STATIC_ASSERT(timed_point_hour, offsetof(timed_route_point, hour) == 0x10);
EF_STATIC_ASSERT(timed_point_minute, offsetof(timed_route_point, minute) == 0x12);
EF_STATIC_ASSERT(timed_point_second, offsetof(timed_route_point, second) == 0x14);
EF_STATIC_ASSERT(timed_point_action, offsetof(timed_route_point, action) == 0x18);
EF_STATIC_ASSERT(timed_route_count, offsetof(timed_route, count) == 0x1c);
EF_STATIC_ASSERT(timed_route_points, offsetof(timed_route, points) == 0x20);

#ifdef __WATCOMC__
static int32_t store_route_integer(double value);
#pragma aux store_route_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]

typedef struct extended_route_seconds {
    uint8_t bytes[10];
} extended_route_seconds;

/* The leg is scaled before the first truncation changes x87 control state.
 * Keep that product at x87 precision across the hour and minute stores. */
static void scale_leg_seconds(extended_route_seconds *seconds, const volatile double *minutes,
                              const double *minute_scale);
#pragma aux scale_leg_seconds = \
    "fld qword ptr ss:[edx]" "fmul qword ptr [ecx]" "fstp tbyte ptr ss:[eax]" \
    parm [eax] [edx] [ecx] modify exact []

static int32_t route_seconds(const extended_route_seconds *leg, const timed_route_point *previous,
                             const double *minute_scale, const double *hour_scale);
#pragma aux route_seconds = \
    "fld tbyte ptr ss:[eax]" "fld qword ptr [ecx]" \
    "fild word ptr [edx+16]" "fmul qword ptr [ebx]" \
    "fild word ptr [edx+18]" "fmulp st(2),st" \
    "faddp st(1),st" "faddp st(1),st" "call truncate_9d72c" \
    "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax]

#else
/* Native stand-ins for the x87 sequences above, at the same extended
 * precision. fistp stores the x87 indefinite integer when out of range. */
static int32_t store_route_integer(long double value)
{
    if (!(value > -2147483649.0L && value < 2147483648.0L))
        return (-2147483647 - 1);
    return (int32_t)value;
}

typedef struct extended_route_seconds {
    long double value;
} extended_route_seconds;

static void scale_leg_seconds(extended_route_seconds *seconds, const volatile double *minutes,
                              const double *minute_scale)
{
    seconds->value = (long double)*minutes * *minute_scale;
}

static int32_t route_seconds(const extended_route_seconds *leg, const timed_route_point *previous,
                             const double *minute_scale, const double *hour_scale)
{
    long double sum = leg->value + ((long double)previous->hour * *hour_scale +
                                    (long double)*minute_scale * previous->minute);

    return store_route_integer(sum < 0.0L ? ceill(sum) : floorl(sum));
}
#endif

/* 0xb52bc. Set arrival times from the preceding point and leg distance. */
void update_route_point_times_b52bc(ef_addr32 route_address, int16_t speed)
{
    const timed_route *route = ef_guest_memory_ptr(route_address);
    int index;

    for (index = 1; index < route->count; ++index) {
        timed_route_point *points = ef_guest_memory_ptr(route->points);
        timed_route_point *previous = &points[index - 1];
        timed_route_point *current = &points[index];
        volatile double distance = int_distance_2d_f83d0(
            (int32_t)(3u * previous->x), (int32_t)(3u * current->x),
            (int32_t)(3u * previous->y), (int32_t)(3u * current->y));
        volatile double minutes = divide_by_scaled_word_f8314(speed, 0, 0, 0, distance);
        extended_route_seconds leg_seconds;
        int16_t whole;

        points = ef_guest_memory_ptr(route->points);
        previous = &points[index - 1];
        current = &points[index];
        if (current->action == 5) {
            minutes = minutes + g_route_action5_delay_minutes;
        } else if (current->action == 8) {
            /* All six entries in the original mode table apply this delay. */
            minutes = g_route_action8_delay_numerator /
                (speed * g_route_minutes_to_hours) + minutes;
        }

        scale_leg_seconds(&leg_seconds, &minutes, &g_route_seconds_per_minute);
        current->hour = (int16_t)store_route_integer(truncate_9d72c(
            (previous->minute + minutes) * g_route_minutes_to_hours + previous->hour));
        whole = (int16_t)store_route_integer(truncate_9d72c(
            (minutes + previous->minute) + (previous->hour * 60)));
        current->minute = (int16_t)(whole % 60);
        whole = (int16_t)route_seconds(&leg_seconds, previous, &g_route_seconds_per_minute,
                                       &g_route_seconds_per_hour);
        current->second = (int16_t)(whole % 60);
    }
}
