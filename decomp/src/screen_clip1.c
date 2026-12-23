/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Clipped screen operations and buffer setup. */

/* 0xc3770, 121 bytes. Allocate the two work buffers at 0x146e40/0x146e44 (size 0x164600) if needed, complain when either failed, then zero both. */
void init_work_buffers_c3770(void)
{
    if (g_work_frame_a == 0u)
        g_work_frame_a = guest_fn_c3f70(g_video_frame_bytes);
    if (g_work_frame_b == 0u)
        g_work_frame_b = guest_fn_c3f70(g_video_frame_bytes);
    if (g_work_frame_a == 0u || g_work_frame_b == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018ee8cu);
    fill_bytes_b3fb0(g_work_frame_a, 0u, g_video_frame_bytes);
    fill_bytes_b3fb0(g_work_frame_b, 0u, g_video_frame_bytes);
}

/* 0x8bd58, 121 bytes. Reset the UI state (record table, four work areas, pool) and then run 0x8bad4 with the caller's two arguments. */
uint32_t reset_ui_state_8bd58(uint32_t a, uint32_t b)
{
    EF_U32(0x0020f420u) = g_page_point_request_hook;
    load_record_table_8fe58();
    fill_bytes_b3fb0(0x002117b0u, 0u, 0x238u);
    fill_bytes_b3fb0(0x0020f240u, 0u, 0xa0u);
    fill_bytes_b3fb0(0x0020f380u, 0u, 0xa0u);
    fill_bytes_b3fb0(0x0020f2e0u, 0u, 0xa0u);
    reset_ui_record_pool();
    clear_dword_12db5c();
    guest_fn_8b7e8_x();
    return guest_fn_8bad4_x(a, b);
}

/* 0xc92e4, 122 bytes. Forward a rectangle to 0xeb174 when it lies wholly inside the screen (limits 0x15b744/0x15b748). */
void draw_clipped_c92e4(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3)
{
    int32_t sx = (int16_t)x, sy = (int16_t)y;
    if (sx >= (int32_t)g_video_width)
        return;
    if (sy >= (int32_t)g_video_height)
        return;
    if (sx + (int32_t)(int16_t)w > (int32_t)g_video_width)
        return;
    if (sy + (int32_t)(int16_t)h > (int32_t)g_video_height)
        return;
    copy_rows_eb174(x & 0xffffu, y & 0xffffu, w & 0xffffu, h & 0xffffu,
                     s0 & 0xffffu, s1 & 0xffffu, s2 & 0xffffu, s3);
}

/* 0xc8e8, 122 bytes. For the current page (word at 0x121e98) call 0x11560 once for each of its entries, passing per-entry slots of the tables at 0x197300..0x197360. */
void draw_page_entries_c8e8(void)
{
    int16_t i = 0;
    for (;;) {
        uint32_t page = (uint32_t)(int32_t)(int16_t)g_debrief_group;
        uint32_t off = (page & 0xffffffffu) * 2u;
        int32_t slot2;
        int16_t colour;
        if (!(i < EF_S16(0x001a53b0u + off)))
            break;
        slot2 = (int32_t)i * 2;
        colour = (int16_t)EF_U16(0x001a52b0u + page * 16u + (uint32_t)slot2);
        i++;
        tally_unit_records_11560((int32_t)(int16_t)g_runtime_input_word_a,
                         (int32_t)EF_S16(0x001a5280u + off),
                         (int32_t)colour,
                         0x00197330u + (uint32_t)slot2,
                         0x00197300u + (uint32_t)slot2,
                         0x00197340u + (uint32_t)slot2,
                         0x00197360u + (uint32_t)slot2,
                         0x00197350u + (uint32_t)slot2);
    }
}

/* 0xdd8dc, 170 bytes. Save the screen area under the parameter block at 0x15ee80 (size clamped against 0x425fc6/0x425fc8) into its buffer and draw the block via 0xcde00. */
void save_and_draw_block_dd8dc(void)
{
    int16_t w = (int16_t)((uint16_t)g_menu_cursor_x - EF_U16(0x0015ee8cu));
    int16_t h = (int16_t)((uint16_t)g_menu_cursor_y - EF_U16(0x0015ee8eu));
    if (w < 0)
        w = 0;
    if (h < 0)
        h = 0;
    get_screen_rows_eb1f0((uint16_t)w, (uint16_t)h, g_pointer_width, g_pointer_height, g_pointer_saved_pixels);
    g_pointer_saved_x = (int16_t)w;
    g_pointer_saved_y = (int16_t)h;
    guest_fn_cde00_x((uint32_t)((int32_t)EF_S16(0x0015ee86u) + (int32_t)g_menu_cursor_y),
                     (uint32_t)((int32_t)EF_S16(0x0015ee84u) + (int32_t)g_menu_cursor_x),
                     0u, EF_U32(0x0015ee80u));
}

