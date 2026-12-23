/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The camera of the external key views. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x31774, 161 bytes. Reposition the camera from the angles at 0x19e572/0x19e560 (0xdc91c) by the offset (0, 0, -dword 0x19e597) rotated into 0x19e5c1, then add the velocity (0x19e560/64/68) plus the extra offsets 0x19e57e/0x19e582 to the position dwords 0x19e5c1/5c5/5c9. Sets byte 0x1a6d1f. */
void reposition_camera_31774(void)
{
    uint16_t angles[4];
    int32_t vec[3];
    g_scene_direction_changed = 1u;
    direction_angles_dc91c((uint32_t)(uintptr_t)angles, 0x0019e572u, 0x0019e560u);
    vec[0] = 0;
    vec[1] = 0;
    vec[2] = -g_sam_coverage_range;
    rotate_vector_by_angles_32414((uint32_t)(uintptr_t)angles, (uint32_t)(uintptr_t)vec, 0x0019e5c1u);
    g_camera_view_target[0] += (uint32_t)g_key_view_focus[0] + EF_U32(0x0019e57eu);
    g_camera_view_target[1] += (uint32_t)g_key_view_focus[1] + g_key_view_focus_height;
    g_camera_view_target[2] += (uint32_t)g_key_view_focus[2];
}

/* 0x319ac, 318 bytes. Update the camera position (dwords 0x19e5c1/5c5/5c9): rotate the offset (0, 0, -dword 0x19e597) by the angle pair at words 0x19e5a5/5a7 into the position, then, when byte 0x19e558 is 2, rotate the offset (0x19e58b/58f/593 + position) by the angles at words 0x19e56c/56e/570 and add the velocity dwords 0x19e560/564/568 to the result; otherwise just add the velocity to the position. */
void update_camera_position_319ac(void)
{
    uint16_t angles[4];
    int32_t vec[3];
    int32_t out[3];
    angles[0] = (uint16_t)g_sam_coverage_width;
    angles[1] = (uint16_t)g_key_view_coverage_offset;
    angles[2] = 0u;
    vec[0] = 0;
    vec[1] = 0;
    vec[2] = -g_sam_coverage_range;
    rotate_vector_by_angles_32414((uint32_t)(uintptr_t)angles, (uint32_t)(uintptr_t)vec, 0x0019e5c1u);
    if (g_key_view_position_mode == 2u) {
        angles[0] = (uint16_t)g_key_view_focus_angles[0];
        angles[1] = (uint16_t)g_key_view_focus_angles[1];
        angles[2] = (uint16_t)g_key_view_focus_angles[2];
        vec[0] = (int32_t)(EF_U32(0x0019e58bu) + (uint32_t)g_camera_view_target[0]);
        vec[1] = (int32_t)(EF_U32(0x0019e58fu) + (uint32_t)g_camera_view_target[1]);
        vec[2] = (int32_t)(EF_U32(0x0019e593u) + (uint32_t)g_camera_view_target[2]);
        rotate_vector_by_angles_32414((uint32_t)(uintptr_t)angles, (uint32_t)(uintptr_t)vec, (uint32_t)(uintptr_t)out);
        g_camera_view_target[0] = (uint32_t)g_key_view_focus[0] + (uint32_t)out[0];
        g_camera_view_target[1] = (uint32_t)g_key_view_focus[1] + (uint32_t)out[1];
        g_camera_view_target[2] = (uint32_t)g_key_view_focus[2] + (uint32_t)out[2];
    } else {
        g_camera_view_target[0] += (uint32_t)g_key_view_focus[0];
        g_camera_view_target[1] += (uint32_t)g_key_view_focus[1];
        g_camera_view_target[2] += (uint32_t)g_key_view_focus[2];
    }
}

/* 0x31d7c, 173 bytes. Recompute the cached bounds record: skipped when byte 0x19e557 is set, and then guarded by a test that compares the address constant 0x19e58b with 1 (ORIGINAL BUG: it was meant to test the byte at that address, so the body below never runs). The body builds a 0x24-byte bounds record on the stack from the cells 0x19e560/0x19e56c/0x19e572 (0x324b0), initialises it (0xd0b68), applies the words 0x19e56e, 0x19e56c, 0x19e570 and the two results (0xd0ebc, 0xd0dbc, 0xd0fb8) and stores the angle (0xd13ac) in word 0x19e5d3 and the pair (0xd13dc) in word 0x19e5d5. */
void recompute_bounds_31d7c(void)
{
    uint8_t rec[0x2c];
    uint32_t r = (uint32_t)(uintptr_t)rec;
    if (g_key_view_orbit_mode != 0u)
        return;
    if (0x0019e58bu != 1u)
        return;
    memset(rec, 0, sizeof(rec));
    aim_angles_to_point_324b0(0x0019e560u, 0x0019e56cu, 0x0019e572u, r + 0x24u);
    init_bounds_d0b68(r);
    update_scene_angle_first(r, (uint16_t)g_key_view_focus_angles[1]);
    update_scene_angle_second(r, (uint16_t)g_key_view_focus_angles[0]);
    update_scene_angle_third(r, (uint16_t)g_key_view_focus_angles[2]);
    update_scene_angle_first(r, *(uint16_t *)&rec[0x26]);
    update_scene_angle_second(r, *(uint16_t *)&rec[0x24]);
    g_camera_view_angles.target_pitch = (uint16_t)angle_d13ac(r);
    g_camera_view_angles.target_roll = (uint16_t)forward_pair_d13dc(r);
}

