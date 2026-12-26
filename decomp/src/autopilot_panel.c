/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_autopilot.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define AUTOPILOT_TITLE EF_LOCALIZED(0x0012f8e1u)
#define WAYPOINT_TITLE EF_LOCALIZED(0x0012f8ebu)
#define HEADING_TITLE EF_LOCALIZED(0x0012f8f4u)
#define TRACKING_TITLE EF_LOCALIZED(0x0012f8fcu)
#define THROTTLE_TITLE EF_LOCALIZED(0x0012f905u)
#define HEIGHT_TITLE EF_LOCALIZED(0x0012f90eu)
#define AIRSPEED_TITLE EF_LOCALIZED(0x0012f915u)
#define FEET_PER_METRE 3.280839895013123
#define KNOTS_PER_METRE_PER_SECOND 1.941747572815534

static void autopilot_panel_text(uint32_t colour, int x, int y, ef_addr32 title)
{
    draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)x, (int16_t)y, title);
}

static void autopilot_panel_divider(int x, int top)
{
    g_line_request.color = 7u;
    g_line_request.x0 = (int16_t)x;
    g_line_request.y0 = (int16_t)(top + 31);
    g_line_request.x1 = (int16_t)x;
    g_line_request.y1 = (int16_t)(top + 39);
    draw_current_line();
}

static void autopilot_panel_height(int left, int top, double value)
{
    unsigned colour = g_autopilot_adjust_axis == AXIS_HEIGHT ? 2u : 1u;
    autopilot_panel_text(colour, left + 15, top + 65, HEIGHT_TITLE);
    draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)(left + 50),
                                 (int16_t)(top + 65), 0x00181b2cu,
                                 -value * FEET_PER_METRE);
}

static void autopilot_panel_speed(int left, int row, uint32_t colour, double value)
{
    autopilot_panel_text(colour, left + 15, row, AIRSPEED_TITLE);
    draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)(left + 50), (int16_t)row,
                                 0x00181b2cu, value * KNOTS_PER_METRE_PER_SECOND);
}

/* 0x20b10, 2881 bytes. The autopilot page: tabs for the four modes and the
 * values of the current one, the adjusted value highlighted. */
