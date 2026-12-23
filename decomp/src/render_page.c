/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x9e0c4,466 bytes. AX=page ID, EDX/EBX/ECX=coordinates; AL=accepted.
 * Saves ESI/EDI/EBP. Callers4d601/80cd2 and hook wrapper9e0b1 confirm ABI. */
uint8_t render_page_9e0c4(uint32_t page_id, uint32_t x, uint32_t y, uint32_t z)
{
    int32_t page = (int32_t)(int16_t)page_id;
    ef_addr32 record;
    uint32_t mode, index, channel;
    uint16_t dx, dy, dz;
    uint8_t accepted = 0u;

    g_active_page_identifier = (uint16_t)page_id;
    g_script_record_page = (uint32_t)page;
    record = lookup_id_b3f58((int16_t)page);
    g_active_page_record_data = record;
    g_active_page_point_data = EF_U32(0x0040d200u + (uint32_t)EF_U16(record) * 4u);
    g_page_point_word_offsets[0] = (uint16_t)(x >> 16);
    g_page_point_word_offsets[1] = (uint16_t)(y >> 16);
    g_page_point_word_offsets[2] = (uint16_t)(z >> 16);
    if ((uint8_t)rotate_view_test_160156(
            EF_U16(g_active_page_point_data + 2u), z, y, x, 0x00417154u) != 0u) {
        g_page_record_world_origin[2] = z;
        dz = (uint16_t)((uint16_t)g_scene_input_high.z - g_page_point_word_offsets[2]);
        dy = (uint16_t)((uint16_t)g_horizon_height - g_page_point_word_offsets[1]);
        g_page_record_world_origin[1] = y;
        dx = (uint16_t)((uint16_t)g_scene_input_high.x - g_page_point_word_offsets[0]);
        g_page_record_world_origin[0] = x;
        g_page_scene_distance = (uint16_t)length_squared_dec90(
            (int16_t)dx, (int16_t)dy, (int16_t)dz);
        record = g_active_page_record_data;
        mode = (EF_U8(record + 0x0au) & 0x7fu) >> 5;
        g_page_point_setup_hook = EF_U32(0x00132af8u + mode * 4u);
        g_page_record_rotation[0] = EF_U16(record + 2u);
        g_page_record_rotation[1] = EF_U16(record + 4u);
        g_page_record_rotation[2] = EF_U16(record + 6u);
        run_page_text_9e508((uint32_t)page, 1u);
        accepted = 1u;
    }
    if (g_animation_step_due != 0u) {
        if ((EF_U8(g_active_page_point_data + 5u) & 1u) != 0u) {
            for (index = 0u; index < EF_U8(g_active_page_point_data + 1u); ++index)
                for (channel = 0u; channel < 8u; ++channel)
                    step_page_value_script_a0c04(index, channel);
        } else {
            for (index = 0u; index < EF_U8(g_active_page_point_data + 1u); ++index)
                step_page_value_script_a0c04(index, 0u);
        }
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(g_page_view_world[0] >> 16),
        (uint32_t)(g_page_view_world[1] >> 16),
        (uint32_t)(g_page_view_world[2] >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
    return accepted;
}

/* 0x9dfc0, 165 bytes. Select a page and its layout; refresh each cell when the layout is active. */
void select_page_layout_9dfc0(int16_t page, uint16_t b, uint16_t c, uint16_t d)
{
    ef_addr32 table;
    ef_addr32 layout;
    int32_t column;
    int32_t row;

    g_active_page_identifier = (uint16_t)page;
    table = lookup_id_b3f58((int32_t)page);
    g_active_page_record_data = table;
    layout = EF_U32(0x0040d200u + (uint32_t)EF_U16(table) * 4u);
    g_page_point_word_offsets[0] = b;
    g_page_point_word_offsets[1] = c;
    g_active_page_point_data = layout;
    g_page_point_word_offsets[2] = d;
    if (g_animation_step_due == 0)
        return;
    if ((EF_U8(layout + 5u) & 1u) != 0) {
        for (column = 0; column < (int32_t)EF_U8(g_active_page_point_data + 1u); column++) {
            for (row = 0; row < 8; row++)
                step_page_value_script_a0c04((int32_t)(int16_t)column, (int32_t)(int16_t)row);
        }
    } else {
        for (column = 0; column < (int32_t)EF_U8(g_active_page_point_data + 1u); column++)
            step_page_value_script_a0c04((int32_t)(int16_t)column, 0);
    }
}

/* 0x9e094, 45 bytes. Run 0x9e0c4 with the hook at 0x132b14 pointing to 0x9e08c and the stack argument saved at 0x41714c, then restore the default hook 0x16010e. */
uint8_t run_with_hook_9e094(uint32_t value, uint32_t x, uint32_t y, uint32_t z, uint32_t arg)
{
    uint8_t accepted;
    EF_U32(0x0041714cu) = arg;
    g_script_record_lookup_hook = 0x0009e08cu;
    accepted = render_page_9e0c4((uint32_t)(int32_t)(int16_t)value, x, y, z);
    g_script_record_lookup_hook = 0x0016010eu;
    return accepted;
}
