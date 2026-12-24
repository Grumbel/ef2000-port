/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Shapes in the units of the current viewport. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xc9360, 404 bytes. Outline the visible box of the clip record at 0x41ec00 (clip words at 0x41ec00..0x41ec06; the box proper is x = 0x41ec08, y = 0x41ec0a, w = 0x41ec0c, h = 0x41ec0e). Colour COLOR (AL; values up to 0x10 go through the map at 0x13793c) and the pattern word 0x15b5cc[STYLE] are used. Nothing is drawn when the box lies entirely outside the screen limits (dwords 0x15b744, 0x15b748) or is empty; each of the four edges is drawn with 0xe7a34 only when it lies on the corresponding clip border. */
void outline_box_c9360(uint32_t color, uint32_t style)
{
    int32_t col = (int32_t)(color & 0xffu);
    uint8_t c;
    uint32_t pat;
    int32_t x, y, w, h;
    if (col <= 0x10)
        col = EF_U8(0x0013793cu + (uint32_t)col);
    c = (uint8_t)col;
    pat = EF_U16(0x0015b5ccu + (style & 0xffu) * 2u);
    x = g_element_clip_x;
    y = g_element_clip_y;
    w = g_element_clip_w;
    h = g_element_clip_h;
    if (x >= (int32_t)g_video_width)
        return;
    if (y >= (int32_t)g_video_height)
        return;
    if (w + x <= 0)
        return;
    if (h + y <= 0)
        return;
    if ((uint16_t)g_element_clip_x == (uint16_t)g_element_rect_x)
        guest_fn_e7a34_x((uint32_t)(h + y - 1), (uint32_t)x, (uint32_t)y, (uint32_t)x, pat, c);
    y = g_element_clip_y;
    h = g_element_clip_h;
    {
        int32_t b = y + h;
        if (b == g_element_rect_y + g_element_rect_h) {
            int32_t xx = g_element_clip_x;
            int32_t ww = g_element_clip_w;
            guest_fn_e7a34_x((uint32_t)(b - 1), (uint32_t)(xx + ww - 1), (uint32_t)(b - 1), (uint32_t)xx, pat, c);
        }
    }
    {
        int32_t r = g_element_clip_w + g_element_clip_x;
        if (r == g_element_rect_w + g_element_rect_x) {
            int32_t yy = g_element_clip_y;
            int32_t hh = g_element_clip_h;
            guest_fn_e7a34_x((uint32_t)yy, (uint32_t)(r - 1), (uint32_t)(hh + yy - 1), (uint32_t)(r - 1), pat, c);
        }
    }
    if ((uint16_t)g_element_clip_y == (uint16_t)g_element_rect_y) {
        int32_t xx = g_element_clip_x;
        int32_t yy = g_element_clip_y;
        int32_t ww = g_element_clip_w;
        guest_fn_e7a34_x((uint32_t)yy, (uint32_t)xx, (uint32_t)yy, (uint32_t)(ww + xx - 1), pat, c);
    }
}

