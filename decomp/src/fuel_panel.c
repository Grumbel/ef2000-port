/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define FUEL_COLOUR_LOW 12u
#define FUEL_COLOUR_RESERVE 14u
#define FUEL_COLOUR_NORMAL 2u
#define FUEL_COLOUR_TEXT 7u
#define FUEL_VALUE_FORMAT 0x00181b2cu
#define DISTANCE_VALUE_FORMAT 0x00181b5cu
#define F64(a) (*(const double *)ef_guest_memory_ptr(a))

static double distance_to_fuel_panel_waypoint(int16_t unit, uint8_t waypoint)
{
    uint32_t point[2] = { 0u, 0u };
    int32_t distance;

    fetch_entry_pair_84e3c((ef_addr32)(uintptr_t)point, (uint32_t)(int32_t)unit, waypoint);
    distance = approx_length_b3988(point[0] - (uint32_t)g_player_x,
                                  point[1] - (uint32_t)g_player_y);
    return distance * F64(0x00181b7du) * F64(0x00181b85u);
}

static double estimate_fuel_needed(double distance)
{
    double speed = F64(0x001a3048u);

    if (speed < 1.0)
        return 0.0;
    return distance * F64(0x001a3068u) * F64(0x00181b8du) * F64(0x00181b95u) / speed;
}

static void draw_fuel_remaining_bar(int x, int y, int width, double fraction)
{
    double fuel = F64(0x001a30a0u);
    int end = (int32_t)truncate_9d72c(x + width * fraction);
    if (fuel < F64(0x00181b6du)) {
        fill_rect_ceccc(FUEL_COLOUR_LOW, x, y, end, y + 5);
        return;
    }
    if (fuel >= F64(0x00181b75u)) {
        fill_rect_ceccc(FUEL_COLOUR_NORMAL, x, y, end, y + 5);
        end = x + width * 2500 / 11000;
    }
    fill_rect_ceccc(FUEL_COLOUR_RESERVE, x, y, end, y + 5);
    fill_rect_ceccc(FUEL_COLOUR_LOW, x, y, x + width * 1000 / 11000, y + 5);
}

static void draw_fuel_needed_bar(int x, int y, int width, double needed)
{
    uint32_t colour;
    int end;

    if (needed > F64(0x00181b9du)) {
        colour = FUEL_COLOUR_LOW;
        end = x + width;
    } else {
        colour = needed > F64(0x001a30a0u) ? FUEL_COLOUR_RESERVE : FUEL_COLOUR_NORMAL;
        end = (int32_t)truncate_9d72c(x + width * needed * F64(0x00181b65u));
    }
    fill_rect_ceccc(colour, x, y, end, y + 5);
}

static ef_addr32 fuel_panel_grid_row(int16_t index)
{
    return g_world_grid_base + (uint32_t)((int32_t)index * 202);
}

static unsigned selected_waypoint_number(void)
{
    return EF_U8(fuel_panel_grid_row(EF_S16(0x0019bb5eu)) + 0x8eu) + 1u;
}

void draw_fuel_panel_21654(uint32_t panel_arg)
{
    static const int16_t bar_tops[] = { 29, 54, 79 };
    int16_t panel_index = (int16_t)panel_arg;
    ef_addr32 panel = 0x00127a98u + (uint32_t)((int32_t)panel_index * 10);
    int centre_x = EF_S16(panel);
    int centre_y = EF_S16(panel + 2u);
    int width = EF_S16(panel + 4u);
    int height = EF_S16(panel + 6u);
    int16_t slot = (int8_t)EF_U8(panel + 8u);
    volatile double fraction = F64(0x001a30a0u) * F64(0x00181b65u);
    int left = centre_x - (width >> 1);
    int right = centre_x + (width >> 1);
    int top = centre_y - (height >> 1);
    int bottom = centre_y + (height >> 1);
    int16_t label_x = (int16_t)(left + 12);
    int16_t value_x = (int16_t)(centre_x + 15);
    int16_t unit;
    ef_addr32 object, row;
    volatile double waypoint_distance, base_distance;
    double waypoint_fuel, base_fuel;
    int i;

    if (slot != -1) {
        uint32_t text = get_text_slot_cd7f0(slot);
        if (text == 0u)
            return;
        enter_scroll_mode_c39f0(text, 256u, 192u);
    }
    fill_rect_ceccc(3u, left, top, right, bottom);
    latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);

    draw_formatted_text_mode_48bb0(FUEL_COLOUR_TEXT, 1u, label_x, (int16_t)(top + 20), 0x0012f91eu);
    draw_formatted_text_mode_48bb0(FUEL_COLOUR_TEXT, 1u, value_x, (int16_t)(top + 20),
                                 FUEL_VALUE_FORMAT, F64(0x001a30a0u));
    for (i = 0; i < 3; ++i) {
        draw_tactical_rect_1f7d4(FUEL_COLOUR_TEXT, (int16_t)(left + 9),
                                (int16_t)(top + bar_tops[i]), (int16_t)(right - 39),
                                (int16_t)(top + bar_tops[i] + 7));
    }
    draw_fuel_remaining_bar(left + 10, top + 30, width - 50, fraction);

    unit = EF_S16(0x001f71cau);
    object = lookup_filtered_indexed_object(unit);
    row = fuel_panel_grid_row(EF_S16(object + 0x28u));
    waypoint_distance = distance_to_fuel_panel_waypoint(unit, EF_U8(row + 0x8eu));
    waypoint_fuel = estimate_fuel_needed(waypoint_distance);
    row = fuel_panel_grid_row(EF_S16(object + 0x28u));
    base_distance = distance_to_fuel_panel_waypoint(EF_S16(0x001f71cau), (uint8_t)(EF_U8(row + 0x8fu) - 1u));
    base_fuel = estimate_fuel_needed(base_distance);
    draw_fuel_needed_bar(left + 10, top + 55, width - 50, waypoint_fuel);
    draw_fuel_needed_bar(left + 10, top + 80, width - 50, base_fuel);

    if (EF_U8(panel + 9u) != 0u) {
        int16_t distance_x = (int16_t)(centre_x + 5);
        draw_formatted_text_mode_48bb0(FUEL_COLOUR_TEXT, 1u, label_x, (int16_t)(top + 45),
                                     0x0012f928u, selected_waypoint_number());
        draw_formatted_text_mode_48bb0(FUEL_COLOUR_TEXT, 1u, value_x, (int16_t)(top + 45),
                                     FUEL_VALUE_FORMAT, waypoint_fuel);
        draw_formatted_text_mode_48bb0(FUEL_COLOUR_TEXT, 1u, label_x, (int16_t)(top + 70), 0x0012f93cu);
        draw_formatted_text_mode_48bb0(FUEL_COLOUR_TEXT, 1u, value_x, (int16_t)(top + 70),
                                     FUEL_VALUE_FORMAT, base_fuel);
        draw_formatted_text_mode_48bb0(1u, 1u, label_x, (int16_t)(top + 95),
                                     0x0012f949u, selected_waypoint_number());
        draw_formatted_text_mode_48bb0(1u, 1u, distance_x, (int16_t)(top + 95),
                                     DISTANCE_VALUE_FORMAT, waypoint_distance);
        draw_formatted_text_mode_48bb0(1u, 1u, label_x, (int16_t)(top + 105), 0x0012f956u);
        draw_formatted_text_mode_48bb0(1u, 1u, distance_x, (int16_t)(top + 105),
                                     DISTANCE_VALUE_FORMAT, base_distance);
        label_box_5fc80((uint32_t)(int32_t)panel_index);
    }
}
