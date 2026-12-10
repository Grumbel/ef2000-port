/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct {
    int16_t x;
    int16_t y;
} ef_clip_line_point;

/* Interpolate from the farther endpoint. On a tie use the endpoint
 * opposite the one being clipped, preserving integer rounding. */
static int16_t edge_crossing(int16_t lo, int16_t hi, int16_t lo_other,
                             int16_t hi_other, int16_t edge,
                             int increasing, int clip_low)
{
    int16_t from_lo = (int16_t)(edge - lo);
    int16_t from_hi = (int16_t)(hi - edge);
    int16_t span = (int16_t)(hi - lo);
    int16_t rise;
    int direction;

    if (increasing) {
        rise = (int16_t)(hi_other - lo_other);
        direction = 1;
    } else {
        rise = (int16_t)(lo_other - hi_other);
        direction = -1;
    }

    if (clip_low ? from_lo > from_hi : from_lo >= from_hi)
        return (int16_t)(lo_other + direction * (from_lo * (int32_t)rise / span));

    return (int16_t)(hi_other - direction * (from_hi * (int32_t)rise / span));
}

uint8_t clip_line_to_viewport(ef_addr32 endpoints)
{
    ef_clip_line_point *points = ef_guest_memory_ptr(endpoints);
    int x_increases = points[0].x < points[1].x;
    int y_increases = points[0].y < points[1].y;
    ef_clip_line_point *left = points + !x_increases;
    ef_clip_line_point *right = points + x_increases;
    ef_clip_line_point *top = points + !y_increases;
    ef_clip_line_point *bottom = points + y_increases;
    int same_direction = x_increases == y_increases;
    int16_t x_min = (int16_t)g_view_clip_left;
    int16_t x_max = (int16_t)g_view_clip_right;
    int16_t y_min = (int16_t)g_view_clip_top;
    int16_t y_max = (int16_t)g_view_clip_bottom;

    if (left->x > x_max || right->x < x_min ||
        top->y > y_max || bottom->y < y_min)
        return 1;

    if (left->x < x_min) {
        left->y = edge_crossing(left->x, right->x, left->y, right->y,
                                x_min, same_direction, 1);
        left->x = x_min;
        if (same_direction ? left->y > y_max : left->y < y_min)
            return 1;
    }
    if (right->x > x_max) {
        right->y = edge_crossing(left->x, right->x, left->y, right->y,
                                 x_max, same_direction, 0);
        right->x = x_max;
        if (same_direction ? right->y < y_min : right->y > y_max)
            return 1;
    }
    if (top->y < y_min) {
        top->x = edge_crossing(top->y, bottom->y, top->x, bottom->x,
                               y_min, same_direction, 1);
        top->y = y_min;
        if (same_direction ? top->x > x_max : top->x < x_min)
            return 1;
    }
    if (bottom->y > y_max) {
        bottom->x = edge_crossing(top->y, bottom->y, top->x, bottom->x,
                                  y_max, same_direction, 0);
        bottom->y = y_max;
        if (same_direction ? bottom->x < x_min : bottom->x > x_max)
            return 1;
    }
    return 0;
}

/* 0xfd518, 2197 bytes. Original assembly callers read carry immediately
 * after the call. Keep that ABI at the entry; C callers use the result. */
#ifdef __WATCOMC__
static void return_clip_carry(uint8_t rejected);
#pragma aux return_clip_carry = "shr al,1" parm [al] modify exact [eax]

void clip_line_to_viewport_fd518(ef_addr32 endpoints)
{
    return_clip_carry(clip_line_to_viewport(endpoints));
}
#endif
