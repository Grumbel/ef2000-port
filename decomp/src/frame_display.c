/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

typedef struct ef_scene_display_entry {
    uint32_t message_fields[6];
    ef_addr32 draw;
} ef_scene_display_entry;

EF_STATIC_ASSERT(ef_scene_display_draw_offset, offsetof(ef_scene_display_entry, draw) == 24);
EF_STATIC_ASSERT(ef_scene_display_stride, sizeof(ef_scene_display_entry) == 28);

extern ef_scene_display_entry g_scene_display_entries[];
extern ef_addr32 g_frame_overlay_hook;
extern uint16_t g_environment_view_flags;
extern uint8_t g_view_marker_enabled;
extern uint8_t g_palette_flash_request;
extern uint8_t g_palette_flash_level;
extern int16_t g_flash_world_x, g_flash_world_z;
extern int16_t g_palette_index_x, g_palette_index_y;

extern void guest_fn_759b8(void);
extern void guest_fn_601c(uint32_t palette_result, uint32_t zero);

/* 0x76704, 239 bytes. Update view effects and draw the frame overlays. */
void update_frame_display(void)
{
    ef_addr32 draw;

    if (g_environment_view_flags & 1u) {
        if (g_ground_effects_enabled != 0u)
            update_g_vision_75ca0();
        if (g_view_marker_enabled != 0u)
            compute_view_marker_75f00();
        if (g_palette_flash_request != 0u) {
            int16_t screen[2];

            project_fixedpoint_pair_from_stack((uint32_t)(int32_t)g_flash_world_z,
                                               (uint32_t)-100,
                                               (uint32_t)(int32_t)g_flash_world_x,
                                               (ef_addr32)(uintptr_t)screen);
            if (screen[0] > 0 && screen[0] < 320 &&
                screen[1] > 0 && screen[1] < 199 &&
                g_palette_flash_request == 2u) {
                g_palette_flash_level = 12u;
                g_palette_flash_request = 0u;
            }
        }
    }

    guest_fn_759b8();
    guest_fn_601c((uint32_t)update_screen_palette_76370(
                     (uint32_t)(int32_t)g_palette_index_x,
                     (uint32_t)(int32_t)g_palette_index_y), 0u);
    draw = g_scene_display_entries[g_scene_control_code].draw;
    if (draw != 0u)
        guest_callptr0_x(draw);
    guest_callptr0_x(g_frame_overlay_hook);
}
