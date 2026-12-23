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
