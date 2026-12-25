/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Trigger-zone scan around a 24.8 fixed-point position. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define ZONE_OBJECTS 6
#define ZONE_REACH 0x300000

/* 0x8e664, 729 bytes. Advance and draw the objects of every active zone
 * (kind 1 at +0x20, six object ids at +0x50) near X/Y/Z. Objects more
 * than 0x300000 away on X or Z are skipped. For the player's own object,
 * the camera anchor (0x1a3588 position, 0x1a3570 angles) is refreshed
 * first. An object is drawn when the scene gate accepts its height, it is
 * not hidden by the fade timer or the padlock state, and the line from
 * X/Y/Z to it is clear. */
void scan_trigger_zones_8e664(int32_t x, int32_t y, int32_t z)
{
    int32_t qx;
    int32_t qy;
    int32_t qz;
    int16_t zone;
    int16_t slot;

    if (g_linked_session != 0) {
        int16_t timer = (int16_t)(EF_U16(0x0012db6au) - g_simulation_tick_step);
        EF_U16(0x0012db6au) = (uint16_t)timer;
        if (timer < 0)
            EF_U16(0x0012db6au) = 0x19;
    }
    zone = 0;
    if ((int16_t)(uint16_t)g_flight_count <= 0)
        return;
    qx = x >> 8;
    qy = y >> 8;
    qz = z >> 8;
    do {
        const ef_flight_group *flight = EF_FLIGHT_GROUP(zone);

        if (flight->active == 1) {
            for (slot = 0; slot < ZONE_OBJECTS; slot++) {
                ef_addr32 obj = lookup_filtered_indexed_object(flight->units[slot]);
                int16_t player;

                if (obj == 0 || (EF_UNIT(obj)->flags & EF_UNIT_FREE) != 0)
                    continue;
                advance_projectile_8de9c(flight->units[slot]);
                if ((int32_t)abs_cf94a(EF_UNIT(obj)->x - x) > ZONE_REACH)
                    continue;
                if ((int32_t)abs_cf94a(EF_UNIT(obj)->z - z) > ZONE_REACH)
                    continue;
                player = g_watched_unit;
                if (player >= 0 && (uint16_t)flight->units[slot] == (uint16_t)player) {
                    EF_U32(0x001a3588u) = (uint32_t)EF_UNIT(obj)->x << 8;
                    EF_U32(0x001a358cu) = (uint32_t)EF_UNIT(obj)->y << 8;
                    EF_U32(0x001a3590u) = (uint32_t)EF_UNIT(obj)->z << 8;
                    EF_U32(0x001a3570u) = (uint32_t)(int32_t)(int16_t)EF_UNIT(obj)->pitch_word;
                    EF_U32(0x001a3574u) = (uint32_t)(int32_t)(int16_t)EF_UNIT(obj)->heading_word;
                    EF_U32(0x001a3578u) = (uint32_t)(int32_t)(int16_t)EF_UNIT(obj)->roll_word;
                }
                player = g_watched_unit;
                if (player >= 0 && (uint16_t)flight->units[slot] == (uint16_t)player &&
                    (g_view_mode == 0x0c || g_view_mode == 0x32))
                    continue;
                if (scene_gate_allows(EF_UNIT(obj)->y) == 0)
                    continue;
                if (g_linked_session != 0 && (EF_UNIT(obj)->flags3 & 0x40u) != 0 &&
                    (int16_t)EF_U16(0x0012db6au) < 0x0c)
                    continue;
                if ((uint16_t)g_watched_unit == (uint16_t)EF_UNIT(obj)->id && g_flight_frozen != 0)
                    continue;
                g_projectile_new_x = (uint32_t)qx;
                g_projectile_new_y = (uint32_t)qy;
                g_projectile_new_z = (uint32_t)qz;
                g_projectile_old_x = (uint32_t)(EF_UNIT(obj)->x >> 8);
                g_projectile_old_y = (uint32_t)(EF_UNIT(obj)->y >> 8);
                g_projectile_old_z = (uint32_t)(EF_UNIT(obj)->z >> 8);
                g_projectile_segment[0] = (uint16_t)qx;
                g_projectile_segment[1] = (uint16_t)qy;
                g_projectile_segment[2] = (uint16_t)qz;
                g_projectile_segment[3] = (uint16_t)(uint32_t)g_projectile_old_x;
                g_projectile_segment[4] = (uint16_t)(uint32_t)g_projectile_old_y;
                g_projectile_segment[5] = (uint16_t)(uint32_t)g_projectile_old_z;
                if (draw_marker_line_7b7d8() != 0u)
                    continue;
                EF_U32(0x0015b7c4u) = cell_distance_at_7b16c(
                    (uint32_t)(int32_t)(int16_t)EF_U16(0x001a35fau),
                    EF_UNIT(obj)->x >> 8, EF_UNIT(obj)->z >> 8);
                draw_record_8e5f0(obj);
            }
        }
        zone++;
    } while (zone < (int16_t)(uint16_t)g_flight_count);
}

/* 0x8d030, 176 bytes. Fire the cell trigger when the player's unit stands on a special terrain value. */
void check_cell_trigger_8d030(void)
{
    int32_t pos[3];
    ef_addr32 unit;
    uint32_t cell;
    uint32_t value;

    if (g_palette_in_cloud != 0)
        return;
    unit = lookup_filtered_indexed_object(g_watched_unit);
    if (unit == 0)
        return;
    if ((EF_UNIT(unit)->flags & EF_UNIT_DYING) != 0 || (EF_UNIT(unit)->flags & EF_UNIT_FREE) != 0 || EF_UNIT(unit)->on_ground == 0)
        return;
    pos[0] = EF_UNIT(unit)->x >> 8;
    pos[1] = EF_UNIT(unit)->y >> 8;
    pos[2] = EF_UNIT(unit)->z >> 8;
    cell = read_plane_cell(0, EF_UNIT(unit)->x >> 0x13, EF_UNIT(unit)->z >> 0x13);
    value = (uint32_t)centre_view_sample_39744((int16_t)cell, (uint16_t)pos[0], (int16_t)((uint32_t)pos[1] >> 0), 0) & 0xffu;
    if (value >= 0x70 && value <= 0x8f)
        reset_object_position(g_watched_unit);
}
