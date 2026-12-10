/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/object_relation.h"
#include "ef_structs/world_grid.h"

typedef struct EF_PACKED map_display_box {
    int16_t x, y, width, height;
    int8_t background_slot;
    uint8_t overlays;
} map_display_box;

typedef struct EF_PACKED map_quad {
    uint16_t count;
    ef_route_point texture[4];
    ef_route_point screen[4];
} map_quad;

EF_STATIC_ASSERT(map_display_box_size, sizeof(map_display_box) == 10);
EF_STATIC_ASSERT(map_quad_screen_offset, offsetof(map_quad, screen) == 18);

extern map_display_box g_map_display_boxes[];

static int32_t truncate_map_value(double value);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux truncate_map_value = \
    "call truncate_9d72c" \
    "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_map_value(double value)
{
    if (!(value > -2147483649.0 && value < 2147483648.0))
        return (-2147483647 - 1);
    return (int32_t)value;
}
#endif

static void draw_map_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    g_tactical_pending_line.color = 15;
    g_tactical_pending_line.x0 = x0;
    g_tactical_pending_line.y0 = y0;
    g_tactical_pending_line.x1 = x1;
    g_tactical_pending_line.y1 = y1;
    forward_record_cf78c();
}

static void draw_speed_ticks(int16_t x, int32_t center_y, int32_t top)
{
    int16_t spacing = (int16_t)truncate_map_value(
        g_player_horizontal_speed * g_cockpit_tick_speed_factor * g_cockpit_map_scale * g_cockpit_tick_scale_factor);
    int32_t inset_top = top + 10;
    int32_t end_y, count, i;

    if (spacing <= 0)
        return;

    end_y = center_y - 5 * spacing;
    draw_map_line(x, (int16_t)center_y, x,
                  (int16_t)(end_y < inset_top ? inset_top : end_y));
    if (spacing == 1) {
        draw_map_line(x - 1, (int16_t)end_y, x + 1, (int16_t)end_y);
        return;
    }

    count = (center_y - inset_top) / spacing;
    for (i = 1; i <= count && i <= 5; ++i) {
        int16_t y = (int16_t)(center_y - i * spacing);
        draw_map_line(x - 1, y, x + 1, y);
    }
}

static const ef_world_grid_cell *map_grid_cell(int16_t index)
{
    return ef_guest_memory_ptr(g_world_grid_base +
                              (uint32_t)((int32_t)index * (int32_t)sizeof(ef_world_grid_cell)));
}

static void draw_map_route(int16_t x, int32_t center_y)
{
    ef_addr32 unit;
    int32_t i;

    load_sincos_dc7bc((uint16_t)-g_tactical_view_yaw);
    unit = lookup_filtered_indexed_object(g_watched_unit);
    reset_spatial_slot_count();

    for (i = 0; i < map_grid_cell(EF_S16(
             unit + offsetof(ef_object_relation_fields, grid_index)))->activity_count; ++i) {
        int32_t position[2];
        int16_t dx, dy;
        ef_route_point point;
        const ef_grid_clock_point *route;

        fetch_entry_pair_84e3c((ef_addr32)(uintptr_t)position, g_watched_unit, (uint8_t)i);
        dx = (int16_t)((int32_t)((uint32_t)position[0] - g_player_x) >> 11);
        dy = (int16_t)((int32_t)((uint32_t)g_player_y - position[1]) >> 11);
        route = ef_guest_memory_ptr(map_grid_cell(g_active_grid_index)->clock_base);
        rotate_point_dc7e4((ef_addr32)(uintptr_t)&point,
                           (int16_t)((int32_t)((uint32_t)dx * g_cockpit_map_scale) / 200),
                           (int16_t)((int32_t)((uint32_t)dy * g_cockpit_map_scale) / 200));
        append_spatial_slot((int16_t)(x + (point.x >> 1)),
                            (int16_t)(center_y + (point.y >> 1)), route[i].kind);
    }
    draw_spatial_route_26424(0, ((g_cockpit_route_option_a - 1) & 2) | ((g_cockpit_route_option_b - 1) & 1));
}

void draw_cockpit_moving_map(int16_t index)
{
    const map_display_box *box = &g_map_display_boxes[index];
    int16_t x = box->x, y = box->y, width = box->width, height = box->height;
    int32_t scale_choice = g_map_scale_choices[g_cockpit_map_scale_option];
    int32_t left = x - (width >> 1), right = x + (width >> 1);
    int32_t top = y - (height >> 1), bottom = y + (height >> 1);
    int32_t scale, offset_x, offset_y, center_y;
    map_quad quad;
    int i;
    char position_label[20];

    if (box->background_slot != -1) {
        uint32_t surface = guest_fn_cd7f0(box->background_slot);
        if (!surface)
            return;
        guest_fn_c39f0(surface, 256, 192);
    }
    if (!g_cockpit_map_texture)
        return;

    g_renderer_texture_source = g_cockpit_map_texture;
    latch_values_ce328(left, right - 1, top, bottom - 1);
    store_four_dwords_17cf9c(left, right, top, bottom);

    scale = truncate_map_value(height * g_cockpit_map_height_factor /
                               (int32_t)((uint32_t)scale_choice * 15200000u));
    g_cockpit_map_scale = scale;
    offset_x = (int32_t)((uint32_t)(g_player_x >> 11) * scale) / 400;
    offset_y = (int32_t)((uint32_t)(399 - (g_player_y >> 11)) * scale) / 400;

    quad.count = 4;
    load_sincos_dc7bc((uint16_t)-g_tactical_view_yaw);
    for (i = 0; i < 4; ++i) {
        int east = i == 1 || i == 2;
        int south = i >= 2;
        quad.texture[i].x = east ? 399 : 0;
        quad.texture[i].y = south ? 399 : 0;
        rotate_point_dc7e4((ef_addr32)(uintptr_t)&quad.screen[i],
                           (int16_t)((uint16_t)(east ? scale : 0) - offset_x),
                           (int16_t)((uint16_t)(south ? scale : 0) - offset_y));
    }
    center_y = y + (g_cockpit_map_centered ? 0 : height / 6);
    for (i = 0; i < 4; ++i) {
        quad.screen[i].x += x;
        quad.screen[i].y += (int16_t)center_y;
    }
    render_texture_stream_c4aeb((ef_addr32)(uintptr_t)&quad);
    draw_map_line(x - 3, (int16_t)center_y, x + 3, (int16_t)center_y);
    draw_map_line(x, (int16_t)(center_y - 5), x, (int16_t)(center_y + 1));

    if (!box->overlays)
        return;

    draw_speed_ticks(x, center_y, top);
    if (g_cockpit_route_option_a || g_cockpit_route_option_b)
        draw_map_route(x, center_y);

    guest_sprintf_a4342((ef_addr32)(uintptr_t)position_label, (ef_addr32)(uintptr_t)g_cockpit_position_format,
                       g_player_x >> 11, g_player_y >> 11);
    draw_formatted_text_mode_48bb0(3, 1, (int16_t)(right - 29), (int16_t)(top + 9),
                                   (ef_addr32)(uintptr_t)position_label);
    draw_formatted_text_mode_48bb0(15, 1, (int16_t)(right - 30), (int16_t)(top + 9),
                                   (ef_addr32)(uintptr_t)position_label);
    label_box_5fc80(index);
}
