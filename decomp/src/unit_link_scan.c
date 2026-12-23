/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    link_scan_remove = 0,
    link_scan_find_existing = 1,
    link_scan_find_empty = 2,
    link_scan_finished = 3,
    link_scan_empty_id = 0xff
};

static void finish_unit_link_scan(ef_unit_link_scan *unit)
{
    unit->slot = EF_UNIT_LINK_SLOTS;
    unit->phase = link_scan_finished;
}

static void start_unit_link_scan(ef_unit_link_scan *unit, int16_t index)
{
    const ef_motion_object *player;
    int32_t range;

    if (unit->phase == link_scan_find_existing) {
        unit->slot = 0;
        unit->phase = link_scan_find_empty;
        return;
    }

    unit->slot = 0;
    unit->candidate = (int16_t)next_unit_6a148((uint32_t)(int32_t)unit->candidate);
    player = ef_guest_memory_ptr(g_current_object);
    range = (int32_t)(g_unit_link_ranges[player->class_code].range * 1000u);
    unit->phase = is_radar_contact(index, unit->candidate, (double)range,
                                                  0.0, 0.0, 0.5235987756, 1.0471975512,
                                                  unit->link_mode);
}

/* 0x73500, 564 bytes. Process one slot of the unit's pending contact scan. */
void scan_unit_contact_links_73500(int16_t index)
{
    ef_addr32 address = lookup_filtered_indexed_object(index);
    ef_unit_link_scan *unit;

    if (address == 0)
        return;
    unit = ef_guest_memory_ptr(address);
    if (unit->slot >= EF_UNIT_LINK_SLOTS)
        start_unit_link_scan(unit, index);

    switch (unit->phase) {
    case link_scan_find_existing:
        if (unit->links[unit->slot] == unit->candidate)
            finish_unit_link_scan(unit);
        else
            ++unit->slot;
        break;
    case link_scan_find_empty:
        if (unit->links[unit->slot] != link_scan_empty_id) {
            ++unit->slot;
            break;
        }
        if (g_ai_link_mode == 1)
            dispatch_unit_event_46254((uint32_t)(int32_t)index, unit->candidate, 0x80, 0, 0, 0);
        unit->links[unit->slot] = unit->candidate;
        if (unit->kind == 1 || unit->kind == 3 || unit->kind == 4)
            report_contact_73820(index, unit->candidate);
        finish_unit_link_scan(unit);
        break;
    case link_scan_remove:
        if (unit->links[unit->slot] == unit->candidate) {
            dispatch_unit_event_46254((uint32_t)(int32_t)index, unit->candidate, 0x81, 0, 0, 0);
            unit->links[unit->slot] = link_scan_empty_id;
            finish_unit_link_scan(unit);
        } else {
            ++unit->slot;
        }
        break;
    }
}

/* 0x73210, 749 bytes. Whether unit TARGET is a contact for SOURCE: within
 * the azimuth and elevation limits around the given direction, in range and
 * in the line of sight. A computer pilot with throttled checks looks only
 * now and then. MODE 1 is the radar: its RANGE is scaled by the fourth root
 * of the target class's factor, and a target above the source that keeps its
 * distance is not seen. Otherwise the range of the source's class counts. */
uint8_t is_radar_contact(int16_t source, int16_t target, double range,
                                        double azimuth, double elevation, double azimuth_limit,
                                        double elevation_limit, uint32_t mode)
{
    const ef_motion_object *source_unit;
    const ef_motion_object *target_unit;
    const ef_unit_link_scan *scan;
    ef_addr32 source_addr;
    ef_addr32 target_addr;
    double displacement[3];
    double local[3];
    volatile double bearing;
    volatile double pitch;
    volatile double distance_limit;

    source_addr = lookup_filtered_indexed_object(source);
    if (source_addr == 0)
        return 0;
    target_addr = lookup_filtered_indexed_object(target);
    if (target_addr == 0)
        return 0;

    source_unit = ef_guest_memory_ptr(source_addr);
    target_unit = ef_guest_memory_ptr(target_addr);
    scan = ef_guest_memory_ptr(source_addr);
    if (source != g_watched_unit && scan->throttle_link_checks != 0) {
        uint16_t sample = (uint16_t)half_word_9c960();
        if (sample % (75 / g_simulation_tick_step) != 0)
            return 0;
    }
    if (source == target || (target_unit->flags & 8) != 0)
        return 0;

    if ((uint8_t)mode != 1 && g_unit_link_ranges[source_unit->class_code].candidate_range == 0)
        return 0;

    displacement[0] = target_unit->position[0] - source_unit->position[0];
    displacement[1] = target_unit->position[1] - source_unit->position[1];
    displacement[2] = target_unit->position[2] - source_unit->position[2];
    mul_object_matrix_transpose_vector(ef_guest_address(displacement), ef_guest_address(local), source);
    bearing = atan2_b4620(local[2], local[0]);
    pitch = atan2_b4620(local[1], local[0]);

    if ((uint8_t)mode != 1) {
        distance_limit = g_unit_link_ranges[source_unit->class_code].candidate_range;
        if (indexed_object_distance(source, target) > distance_limit)
            return 0;
    }
    if (abs_double_b427c(bearing - azimuth) > azimuth_limit ||
        abs_double_b427c(pitch - elevation) > elevation_limit)
        return 0;

    if ((uint8_t)mode == 1) {
        distance_limit = pow_b3fec(g_unit_link_ranges[target_unit->class_code].range_factor, 0.25) * range;
        if (indexed_object_distance(source, target) > distance_limit)
            return 0;
        if (!(abs_double_b427c(axis_offset_6a760(source, target) -
                               source_unit->speed) >= g_unit_link_axis_tolerance) &&
            target_unit->position[2] > source_unit->position[2])
            return 0;
    }

    return (uint8_t)store_scaled_vectors_7b08c(ef_guest_address(source_unit->position),
                                             ef_guest_address(target_unit->position)) == 0;
}
