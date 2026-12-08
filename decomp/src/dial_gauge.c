/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Drawing the dial gauge set up at 0x125ac4 into its text-slot block. */

#include "ef_abi.h"
#include "ef_mem.h"

#define DIAL_X 0x00125ac6u     /* int16 centre */
#define DIAL_Y 0x00125ac8u     /* int16 centre */
#define DIAL_R 0x00125acau     /* int16 radius */
#define DIAL_FG 0x00125accu    /* byte colour */
#define DIAL_BG 0x00125acdu    /* byte colour */
#define DIAL_SHAPE 0x00125aceu /* byte: 0 fan, 1 bar, else background only */
#define DIAL_SLOT 0x00125acfu  /* int8 text slot, -1 = none */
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

    if ((int8_t)EF_U8(DIAL_SLOT) == -1)
        return;
    folded = (int32_t)angle;
    sign = folded > 0x4000 ? -1 : 1;
    if (folded > 0x4000)
        folded = -(0xffff - folded);
    for (i = 0; i < 11; ++i)
        points[i][0] = points[i][1] = 0;
    load_sincos_dc7bc(rotation);
    if (EF_U8(DIAL_SHAPE) == 0u) {
        for (n = 0; n < 9; ++n)
            rotate_point_dc7e4((ef_addr32)(uintptr_t)points[n],
                               (int16_t)(sign * (int16_t)EF_U16(FAN_TABLE + (uint32_t)n * 4u)),
                               (int16_t)((int16_t)EF_U16(FAN_TABLE + 2u + (uint32_t)n * 4u) * folded / 0x4000));
    } else if (EF_U8(DIAL_SHAPE) == 1u) {
        int16_t r = (int16_t)EF_U16(DIAL_R);
        int16_t y = (int16_t)(-r * folded / 0x4000);
        int16_t x = (int16_t)(sign * -r);

        rotate_point_dc7e4((ef_addr32)(uintptr_t)points[0], x, y);
        rotate_point_dc7e4((ef_addr32)(uintptr_t)points[1], (int16_t)-x, y);
        n = 2;
    } else {
        n = 0;
    }
    radius = (int16_t)(EF_U16(DIAL_R) * sign);
    rotate_point_dc7e4((ef_addr32)(uintptr_t)points[n], radius, radius);
    rotate_point_dc7e4((ef_addr32)(uintptr_t)points[n + 1], (int16_t)(-EF_U16(DIAL_R) * sign), radius);
    for (i = 0; i < 11; ++i) {
        points[i][0] += (int16_t)EF_U16(DIAL_X);
        points[i][1] += (int16_t)EF_U16(DIAL_Y);
    }

    block = get_text_slot_cd7f0((int16_t)(int8_t)EF_U8(DIAL_SLOT));
    if (block == 0u)
        return;
    enter_scroll_mode_c39f0(block, 0x100, 0xc0);
    fg = sign == 1 ? EF_U8(DIAL_FG) : EF_U8(DIAL_BG);
    bg = sign == 1 ? EF_U8(DIAL_BG) : EF_U8(DIAL_FG);
    {
        int32_t x = (int16_t)EF_U16(DIAL_X);
        int32_t y = (int16_t)EF_U16(DIAL_Y);
        int32_t r = (int16_t)EF_U16(DIAL_R);

        store_four_dwords_17cf9c((uint32_t)(x - r), (uint32_t)(x + r), (uint32_t)(y - r), (uint32_t)(y + r));
        latch_values_ce328((uint32_t)(x - r), (uint32_t)(x + r), (uint32_t)(y - r), (uint32_t)(y + r));
        fill_rect_clipped_cec00(bg, x - r, y - r, x + r, y + r);
    }
    poly.color = fg;
    if (EF_U8(DIAL_SHAPE) == 0u) {
        int16_t centre[2];

        poly.count = 3;
        for (i = 0; i < 8; ++i) {
            centre[0] = (int16_t)EF_U16(DIAL_X);
            centre[1] = (int16_t)EF_U16(DIAL_Y);
            set_corner(&poly, 0, points[i]);
            set_corner(&poly, 1, points[i + 1]);
            set_corner(&poly, 2, centre);
            render_index_stream_c4d43((ef_addr32)(uintptr_t)&poly);
        }
        poly.count = 4;
        set_corner(&poly, 0, points[0]);
        set_corner(&poly, 1, points[8]);
        set_corner(&poly, 2, points[9]);
        set_corner(&poly, 3, points[10]);
        render_index_stream_c4d43((ef_addr32)(uintptr_t)&poly);
    } else if (EF_U8(DIAL_SHAPE) == 1u) {
        poly.count = 4;
        for (i = 0; i < 4; ++i)
            set_corner(&poly, i, points[i]);
        render_index_stream_c4d43((ef_addr32)(uintptr_t)&poly);
    }
    leave_scroll_mode_c39ac();
}
