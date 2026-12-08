/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Symmetric double-step line drawing into the screen buffer. */

#include "ef_abi.h"
#include "ef_mem.h"

#define SCREEN EF_U32(0x0015b754u)            /* screen buffer base */
#define ROW_OFFSET(y) EF_U32(0x00163200u + (uint32_t)(y) * 4u)
#define ROW_STEP 0x001631f4u                  /* dword, bytes per screen row */
#define LINE_MAJOR 0x004208d0u                /* dword, major-axis length */
#define LINE_MINOR 0x004208d4u                /* dword, minor-axis length */
#define MINOR_STEP 0x004208d8u                /* dword, byte step along the minor axis */
#define LINE_SIGN_X 0x004208dcu               /* dword, +1/-1 */
#define LINE_SIGN_Y 0x004208e0u               /* dword, +1/-1 */

#define PLOT(p) (EF_U8(p) = color)

/* Plot a line of LENGTH major steps (MAJOR bytes each) with D minor steps
 * (MINOR bytes each) from both end pixels TOP and BOTTOM at once. Both ends
 * advance towards each other two major steps at a time; the error term
 * selects one of three two-pixel patterns per step, and up to three
 * leftover pixels finish the line. */
static void draw_pixels_both_ends(ef_addr32 top, ef_addr32 bottom, int32_t length, int32_t d,
                                  uint32_t major, uint32_t minor, uint8_t color)
{
    int32_t straight_step = 4 * d - 2 * length;
    int32_t pairs;
    int32_t rest;
    int32_t err;
    int32_t i;

    pairs = (length - 1) / 4;
    rest = (length - 1) & 3;
    PLOT(top);
    PLOT(bottom);
    if (straight_step < 0) {
        /* Mostly straight: at most one minor step per two pixels. */
        int32_t limit = 2 * d;

        err = 4 * d - length;
        for (i = 0;; ++i) {
            top += major;
            if (i >= pairs)
                break;
            bottom -= major;
            if (err < 0) {
                PLOT(top);
                top += major;
                PLOT(top);
                PLOT(bottom);
                bottom -= major;
                PLOT(bottom);
                err += 4 * d;
            } else if (err < limit) {
                PLOT(top);
                top += major + minor;
                PLOT(top);
                PLOT(bottom);
                bottom -= major + minor;
                PLOT(bottom);
                err += straight_step;
            } else {
                PLOT(top + minor);
                top += minor + major;
                bottom -= minor;
                PLOT(top);
                PLOT(bottom);
                bottom -= major;
                PLOT(bottom);
                err += straight_step;
            }
        }
        if (rest != 0) {
            if (err < 0) {
                PLOT(top);
                if (rest > 1)
                    PLOT(top + major);
                if (rest > 2)
                    PLOT(bottom - major);
            } else if (err < limit) {
                PLOT(top);
                if (rest > 1)
                    PLOT(top + major + minor);
                if (rest > 2)
                    PLOT(bottom - major);
            } else {
                PLOT(top + minor);
                if (rest > 1)
                    PLOT(top + minor + major);
                if (rest > 2)
                    PLOT(bottom - major - minor);
            }
        }
    } else {
        /* Mostly diagonal: at least one minor step per two pixels. */
        int32_t limit = 2 * (d - length);
        int32_t diagonal_step = 4 * (d - length);
        ef_addr32 first;

        err = diagonal_step + length;
        for (i = 0;; ++i) {
            top += major;
            first = top;
            top += minor;
            if (i >= pairs)
                break;
            bottom -= major;
            if (err > 0) {
                PLOT(top);
                top += major + minor;
                PLOT(top);
                PLOT(bottom - minor);
                bottom -= minor + major + minor;
                PLOT(bottom);
                err += diagonal_step;
            } else if (err < limit) {
                PLOT(first);
                top += major;
                PLOT(top);
                PLOT(bottom);
                bottom -= major + minor;
                PLOT(bottom);
                err += straight_step;
            } else {
                PLOT(top);
                top += major;
                PLOT(top);
                PLOT(bottom - minor);
                bottom -= minor + major;
                PLOT(bottom);
                err += straight_step;
            }
        }
        if (rest != 0) {
            if (err > 0) {
                PLOT(top);
                if (rest > 1)
                    PLOT(top + major + minor);
                if (rest > 2)
                    PLOT(bottom - major - minor);
            } else if (err < limit) {
                PLOT(first);
                if (rest > 1)
                    PLOT(top + major);
                if (rest > 2)
                    PLOT(bottom - major);
            } else {
                PLOT(top);
                if (rest > 1)
                    PLOT(top + major);
                if (rest > 2)
                    PLOT(err > limit ? bottom - major - minor : bottom - major);
            }
        }
    }
}

