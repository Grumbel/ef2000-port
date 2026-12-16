/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct tactical_projection {
    int32_t x, y;
    int16_t width, height;
    int32_t divisor;
    int32_t range;
    int16_t side;
} tactical_projection;

typedef struct tactical_screen_position {
    int32_t x, y;
} tactical_screen_position;

typedef struct tactical_contact_pixel {
    int16_t x, y, color;
} tactical_contact_pixel;

typedef struct tactical_contact_pixels {
    tactical_contact_pixel friendly[2200];
    tactical_contact_pixel other[2200];
    tactical_contact_pixel neutral[2200];
    ef_route_point highlighted[45];
    int16_t friendly_count, other_count, neutral_count, highlighted_count;
} tactical_contact_pixels;

#ifndef EF_DECOMP_NATIVE
extern ef_tactical_ring_offset g_contact_range_ring[36];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_contact_range_ring_ready;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_contact_style;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_show_ground_contacts;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_show_air_contacts;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_range_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_tactical_range_divisors[];
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_tactical_range_nm[];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_compact_display;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_tactical_full_picture;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_highlight_unresolved;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_air_coverage_override;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_awacs_by_side[];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_jstars_by_side[];
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_tactical_grid_to_world;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_tactical_world_to_grid;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_tactical_range_to_world;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_tactical_contact_heading_scale;
#endif
#ifndef EF_DECOMP_NATIVE
extern char g_tactical_awacs_label[];
#endif
#ifndef EF_DECOMP_NATIVE
extern char g_tactical_jstars_label[];
#endif
#ifndef EF_DECOMP_NATIVE
extern char g_tactical_contact_range_label[];
#endif

#ifdef EF_DECOMP_NATIVE
/* 0x9d72c truncates ST0 toward zero; fistp then stores it exactly. */
static int32_t truncate_contact_double(double value)
{
    return (int32_t)value;
}
#else
static int32_t truncate_contact_double(double value);
#pragma aux truncate_contact_double = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#endif

static ef_world_grid_cell *contact_cell(int16_t index)
{
    return &((ef_world_grid_cell *)ef_guest_memory_ptr(g_world_grid_base))[index];
}

static ef_external_grid_node *contact_external_cell(int16_t index)
{
    return &((ef_external_grid_node *)ef_guest_memory_ptr(g_external_grid_base))[index];
}

static uint16_t contact_rotation(void)
{
    return (uint16_t)(0xffffu - (uint16_t)g_tactical_view_yaw);
}

static int32_t project_contact_axis(int32_t delta, int16_t size, int32_t divisor)
{
    return (int32_t)((uint32_t)delta * (uint32_t)(int32_t)size) / divisor;
}

static void contact_screen_position(const tactical_projection *view,
                                    int32_t east, int32_t north,
                                    int route, tactical_screen_position *screen)
{
    int32_t dx = (int32_t)((uint32_t)east - (uint32_t)g_player_x);
    int32_t dy = (int32_t)((uint32_t)g_player_y - (uint32_t)north);
    int32_t divisor = route ? view->divisor : (int32_t)((uint32_t)view->divisor << 11);
    ef_route_point rotated;

    dx = project_contact_axis(dx, view->width, divisor);
    dy = project_contact_axis(dy, view->height, divisor);
    if (route) {
        dx >>= 11;
        dy >>= 11;
    } else {
        load_sincos_dc7bc(contact_rotation());
    }

    rotate_point_dc7e4(ef_guest_address(&rotated), (int16_t)dx, (int16_t)dy);
    screen->x = view->x + (rotated.x >> 1);
    screen->y = view->y + (rotated.y >> 1);
}

static void draw_contact_route(const tactical_projection *view, ef_addr32 player)
{
    int32_t i;
    if (g_cockpit_route_option_a == 0 && g_cockpit_route_option_b == 0)
        return;

    reset_spatial_slot_count();
    for (i = 0; i < contact_cell(EF_S16(player + 0x28u))->activity_count; ++i) {
        int32_t position[2];
        tactical_screen_position screen;
        uint8_t kind;
        const ef_grid_clock_point *route;
        fetch_entry_pair_84e3c(ef_guest_address(position),
                              (int16_t)((int32_t)g_grid_secondary_selector >> 16),
                              (uint8_t)i);
        route = ef_guest_memory_ptr(contact_cell(g_active_grid_index)->clock_base);
        kind = route[i].kind;
        contact_screen_position(view, position[0], position[1], 1, &screen);
        append_spatial_slot((int16_t)screen.x, (int16_t)screen.y, kind);
    }
    if (g_tactical_compact_display == 0 || g_tactical_contact_style == 3)
        draw_spatial_route_26424(0, ((g_cockpit_route_option_a - 1) & 2) |
                                    ((g_cockpit_route_option_b - 1) & 1));
}

