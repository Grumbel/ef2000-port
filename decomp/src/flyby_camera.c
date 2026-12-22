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
#define TRACKED 0x00214458u

#define HEADING 0x002144b6u
#define PITCH 0x002144b4u
#define ROLL 0x002144b0u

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
    ef_addr32 object = EF_U32(TRACKED);
    int16_t pass;

    target[0] = EF_S32(object);
    target[1] = EF_S32(object + 4u);
    target[2] = EF_S32(object + 8u);
    direction_angles_dc91c(ef_guest_address(angles), ef_guest_address(target), CAMERA_X);
    EF_U16(HEADING) = (uint16_t)((int16_t)EF_U16(HEADING) +
                                 ((int16_t)(angles[0] - (int16_t)EF_U16(HEADING)) >> 1));
    EF_U16(PITCH) = (uint16_t)((int16_t)EF_U16(PITCH) +
                               ((int16_t)(angles[1] - (int16_t)EF_U16(PITCH)) >> 1));
    EF_U16(ROLL) = (uint16_t)((int16_t)EF_U16(ROLL) + (-(int32_t)(int16_t)EF_U16(ROLL) >> 2));
    configure_scene_angle_triplet((int16_t)EF_U16(HEADING), (int16_t)EF_U16(PITCH),
                                  (int16_t)EF_U16(ROLL));
    g_scene_query_pair[0] = EF_S32(CAMERA_X) >> 8;
    g_scene_gate_limit = EF_S32(CAMERA_Y) >> 8;
    g_scene_query_pair[1] = EF_S32(CAMERA_Z) >> 8;
    if (scene_metric_reaches_threshold((int32_t)g_scene_query_pair[0], g_scene_gate_limit) == 0) {
        int32_t floor_y = scene_metric_remaining();
        g_scene_gate_limit = floor_y;
        EF_S32(CAMERA_Y) = floor_y << 8;
    }
    request_scene_pair((int16_t)-(int16_t)EF_U16(HEADING), (int16_t)-(int16_t)EF_U16(ROLL));
    set_scene_angles((int16_t)-(int16_t)EF_U16(HEADING), (int16_t)-(int16_t)EF_U16(PITCH),
                     (int16_t)-(int16_t)EF_U16(ROLL));
    set_scene_input_triplet(EF_S32(CAMERA_X) << 8, EF_S32(CAMERA_Y) << 8, EF_S32(CAMERA_Z) << 8);
    object = EF_U32(TRACKED);
    EF_S32(0x00214340u) = approx_distance3_b39ec(EF_S32(CAMERA_X) / 256 - (EF_S32(object) >> 8),
                                                 EF_S32(CAMERA_Y) / 256 - (EF_S32(object + 4u) >> 8),
                                                 EF_S32(CAMERA_Z) / 256 - (EF_S32(object + 8u) >> 8));
    pass = (int16_t)(angles[1] - (int16_t)(uint16_t)g_tactical_view_yaw);
    if ((pass > 0 && pass < 0x4000) || (pass < 0 && pass > -0x4000)) {
        if (g_key_view_stepped_in_scene_8 != 0) {
            uint8_t model = EF_U8(EF_U32(TRACKED) + 0xe9u);
            show_menu_value_8018c(model >= 0x1c && model <= 0x1f ? 0x37 : 0x35, 0u);
            g_key_view_stepped_in_scene_8 = 0;
        }
        if (EF_S32(0x00214340u) > 0x190) {
            clear_scene_event_counters();
            record_scene_event(g_scene_control_code == 0x22 || g_linked_session != 0 ? 0xd : 0x3e);
            request_scene_refresh();
            object = EF_U32(TRACKED);
            g_view_motion[0] = (EF_S32(CAMERA_X) - EF_S32(object)) << 8;
            g_view_motion[1] = (EF_S32(CAMERA_Y) - EF_S32(object + 4u)) << 8;
            g_view_motion[2] = (EF_S32(CAMERA_Z) - EF_S32(object + 8u)) << 8;
            init_bounds_d0b68(0x0012dbecu);
            g_scene_update_latch = 0xf;
        }
    }
    EF_U8(0x0021454au) = 1;
    request_scene_refresh();
}
