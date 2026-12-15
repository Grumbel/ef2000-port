/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Terrain clearance probe ahead of a unit, used to limit camera pitch. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PROBE_STEPS 20
#define PROBE_STEP 20
#define UNIT_X 0x49u
#define UNIT_Y 0x51u
#define UNIT_Z 0x59u
#define UNIT_HEADING 0x61u
#define SLOPE_SCALE 0x00188a78u
#define AIM_RANGE 0x00188a68u
#define AIM_DIRECTION 0x001a2f30u
#define CELL_SCALE 0x00188a70u
#define REPLAY_ACTIVE 0x00122c5cu
#define VIEW_EXTERNAL 0x001a3634u
#define CROSS_SOUND 0x3eu

/* fistp of an already integral value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

/* 0x00082478, 628 bytes (ret 8). Return the steepest angle from UNIT down
 * to the terrain along its heading: 20 probes at growing distances
 * (20, 60, 120, ... units) look up the ground height (0x7b040) and keep
 * the one with the largest scaled drop per distance; DEPTH is added to its
 * ground height before the angle is taken. 0.0 for an unknown unit. For
 * the watched unit, also store the segment from its position to the aim
 * point and show the tactical cross (with sound 0x3e) when that point
 * lies over a plane cell, outside replays, external views and with the
 * landing gear up. */
double terrain_pitch_limit_82478(int16_t unit, double depth)
{
    ef_addr32 object;
    double point[3];
    double distance = 0.0;
    double best_slope = -10000.0;
    double best_distance;
    double best_height;
    double angle;
    uint8_t step;

    object = lookup_filtered_indexed_object(unit);
    if (object == 0u)
        return 0.0;
    for (step = 0; step < PROBE_STEPS; step++) {
        double ground;
        double drop;
        double inverse;
        double slope;

        distance += (double)(((int32_t)step + 1) * PROBE_STEP);
        point[0] = guest_fn_b45a2(EF_F64(object + UNIT_HEADING)) * distance +
                   EF_F64(object + UNIT_X);
        point[1] = guest_fn_b45ac(EF_F64(object + UNIT_HEADING)) * distance +
                   EF_F64(object + UNIT_Y);
        point[2] = EF_F64(object + UNIT_Z);
        ground = lookup_scaled_cell_7b040(ef_guest_address(point));
        drop = (point[2] - ground) * EF_F64(SLOPE_SCALE);
        inverse = 1.0 / distance;
        slope = drop * inverse;
        if (slope > best_slope) {
            best_slope = slope;
            best_distance = distance;
            best_height = ground + depth;
        }
    }
    angle = atan2_b4620(EF_F64(object + UNIT_Z) - best_height, best_distance);
    if (unit == g_watched_unit) {
        double range = EF_F64(AIM_RANGE);
        double scale;
        double aim_x = EF_F64(AIM_DIRECTION) * range + EF_F64(object + UNIT_X);
        double aim_y = EF_F64(AIM_DIRECTION + 8u) * range + EF_F64(object + UNIT_Y);
        double aim_z = range * EF_F64(AIM_DIRECTION + 16u) + EF_F64(object + UNIT_Z);
        int32_t end_x;
        int32_t end_y;
        int32_t end_z;

        scale = EF_F64(CELL_SCALE);
        end_y = store_integer(truncate_9d72c(aim_y * scale));
        g_projectile_new_x = EF_S32(object) >> 8;
        end_z = store_integer(truncate_9d72c(aim_z * scale));
        g_projectile_new_y = EF_S32(object + 4u) >> 8;
        g_projectile_new_z = EF_S32(object + 8u) >> 8;
        end_x = store_integer(truncate_9d72c(aim_x * scale));
        g_projectile_old_x = end_y;
        g_projectile_old_y = end_z;
        g_projectile_old_z = end_x;
        g_projectile_segment[1] = (int16_t)g_projectile_new_y;
        g_projectile_segment[3] = (int16_t)end_y;
        g_projectile_segment[0] = (int16_t)g_projectile_new_x;
        g_projectile_segment[4] = (int16_t)end_z;
        g_projectile_segment[2] = (int16_t)g_projectile_new_z;
        g_projectile_segment[5] = (int16_t)end_x;
        if (EF_U8(REPLAY_ACTIVE) == 0u && EF_U8(VIEW_EXTERNAL) == 0u &&
            g_landing_gear_down == 0u &&
            lookup_plane_cell_7af60(0u, g_projectile_new_x, 0u, g_projectile_new_z) != 0u) {
            g_tactical_cross_visible = 1;
            trigger_sound_8160c(CROSS_SOUND);
        } else {
            g_tactical_cross_visible = 0;
        }
    }
    return angle;
}