static void draw_ground_contact(const tactical_projection *view, ef_addr32 object)
{
    ef_external_grid_node *location;
    uint16_t side;
    int32_t east, north;
    tactical_screen_position screen;
    uint16_t color;

    if (object == 0 || (EF_U8(object + 0x30u) & 2) != 0)
        return;
    location = contact_external_cell(EF_S16(object + 0x38u));
    side = EF_U16(object + 0x3eu);
    if (side != (uint16_t)view->side && location->unknown_02[0] == 0 &&
        g_tactical_full_picture == 0)
        return;

    if (location->unknown_00 == 1) {
        east = EF_S32(object) >> 8;
        north = EF_S32(object + 8u) >> 8;
    } else {
        east = location->component_a;
        north = location->component_c;
    }
    contact_screen_position(view, east, north, 0, &screen);
    if (g_tactical_highlight_unresolved == 1 && location->unknown_00 != 1)
        fill_clipped_diamond_e2c40(13, (int16_t)screen.x, (int16_t)screen.y, 2);

    switch (side) {
    case 0:
    case 1:
        color = side == (uint16_t)view->side ? 2 : 12;
        break;
    case 2:
        color = 6;
        break;
    case 4:
        color = 12;
        break;
    default:
        return;
    }
    draw_cross_3bc60(color, screen.x, screen.y);
}

static void draw_ground_contacts(const tactical_projection *view, ef_addr32 player)
{
    int16_t row;
    for (row = 0; row < g_map_row_count; ++row) {
        ef_external_grid_node *location;
        uint32_t i;
        if (row == 0xff)
            continue;
        location = contact_external_cell(row);
        {
            volatile double range = view->range * g_tactical_range_to_world;
            int32_t dx = truncate_contact_double(
                *(double *)ef_guest_memory_ptr(player + 0x49u) -
                location->component_c * g_tactical_grid_to_world);
            if ((int32_t)abs_a28f2(dx) >= range ||
                (int32_t)abs_a28f2(truncate_contact_double(
                    *(double *)ef_guest_memory_ptr(player + 0x51u) -
                    location->component_a * g_tactical_grid_to_world)) >= range)
                continue;
        }

        for (i = 0; i < 10; ++i) {
            const int16_t *ids = (const int16_t *)((const uint8_t *)contact_external_cell(row) + 0x28u);
            if (ids[i] != 0)
                draw_ground_contact(view, lookup_scene_node(ids[i]));
        }
    }
}

static uint16_t tactical_contact_color(uint16_t side, const tactical_projection *view,
                                       const ef_world_grid_cell *row)
{
    uint8_t mode = row->detail_mode;
    if (side == 0 && view->side != 0) {
        switch (mode) {
        case 0: case 2: case 13: return 13;
        case 4: case 8: return 14;
        case 5: return 15;
        default: return 12;
        }
    }
    if (side == 1 && view->side == 1) {
        if (g_active_grid_index != 0xff &&
            row->adjacency_group == contact_cell(g_active_grid_index)->adjacency_group) {
            switch (mode) {
            case 1: return 6;
            case 2: return 13;
            case 11: return 12;
            default: return 2;
            }
        }
        if (mode == 4 || mode == 8)
            return 14;
        if (mode == 5)
            return 15;
        return 2;
    }
    return view->side == (int16_t)side ? 2 : 12;
}

static void append_contact_pixel(tactical_contact_pixel *list, int16_t *count,
                                 tactical_screen_position screen, uint16_t color)
{
    tactical_contact_pixel *pixel = &list[(*count)++];
    pixel->x = (int16_t)screen.x;
    pixel->y = (int16_t)screen.y;
    pixel->color = color;
}

