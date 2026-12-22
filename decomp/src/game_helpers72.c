/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Cursor forwarding and scene camera latching. */

/* 0x845c0, 91 bytes. Forward the cursor vector, redoing it once when the hit test accepts the position. */
uint8_t forward_cursor_vector_845c0(void)
{
    uint16_t bx;
    uint16_t dx;

    guest_fn_842b4_x();
    update_ui_composite();
    bx = (uint16_t)g_designator_point_x;
    dx = (uint16_t)g_designator_point_y;
    forward_vector_to_83708(0x001fcbd4u);
    if ((uint16_t)g_cursor_screen_shift_x != 0 || (uint16_t)g_cursor_screen_shift_y != 0) {
        if (shift_cursor_ray_834e8((int16_t)bx, (int16_t)dx) != 0) {
            guest_fn_842b4_x();
            forward_vector_to_83708(0x001fcbd4u);
        }
    }
    return 0;
}

/* 0x944f4, 135 bytes. Latch the camera position and place the scene with the negated view angles. */
void latch_scene_camera_944f4(void)
{
    g_scene_query_pair[0] = (uint32_t)g_player_x;
    g_scene_gate_limit = (uint32_t)g_player_height;
    g_scene_query_pair[1] = (uint32_t)g_player_y;
    request_scene_pair((int16_t)(-(int32_t)(uint16_t)g_palette_index_x), 0);
    rotate_offset_c8d30((uint32_t)g_tactical_view_origin[0] << 8, (uint32_t)g_tactical_view_origin[1] << 8, (uint32_t)g_tactical_view_origin[2] << 8,
                     (uint32_t)(-(EF_S32(0x00127d3au) >> 16)),
                        (uint32_t)(-(EF_S32(0x00127d3cu) >> 16)), 0x3c);
    set_scene_angles((int16_t)(-(int32_t)(uint16_t)g_palette_index_x), (int16_t)(-(int32_t)(uint16_t)g_tactical_view_yaw), 0);
}
