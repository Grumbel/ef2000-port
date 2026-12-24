/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The rectangles of the screen to copy. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe51c4, 224 bytes. Add a clipped rectangle to the dirty-rectangle list at 0x4339a0 (8-byte entries, running index in dword 0x433ea0, count word 0x433eac): the rectangle given by A (EAX), C (EDX), B (EBX), D (ECX) is rejected unless A < word 0x433ea4, B > word 0x433ea6, C < word 0x433ea8 and D > word 0x433eaa; with the stack flag ADD (ret 4) nonzero it is clamped to those bounds and stored as (A', C', B' - A', D' - C') at the current entry, the index and the count are advanced; the byte 0x433eae is set to 1 whenever the rectangle passed the bounds. */
void add_dirty_rect_e51c4(uint32_t a, uint32_t c, uint32_t b, uint32_t d, uint32_t add)
{
    uint32_t idx = g_dirty_rect_index;
    int16_t va = (int16_t)a, vb = (int16_t)b, vc = (int16_t)c, vd = (int16_t)d;
    if (va >= (int16_t)EF_U16(0x00433ea4u) || vb <= (int16_t)EF_U16(0x00433ea6u) ||
        vc >= (int16_t)EF_U16(0x00433ea8u) || vd <= (int16_t)EF_U16(0x00433eaau)) {
        g_dirty_rect_index = idx;
        return;
    }
    if ((add & 0xffu) != 0u) {
        int16_t lim;
        uint32_t e = 0x004339a0u + idx * 8u;
        lim = (int16_t)EF_U16(0x00433ea6u);
        if (!(va > lim)) va = lim;
        EF_U16(e) = (uint16_t)va;
        lim = (int16_t)EF_U16(0x00433eaau);
        if (!(vc > lim)) vc = lim;
        EF_U16(e + 2u) = (uint16_t)vc;
        lim = (int16_t)EF_U16(0x00433ea4u);
        if (!(vb < lim)) vb = lim;
        EF_U16(e + 4u) = (uint16_t)(vb - va);
        lim = (int16_t)EF_U16(0x00433ea8u);
        if (!(vd < lim)) vd = lim;
        EF_U16(e + 6u) = (uint16_t)(vd - vc);
        idx++;
        g_dirty_rect_count = (uint16_t)(g_dirty_rect_count + 1u);
    }
    g_dirty_rect_added = 1u;
    g_dirty_rect_index = idx;
}

/* 0xe58a8, 183 bytes. Clip the rectangle at 0x41ec08 (x, y, width, height words) to the screen: a negative origin moves into the size, a rectangle reaching past the screen width 0x15b744 / height 0x15b748 is shortened. */
void clip_rect_to_screen_e58a8(void)
{
    int16_t x = g_element_clip_x;
    int16_t y;
    uint16_t extent;
    int32_t end, origin;

    if (x < 0) {
        extent = (uint16_t)((uint16_t)g_element_clip_w + (uint16_t)x);
        g_element_clip_x = 0u;
        g_element_clip_w = extent;
    }
    /* Keep the original overlapping dword reads and origin-first writes. */
    end = g_element_clip_w;
    origin = g_element_clip_x;
    if (end + origin >= (int32_t)g_video_width)
        g_element_clip_w = (uint16_t)((uint16_t)g_video_width - (uint16_t)g_element_clip_x);
    y = g_element_clip_y;
    if (y < 0) {
        extent = (uint16_t)((uint16_t)g_element_clip_h + (uint16_t)y);
        g_element_clip_y = 0u;
        g_element_clip_h = extent;
    }
    origin = g_element_clip_y;
    end = g_element_clip_h;
    if (end + origin >= (int32_t)g_video_height)
        g_element_clip_h = (uint16_t)((uint16_t)g_video_height - (uint16_t)g_element_clip_y);
}

#define E52A4_S16(a) ((int16_t)EF_U16(a))
#define E52A4_X(v) ((uint32_t)(int32_t)(int16_t)(v))