static void draw_air_contact(const tactical_projection *view, tactical_contact_pixels *pixels,
                             int16_t source_row, ef_addr32 object)
{
    int16_t index;
    uint16_t side, heading;
    ef_world_grid_cell *cell;
    int32_t east, north;
    tactical_screen_position screen;
    ef_route_point heading_tip;
    uint32_t box_mode;

    if (object == 0 || (EF_U8(object + 0x24u) & 12) != 0)
        return;
    index = EF_S16(object + 0x28u);
    cell = contact_cell(index);
    side = (uint16_t)(cell->locator_packed >> 16);
    if (side != (uint16_t)view->side && cell->unknown_21 == 0 &&
        g_tactical_full_picture == 0)
        return;
    if (cell->reset_state == 1) {
        east = EF_S32(object) >> 8;
        north = EF_S32(object + 8u) >> 8;
        heading = EF_U16(object + 0xeu);
    } else {
        east = truncate_contact_double(cell->position_b * g_tactical_world_to_grid);
        north = truncate_contact_double(cell->position_a * g_tactical_world_to_grid);
        heading = (uint16_t)((uint32_t)truncate_contact_double(
            *(double *)((uint8_t *)cell + 0x81u) * g_tactical_contact_heading_scale) * 182u);
    }
    contact_screen_position(view, east, north, 0, &screen);
    if (g_tactical_highlight_unresolved == 1 && contact_cell(index)->reset_state != 1)
        fill_clipped_diamond_e2c40(13, (int16_t)screen.x, (int16_t)screen.y, 2);
    load_sincos_dc7bc((uint16_t)(heading - g_tactical_view_yaw));
    rotate_point_dc7e4(ef_guest_address(&heading_tip), 0, 6);
    box_mode = grid_row_state_allowed(index) ? 1 : 3;

    if (side == 2) {
        draw_marked_box_3bcc0(screen.x, screen.y, ef_guest_address(&heading_tip), 6, box_mode);
        append_contact_pixel(pixels->neutral, &pixels->neutral_count, screen, 7);
    } else if (side == 0 || side == 1 || side == 4) {
        int friendly = side != 4 && side == (uint16_t)view->side;
        uint16_t color = side == 4 ? 12 : tactical_contact_color(side, view, contact_cell(source_row));
        draw_marked_box_3bcc0(screen.x, screen.y, ef_guest_address(&heading_tip),
                             friendly ? 1 : 9, box_mode);
        if (friendly)
            append_contact_pixel(pixels->friendly, &pixels->friendly_count, screen, color);
        else
            append_contact_pixel(pixels->other, &pixels->other_count, screen, color);
    }
    if (g_tactical_full_picture != 0 && contact_cell(index)->detail_mode == 5) {
        ef_route_point *point = &pixels->highlighted[pixels->highlighted_count++];
        point->x = (int16_t)screen.x;
        point->y = (int16_t)screen.y;
    }
}

static void collect_air_contacts(const tactical_projection *view,
                                 tactical_contact_pixels *pixels, ef_addr32 player)
{
    int16_t row;
    for (row = 0; row < g_unit_count; ++row) {
        const ef_world_grid_cell *cell;
        uint32_t i;
        if (row == 0xff)
            continue;
        cell = contact_cell(row);
        {
            volatile double range = view->range * g_tactical_range_to_world;
            int32_t dx = truncate_contact_double(
                *(double *)ef_guest_memory_ptr(player + 0x49u) - cell->position_a);
            if ((int32_t)abs_a28f2(dx) >= range ||
                (int32_t)abs_a28f2(truncate_contact_double(
                    *(double *)ef_guest_memory_ptr(player + 0x51u) - cell->position_b)) >= range)
                continue;
        }
        for (i = 0; i < 6; ++i) {
            uint16_t slot = EF_U16(ef_guest_address(contact_cell(row)) + 0x50u + i * 2u);
            if (slot != 0xffu && (int32_t)slot != (int32_t)g_grid_secondary_selector >> 16)
                draw_air_contact(view, pixels, row, lookup_filtered_indexed_object((int16_t)slot));
        }
    }
}

static void plot_contact_pixels(const tactical_contact_pixel *pixels, int16_t count)
{
    int16_t i;
    for (i = 0; i < count; ++i)
        plot_byte_clipped((uint8_t)pixels[i].color, pixels[i].x, pixels[i].y);
}

static void draw_tactical_center(const tactical_projection *view)
{
    draw_tactical_range_line(15, view->x - 3, view->y, view->x + 3, view->y);
    draw_tactical_range_line(15, view->x, view->y - 5, view->x, view->y + 1);
}

