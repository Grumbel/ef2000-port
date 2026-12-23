/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <stdint.h>

/* Store the already truncated HEIGHT with fistp. */
static void store_report_height(ef_flight_report *report, double height);
#pragma aux store_report_height = \
    "fistp dword ptr 11H[eax]" \
    parm [eax] [8087] modify exact []
#ifdef EF_DECOMP_NATIVE
static void store_report_height(ef_flight_report *report, double height)
{
    report->position.height = (uint32_t)(int32_t)__builtin_rint(height);
}
#endif

/* The hook is an indirect callee-cleanup call. push the text, call
 * through the pointer, and leave the stack to the callee. */
static void call_report_error(ef_addr32 hook, ef_addr32 message);
#pragma aux call_report_error = \
    "push edx" \
    "call dword ptr [eax]" \
    parm [eax] [edx] modify exact [eax ecx edx]
#ifdef EF_DECOMP_NATIVE
static void call_report_error(ef_addr32 hook, ef_addr32 message)
{
    guest_callptr1_x(hook, message);
}
#endif

/* Complain when the report after the last one does not fit. */
static void check_report_count(int32_t count)
{
    if (count > g_flight_report_limit)
        call_report_error(g_gui_error_hook, ef_guest_address(g_too_many_flight_reports));
}

/* Whether a unit of FLIGHT is still there. */
static int flight_survives(const ef_flight_group *flight)
{
    int slot;
    int survives = 0;

    for (slot = 0; slot < 6; ++slot) {
        uint16_t unit = (uint16_t)flight->units[slot];
        ef_addr32 object;

        if (unit == 0xff)
            continue;
        object = lookup_filtered_indexed_object((int16_t)unit);
        if (object != 0 && (EF_U8(object + 0x24u) & 0x04) == 0)
            survives = 1;
    }
    return survives;
}

static int32_t limit_to_map(int32_t cell)
{
    if (cell < 0)
        return 0;
    return cell > 399 ? 399 : cell;
}

/* 0xd290, 671 bytes. After a mission of the campaign, write the reports on all
 * flights and then on the groups of ships (g_flight_reports). Index 0xff is
 * not used in either list. Returns the number of reports. */
int32_t write_flight_reports(void)
{
    int32_t count = 0;
    int32_t index;

    for (index = 0; index < g_flight_count; ++index) {
        ef_flight_group *flight;
        ef_flight_report *report;

        if (index == 0xff)
            continue;
        check_report_count(count);
        flight = EF_FLIGHT_GROUP(index);
        report = EF_FLIGHT_REPORT_AT(g_flight_reports, count);
        if (!flight_survives(flight))
            report->state = EF_FLIGHT_LOST;
        else if (flight->mode == EF_MODE_IN_HANGAR)
            report->state = EF_FLIGHT_IN_HANGAR;
        else
            report->state = EF_FLIGHT_UNDER_WAY;
        report->mission = flight->mission_group;
        report->flight = flight->mission_flight;
        report->position.x = (uint32_t)(int32_t)(int16_t)double_to_scaled_b4250(flight->position[1]);
        report->position.y = (uint32_t)(int32_t)(int16_t)double_to_scaled_b4250(flight->position[0]);
        store_report_height(report, truncate_9d72c(flight->position[2] / g_completion_height_divisor));
        report->base = flight->base;
        report->waypoint = flight->waypoint;
        ++count;
    }
    for (index = 0; index < g_map_row_count; ++index) {
        ef_ground_site *site;
        ef_flight_report *report;

        if (index == 0xff)
            continue;
        check_report_count(count);
        site = EF_GROUND_SITE(index);
        if (command_code_is_group_1b(site->type) == 0)
            continue;
        report = EF_FLIGHT_REPORT_AT(g_flight_reports, count);
        report->mission = site->mission;
        report->flight = site->flight;
        report->position.x = (uint32_t)limit_to_map(site->position_y >> 11);
        report->position.y = (uint32_t)limit_to_map(site->position_x >> 11);
        report->position.height = (uint32_t)(0x190 - (site->position_height >> 11));
        report->waypoint = (int16_t)node_position_386f8((int16_t)index);
        report->state = EF_GROUND_SITE(index)->unit_count != 0 ? EF_FLIGHT_UNDER_WAY : EF_FLIGHT_LOST;
        ++count;
    }
    g_flight_report_count = (uint32_t)count;
    return count;
}
