/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef struct ef_scene_display_entry {
    uint32_t message_fields[6];
    ef_addr32 draw;
} ef_scene_display_entry;

EF_STATIC_ASSERT(ef_scene_display_draw_offset, offsetof(ef_scene_display_entry, draw) == 24);
EF_STATIC_ASSERT(ef_scene_display_stride, sizeof(ef_scene_display_entry) == 28);

#ifndef EF_DECOMP_NATIVE
extern ef_scene_display_entry g_scene_display_entries[];
#endif
#ifndef EF_DECOMP_NATIVE
extern ef_addr32 g_frame_overlay_hook;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint16_t g_environment_view_flags;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_view_marker_enabled;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_palette_flash_request;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_palette_flash_level;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_flash_world_x;
extern int16_t g_flash_world_z;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_palette_index_x;
extern int16_t g_palette_index_y;
#endif

#ifndef EF_DECOMP_NATIVE
extern int32_t g_palette_last_position;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_palette_selected_bank;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint16_t g_palette_in_cloud;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_cloud_marker_ticks;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_frame_palette[0x300];
#endif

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
                                               ef_guest_address(screen));
            if (screen[0] > 0 && screen[0] < 320 &&
                screen[1] > 0 && screen[1] < 199 &&
                g_palette_flash_request == 2u) {
                g_palette_flash_level = 12u;
                g_palette_flash_request = 0u;
            }
        }
    }

    select_frame_palette();
    (void)update_screen_palette_76370((uint32_t)(int32_t)g_palette_index_x,
                                     (uint32_t)(int32_t)g_palette_index_y);
    update_cockpit_frame();
    draw = g_scene_display_entries[g_scene_control_code].draw;
    if (draw != 0u)
        guest_callptr0_x(draw);
    guest_callptr0_x(g_frame_overlay_hook);
}

static int32_t palette_midpoint(int32_t lower, int32_t upper)
{
    int32_t width = (int32_t)((uint32_t)upper - (uint32_t)lower);

    return (int32_t)((uint32_t)lower + (uint32_t)(width / 2));
}

/* 0x759b8, 714 bytes. Select the scene palette and apply the cloud remap. */
void select_frame_palette(void)
{
    int32_t position = (int32_t)(0u - (uint32_t)g_scene_gate_limit);
    int32_t upper = 1;
    int32_t lower, midpoint, cloud;
    int32_t intensity = 0;
    uint32_t shade = 0;
    ef_addr32 frame_palette = ef_guest_address(g_frame_palette);

    if (position == g_palette_last_position && g_cloud_marker_ticks == 0)
        return;

    g_palette_last_position = position;
    g_palette_in_cloud = 0;
    if (g_cloud_marker_ticks > 0)
        --g_cloud_marker_ticks;

    while (upper < g_palette_count && position > g_palette_values[upper])
        ++upper;
    lower = upper - 1;
    midpoint = palette_midpoint(g_palette_values[lower], g_palette_values[upper]);

    for (cloud = 0; cloud < g_cloud_level_count; ++cloud) {
        const ef_cloud_level *level = &g_cloud_levels[cloud];
        int32_t entry = level->values[0];
        int32_t fade_in_end = level->values[1];
        int32_t fade_out_start = level->values[2];
        int32_t exit = level->values[3];

        if (position <= entry || position >= exit)
            continue;

        g_palette_in_cloud = 1;
        midpoint = palette_midpoint(entry, exit);
        shade = level->bytes[0];
        intensity = 31;
        if (position < fade_in_end) {
            intensity = (int32_t)(((uint32_t)position - (uint32_t)entry) * 31u) /
                (int32_t)((uint32_t)fade_in_end - (uint32_t)entry);
        } else if (position > fade_out_start) {
            int32_t falloff =
                (int32_t)(((uint32_t)position - (uint32_t)fade_out_start) * 31u) /
                (int32_t)((uint32_t)exit - (uint32_t)fade_out_start);
            intensity = (int32_t)(31u - (uint32_t)falloff);
        }
        if (intensity > 31)
            intensity = 31;
        if (intensity < 0)
            intensity = 0;
        break;
    }

    g_palette_selected_bank = (uint32_t)(position < midpoint ? lower : upper);
    g_texture_atlas_page_index = g_palette_selected_bank;
    if (position < g_palette_values[0]) {
        memcpy_dc832(frame_palette, ef_guest_address(g_palette_banks[0]),
                     sizeof(g_frame_palette));
    } else if (position > g_palette_values[g_palette_count - 1]) {
        memcpy_dc832(frame_palette,
                     ef_guest_address(g_palette_banks[g_palette_count - 1]),
                     sizeof(g_frame_palette));
    } else {
        int32_t base = g_palette_values[lower];
        int32_t span = (int32_t)((uint32_t)g_palette_values[upper] - (uint32_t)base);
        int32_t step = (int32_t)nonzero_or_one((uint32_t)(span / 50));
        int32_t progress = (int32_t)((uint32_t)position - (uint32_t)base) / step;
        int32_t weight = (int16_t)(50u - (uint32_t)progress);

        blend_palette_757bc(weight, ef_guest_address(g_palette_banks[lower]),
                            ef_guest_address(g_palette_banks[upper]),
                            frame_palette, 256, 0);
    }
    rebuild_remap_table_e7e30((uint32_t)intensity, g_texture_atlas_page_index, shade);
    g_vision_tint_changed = 1;
}
