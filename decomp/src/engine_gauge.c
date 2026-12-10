/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The engine RPM dial of the cockpit engine display. */

#include "ef_abi.h"
#include "ef_mem.h"

/* The dial is an arc of 20 points on two ellipses, built by 0x1fd88 from
 * the radii at 0x1237fa (outer) and 0x1237fc (inner); each point is an
 * x, y word pair relative to the dial centre. */
#define DIAL_BUILT EF_U8(0x001237f8u)
#define OUTER_X(i) EF_S16(0x0019b030u + (uint32_t)((int32_t)(i) * 4))
#define OUTER_Y(i) EF_S16(0x0019b032u + (uint32_t)((int32_t)(i) * 4))
#define INNER_X(i) EF_S16(0x0019b080u + (uint32_t)((int32_t)(i) * 4))
#define INNER_Y(i) EF_S16(0x0019b082u + (uint32_t)((int32_t)(i) * 4))
#define SEGMENTS 20
#define LAST (SEGMENTS - 1)

/* The edge record forwarded by 0xcf78c: colour, then two points. */
#define EDGE 0x004208e4u

#define LABEL_ZERO 0x00181af0u    /* "0" */
#define LABEL_REHEAT 0x00181b1cu  /* "AB" */
#define FORMAT_VALUE 0x00181b20u  /* "%hd" */

#define COLOUR_LOW 12u
#define COLOUR_MID 2u
#define COLOUR_HIGH 14u
#define COLOUR_VALUE 7u
#define REHEAT_RPM 110
#define REHEAT_FILL 100

/* A quad as a render stream: colour, corner count and four corners. */
struct quad {
	uint16_t colour;
	uint16_t corners;
	int16_t xy[8];
};

static uint8_t segment_colour(int32_t i)
{
	if (i < 10)
		return COLOUR_LOW;
	if (i < 18)
		return COLOUR_MID;
	return COLOUR_HIGH;
}

/* A tick from 5/6 to 7/6 of the outer radius at point I. */
static void draw_tick(int32_t x, int32_t y, int32_t i, uint32_t colour)
{
	renderer_viewport_five_c8ccc((uint16_t)(OUTER_Y(i) * 5 / 6 + y), (uint16_t)(OUTER_X(i) * 5 / 6 + x),
	                             (uint16_t)(OUTER_Y(i) * 7 / 6 + y), (uint16_t)(OUTER_X(i) * 7 / 6 + x),
	                             (uint16_t)colour);
}

/* 0x2065c, 1185 bytes. Draw the RPM dial of one engine centred on X (BX),
 * Y (CX): RPM (AX, percent) lights the segments up to 90 percent of it
 * (green from the tenth, yellow from the eighteenth), with REHEAT (DL)
 * the whole dial is lit and the reading is 110. Unlit segments show only
 * their inner edge on a LARGE display (stack byte), which also gets the
 * end ticks and their "0" and "AB" labels. The reading is printed in a
 * box below the centre; readings ending in 9 are rounded up. */
