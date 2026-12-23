/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Angles of the external cameras and the keys that turn them. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x31818, 402 bytes. Place the camera beside the midpoint of the base
 * point 0x19e560 and the target 0x19e572: the half differences go to
 * 0x19e5c1/0x19e5c5/0x19e5c9, the unit-2048 vector rotated to the target
 * heading + 90 degrees (0xdc91c, 0x32414) is scaled by the half distance
 * times 0.00125 (at least 1.0) and its x and z components, truncated, plus
 * the base point offset the camera sideways; the camera pitch word
 * 0x19e5d3 is cleared and its heading 0x19e5d5 faces the line (heading -
 * 90 degrees). */
void place_midpoint_camera_31818(void)
{
    uint16_t heading[4];
    uint16_t turn[3];
    int32_t ahead[3];
    int32_t side[3];
    int32_t dx, dy, dz;
    double dist;

    direction_angles_dc91c(ef_guest_address(heading), 0x0019e572u, 0x0019e560u);
    dx = (int32_t)(EF_U32(0x0019e572u) - (uint32_t)g_key_view_focus[0]) >> 1;
    dy = (int32_t)(EF_U32(0x0019e576u) - (uint32_t)g_key_view_focus[1]) >> 1;
    dz = (int32_t)(EF_U32(0x0019e57au) - (uint32_t)g_key_view_focus[2]) >> 1;
    dist = (double)dx * (double)dx;
    dist = (double)dy * (double)dy + dist;
    dist = guest_fn_a4470((double)dz * (double)dz + dist);
    g_camera_view_target[0] = (uint32_t)dx;
    g_camera_view_target[1] = (uint32_t)dy;
    g_camera_view_target[2] = (uint32_t)dz;

    ahead[0] = 0;
    ahead[1] = 0;
    ahead[2] = 0x800;
    turn[0] = 0;
    turn[1] = (uint16_t)(heading[1] + 0x4000u);
    turn[2] = 0;
    rotate_vector_by_angles_32414(ef_guest_address(turn), ef_guest_address(ahead),
        ef_guest_address(side));
    dist *= 0.00125; /* 0.00125 */
    if (1.0 > dist)
        dist = 1.0;
    side[0] = (int32_t)truncate_9d72c((double)side[0] * dist);
    side[2] = (int32_t)truncate_9d72c((double)side[2] * dist);

    g_camera_view_target[0] += (uint32_t)side[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] += (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] += (uint32_t)side[2] + (uint32_t)g_key_view_focus[2];
    g_camera_view_angles.target_pitch = 0;
    g_camera_view_angles.target_roll = (uint16_t)(heading[1] - 0x4000u);
}

/* 0x31b40, 462 bytes. Rebuild the view-angle results at 0x19e5d3/0x19e5d5/0x19e5d7 from the camera state at 0x19e55f..0x19e5b5: rotate the offset vector by the camera angles, take the direction angles to the target (or the explicit target at 0x19e572), and for the tracking mode (0x19e558 != 2) or the 2 mode use a scratch scene built from the angle words to derive the angle results. */
void update_view_angles_31b40(void)
{
    uint32_t frame[0x11];
    uint32_t *a = &frame[9];
    uint32_t *b = &frame[12];
    uint16_t *out = (uint16_t *)&frame[15];
    ef_addr32 scene = ef_guest_address(frame);
    ef_addr32 aAddr = ef_guest_address(a);
    ef_addr32 bAddr = ef_guest_address(b);
    ef_addr32 outAddr = ef_guest_address(out);

    init_bounds_d0b68(scene);
    update_scene_angle_first(scene, (uint16_t)g_key_view_focus_angles[1]);
    update_scene_angle_second(scene, (uint16_t)g_key_view_focus_angles[0]);
    update_scene_angle_third(scene, (uint16_t)g_key_view_focus_angles[2]);
    rotate_vector_by_angles_32414(0x0019e56cu, 0x0019e58bu, aAddr);
    a[0] += (uint32_t)g_key_view_focus[0];
    a[1] += (uint32_t)g_key_view_focus[1];
    a[2] += (uint32_t)g_key_view_focus[2];
    if (EF_U8(0x0019e58au) == 0u)
        direction_angles_dc91c(outAddr, aAddr, 0x0019e5b5u);
    else
        direction_angles_dc91c(outAddr, 0x0019e572u, 0x0019e5b5u);
    g_camera_view_angles.target_pitch = out[0];
    g_camera_view_angles.target_roll = out[1];
    if (g_camera_view_mode == 0u && g_key_view_position_mode != 2u) {
        a[0] = EF_U32(0x0019e58bu);
        a[1] = EF_U32(0x0019e58fu);
        a[2] = EF_U32(0x0019e593u);
        b[0] = EF_U32(0x0019e57eu);
        b[1] = g_key_view_focus_height;
        b[2] = EF_U32(0x0019e586u);
        direction_angles_dc91c(outAddr, aAddr, bAddr);
        update_scene_angle_first(scene, out[1]);
        update_scene_angle_second(scene, out[0]);
        g_camera_view_angles.target_yaw = (uint16_t)angle_d13ec(scene);
    }
    if (g_key_view_position_mode == 2u) {
        update_scene_angle_first(scene, (uint16_t)g_key_view_coverage_offset);
        update_scene_angle_second(scene, (uint16_t)g_sam_coverage_width);
        if (g_key_view_orbit_mode == 0u) {
            g_camera_view_angles.target_pitch = (uint16_t)angle_d13ac(scene);
            g_camera_view_angles.target_roll = (uint16_t)forward_pair_d13dc(scene);
            if ((uint16_t)g_sam_coverage_width != 0u)
                g_scene_direction_changed = 1u;
            if ((uint16_t)g_key_view_coverage_offset != 0u)
                g_scene_direction_changed = 1u;
        }
        g_camera_view_angles.target_yaw = (uint16_t)angle_d13ec(scene);
    }
}

