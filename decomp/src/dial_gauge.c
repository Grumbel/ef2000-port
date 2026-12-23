/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Drawing the dial gauge set up at 0x125ac4 into its text-slot block. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define FAN_TABLE 0x001a1510u  /* nine (x, y) word pairs */

/* Polygon stream for 0xc4d43: colour, corner count, corners. */
struct dial_polygon {
    uint16_t color;
    uint16_t count;
    int16_t xy[8];
};

static void set_corner(struct dial_polygon *poly, int i, const int16_t *point)
{
    poly->xy[2 * i] = point[0];
    poly->xy[2 * i + 1] = point[1];
}

/* 0x387e0, 1030 bytes. Draw the dial for the pitch-like ANGLE (folded so
 * that values above 0x4000 count down from 0xffff and flip the dial with
 * SIGN = -1) and the rotation angle ROTATION (0xdc7bc). Shape 0 is a fan of
 * eight triangles through the nine table points, their y scaled by the
 * folded angle, closed by a quad; shape 1 is a bar. The points are rotated
 * (0xdc7e4) and moved to the centre. The square around the centre is
 * cleared in one colour and the shape drawn in the other; a flipped dial
 * swaps them. */
void draw_dial_387e0(uint16_t angle, uint16_t rotation)
{
    int16_t points[11][2];
    int32_t folded;
    int16_t sign;
    int16_t radius;
    int16_t n;
    int16_t i;
    uint16_t fg;
    uint8_t bg;
    ef_addr32 block;
    struct dial_polygon poly;

    if (g_dial_texture_slot == -1)
        return;
    folded = (int32_t)angle;
    sign = folded > 0x4000 ? -1 : 1;
    if (folded > 0x4000)
        folded = -(0xffff - folded);
    for (i = 0; i < 11; ++i)
        points[i][0] = points[i][1] = 0;
    load_sincos_dc7bc(rotation);
    if (g_dial_shape == 0u) {
        for (n = 0; n < 9; ++n)
            rotate_point_dc7e4(ef_guest_address(points[n]),
                               (int16_t)(sign * (int16_t)EF_U16(FAN_TABLE + (uint32_t)n * 4u)),
                               (int16_t)((int16_t)EF_U16(FAN_TABLE + 2u + (uint32_t)n * 4u) * folded / 0x4000));
    } else if (g_dial_shape == 1u) {
        int16_t r = g_dial_radius;
        int16_t y = (int16_t)(-r * folded / 0x4000);
        int16_t x = (int16_t)(sign * -r);

        rotate_point_dc7e4(ef_guest_address(points[0]), x, y);
        rotate_point_dc7e4(ef_guest_address(points[1]), (int16_t)-x, y);
        n = 2;
    } else {
        n = 0;
    }
    radius = (int16_t)((uint16_t)g_dial_radius * sign);
    rotate_point_dc7e4(ef_guest_address(points[n]), radius, radius);
    rotate_point_dc7e4(ef_guest_address(points[n + 1]), (int16_t)(-(uint16_t)g_dial_radius * sign), radius);
    for (i = 0; i < 11; ++i) {
        points[i][0] += g_dial_x;
        points[i][1] += g_dial_y;
    }

    block = get_texture_slot((int16_t)g_dial_texture_slot);
    if (block == 0u)
        return;
    enter_scroll_mode_c39f0(block, 0x100, 0xc0);
    fg = sign == 1 ? g_dial_foreground : g_dial_background;
    bg = sign == 1 ? g_dial_background : g_dial_foreground;
    {
        int32_t x = g_dial_x;
        int32_t y = g_dial_y;
        int32_t r = g_dial_radius;

        store_four_dwords_17cf9c((uint32_t)(x - r), (uint32_t)(x + r), (uint32_t)(y - r), (uint32_t)(y + r));
        latch_values_ce328((uint32_t)(x - r), (uint32_t)(x + r), (uint32_t)(y - r), (uint32_t)(y + r));
        fill_rect_clipped_cec00(bg, x - r, y - r, x + r, y + r);
    }
    poly.color = fg;
    if (g_dial_shape == 0u) {
        int16_t centre[2];

        poly.count = 3;
        for (i = 0; i < 8; ++i) {
            centre[0] = g_dial_x;
            centre[1] = g_dial_y;
            set_corner(&poly, 0, points[i]);
            set_corner(&poly, 1, points[i + 1]);
            set_corner(&poly, 2, centre);
            render_index_stream_c4d43(ef_guest_address(&poly));
        }
        poly.count = 4;
        set_corner(&poly, 0, points[0]);
        set_corner(&poly, 1, points[8]);
        set_corner(&poly, 2, points[9]);
        set_corner(&poly, 3, points[10]);
        render_index_stream_c4d43(ef_guest_address(&poly));
    } else if (g_dial_shape == 1u) {
        poly.count = 4;
        for (i = 0; i < 4; ++i)
            set_corner(&poly, i, points[i]);
        render_index_stream_c4d43(ef_guest_address(&poly));
    }
    leave_scroll_mode_c39ac();
}

/* 0x38750, 144 bytes. Set the dial's place, radius, two colours, texture
 * slot and shape and scale the 18 points of its fan. A slot without a
 * texture leaves no dial. */
void set_up_dial(uint16_t a, uint16_t b, uint16_t scale, uint8_t d, uint8_t stack_e, uint8_t stack_f, uint8_t stack_g)
{
    int16_t i;

    if (get_texture_slot((int32_t)(int8_t)stack_f) == 0) {
        g_dial_texture_slot = 0xff;
        return;
    }
    g_dial_x = a;
    g_dial_y = b;
    g_dial_background = d;
    g_dial_texture_slot = stack_f;
    g_dial_radius = scale;
    g_dial_foreground = stack_e;
    g_dial_shape = stack_g;
    for (i = 0; i < 0x12; i++) {
        int32_t base = (int16_t)EF_U16(0x00125aa2u + (uint32_t)((int32_t)i * 2));

        EF_U16(0x001a1510u + (uint32_t)((int32_t)i * 2)) = (uint16_t)(base * (int32_t)(int16_t)scale / 100);
    }
}