void draw_engine_gauge_2065c(int16_t rpm, uint8_t reheat, int16_t x, int16_t y, uint8_t large)
{
	struct quad quad;
	char text[12];
	int16_t fill;
	int16_t i;
	uint8_t colour;
	int32_t width;

	if (DIAL_BUILT == 0u)
		build_circle_1fd88();
	quad.corners = 4;
	if (large != 0u) {
		draw_formatted_text_mode_48bb0(COLOUR_LOW, 1u, (int16_t)(OUTER_X(0) * 9 / 6 + x - 1),
		                               (int16_t)(OUTER_Y(0) * 9 / 6 + y), LABEL_ZERO);
		draw_tick(x, y, 0, COLOUR_LOW);
		draw_tick(x, y, LAST, COLOUR_HIGH);
	}

	fill = 0;
	if (rpm != 0) {
		if (reheat == 0u) {
			fill = (int16_t)(rpm * 18 / 20);
			if (rpm % 10 == 9)
				rpm++;
		} else {
			rpm = REHEAT_RPM;
			draw_formatted_text_mode_48bb0(COLOUR_HIGH, 1u, (int16_t)(OUTER_X(LAST) * 9 / 6 + x - 1),
			                               (int16_t)(OUTER_Y(LAST) * 9 / 6 + y), LABEL_REHEAT);
			fill = REHEAT_FILL;
		}
	}

	for (i = 0; i < SEGMENTS; i++) {
		colour = segment_colour(i);
		if (i == 0)
			continue;
		if (i * 100 / SEGMENTS <= fill) {
			quad.colour = colour;
			quad.xy[0] = (int16_t)(x + OUTER_X(i - 1));
			quad.xy[1] = (int16_t)(y + OUTER_Y(i - 1));
			quad.xy[2] = (int16_t)(x + OUTER_X(i));
			quad.xy[3] = (int16_t)(y + OUTER_Y(i));
			quad.xy[4] = (int16_t)(x + INNER_X(i));
			quad.xy[5] = (int16_t)(y + INNER_Y(i));
			quad.xy[6] = (int16_t)(x + INNER_X(i - 1));
			quad.xy[7] = (int16_t)(y + INNER_Y(i - 1));
			render_index_stream_c4d43((ef_addr32)(uintptr_t)&quad);
			EF_U16(EDGE) = colour;
			EF_U16(EDGE + 2u) = (uint16_t)(x + OUTER_X(i - 1));
			EF_U16(EDGE + 4u) = (uint16_t)(y + OUTER_Y(i - 1));
			EF_U16(EDGE + 6u) = (uint16_t)(x + OUTER_X(i));
			EF_U16(EDGE + 8u) = (uint16_t)(y + OUTER_Y(i));
			forward_record_cf78c();
		} else if (large != 0u) {
			renderer_viewport_five_c8ccc((uint16_t)(INNER_Y(i) + y), (uint16_t)(INNER_X(i) + x),
			                             (uint16_t)(INNER_Y(i - 1) + y), (uint16_t)(INNER_X(i - 1) + x),
			                             colour);
		}
	}

	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, FORMAT_VALUE, (int32_t)rpm);
	width = (int16_t)formatted_text_width_48c34(1u, (ef_addr32)(uintptr_t)text);
	draw_formatted_text_mode_48bb0(COLOUR_VALUE, 1u, (int16_t)(x - (width >> 1)), (int16_t)(y - 4),
	                               (ef_addr32)(uintptr_t)text);
	width = (int16_t)formatted_text_width_48c34(1u, (ef_addr32)(uintptr_t)text);
	draw_tactical_rect_1f7d4(COLOUR_VALUE, (int16_t)(x - ((int16_t)formatted_text_width_48c34(1u, (ef_addr32)(uintptr_t)text) >> 1) - 2),
	                         (int16_t)(y - 6), (int16_t)((width >> 1) + x + 1), (int16_t)(y + 2));
}

/* Fuel and rate share one pair of ellipse tables. The fill encodes the
 * reading on a percentage scale, with a different colour ramp per dial. */
#define EF_DOUBLE(a) (*(const double *)ef_guest_memory_ptr(a))
#define FUEL_OUTER_POINT(i, axis) EF_S16(0x0019afe0u + (uint32_t)(i) * 4u + (axis))
#define FUEL_INNER_POINT(i, axis) EF_S16(0x0019af90u + (uint32_t)(i) * 4u + (axis))

static void draw_fuel_gauge_label(int32_t x, int32_t y, uint16_t colour,
                                   ef_addr32 title, ef_addr32 format, double value)
{
    char text[24];
    ef_addr32 buffer = (ef_addr32)(uintptr_t)text;
    int32_t outer_x = FUEL_OUTER_POINT(0, 0u);
    int32_t outer_y = FUEL_OUTER_POINT(0, 2u);
    int16_t margin;
    int32_t width, right;

    draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)(outer_x * 9 / 6 + x - 1),
                                  (int16_t)(outer_y * 9 / 6 + y), LABEL_ZERO);
    renderer_viewport_five_c8ccc((uint16_t)(outer_y * 5 / 6 + y),
                                 (uint16_t)(outer_x * 5 / 6 + x),
                                 (uint16_t)(outer_y * 7 / 6 + y),
                                 (uint16_t)(outer_x * 7 / 6 + x), colour);

    margin = EF_S16(0x001237fau);
    draw_formatted_text_mode_48bb0(COLOUR_VALUE, 1u, (int16_t)(x - margin),
                                  (int16_t)(y - margin), title);
    format_ui_status_float(buffer, format, value);
    width = (int16_t)formatted_text_width_48c34(1u, buffer);
    draw_formatted_text_mode_48bb0(COLOUR_VALUE, 1u, (int16_t)(x - (width >> 1)),
                                  (int16_t)(y - 2), buffer);
    width = (int16_t)formatted_text_width_48c34(1u, buffer);
    right = (width >> 1) + x + 1;
    width = (int16_t)formatted_text_width_48c34(1u, buffer);
    draw_tactical_rect_1f7d4(COLOUR_VALUE, (int16_t)(x - (width >> 1) - 2),
                           (int16_t)(y - 4), (int16_t)right, (int16_t)(y + 4));
}