/* Original 0xe52a4 (1417 bytes). Clip the pending screen rectangle at
 * 0x41ec08 (x, y, w, h words), then test it against every overlapping
 * window of the list after window ID's slot: fully covered -> returns 2,
 * partly covered windows get their border dirty rects added (and, with
 * RECORD set, the overlap rectangles are collected at 0x4339a0). Returns 1
 * when any overlap was found, else 0. */
uint8_t clip_against_windows_e52a4(uint32_t id, uint8_t record)
{
    uint16_t di;
    ef_addr32 win;
    int16_t rx, ry, rw, rh;
    int16_t px, py, pw, ph;
    int16_t g4, g6, g8, ga, bx, cx, dx;
    uint16_t lim_c, lim_8, lim_10;
    uint8_t slot;

    g_dirty_rect_added = 0u;
    if (record != 0u) {
        g_dirty_rect_count = 0u;
        fill_bytes_b3fb0(0x004339a0u, 0u, 0x500u);
    }
    rx = E52A4_S16(0x0041ec08u);
    ry = E52A4_S16(0x0041ec0au);
    rw = E52A4_S16(0x0041ec0cu);
    rh = E52A4_S16(0x0041ec0eu);
    if ((int32_t)rw + rx <= 0 || (int32_t)ry + rh <= 0 ||
        (int32_t)rx >= (int32_t)g_video_width || (int32_t)ry >= (int32_t)g_video_height ||
        rw <= 0 || rh <= 0)
        return 2u;
    clip_rect_to_screen_e58a8();
    slot = (uint8_t)find_window_order_index((uint16_t)id);
    if (g_gui_window_order[slot + 1] == 0u)
        return 0u;
    di = (uint16_t)((uint16_t)slot + 1u);
    g_dirty_rect_index = 0u;
    if (di >= g_gui_windows_counted)
        return g_dirty_rect_added;
    for (;;) {
        uint16_t entry = g_gui_window_order[di];

        if (entry == 0u)
            break;
        win = g_gui_windows[entry];
        if (win == 0u)
            break;
        /* re-read the (possibly clipped) rectangle for every window */
        rx = E52A4_S16(0x0041ec08u);
        ry = E52A4_S16(0x0041ec0au);
        rw = E52A4_S16(0x0041ec0cu);
        rh = E52A4_S16(0x0041ec0eu);
        if (EF_WINDOW(win)->number != (uint16_t)id) {
            px = E52A4_S16(win + 0x41u);
            py = E52A4_S16(win + 0x43u);
            pw = E52A4_S16(win + 0x45u);
            ph = E52A4_S16(win + 0x47u);
            if ((int32_t)px < (int32_t)rx + rw && (int32_t)py < (int32_t)ry + rh &&
                (int32_t)px + pw > (int32_t)rx && (int32_t)py + ph > (int32_t)ry) {
                g6 = (px > rx) ? px : rx;
                ga = (py > ry) ? py : ry;
                g4 = (int16_t)(((int32_t)px + pw < (int32_t)rx + rw) ? (int32_t)px + pw : (int32_t)rx + rw);
                g8 = (int16_t)(((int32_t)py + ph < (int32_t)ry + rh) ? (int32_t)py + ph : (int32_t)ry + rh);
                EF_U16(0x00433ea6u) = (uint16_t)g6;
                EF_U16(0x00433eaau) = (uint16_t)ga;
                EF_U16(0x00433ea4u) = (uint16_t)g4;
                EF_U16(0x00433ea8u) = (uint16_t)g8;
                lim_c = (uint16_t)(px + 2);
                cx = (int16_t)(py + 1);
                if (EF_WINDOW(win)->title_width != 0u) {
                    bx = (int16_t)(px + EF_WINDOW(win)->title_width + 4);
                    dx = (int16_t)(py + 0x11);
                } else {
                    bx = (int16_t)(px + pw);
                    dx = cx;
                }
                lim_8 = (uint16_t)(py + ph - 3);
                lim_10 = (uint16_t)(px + pw - 3);
                if (!(g4 > (int16_t)lim_c) && cx >= g8)
                    goto next;
                if (!(bx > g6) && dx >= g8)
                    goto next;
                if (!(g6 < (int16_t)lim_10) && ga >= (int16_t)lim_8)
                    goto next;
                if ((g6 > (int16_t)lim_c || cx < ga) && (bx > g4 || dx < ga) &&
                    ((int16_t)lim_10 > g4 || (int16_t)lim_8 > g8)) {
                    if (g6 == E52A4_S16(0x0041ec08u) && ga == E52A4_S16(0x0041ec0au) &&
                        (int32_t)(int16_t)(g4 - g6) == (int32_t)E52A4_S16(0x0041ec0cu) &&
                        (int32_t)(int16_t)(g8 - ga) == (int32_t)E52A4_S16(0x0041ec0eu))
                        return 2u;
                    if (record != 0u) {
                        uint32_t n = g_dirty_rect_index;
                        uint16_t cnt = (uint16_t)(g_dirty_rect_count + 1u);

                        EF_U16(0x004339a0u + n * 8u) = (uint16_t)g6;
                        EF_U16(0x004339a2u + n * 8u) = (uint16_t)ga;
                        EF_U16(0x004339a4u + n * 8u) = (uint16_t)(g4 - g6);
                        EF_U16(0x004339a6u + n * 8u) = (uint16_t)(g8 - ga);
                        g_dirty_rect_index = n + 1u;
                        g_dirty_rect_count = cnt;
                    }
                    g_dirty_rect_added = 1u;
                    goto next;
                }
                if (EF_WINDOW(win)->title_width != 0u) {
                    add_dirty_rect_e51c4(E52A4_X(px + 3), E52A4_X(py),
                                         E52A4_X(px + EF_WINDOW(win)->title_width + 4),
                                         E52A4_X(py + 3), record);
                    add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + 3),
                                         E52A4_X(px + 3 + EF_WINDOW(win)->title_width + 1),
                                         E52A4_X(py + 0x12), record);
                    add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + 0x12), E52A4_X(px + pw),
                                         E52A4_X(py + ph - 3), record);
                } else {
                    add_dirty_rect_e51c4(E52A4_X(px + 3), E52A4_X(py), E52A4_X(px + pw),
                                         E52A4_X(py + 3), record);
                    add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + 3), E52A4_X(px + pw),
                                         E52A4_X(py + ph - 3), record);
                }
                add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + ph - 3), E52A4_X(px + pw - 3),
                                     E52A4_X(py + ph), record);
            }
        }
next:
        di++;
        if (di >= g_gui_windows_counted)
            break;
    }
    return g_dirty_rect_added;
}

/* 0xe5830, 62 bytes. Return AL from window clipping; sole caller
 * a6d49 branches on 0/1/2 to save, skip or restore dirty rectangles. */
uint8_t clip_icon_to_uncovered(ef_addr32 icon)
{
    uint8_t flag = g_gui_direct_draw != 2u;

    place_window_icon(g_gui_windows[EF_ICON(icon)->window_number], icon);
    return clip_against_windows_e52a4(EF_ICON(icon)->window_number, flag);
}

/* 0xe5960, 58 bytes. Compute the visible part of a window in g_element_clip.
 * */
void set_clip_to_window_view(ef_addr32 window)
{
    uint16_t x = (uint16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x);
    uint32_t y = (uint16_t)EF_WINDOW(window)->y + (uint32_t)(uint16_t)EF_WINDOW(window)->view_y;

    g_element_clip_x = x;
    g_element_clip_y = (uint16_t)y;
    g_element_clip_w = (uint16_t)EF_WINDOW(window)->view_width;
    g_element_clip_h = (uint16_t)EF_WINDOW(window)->view_height;
}
