/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static ef_addr32 local_addr(int32_t *p)
{
    return ef_guest_address(p);
}

static int32_t target_offset(int32_t target, uint32_t from)
{
    return (int32_t)(((uint32_t)target << 8) - from);
}

/* Point where the ray from the eye reaches height zero, along one axis. */
static int32_t ground_crossing(uint32_t from, uint32_t to, int32_t rise)
{
    return (int32_t)from + muldiv_saturate_833a0(-(int32_t)g_cursor_ray_from_y, (int32_t)(to - from), rise);
}

/* 0x834e8, 541 bytes. AX/DX cursor screen point; returns AL. Move the
 * cursor ray's ground point by the pending screen shift
 * (g_cursor_screen_shift_x/y): intersect the ray with the ground, project
 * the cursor point and the shifted point, and move the ground point by
 * the difference. Fails (0) when the ray does not descend, a point does
 * not project or the moved point is not near the eye. When the moved
 * point lies outside the target bounds (0x832b8) the ray end is set along
 * the new direction at the eye's distance to the target, otherwise to
 * the ground point itself. EDX is clobbered. */
uint8_t shift_cursor_ray_834e8(int32_t screen_x, int32_t screen_y)
{
    int16_t sx = (int16_t)screen_x;
    int16_t sy = (int16_t)screen_y;
    int32_t rise = (int32_t)(g_cursor_ray_to_y - g_cursor_ray_from_y);
    int32_t ground_x;
    int32_t ground_z;
    int32_t from_sx, from_sy, to_sx, to_sy;
    int32_t target_dist;
    int32_t ground_dist;

    if (rise <= 0)
        return 0;
    ground_x = ground_crossing(g_cursor_ray_from_x, g_cursor_ray_to_x, rise);
    ground_z = ground_crossing(g_cursor_ray_from_z, g_cursor_ray_to_z, rise);
    if (!project_point_83424(sx, sy, g_cursor_ray_from_y, local_addr(&from_sx), local_addr(&from_sy)))
        return 0;
    if (!project_point_83424((int16_t)(sx + g_cursor_screen_shift_x), (int16_t)(sy + g_cursor_screen_shift_y),
                             g_cursor_ray_from_y, local_addr(&to_sx), local_addr(&to_sy)))
        return 0;
    ground_x += from_sx - to_sx;
    ground_z += from_sy - to_sy;
    if (!ui_point_near_reference(ground_x, ground_z))
        return 0;

    if (!box_outside_bounds_832b8(ground_x, 0, ground_z)) {
        g_cursor_ray_to_z = (uint32_t)ground_z;
        g_cursor_ray_to_x = (uint32_t)ground_x;
        g_cursor_ray_to_y = 0;
        return 1;
    }
    target_dist = approx_distance3_b39ec(target_offset(g_cursor_target_x, g_cursor_ray_from_x),
                                         target_offset(g_cursor_target_y, g_cursor_ray_from_y),
                                         target_offset(g_cursor_target_z, g_cursor_ray_from_z));
    ground_dist = approx_distance3_b39ec(ground_x - (int32_t)g_cursor_ray_from_x, -(int32_t)g_cursor_ray_from_y,
                                         ground_z - (int32_t)g_cursor_ray_from_z);
    if (ground_dist <= 0)
        return 0;
    g_cursor_ray_to_x = g_cursor_ray_from_x +
                        (uint32_t)muldiv_saturate_833a0(ground_x - (int32_t)g_cursor_ray_from_x, target_dist, ground_dist);
    g_cursor_ray_to_y = g_cursor_ray_from_y +
                        (uint32_t)muldiv_saturate_833a0(-(int32_t)g_cursor_ray_from_y, target_dist, ground_dist);
    g_cursor_ray_to_z = g_cursor_ray_from_z +
                        (uint32_t)muldiv_saturate_833a0(ground_z - (int32_t)g_cursor_ray_from_z, target_dist, ground_dist);
    return 1;
}

