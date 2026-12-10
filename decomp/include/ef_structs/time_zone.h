/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_TIME_ZONE_H
#define EF_STRUCTS_TIME_ZONE_H

#include "ef_types.h"

typedef struct {
    int32_t second;
    int32_t minute;
    int32_t hour;
    int32_t month_day;
    int32_t month;
    int32_t year;
    int32_t weekday;
    int32_t year_day;
    int32_t daylight;
} ef_calendar_time;

typedef struct {
    int32_t second;
    int32_t minute;
    int32_t hour;
    int32_t week;
    int32_t month;
    int32_t reserved;
    int32_t weekday;
    int32_t year_day;
    int32_t mode;
} ef_time_zone_rule;

EF_STATIC_ASSERT(calendar_day_offset, offsetof(ef_calendar_time, month_day) == 0x0c);
EF_STATIC_ASSERT(calendar_dst_offset, offsetof(ef_calendar_time, daylight) == 0x20);
EF_STATIC_ASSERT(time_zone_rule_mode_offset, offsetof(ef_time_zone_rule, mode) == 0x20);
EF_STATIC_ASSERT(time_zone_rule_size, sizeof(ef_time_zone_rule) == 0x24);

#endif
