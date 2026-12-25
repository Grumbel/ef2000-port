/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Spawning a unit at an indexed object through the shared unit record at
 * 0x20f1a0 (positions in 24.8 fixed point). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define UNIT 0x0020f1a0u

/* Run one step of the unit-record hook (0x866e0 decides whether it is
 * due) after clearing the step flag at 0x20f22f. */
static void step_unit_hook(void)
{
    g_preview_approach_phase = 0;
    if (ui_record_current_is_active(UNIT) == 1u)
        guest_callptr_eax_x((ef_addr32)g_preview_record.step, UNIT);
}

/* 0x8af68, 747 bytes. Spawn a unit of KIND at object ID. Look up the object
 * (missing ones are fatal), move its position by the 0x85c90 page row
 * rotated by its three angle words (0xe9b38) and create the unit record
 * with 0x87a20. With the view distance word 0x127d92 forced to 10, step
 * the unit hook and publish the old/new cell positions at 0x420904.. until
 * it lands on a plane cell (0x7ae88/0x7af60; 0x7b7d8 may snap it to the
 * point at 0x1f8ea8) or the hook is cleared. Kinds 0x2d and 0x2e that did
 * not land are recreated from the record and stepped until they are at or
 * above the ground (0x7b16c). Finally the record position is converted
 * into OUT (0x88c54). The two stack arguments are unused. */
void spawn_unit_at_object_8af68(ef_addr32 out, int16_t id, int16_t kind,
                                uint32_t unused0, uint32_t unused1)
{
    int32_t vec[3];
    ef_addr32 object;
    uint8_t landed = 0;
    uint16_t saved_distance;

    (void)unused0;
    (void)unused1;
    object = lookup_filtered_indexed_object(id);
    if (object == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018a7c8u); /* fatal sink */
    vec[0] = EF_UNIT(object)->x;
    vec[1] = EF_UNIT(object)->y;
    vec[2] = EF_UNIT(object)->z;
    g_preview_initializing = 1;
    guest_fn_e9b38_x(page_row_85c90((int16_t)EF_UNIT(object)->selected_store),
                     (uint32_t)(int32_t)(int16_t)EF_UNIT(object)->roll_word,
                     (uint32_t)(int32_t)(int16_t)EF_UNIT(object)->heading_word,
                     (uint32_t)(int32_t)(int16_t)EF_UNIT(object)->pitch_word,
                     ef_guest_address(vec));
    g_preview_initializing = 0;
    guest_fn_87a20_x(UNIT, (uint32_t)vec[0], (uint32_t)vec[1], (uint32_t)vec[2],
                     (uint32_t)(int32_t)(int16_t)EF_UNIT(object)->pitch_word,
                     (uint32_t)(int32_t)(int16_t)EF_UNIT(object)->heading_word,
                     (uint32_t)(int32_t)(int16_t)EF_UNIT(object)->roll_word,
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0x14u),
                     (uint32_t)(int32_t)kind, 0u, object);
    saved_distance = g_simulation_tick_step;
    g_simulation_tick_step = 10;
    do {
        int32_t x = g_preview_record.x >> 8;
        int32_t y = EF_S32(UNIT + 4u) >> 8;
        int32_t z = EF_S32(UNIT + 8u) >> 8;

        step_unit_hook();
        g_projectile_new_x = x;
        g_projectile_new_y = y;
        g_projectile_new_z = z;
        g_projectile_segment[0] = (uint16_t)x;
        g_projectile_segment[1] = (uint16_t)y;
        g_projectile_segment[2] = (uint16_t)z;
        g_projectile_old_x = g_preview_record.x >> 8;
        g_projectile_old_y = EF_S32(UNIT + 4u) >> 8;
        g_projectile_old_z = EF_S32(UNIT + 8u) >> 8;
        g_projectile_segment[3] = EF_U16(0x00420914u);
        g_projectile_segment[4] = EF_U16(0x00420908u);
        g_projectile_segment[5] = EF_U16(0x0042091cu);
        if (lookup_plane_cell_7ae88(0u, g_projectile_old_x, 0u, g_projectile_old_z) != 0u)
            landed = 1;
        if (lookup_plane_cell_7af60(0u, g_preview_record.x >> 8, 0u, EF_S32(UNIT + 8u) >> 8) != 0u) {
            if (draw_marker_line_7b7d8() != 0u) {
                g_preview_record.x = g_cursor_target_x << 8;
                EF_S32(UNIT + 4u) = g_cursor_target_y << 8;
                EF_S32(UNIT + 8u) = g_cursor_target_z << 8;
            }
            landed = 1;
        }
    } while (g_preview_record.step != 0 && landed == 0);
    if ((kind == 0x2d || kind == 0x2e) && landed == 0) {
        uint8_t above;

        g_preview_initializing = 1;
        guest_fn_87a20_x(UNIT, (uint32_t)g_preview_record.x, EF_U32(UNIT + 4u), EF_U32(UNIT + 8u),
                         (uint32_t)(int32_t)(int16_t)(uint16_t)g_preview_record.orientation[0],
                         (uint32_t)(int32_t)(int16_t)(uint16_t)g_preview_record.orientation[1],
                         (uint32_t)(int32_t)(int16_t)(uint16_t)g_preview_record.orientation[2],
                         g_preview_record.step_parameter, 0x10u, 0u, object);
        g_preview_initializing = 0;
        do {
            int32_t y;

            above = 0;
            step_unit_hook();
            y = EF_S32(UNIT + 4u);
            if (y > 0 ||
                (int32_t)cell_distance_at_7b16c(0u, g_preview_record.x >> 8, EF_S32(UNIT + 8u) >> 8) + (y >> 8) >= 0)
                above = 1;
        } while (g_preview_record.step != 0 && above == 0);
    }
    g_simulation_tick_step = saved_distance;
    convert_scene_vector(UNIT, out);
}

/* 0x2af20, 65 bytes. Set three flag byte ranges at 0x19bb60.. to 1. */
void set_flag_ranges_2af20(void)
{
    uint32_t i;

    for (i = 0; i < 7; i++)
        EF_U8(0x0019bb6eu + i) = 1;
    for (i = 0; i < 9; i++)
        EF_U8(0x0019bb60u + i) = 1;
    for (i = 0; i < 5; i++)
        EF_U8(0x0019bb69u + i) = 1;
}

/* 0x2af64, 17 bytes. Clear the flag ranges of 0x2af20 and the number of
 * units. */
void clear_unit_table(void)
{
    set_flag_ranges_2af20();
    g_flight_count = 0;
}