/* 0x832b8, 232 bytes. Latch the scaled box corner and test it against the current volume bounds. */
uint8_t box_outside_bounds_832b8(int32_t a, int32_t b, int32_t c)
{
    int32_t x = a >> 8;
    int32_t y = b >> 8;
    int32_t z = c >> 8;
    int32_t limit;

    g_projectile_new_x = (int32_t)g_cursor_ray_from_x >> 8;
    g_projectile_old_x = x;
    g_projectile_new_y = (int32_t)g_cursor_ray_from_y >> 8;
    g_projectile_old_y = y;
    g_projectile_old_z = z;
    g_projectile_new_z = (int32_t)g_cursor_ray_from_z >> 8;
    g_projectile_segment[3] = (uint16_t)x;
    g_projectile_segment[0] = EF_U16(0x00420910u);
    g_projectile_segment[4] = (uint16_t)y;
    g_projectile_segment[1] = EF_U16(0x00420904u);
    g_projectile_segment[5] = (uint16_t)z;
    g_projectile_segment[2] = EF_U16(0x00420918u);
    if (guest_fn_7b7d8_w() == 0)
        return 0;
    if (g_cursor_target_y == 0)
        return 0;
    limit = g_cursor_target_x;
    if (!(x - 3 > limit) && !(x + 3 < limit))
        return 0;
    limit = g_cursor_target_y;
    if (!(y - 3 > limit) && !(y + 3 < limit))
        return 0;
    limit = g_cursor_target_z;
    if (!(z - 3 > limit) && !(z + 3 < limit))
        return 0;
    return 1;
}

/* 0x833a0, 131 bytes. Compute a*b/c, saturating to +/-0x7fffffff-ish when the product overflows. */
int32_t muldiv_saturate_833a0(int32_t a, int32_t b, int32_t c)
{
    int64_t product = (int64_t)(int32_t)abs_cf94a(a) * (int64_t)(int32_t)abs_cf94a(b);
    int64_t limit = (int64_t)(int32_t)abs_cf94a(c) * (int64_t)0x7fffffff;

    if (product > limit) {
        if ((a ^ b ^ c) < 0)
            return (int32_t)0x80000000u;
        return 0x7fffffff;
    }
    if (c == 0)
        return 0; /* original traps on divide by zero */
    return (int32_t)(((int64_t)a * (int64_t)b) / (int64_t)c);
}

/* 0x83424, 194 bytes. Project a point through the view matrix; false when it is behind the viewer. */
uint8_t project_point_83424(int16_t x, int16_t y, uint32_t scale, ef_addr32 out_x, ef_addr32 out_y)
{
    int32_t yy = y;
    int32_t xx = x;
    int32_t shift = (int32_t)(0x800 >> (4 - EF_S16(0x001fcbe0u)));
    int32_t zz = (int16_t)shift;
    int32_t sum_x = (int32_t)(uint32_t)g_view_rotation_q15[0] * xx + (int32_t)(uint32_t)g_view_rotation_q15[3] * yy
                    + (int32_t)(uint32_t)g_view_rotation_q15[6] * zz;
    int32_t sum_z = (int32_t)(uint32_t)g_view_rotation_q15[7] * zz + ((int32_t)(uint32_t)g_view_rotation_q15[4] * yy
                    + (int32_t)(uint32_t)g_view_rotation_q15[1] * xx);
    int32_t sum_y = (int32_t)(uint32_t)g_view_rotation_q15[8] * zz + ((int32_t)(uint32_t)g_view_rotation_q15[5] * yy
                    + xx * (int32_t)(uint32_t)g_view_rotation_q15[2]);

    if (sum_z <= 0)
        return 0;
    EF_S32(out_x) = muldiv_saturate_833a0((int32_t)scale, sum_x, sum_z);
    EF_S32(out_y) = muldiv_saturate_833a0((int32_t)scale, sum_y, sum_z);
    return 1;
}

/* 0x842b4, 188 bytes. Center the view on the current camera position and publish its origin. */
void center_view_842b4(void)
{
    int16_t offset[4];

    guest_fn_dc91c(ef_guest_address(offset), 0x001fcc2cu, 0x001fcc14u);
    guest_fn_91afc((int16_t)(-offset[0]), 0);
    set_params_and_run_c4654(0, (uint32_t)(-(int32_t)offset[1]), (uint32_t)(-(int32_t)offset[0]));
    g_scene_input_triplet.x = g_cursor_ray_from_x << 8;
    g_scene_input_triplet.y = g_cursor_ray_from_y << 8;
    g_scene_input_triplet.z = g_cursor_ray_from_z << 8;
    g_scene_input_high.x = (uint16_t)((int32_t)(uint32_t)g_scene_input_triplet.x >> 16);
    g_horizon_height = (uint16_t)((int32_t)(uint32_t)g_scene_input_triplet.y >> 16);
    g_scene_input_high.z = (uint16_t)((int32_t)(uint32_t)g_scene_input_triplet.z >> 16);
    EF_U16(0x001fcc38u) = (uint16_t)(offset[0] - (int16_t)EF_U16(0x001fcc20u));
    g_designator_bearing = (uint16_t)(offset[1] - g_designator_heading);
}