/* 0x322ac, 207 bytes. Jitter the word 0x19e5cd (e.g. a shake offset) while the flags allow it (byte 0x19e557 is not 1, byte 0x19e5de is set, the object named by the high word of 0x1f71c8 exists and has +0x18d set). The amplitude is the double product 0x1a3078 * 0x182a31 * 0x182a39 rounded by 0x9d72c, plus 0x3c when byte 0x1a362e is set and plus 0x3c more when bit 0x20 of object+0x24 is set (16 bit); unless it is zero a random value (0xa45b3, 16 bit) modulo the amplitude minus half the amplitude is added to the word. */
void jitter_offset_322ac(void)
{
    ef_addr32 obj;
    double a, b, c;
    int32_t amp;
    uint16_t w;
    int32_t ws;
    int32_t r;
    int32_t half;
    if (g_key_view_orbit_mode == 1u || EF_U8(0x0019e5deu) == 0u)
        return;
    obj = lookup_filtered_indexed_object(g_watched_unit);
    if (obj == 0u || EF_U8(obj + 0x18du) == 0u)
        return;
    a = g_player_ground_speed;
    b = 0.005555555555555555;
    c = 50.0;
    amp = (int32_t)truncate_9d72c(a * b * c);
    w = (uint16_t)amp;
    if (g_brakes_forced != 0u)
        w = (uint16_t)(amp + 0x3c);
    if ((EF_U8(obj + 0x24u) & 0x20u) != 0u)
        w = (uint16_t)(w + 0x3c);
    if (w == 0u)
        return;
    ws = (int16_t)w;
    r = (int32_t)(step_generator_a45b3() & 0xffffu) % ws;
    half = (ws - (ws >> 31)) >> 1;
    g_camera_view_angles.pitch = (uint16_t)(g_camera_view_angles.pitch + (uint32_t)(r - half));
}

/* 0x3237c, 150 bytes. Update two running minima (0x19e5c5 with its companion word 0x19e5a5, and 0x19e5b9) from the distances computed by 0x7b16c between pairs of fixed-point values, offset by 0x19e55b. */
void update_distance_minima_3237c(void)
{
    int32_t d = -(int32_t)cell_distance_at_7b16c(0u, (uint32_t)(g_camera_view_target[0] >> 8), (uint32_t)(g_camera_view_target[2] >> 8));
    int32_t v = (int32_t)((uint32_t)d << 8) + EF_S32(0x0019e55bu);
    if (v < g_camera_view_target[1]) {
        int32_t idx = g_key_view_track_cursor;
        g_camera_view_target[1] = v;
        g_sam_coverage_width = EF_U16((uint32_t)(idx * 161) + 0x0019cc33u);
    }
    d = -(int32_t)cell_distance_at_7b16c(0u, (uint32_t)(g_key_view_eye[0] >> 8), (uint32_t)(g_key_view_eye[2] >> 8));
    v = (int32_t)((uint32_t)d << 8) + EF_S32(0x0019e55bu);
    if (v < g_key_view_eye[1])
        g_key_view_eye[1] = v;
}

/* 0x326d8, 263 bytes. Build the label text at 0x19e4da: copy a short constant chosen by byte 0x19e555 (0..7, else a default; 5 to 8 bytes each from 0x182708 and 0x182a44..0x182a7c), then when byte 0x19e558 is 4 or 5 append the suffix chosen by byte 0x19e556 (1..7 from 0x182a84.., values above 7 use 0x182acc, 0 appends nothing). */
void build_mode_label_326d8(void)
{
    static const uint32_t src[9] = {
        0x00182708u, 0x00182a44u, 0x00182a54u, 0x00182a4cu, 0x00182a5cu,
        0x00182a64u, 0x00182a6cu, 0x00182a74u, 0x00182a7cu
    };
    static const uint8_t len[9] = { 5u, 7u, 8u, 7u, 6u, 8u, 7u, 7u, 6u };
    static const uint32_t suffix[8] = {
        0u, 0x00182a84u, 0x00182a90u, 0x00182acc, 0x00182a9cu,
        0x00182aa8u, 0x00182ab4u, 0x00182ac0u
    };
    uint32_t k = g_key_view_subject_mode;
    uint32_t i;
    uint32_t m;
    uint32_t s;
    if (k > 7u)
        k = 8u;
    for (i = 0u; i < len[k]; i++)
        EF_U8(0x0019e4dau + i) = EF_U8(src[k] + i);
    m = g_key_view_position_mode;
    if (m == 4u || m == 5u) {
        s = g_key_view_subject_track;
        if (s > 7u)
            s = 3u;
        if (s != 0u)
            (void)strcat_9ca57(0x0019e4dau, suffix[s]);
    }
}