/* 0xcf050, 850 bytes. Draw the line from (X0, Y0) to (X1, Y1) in COLOR,
 * with the major/minor lengths prepared by the caller (0xcf3a4) for a
 * steep line: the major step is one row, the minor step 0x4208d8. A zero
 * major length plots only the upper end. */
void draw_line_double_step_cf050(int32_t y0, int32_t x0, int32_t y1, int32_t x1, uint8_t color)
{
    uint32_t major = EF_U32(ROW_STEP);
    uint32_t minor = EF_U32(MINOR_STEP);
    ef_addr32 top;
    ef_addr32 bottom;

    if (y0 > y1) {
        top = ROW_OFFSET(y1) + (uint32_t)x1 + SCREEN;
        bottom = ROW_OFFSET(y0) + (uint32_t)x0 + SCREEN;
    } else {
        top = ROW_OFFSET(y0) + (uint32_t)x0 + SCREEN;
        bottom = ROW_OFFSET(y1) + (uint32_t)x1 + SCREEN;
    }
    if (EF_S32(LINE_MAJOR) == 0)
        PLOT(top);
    else
        draw_pixels_both_ends(top, bottom, EF_S32(LINE_MAJOR), EF_S32(LINE_MINOR), major, minor, color);
    EF_U32(MINOR_STEP) = minor;
    EF_U32(ROW_STEP) = major;
}

/* 0xcf3a4, 993 bytes. Draw the line from (X0, Y0) to (X1, Y1) in COLOR.
 * Store the axis lengths |X1 - X0| and |Y1 - Y0| at 0x4208d0/0x4208d4,
 * their signs at 0x4208dc/0x4208e0 and the diagonal direction (+1 when the
 * signs agree, else -1) at 0x4208d8. Steep lines go through 0xcf050 with
 * the axes swapped; the rest are drawn here with a major step of one byte
 * and a minor step of a row times the direction. */
void draw_line_cf3a4(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color)
{
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t direction;
    ef_addr32 left;
    ef_addr32 right;

    EF_S32(LINE_MAJOR) = (int32_t)abs_a28f2(dx);
    EF_S32(LINE_MINOR) = (int32_t)abs_a28f2(dy);
    EF_S32(LINE_SIGN_X) = dx >= 0 ? 1 : -1;
    EF_S32(LINE_SIGN_Y) = dy >= 0 ? 1 : -1;
    direction = EF_S32(LINE_SIGN_X) == EF_S32(LINE_SIGN_Y) ? 1 : -1;
    EF_S32(MINOR_STEP) = direction;
    if (EF_S32(LINE_MINOR) > EF_S32(LINE_MAJOR)) {
        int32_t length = EF_S32(LINE_MINOR);

        EF_S32(LINE_MINOR) = EF_S32(LINE_MAJOR);
        EF_S32(LINE_MAJOR) = length;
        draw_line_double_step_cf050(y0, x0, y1, x1, color);
        return;
    }
    if (x0 > x1) {
        left = ROW_OFFSET(y1) + (uint32_t)x1 + SCREEN;
        right = ROW_OFFSET(y0) + (uint32_t)x0 + SCREEN;
    } else {
        left = ROW_OFFSET(y0) + (uint32_t)x0 + SCREEN;
        right = ROW_OFFSET(y1) + (uint32_t)x1 + SCREEN;
    }
    if (EF_S32(LINE_MAJOR) == 0) {
        PLOT(left);
        return;
    }
    EF_U32(MINOR_STEP) = (uint32_t)(direction * EF_S32(ROW_STEP));
    draw_pixels_both_ends(left, right, EF_S32(LINE_MAJOR), EF_S32(LINE_MINOR),
                          1u, EF_U32(MINOR_STEP), color);
}