static uint16_t fuel_segment_colour(int percentage, int rate)
{
    if (rate)
        return percentage < 40 ? 2u : percentage < 70 ? 14u : 12u;
    return percentage < 10 ? 12u : percentage < 27 ? 14u : 2u;
}

static void draw_fuel_segments(int32_t x, int32_t y, int16_t fill, int large, int rate)
{
    struct quad quad;
    int i;

    quad.corners = 4;
    for (i = 1; i < SEGMENTS; ++i) {
        int percentage = i * 100 / SEGMENTS;
        uint16_t colour = fuel_segment_colour(percentage, rate);

        if (percentage <= fill) {
            quad.colour = colour;
            quad.xy[0] = (int16_t)(x + FUEL_OUTER_POINT(i - 1, 0u));
            quad.xy[1] = (int16_t)(y + FUEL_OUTER_POINT(i - 1, 2u));
            quad.xy[2] = (int16_t)(x + FUEL_OUTER_POINT(i, 0u));
            quad.xy[3] = (int16_t)(y + FUEL_OUTER_POINT(i, 2u));
            quad.xy[4] = (int16_t)(x + FUEL_INNER_POINT(i, 0u));
            quad.xy[5] = (int16_t)(y + FUEL_INNER_POINT(i, 2u));
            quad.xy[6] = (int16_t)(x + FUEL_INNER_POINT(i - 1, 0u));
            quad.xy[7] = (int16_t)(y + FUEL_INNER_POINT(i - 1, 2u));
            render_index_stream_c4d43((ef_addr32)(uintptr_t)&quad);
            EF_U16(EDGE) = colour;
            EF_S16(EDGE + 2u) = quad.xy[0];
            EF_S16(EDGE + 4u) = quad.xy[1];
            EF_S16(EDGE + 6u) = quad.xy[2];
            EF_S16(EDGE + 8u) = quad.xy[3];
            forward_record_cf78c();
        } else if (large) {
            renderer_viewport_five_c8ccc((uint16_t)(y + FUEL_INNER_POINT(i, 2u)),
                                         (uint16_t)(x + FUEL_INNER_POINT(i, 0u)),
                                         (uint16_t)(y + FUEL_INNER_POINT(i - 1, 2u)),
                                         (uint16_t)(x + FUEL_INNER_POINT(i - 1, 0u)),
                                         colour);
        }
    }
}

void draw_fuel_gauges_1ff0c(uint32_t large_arg, uint32_t x_arg, uint32_t y_arg)
{
    double fuel = EF_DOUBLE(0x001a30a0u);
    double rate = EF_DOUBLE(0x001a3068u);
    double factor = EF_DOUBLE(0x00181b01u);
    int16_t fuel_fill = (int16_t)(int32_t)truncate_9d72c(
        fuel * factor * EF_DOUBLE(0x00181b09u));
    int16_t rate_fill = (int16_t)(int32_t)truncate_9d72c(
        factor * rate * EF_DOUBLE(0x00181b11u));
    int large = (uint8_t)large_arg != 0u;
    int16_t x = (int16_t)x_arg;
    int16_t y = (int16_t)y_arg;

    if (EF_U8(0x001237feu) == 0u)
        build_circle_1fe4c();
    if (large)
        draw_fuel_gauge_label(x, y, 12u, 0x0012e005u, 0x00181af4u, fuel);
    draw_fuel_segments(x, y, fuel_fill, large, 0);

    x = (int16_t)(x + 50);
    if (large)
        draw_fuel_gauge_label(x, y, 2u, 0x0012f964u, 0x00181afcu, rate);
    draw_fuel_segments(x, y, rate_fill, large, 1);
}
