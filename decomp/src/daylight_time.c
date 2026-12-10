/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    TRANSITION_BY_WEEK = 0,
    TRANSITION_JULIAN_DAY = 1
};

static int compare_day(const ef_calendar_time *time, const ef_time_zone_rule *rule,
                       int leap_year, int month_days)
{
    if (rule->mode == TRANSITION_BY_WEEK) {
        int32_t weekday_delta = time->weekday - rule->weekday;
        int32_t week_day = time->month_day - (weekday_delta + 7) % 7;
        int32_t previous_week_day = time->month_day - 1 - (weekday_delta + 6) % 7;

        if (time->month < rule->month)
            return -1;
        if (time->month > rule->month)
            return 1;
        if (rule->week == 5) {
            /* The last occurrence is the only one with fewer than seven
             * days left in the month. */
            if (week_day <= month_days - 7)
                return -1;
            return previous_week_day > month_days - 7 ? 1 : 0;
        } else {
            int32_t first_day_of_week = (rule->week - 1) * 7 + 1;

            if (week_day < first_day_of_week)
                return -1;
            return previous_week_day >= first_day_of_week ? 1 : 0;
        }
    } else {
        int32_t year_day = rule->year_day;

        if (rule->mode == TRANSITION_JULIAN_DAY) {
            if (leap_year && year_day > g_calendar_month_offsets[2])
                ++year_day;
            --year_day;
        }
        if (time->year_day < year_day)
            return -1;
        return time->year_day > year_day;
    }
}

static int before_transition(ef_addr32 time_address, const ef_calendar_time *time,
                             const ef_time_zone_rule *rule, int leap, int days)
{
    int day_order = compare_day(time, rule, leap, days);

    return day_order < 0 ||
           (day_order == 0 &&
            triple_less_than(time_address, (ef_addr32)(uintptr_t)rule));
}

/* 0x10e97f, 691 bytes. Evaluate the daylight-saving rules in chronological
 * order. A season whose start follows its end spans the new year. */
uint32_t apply_daylight_time_10e97f(ef_addr32 time_address)
{
    ef_calendar_time *time = ef_guest_memory_ptr(time_address);
    uint32_t daylight = 0;

    if (EF_U8(g_time_zone_daylight_label)) {
        const ef_time_zone_rule *first = &g_time_zone_daylight_start;
        const ef_time_zone_rule *last = &g_time_zone_daylight_end;
        int reversed = compare_dates_10e957((ef_addr32)(uintptr_t)first,
                                            (ef_addr32)(uintptr_t)last,
                                            (uint32_t)time->year);
        int leap = is_leap_year((int32_t)((uint32_t)time->year + 1900u));
        const int16_t *months = leap ? g_calendar_leap_month_offsets :
                                       g_calendar_month_offsets;
        int month_days = months[time->month + 1] - months[time->month];

        if (reversed) {
            first = &g_time_zone_daylight_end;
            last = &g_time_zone_daylight_start;
        }

        daylight = !before_transition(time_address, time, first, leap, month_days) &&
                   before_transition(time_address, time, last, leap, month_days);
        if (reversed)
            daylight = !daylight;
    }

    time->daylight = daylight;
    return daylight;
}