/* 0xa0aa0, 186 bytes. Fetch the 6-byte point entry of the current page (table at 0x41717c + 0xa), let the hook at 0x132af4 transform it, add the offset at 0x417194..98 and store the squared distance from the origin at 0x159094..9c in 0x132abc. */
void measure_page_point_a0aa0(uint32_t index)
{
    ef_addr32 ent = g_active_page_point_data + 0xau + (uint32_t)((int32_t)(int16_t)index * 6);
    int16_t x, y, z;
    g_page_point_work_coordinates[1] = EF_U16(ent + 2u);
    guest_callptr2r_x(g_page_point_setup_hook, (int32_t)EF_S16(ent), (int32_t)EF_S16(ent + 4u));
    x = (int16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    y = (int16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    z = (int16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    g_page_point_work_coordinates[0] = (uint16_t)x;
    g_page_point_work_coordinates[1] = (uint16_t)y;
    g_page_point_work_coordinates[2] = (uint16_t)z;
    g_page_scene_distance = (uint16_t)length_squared_dec90((int16_t)(x - (int16_t)(uint16_t)g_scene_input_high.x),
                                                          (int16_t)(y - g_horizon_height),
                                                          (int16_t)(z - (int16_t)(uint16_t)g_scene_input_high.z));
}

/* 0x9bca4, 83 bytes. Draw a bar of height h (when non-zero) at x: a coloured strip via 0xc99ac and a highlight via 0xc9a98. */
void draw_bar_9bca4(uint32_t colour, uint32_t unused, uint32_t x, uint32_t h)
{
    int32_t sx = (int16_t)x;
    (void)unused;
    if ((uint16_t)h == 0u)
        return;
    guest_fn_c99ac_x(colour & 0xffu, 0x78, sx, (int32_t)(int16_t)(h + 0x78u), (int32_t)(int16_t)(x + 0xeu));
    guest_fn_c9a98_x(8u, 0x78, sx, (int32_t)(int16_t)(h + 0x79u), (int32_t)(int16_t)(x + 0xfu));
}

/* 0xdc21c, 52 bytes. Store two 16.16 coordinates (with a half-unit bias) from stack arguments. */
void set_view_origin_dc21c(uint32_t stack_a, uint32_t stack_b, uint32_t stack_y, uint32_t stack_x)
{
    (void)stack_a;
    (void)stack_b;
    EF_U16(0x0015bdb8u) = (uint16_t)stack_x;
    EF_U32(0x00164658u) = (stack_x << 16) | 0x8000u;
    EF_U16(0x0015bdbcu) = (uint16_t)stack_y;
    EF_U32(0x0016465cu) = (stack_y << 16) | 0x8000u;
}

/* 0xdd988, 90 bytes. Copy the saved view state at 0x15ee80..0x15ee90 to eight output pointers. */
void get_view_state_dd988(ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c, ef_addr32 out_d,
                          ef_addr32 stack_e, ef_addr32 stack_f, ef_addr32 stack_g, ef_addr32 stack_h)
{
    EF_U32(out_a) = EF_U32(0x0015ee80u);
    EF_U32(out_b) = g_pointer_saved_pixels;
    EF_U16(out_c) = EF_U16(0x0015ee84u);
    EF_U16(out_d) = EF_U16(0x0015ee86u);
    EF_U16(stack_e) = g_pointer_width;
    EF_U16(stack_f) = g_pointer_height;
    EF_U16(stack_g) = EF_U16(0x0015ee8cu);
    EF_U16(stack_h) = EF_U16(0x0015ee8eu);
}

/* 0xdec4c, 65 bytes. Read a byte from the clipped 8-bit plane, or -1 outside the window. */
uint32_t read_plane_pixel_dec4c(int32_t x, int32_t y)
{
    if (x < (int32_t)g_view_clip_left || x > (int32_t)g_view_clip_right ||
        y < (int32_t)g_view_clip_top || y > (int32_t)g_view_clip_bottom)
        return 0xffffffffu;
    return EF_U8(EF_U32(0x00163200u + (uint32_t)y * 4u) + (uint32_t)x + g_raster_framebuffer);
}

/* 0xdcc10, 67 bytes. Reset the 320x200 clip state. */
void reset_clip_dcc10(void)
{
    store_four_dwords_17cf9c(0, 0x13f, 0, 0xc7);
    EF_U8(0x0015ee5cu) = 0;
    EF_U16(0x00425fa4u) = 1;
    EF_U16(0x0015ee5au) = 3;
    g_scrolling_text_visible_characters = 0;
}

/* 0xdcc54, 67 bytes. Same as dcc10 with the stores in a different order. */
void reset_clip_dcc54(void)
{
    store_four_dwords_17cf9c(0, 0x13f, 0, 0xc7);
    EF_U16(0x00425fa4u) = 1;
    EF_U16(0x0015ee5au) = 3;
    EF_U8(0x0015ee5cu) = 0;
    g_scrolling_text_visible_characters = 0;
}