void draw_autopilot_panel_20b10(uint32_t panel_arg)
{
    int16_t panel_index = (int16_t)panel_arg;
    ef_addr32 panel = 0x00127a98u + (uint32_t)((int32_t)panel_index * 10);
    int centre_x = EF_S16(panel);
    int centre_y = EF_S16(panel + 2u);
    int width = EF_S16(panel + 4u);
    int height = EF_S16(panel + 6u);
    int16_t slot = (int8_t)EF_U8(panel + 8u);
    int left = centre_x - (width >> 1);
    int right = centre_x + (width >> 1);
    int top = centre_y - (height >> 1);
    int bottom = centre_y + (height >> 1);
    int heading_column = centre_x - (width >> 2);
    int throttle_column = centre_x + (width >> 2);
    int labels;
    uint32_t colour;

    if (slot != -1) {
        uint32_t text = get_texture_slot(slot);
        if (text == 0u)
            return;
        enter_scroll_mode_c39f0(text, 256u, 192u);
    }

    fill_rect_ceccc(3u, left, top, right, bottom);
    latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    autopilot_panel_text(7u, centre_x - 17, top + 19, AUTOPILOT_TITLE);
    draw_tactical_rect_1f7d4(7, (int16_t)(left + 3), (int16_t)(top + 30),
                           (int16_t)(right - 3), (int16_t)(top + 40));
    autopilot_panel_divider(heading_column + 2, top);
    autopilot_panel_divider(centre_x, top);
    autopilot_panel_divider(throttle_column - 2, top);

    labels = EF_U8(panel + 9u) != 0u;
    if (labels) {
        autopilot_panel_text(7u, left + 7, top + 33, WAYPOINT_TITLE);
        autopilot_panel_text(7u, heading_column + 7, top + 33, HEADING_TITLE);
        autopilot_panel_text(7u, centre_x + 4, top + 33, TRACKING_TITLE);
        autopilot_panel_text(7u, throttle_column + 2, top + 33, THROTTLE_TITLE);
    } else {
        draw_tactical_rect_1f7d4(7, (int16_t)(left + 2), (int16_t)(top + 29),
                               (int16_t)(right - 2), (int16_t)(top + 41));
        autopilot_panel_divider(heading_column + 3, top);
        autopilot_panel_divider(centre_x + 1, top);
        autopilot_panel_divider(throttle_column - 3, top);
    }

    switch (g_autopilot_mode) {
    case AUTOPILOT_WAYPOINT: {
        fill_rect_ceccc(2u, left + 4, top + 31, heading_column + 1, top + 39);
        if (labels) {
            autopilot_panel_text(3u, left + 5, top + 33, WAYPOINT_TITLE);
            draw_formatted_text_mode_48bb0(7u, 1u, (int16_t)(centre_x + 49),
                                         (int16_t)(top + 52), 0x00181b24u,
                                         (unsigned)(uint16_t)g_info_heading / 182u);
        }
        autopilot_panel_text(7u, centre_x + 7, top + 52, HEADING_TITLE);
        colour = g_autopilot_adjust_axis == AXIS_WAYPOINT ? 2u : 1u;
        autopilot_panel_text(colour, left + 15, top + 52, WAYPOINT_TITLE);
        draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)(left + 50),
                                     (int16_t)(top + 52), 0x00181b28u,
                                     (unsigned)EF_FLIGHT_GROUP(g_active_group)->waypoint + 1u);
        autopilot_panel_height(left, top, g_autopilot_waypoint_height);
        colour = g_autopilot_adjust_axis == AXIS_SPEED ? 2u : 1u;
        autopilot_panel_speed(left, top + 78, colour, g_autopilot_waypoint_speed);
        break;
    }
    case AUTOPILOT_HEADING: {
        volatile double degrees;
        fill_rect_ceccc(2u, heading_column + 3, top + 31, centre_x - 1, top + 39);
        if (labels)
            autopilot_panel_text(3u, heading_column + 7, top + 33, HEADING_TITLE);
        degrees = AUTOPILOT_HEADING_DEGREES;
        if (degrees < 0.0)
            degrees += 360.0;
        colour = g_autopilot_adjust_axis == AXIS_HEADING ? 2u : 1u;
        autopilot_panel_text(colour, left + 15, top + 52, HEADING_TITLE);
        draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)(left + 50),
                                     (int16_t)(top + 52), 0x00181b2cu, degrees);
        autopilot_panel_height(left, top, g_autopilot_selected_height);
        colour = g_autopilot_adjust_axis == AXIS_SPEED ? 2u : 1u;
        autopilot_panel_speed(left, top + 78, colour, g_autopilot_heading_speed);
        break;
    }
    case AUTOPILOT_TRACKING: {
        ef_addr32 watched = lookup_filtered_indexed_object(g_watched_unit);
        lookup_filtered_indexed_object(EF_UNIT(watched)->target);
        fill_rect_ceccc(2u, centre_x + 1, top + 31, throttle_column - 3, top + 39);
        if (labels)
            autopilot_panel_text(3u, centre_x + 4, top + 33, TRACKING_TITLE);
        autopilot_panel_speed(left, top + 52, 2u, g_autopilot_tracking_speed);
        break;
    }
    case AUTOPILOT_THROTTLE:
        fill_rect_ceccc(2u, throttle_column - 1, top + 31, right - 4, top + 39);
        if (labels)
            autopilot_panel_text(3u, throttle_column + 2, top + 33, THROTTLE_TITLE);
        autopilot_panel_speed(left, top + 52, 2u, g_autopilot_throttle_speed);
        break;
    }

    if (EF_U8(panel + 9u) != 0u)
        label_box_5fc80((uint32_t)(int32_t)panel_index);
}
