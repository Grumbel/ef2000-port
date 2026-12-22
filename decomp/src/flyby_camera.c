/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fly-by camera: a fixed camera point (0x21443c, 24.8 fixed point)
 * tracking the object at 0x214458. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define CAMERA_X 0x0021443cu
#define CAMERA_Y 0x00214440u
#define CAMERA_Z 0x00214444u


/* 0x94d08, 756 bytes. Ease the camera heading and pitch halfway towards
 * the tracked object and its roll a quarter of the way back to level,
 * apply them, keep the camera above the ground and publish its position.
 * Store the camera distance in 0x214340. When the object passes the
 * camera (relative pitch within a quarter turn), close a pending menu
 * prompt (0x198408). At more than 0x190 distance, also record a fly-by
 * event and set up the hand-over bounds (0x12dba8..). */
void update_flyby_camera_94d08(void)
{
    int16_t angles[2];
    int32_t target[3];
    ef_addr32 object = g_scene_subject;
    int16_t pass;

    target[0] = EF_S32(object);
    target[1] = EF_S32(object + 4u);
    target[2] = EF_S32(object + 8u);
    direction_angles_dc91c(ef_guest_address(angles), ef_guest_address(target), CAMERA_X);
    g_scene_angle_saved_first = (uint16_t)((int16_t)g_scene_angle_saved_first +
                                 ((int16_t)(angles[0] - (int16_t)g_scene_angle_saved_first) >> 1));
    g_scene_angle_saved_second = (uint16_t)((int16_t)g_scene_angle_saved_second +
                               ((int16_t)(angles[1] - (int16_t)g_scene_angle_saved_second) >> 1));
    g_scene_angle_saved_third = (uint16_t)((int16_t)g_scene_angle_saved_third + (-(int32_t)(int16_t)g_scene_angle_saved_third >> 2));
    configure_scene_angle_triplet((int16_t)g_scene_angle_saved_first, (int16_t)g_scene_angle_saved_second,
                                  (int16_t)g_scene_angle_saved_third);
    g_camera_ground_position[0] = EF_S32(CAMERA_X) >> 8;
    g_camera_height = EF_S32(CAMERA_Y) >> 8;
    g_camera_ground_position[1] = EF_S32(CAMERA_Z) >> 8;
    if (scene_metric_reaches_threshold((int32_t)g_camera_ground_position[0], g_camera_height) == 0) {
        int32_t floor_y = scene_metric_remaining();
        g_camera_height = floor_y;
        EF_S32(CAMERA_Y) = floor_y << 8;
    }
    request_scene_pair((int16_t)-(int16_t)g_scene_angle_saved_first, (int16_t)-(int16_t)g_scene_angle_saved_third);
    set_scene_angles((int16_t)-(int16_t)g_scene_angle_saved_first, (int16_t)-(int16_t)g_scene_angle_saved_second,
                     (int16_t)-(int16_t)g_scene_angle_saved_third);
    set_scene_input_triplet(EF_S32(CAMERA_X) << 8, EF_S32(CAMERA_Y) << 8, EF_S32(CAMERA_Z) << 8);
    object = g_scene_subject;
    EF_S32(0x00214340u) = approx_distance3_b39ec(EF_S32(CAMERA_X) / 256 - (EF_S32(object) >> 8),
                                                 EF_S32(CAMERA_Y) / 256 - (EF_S32(object + 4u) >> 8),
                                                 EF_S32(CAMERA_Z) / 256 - (EF_S32(object + 8u) >> 8));
    pass = (int16_t)(angles[1] - g_view_heading);
    if ((pass > 0 && pass < 0x4000) || (pass < 0 && pass > -0x4000)) {
        if (g_key_view_stepped_in_scene_8 != 0) {
            uint8_t model = EF_U8(g_scene_subject + 0xe9u);
            show_menu_value_8018c(model >= 0x1c && model <= 0x1f ? 0x37 : 0x35, 0u);
            g_key_view_stepped_in_scene_8 = 0;
        }
        if (EF_S32(0x00214340u) > 0x190) {
            clear_scene_event_counters();
            record_scene_event(g_view_mode == 0x22 || g_linked_session != 0 ? 0xd : 0x3e);
            request_scene_refresh();
            object = g_scene_subject;
            g_eye_offset[0] = (EF_S32(CAMERA_X) - EF_S32(object)) << 8;
            g_eye_offset[1] = (EF_S32(CAMERA_Y) - EF_S32(object + 4u)) << 8;
            g_eye_offset[2] = (EF_S32(CAMERA_Z) - EF_S32(object + 8u)) << 8;
            init_bounds_d0b68(0x0012dbecu);
            g_view_distance = 0xf;
        }
    }
    EF_U8(0x0021454au) = 1;
    request_scene_refresh();
}