/* 0xc94f4, 182 bytes. Clip the rectangle (X0, Y0)-(X1, Y1) to the screen size 0x15b744 x 0x15b748 (ret 4, Y1 on the stack); a rectangle entirely outside is ignored, otherwise store the clipped corners at 0x4208e6..0x4208ec and the colour byte at 0x4208e4 and run 0xcf78c. */
void set_clip_rect_c94f4(uint32_t colour, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
{
    int32_t w = (int32_t)g_video_width;
    int32_t h = (int32_t)g_video_height;
    int16_t ax0 = (int16_t)x0;
    int16_t ay0 = (int16_t)y0;
    int16_t ax1 = (int16_t)x1;
    int16_t ay1 = (int16_t)y1;
    if (ax0 < 0 && ax1 < 0)
        return;
    if (ay0 < 0 && ay1 < 0)
        return;
    if (ax0 >= w && ax1 >= w)
        return;
    if (ay0 >= h && ay1 >= h)
        return;
    if (ax0 < 0)
        ax0 = 0;
    if (ay0 < 0)
        ay0 = 0;
    if (ax1 >= w)
        ax1 = (int16_t)((uint16_t)g_video_width - 1u);
    if (ay1 >= h)
        ay1 = (int16_t)((uint16_t)g_video_height - 1u);
    g_line_request.x0 = (uint16_t)ax0;
    g_line_request.y0 = (uint16_t)ay0;
    g_line_request.x1 = (uint16_t)ax1;
    g_line_request.y1 = (uint16_t)ay1;
    g_line_request.color = (uint16_t)(colour & 0xffu);
    draw_current_line();
}

/* 0xc95ac, 212 bytes. Draw a rectangle in colour COLOUR (EAX, byte) given in viewport units: the signed words X1 (EDX), Y1 (EBX), X2 (ECX) and Y2 (stack, ret 4) are scaled by the double at viewport+0x9f of the record at [0x41eea0] (nothing when NULL), offset by the viewport words (x: +0x41 + +0x71 - +0x69, y: +0x43 + +0x73 - +0x6b), rounded with 0x9d72c and drawn with 0xc8ccc(y2, x2, y1, x1, colour). */
void draw_scaled_rect_c95ac(uint32_t colour, uint32_t x1, uint32_t y1, uint32_t x2, uint32_t y2)
{
    ef_addr32 window = g_gui_window;
    double scale;
    double ox;
    double oy;
    int32_t r1;
    int32_t r2;
    int32_t r3;
    int32_t r4;
    if (window == 0u)
        return;
    memcpy(&scale, ef_guest_memory_ptr(window + 0x9fu), sizeof scale);
    ox = (double)EF_WINDOW(window)->x;
    r1 = (int32_t)truncate_9d72c((double)(int16_t)x1 * scale + ox + (double)EF_WINDOW(window)->view_x - (double)EF_WINDOW(window)->scroll_x);
    oy = (double)EF_WINDOW(window)->y;
    r2 = (int32_t)truncate_9d72c((double)(int16_t)y1 * scale + oy + (double)EF_WINDOW(window)->view_y - (double)EF_WINDOW(window)->scroll_y);
    r3 = (int32_t)truncate_9d72c((double)(int16_t)x2 * scale + ox + (double)EF_WINDOW(window)->view_x - (double)EF_WINDOW(window)->scroll_x);
    r4 = (int32_t)truncate_9d72c((double)(int16_t)y2 * scale + oy + (double)EF_WINDOW(window)->view_y - (double)EF_WINDOW(window)->scroll_y);
    draw_tactical_line((uint32_t)r4, (uint32_t)r3, (uint32_t)r2, (uint32_t)r1, colour & 0xffu);
}

/* 0xc9680, 180 bytes. Draw a full circle of colour COLOUR (EAX, byte) in the viewport record at [0x41eea0] (nothing when NULL). D (EDX), B (EBX) and R (ECX) are signed words scaled by the double at viewport+0x9f; the circle centre is (cy = D*scale + (w41 + w71 - w69), cx = B*scale + (w43 + w73 - w6b)) with 16 bit offsets and the radius R*scale, each rounded with 0x9d72c; the arc runs from 0 to 0xffff via 0xfe49c. */
void draw_circle_scaled_c9680(uint32_t colour, uint32_t d, uint32_t b, uint32_t r)
{
    ef_addr32 window = g_gui_window;
    double scale;
    int32_t radius;
    int32_t cx;
    int32_t cy;
    int16_t off_y;
    int16_t off_x;
    if (window == 0u)
        return;
    memcpy(&scale, ef_guest_memory_ptr(window + 0x9fu), sizeof scale);
    off_y = (int16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x - (uint16_t)EF_WINDOW(window)->scroll_x);
    off_x = (int16_t)((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - (uint16_t)EF_WINDOW(window)->scroll_y);
    radius = (int32_t)truncate_9d72c((double)(int16_t)r * scale);
    cx = (int32_t)truncate_9d72c((double)(int16_t)b * scale + (double)off_x);
    cy = (int32_t)truncate_9d72c((double)(int16_t)d * scale + (double)off_y);
    draw_arc_by_length_fe49c(colour & 0xffu, (uint32_t)cy, (uint32_t)cx, 0u, 0xffffu, (uint32_t)radius);
}

/* 0xc98f8, 177 bytes. Arc version of 0xc9680: draw an arc in colour COLOUR (EAX, byte) from angle LO (ECX, passed straight through) to HI (stack dword) in the viewport record at [0x41eea0] (nothing when NULL). D (EDX), B (EBX) and the radius R (second stack word, ret 8) are signed words scaled by the double at viewport+0x9f; the centre is (cy = D*scale + (w41 + w71 - w69), cx = B*scale + (w43 + w73 - w6b)), all rounded with 0x9d72c, and the arc is drawn with 0xfe49c. */
void draw_arc_scaled_c98f8(uint32_t colour, uint32_t d, uint32_t b, uint32_t lo, uint32_t hi, uint32_t r)
{
    ef_addr32 window = g_gui_window;
    double scale;
    int32_t radius;
    int32_t cx;
    int32_t cy;
    int16_t off_y;
    int16_t off_x;
    if (window == 0u)
        return;
    memcpy(&scale, ef_guest_memory_ptr(window + 0x9fu), sizeof scale);
    off_y = (int16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x - (uint16_t)EF_WINDOW(window)->scroll_x);
    off_x = (int16_t)((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - (uint16_t)EF_WINDOW(window)->scroll_y);
    radius = (int32_t)truncate_9d72c((double)(int16_t)r * scale);
    cx = (int32_t)truncate_9d72c((double)(int16_t)b * scale + (double)off_x);
    cy = (int32_t)truncate_9d72c((double)(int16_t)d * scale + (double)off_y);
    draw_arc_by_length_fe49c(colour & 0xffu, (uint32_t)cy, (uint32_t)cx, lo, hi, (uint32_t)radius);
}

/* 0xc99ac, 235 bytes. Fill a rectangle in colour COLOUR (EAX, byte) given in viewport units: X0 (EDX), Y0 (EBX), X1 (ECX) and Y1 (stack, ret 4) as signed words, scaled by the viewport scale (double at +0x9f of the record at [0x41eea0]; nothing when NULL, X0 == X1 or Y0 == Y1) with the same offsets as 0xc95ac, rounded by 0x9d72c and filled with the clipped fill 0xcec00. */
void fill_scaled_rect_c99ac(uint32_t colour, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
{
    ef_addr32 window = g_gui_window;
    double scale;
    double xoff;
    double yoff;
    int32_t rx0;
    int32_t ry0;
    int32_t rx1;
    int32_t ry1;
    if (window == 0u)
        return;
    if ((int16_t)x1 == (int16_t)x0 || (int16_t)y0 == (int16_t)y1)
        return;
    memcpy(&scale, ef_guest_memory_ptr(window + 0x9fu), sizeof scale);
    xoff = (double)(int16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x - (uint16_t)EF_WINDOW(window)->scroll_x);
    yoff = (double)(int16_t)((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - (uint16_t)EF_WINDOW(window)->scroll_y);
    ry1 = (int32_t)truncate_9d72c((double)(int16_t)y1 * scale + yoff);
    rx1 = (int32_t)truncate_9d72c((double)(int16_t)x1 * scale + xoff);
    ry0 = (int32_t)truncate_9d72c((double)(int16_t)y0 * scale + yoff);
    rx0 = (int32_t)truncate_9d72c((double)(int16_t)x0 * scale + xoff);
    fill_rect_clipped_cec00(colour & 0xffu, rx0, ry0, rx1, ry1);
}

/* 0xc9ecc, 92 bytes. Set the view origin, its middle and both clip
 * rectangles to the whole screen. */
void set_whole_screen_clip(void)
{
    int32_t w = (int32_t)g_video_width;
    int32_t h = (int32_t)g_video_height;
    int32_t hx = w / 2 - 1;
    int32_t hy = h / 2 - 1;
    int32_t x = (int32_t)g_video_width - 1;
    int32_t y = (int32_t)g_video_height - 1;
    set_view_origin_dc21c((uint32_t)y, (uint32_t)x, (uint32_t)hy, (uint32_t)hx);
    guest_fn_ce328_w(0, x, 0, y);
    store_four_dwords_17cf9c(0u, (uint32_t)x, 0u, (uint32_t)y);
}

/* 0xc9f28, 153 bytes. Set the view to the rectangle at 0x41ec08 (x, y, width, height words): origin at the centre, latch the rectangle twice and refresh the view scale when bit 0 of obj+0x3c is set. */
void set_view_rect_c9f28(uint32_t window)
{
    int32_t x0 = g_element_clip_x;
    int32_t y0 = g_element_clip_y;
    int32_t x1 = g_element_clip_w + x0 - 1;
    int32_t y1 = g_element_clip_h + y0 - 1;
    set_view_origin_dc21c((uint32_t)y1, (uint32_t)x1, (uint32_t)((y1 + y0) / 2 - 1), (uint32_t)((x1 + x0) / 2 - 1));
    guest_fn_ce328_w(x0, x1, y0, y1);
    store_four_dwords_17cf9c((uint32_t)x0, (uint32_t)x1, (uint32_t)y0, (uint32_t)y1);
    if (EF_WINDOW(window)->style & 1u)
        use_default_view_scale();
}

/* 0xce08c, 6 bytes. */
uint32_t get_global_ce08c(void)
{
    return EF_U32(0x0015b764u);
}

/* 0xce0b0, 25 bytes. Scale a value relative to the horizontal viewport origin and size. */
double scale_view_x_ce0b0(float value, float factor)
{
    return ((double)value - (double)(int32_t)g_view_origin_x) * (double)factor / (double)g_view_scale_x;
}

/* 0xce0cc, 25 bytes. Scale a value relative to the vertical viewport origin and size. */
double scale_view_y_ce0cc(float value, float factor)
{
    return ((double)value - (double)(int32_t)g_view_origin_y) * (double)factor / (double)g_view_scale_y;
}

/* 0xcdf48, 24 bytes. Dwords 0x17cf9c..a8 = EAX, EDX, EBX, ECX. */
void store_four_dwords_17cf9c(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    g_draw_clip_left = (int32_t)a;
    g_draw_clip_right = (int32_t)b;
    g_draw_clip_top = (int32_t)c;
    g_draw_clip_bottom = (int32_t)d;
}