static void draw_contact_labels(const tactical_projection *view, const map_display_box *box,
                                const tactical_contact_pixels *pixels, int awacs, int jstars,
                                int16_t widget)
{
    int32_t left = view->x - (box->width >> 1);
    int32_t top = view->y - (box->height >> 1);
    ef_addr32 awacs_label = ef_guest_address(g_tactical_awacs_label);
    ef_addr32 jstars_label = ef_guest_address(g_tactical_jstars_label);
    int16_t i;

    if (g_tactical_compact_display != 0) {
        draw_formatted_text_mode_48bb0(3, 1, (int16_t)(left + 6), (int16_t)(top + 9), awacs_label);
        draw_formatted_text_mode_48bb0(3, 1, (int16_t)(left + 6), (int16_t)(top + 15), jstars_label);
    }
    draw_formatted_text_mode_48bb0(awacs ? 2 : 12, 1, (int16_t)(left + 5),
                                 (int16_t)(top + 9), awacs_label);
    draw_formatted_text_mode_48bb0(jstars ? 2 : 12, 1, (int16_t)(left + 5),
                                 (int16_t)(top + 15), jstars_label);

    if (g_tactical_full_picture != 0) {
        for (i = 0; i < pixels->highlighted_count; ++i)
            plot_byte_clipped(6, pixels->highlighted[i].x, pixels->highlighted[i].y);
    }
    if (g_tactical_compact_display == 0) {
        draw_formatted_text_mode_48bb0(7, 1, (int16_t)(view->x + (box->width >> 1) - 30),
            (int16_t)(top + 9), ef_guest_address(g_tactical_contact_range_label),
            (int32_t)g_tactical_range_nm[g_tactical_range_index]);
        draw_tactical_center(view);
        label_box_5fc80(widget);
    }
}

/* 0x3a3a8: Draw the forward tactical display's route, ground and air picture. */
void draw_tactical_contact_display_3a3a8(int16_t widget)
{
    const map_display_box *box = &g_map_display_boxes[widget];
    tactical_projection view;
    tactical_contact_pixels pixels;
    int32_t half_width, half_height;
    ef_addr32 player;
    int awacs, jstars;

    view.x = box->x;
    view.y = box->y;
    view.width = box->width;
    view.height = box->height;
    view.range = g_tactical_range_nm[g_tactical_range_index];
    view.divisor = g_tactical_range_divisors[g_tactical_range_index];
    player = lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16));
    if (player == 0)
        return;

    g_renderer_texture_source = get_text_slot_cd7f0(box->background_slot);
    if (g_renderer_texture_source == 0)
        return;
    enter_scroll_mode_c39f0(g_renderer_texture_source, 0x100u, 0xc0u);
    if (g_contact_range_ring_ready == 0)
        build_ring_table_3a2d0();
    g_tactical_contact_style = box->overlays;
    g_renderer_texture_source = get_text_slot_cd7f0(8);
    if (g_renderer_texture_source == 0)
        return;

    half_width = view.width >> 1;
    half_height = view.height >> 1;
    latch_values_ce328(view.x - half_width, view.x + half_width,
                      view.y - half_height, view.y + half_height);
    store_four_dwords_17cf9c(view.x - half_width, view.x + half_width,
                             view.y - half_height, view.y + half_height);
    if (g_tactical_contact_style == 3)
        draw_widget_rect_49144(widget);
    if (g_tactical_compact_display != 0) {
        view.width = (int16_t)g_cockpit_map_scale;
        view.height = view.width;
        view.divisor = 200;
        view.range = 80;
    }
    draw_tactical_range_rings(g_contact_range_ring, view.x, view.y,
        g_tactical_contact_style == 3 ? 7 : 12, g_tactical_contact_style == 3, 0);

    view.side = (int16_t)(contact_cell(g_active_grid_index)->locator_packed >> 16);
    awacs = g_tactical_awacs_by_side[view.side];
    jstars = g_tactical_jstars_by_side[view.side];
    load_sincos_dc7bc(contact_rotation());
    g_spatial_label_mode = box->overlays;
    draw_contact_route(&view, player);
    if (g_tactical_show_ground_contacts != 0 && (jstars || g_tactical_full_picture != 0))
        draw_ground_contacts(&view, player);

    pixels.friendly_count = pixels.other_count = pixels.neutral_count = pixels.highlighted_count = 0;
    if (g_tactical_show_air_contacts != 0 &&
        (g_tactical_air_coverage_override != 0 || awacs || g_tactical_full_picture != 0))
        collect_air_contacts(&view, &pixels, player);
    plot_contact_pixels(pixels.friendly, pixels.friendly_count);
    plot_contact_pixels(pixels.other, pixels.other_count);
    plot_contact_pixels(pixels.neutral, pixels.neutral_count);

    if (g_tactical_contact_style == 3)
        draw_tactical_center(&view);
    else if (g_tactical_contact_style == 2)
        draw_contact_labels(&view, box, &pixels, awacs, jstars, widget);
    leave_scroll_mode_c39ac();
}