/* 0x324b0, 488 bytes. Rotate the (to - from) offset (x,y scaled >>8) into the frame given by the angle triple ANGLES, take its direction angles into OUT (two words) and, when the limit flags at 0x19e5a9/0x19e5af are 1, clamp each angle into its [min,max] window at 0x19e5ab/ad and 0x19e5b1/b3 by snapping to the nearer bound. */
void aim_angles_to_point_324b0(ef_addr32 from, ef_addr32 angles, ef_addr32 to, ef_addr32 out)
{
    uint32_t m[9];
    int32_t v[3];
    int32_t r[3];
    uint32_t zero[3] = {0u, 0u, 0u};
    uint16_t ang[2];
    ef_addr32 scene = ef_guest_address(m);
    int32_t dz;
    uint32_t w;
    uint32_t hi;
    uint32_t lo;

    v[0] = (EF_S32(to) - EF_S32(from)) >> 8;
    v[1] = (EF_S32(to + 4u) - EF_S32(from + 4u)) >> 8;
    dz = EF_S32(to + 8u) - EF_S32(from + 8u);
    init_bounds_d0b68(scene);
    update_scene_angle_first(scene, EF_U16(angles + 2u));
    update_scene_angle_second(scene, EF_U16(angles));
    v[2] = dz >> 8;
    update_scene_angle_third(scene, EF_U16(angles + 4u));
    r[0] = (int32_t)((uint32_t)(v[1] * (int32_t)m[3] + v[0] * (int32_t)m[0] + v[2] * (int32_t)m[6]) ) >> 15;
    r[1] = (int32_t)((uint32_t)(v[0] * (int32_t)m[1] + v[1] * (int32_t)m[4] + v[2] * (int32_t)m[7])) >> 15;
    r[2] = (int32_t)((uint32_t)(v[0] * (int32_t)m[2] + v[1] * (int32_t)m[5] + v[2] * (int32_t)m[8])) >> 15;
    direction_angles_dc91c(ef_guest_address(ang), ef_guest_address(r),
                           ef_guest_address(zero));
    w = ang[0];
    hi = EF_U16(0x0019e5abu);
    lo = EF_U16(0x0019e5adu);
    if (EF_U16(0x0019e5a9u) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        ang[0] = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
    w = ang[1];
    hi = EF_U16(0x0019e5b1u);
    lo = EF_U16(0x0019e5b3u);
    if (EF_U16(0x0019e5afu) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        ang[1] = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
    EF_U16(out) = ang[0];
    EF_U16(out + 2u) = ang[1];
}

/* 0x3287c, 512 bytes. Apply the direction key bits at 0x2144aa to the camera: in mode 1 (byte 0x19e557) bits 0x10/0x20 change the zoom dword at 0x19e597 (clamped to 0x19e59b..0x19e59f) and the arrow bits step the two angle words at 0x19e5a5/0x19e5a7 by 500; otherwise only the angle words are stepped and then snapped into their limit windows (0x19e5ab/ad, 0x19e5b1/b3) when the limit flags are 1. */
void apply_camera_keys_3287c(void)
{
    uint32_t keys;
    uint32_t w;
    uint32_t hi;
    uint32_t lo;

    if (g_key_view_orbit_mode == 1u) {
        if (EF_U8(0x002144aau) & 0x10u)
            g_sam_coverage_range -= (uint32_t)EF_S16(0x0019e5a3u);
        if (EF_U8(0x002144aau) & 0x20u)
            g_sam_coverage_range += (uint32_t)EF_S16(0x0019e5a3u);
        if ((uint32_t)g_sam_coverage_range < EF_U32(0x0019e59bu))
            g_sam_coverage_range = EF_U32(0x0019e59bu);
        if ((uint32_t)g_sam_coverage_range > EF_U32(0x0019e59fu))
            g_sam_coverage_range = EF_U32(0x0019e59fu);
        if (EF_U8(0x002144aau) & 0x08u)
            g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width - 0x1f4u);
        if (EF_U8(0x002144aau) & 0x04u)
            g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width + 0x1f4u);
        if (EF_U8(0x002144aau) & 0x01u)
            g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset - 0x1f4u);
        if (EF_U8(0x002144aau) & 0x02u)
            g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset + 0x1f4u);
        return;
    }
    keys = EF_U8(0x002144aau);
    if (keys & 0x08u)
        g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width - 0x1f4u);
    if (EF_U8(0x002144aau) & 0x04u)
        g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width + 0x1f4u);
    if (EF_U8(0x002144aau) & 0x01u)
        g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset - 0x1f4u);
    if (EF_U8(0x002144aau) & 0x02u)
        g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset + 0x1f4u);
    w = (uint16_t)g_sam_coverage_width;
    hi = EF_U16(0x0019e5abu);
    lo = EF_U16(0x0019e5adu);
    if (EF_U16(0x0019e5a9u) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        g_sam_coverage_width = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
    w = (uint16_t)g_key_view_coverage_offset;
    hi = EF_U16(0x0019e5b1u);
    lo = EF_U16(0x0019e5b3u);
    if (EF_U16(0x0019e5afu) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        g_key_view_coverage_offset = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
}
