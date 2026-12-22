/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Trigger-zone scan around a 24.8 fixed-point position. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define ZONE_TABLE 0x0019bb58u /* pointer to 0xca-byte zone records */
#define ZONE_COUNT 0x0019bb5cu /* int16 record count */
#define ZONE_SIZE 0xcau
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
    if ((int16_t)EF_U16(ZONE_COUNT) <= 0)
        return;
    qx = x >> 8;
    qy = y >> 8;
    qz = z >> 8;
    do {
        uint32_t record = (uint32_t)((int32_t)zone * ZONE_SIZE);

        if (EF_U8(EF_U32(ZONE_TABLE) + record + 0x20u) == 1) {
            for (slot = 0; slot < ZONE_OBJECTS; slot++) {
                ef_addr32 entry = EF_U32(ZONE_TABLE) + record + (uint32_t)((int32_t)slot * 2);
                ef_addr32 obj = lookup_filtered_indexed_object((int16_t)EF_U16(entry + 0x50u));
                int16_t player;

                if (obj == 0 || (EF_U8(obj + 0x24u) & 8u) != 0)
                    continue;
                advance_projectile_8de9c((int16_t)EF_U16(EF_U32(ZONE_TABLE) + record +
                                                          (uint32_t)((int32_t)slot * 2) + 0x50u));
                if ((int32_t)abs_cf94a((int32_t)EF_U32(obj) - x) > ZONE_REACH)
                    continue;
                if ((int32_t)abs_cf94a((int32_t)EF_U32(obj + 8u) - z) > ZONE_REACH)
                    continue;
                entry = EF_U32(ZONE_TABLE) + record + (uint32_t)((int32_t)slot * 2);
                player = (int16_t)(uint16_t)g_watched_unit;
                if (player >= 0 && EF_U16(entry + 0x50u) == (uint16_t)player) {
                    EF_U32(0x001a3588u) = EF_U32(obj) << 8;
                    EF_U32(0x001a358cu) = EF_U32(obj + 4u) << 8;
                    EF_U32(0x001a3590u) = EF_U32(obj + 8u) << 8;
                    EF_U32(0x001a3570u) = (uint32_t)(int32_t)(int16_t)EF_U16(obj + 0xcu);
                    EF_U32(0x001a3574u) = (uint32_t)(int32_t)(int16_t)EF_U16(obj + 0xeu);
                    EF_U32(0x001a3578u) = (uint32_t)(int32_t)(int16_t)EF_U16(obj + 0x10u);
                }
                entry = EF_U32(ZONE_TABLE) + record + (uint32_t)((int32_t)slot * 2);
                player = (int16_t)(uint16_t)g_watched_unit;
                if (player >= 0 && EF_U16(entry + 0x50u) == (uint16_t)player &&
                    (g_scene_control_code == 0x0c || g_scene_control_code == 0x32))
                    continue;
                if (scene_gate_allows((int32_t)EF_U32(obj + 4u)) == 0)
                    continue;
                if (g_linked_session != 0 && (EF_U8(obj + 0x26u) & 0x40u) != 0 &&
                    (int16_t)EF_U16(0x0012db6au) < 0x0c)
                    continue;
                if ((uint16_t)g_watched_unit == EF_U16(obj + 0x16u) && EF_U8(0x001a363au) != 0)
                    continue;
                g_projectile_new_x = (uint32_t)qx;
                g_projectile_new_y = (uint32_t)qy;
                g_projectile_new_z = (uint32_t)qz;
                g_projectile_old_x = (uint32_t)((int32_t)EF_U32(obj) >> 8);
                g_projectile_old_y = (uint32_t)((int32_t)EF_U32(obj + 4u) >> 8);
                g_projectile_old_z = (uint32_t)((int32_t)EF_U32(obj + 8u) >> 8);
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
                    (int32_t)EF_U32(obj) >> 8, (int32_t)EF_U32(obj + 8u) >> 8);
                draw_record_8e5f0(obj);
            }
        }
        zone++;
    } while (zone < (int16_t)EF_U16(ZONE_COUNT));
}
