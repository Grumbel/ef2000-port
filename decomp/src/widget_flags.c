/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Enabling widgets and marking them for redrawing. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4b5c, 36 bytes. When byte +0x11 is clear run 0xa4a94 and 0xa4a20 on
 * byte +0x10, then 0xa6038. */
void send_gui_window_to_back(ef_addr32 widget)
{
    if (EF_U8(widget + 0x11u) == 0) {
        hide_window_family(EF_U8(widget + 0x10u));
        show_window_family_at_back(EF_U8(widget + 0x10u));
        draw_all_gui_windows();
    }
}

/* 0xa4c84, 45 bytes. Call 0xa4b80(i) for i = 1..word 0x41eed8. */
void close_all_gui_windows(void)
{
    uint32_t i = 1;
    while (i <= g_gui_windows_counted) {
        close_gui_window(i);
        ++i;
    }
}

/* 0xa4e98, 40 bytes. Clear 41 dwords at 0x41edfc. */
void clear_gui_window_table(void)
{
    uint32_t i;
    for (i = 0; i <= 0x28; ++i)
        EF_U32(0x0041edfcu + i * 4u) = 0;
}

/* 0xa4ec0, 43 bytes. Initialise margin words from flag bit 0 of byte +0x3a. */
void init_window_margins(ef_addr32 widget)
{
    uint32_t base = (EF_U8(widget + 0x3au) & 1u) ? 0x12u : 0u;
    EF_U16(widget + 0x5fu) = 4;
    EF_U16(widget + 0x63u) = 2;
    EF_U16(widget + 0x61u) = 4;
    EF_U16(widget + 0x5du) = (uint16_t)(base + 2u);
}

/* 0xa5980, 44 bytes. Lay out the scroll bars of every window. */
void lay_out_all_window_components(void)
{
    uint16_t i = 1;
    while (i <= g_gui_windows_counted) {
        lay_out_window_components(EF_U32(0x0041edfcu + (uint32_t)i * 4u));
        ++i;
    }
}

/* 0xa59d8, 144 bytes. Work out margins, size, position, scroll bars and
 * children of every window not yet laid out. */
void lay_out_gui_windows(void)
{
    uint32_t i;
    for (i = 1; (uint16_t)i <= g_gui_windows_counted; ++i) {
        ef_addr32 object = EF_U32(0x0041edfcu + i * 4u);
        if (EF_U8(object + 0x3bu) & 0x80u)
            continue;
        init_window_margins(object);
        update_window_minimum_size(object);
        grow_window_work_area(object);
        limit_window_size(object);
        clamp_window_position(object);
        lay_out_window_components(object);
        place_system_icons(object);
        align_window_icons(object);
        clamp_window_icons(object);
        default_icon_window_masks(object);
        disable_fixed_window_title(object);
        fit_window_title(object);
        EF_U8(object + 0x3bu) |= 0x80u;
    }
}

/* 0xa5a68, 84 bytes. Take every window with both flags 2 and 4 out of the
 * window order and put it in again. */
void restack_no_overlap_windows(void)
{
    uint32_t i;
    for (i = 1; (uint16_t)i <= g_gui_windows_counted; ++i) {
        ef_addr32 object = EF_U32(0x0041edfcu + i * 4u);
        if (object != 0 && (EF_U8(object + 0x3bu) & 2u) && (EF_U8(object + 0x3bu) & 4u)) {
            hide_window_family(i);
            show_window_family_in_front(i);
        }
    }
}

/* 0xa729c, 60 bytes. Call a7380 on enabled siblings of the same group as other. */
void unselect_other_icons(ef_addr32 widget, ef_addr32 other)
{
    ef_addr32 child;

    for (child = EF_U32(widget + 0x91u); child != 0; child = EF_U32(child + 0x21u)) {
        if ((EF_U8(child + 0x85u) & 0x1fu) == (EF_U8(other + 0x85u) & 0x1fu) &&
            child != other && (EF_U8(child + 0x1du) & 1u) != 0)
            unselect_gui_icon(child);
    }
}

/* 0xa72d8, 61 bytes. Enable a widget, notifying its group. */
void select_gui_icon(ef_addr32 widget)
{
    if (widget == 0 || (EF_U8(widget + 0x1du) & 1u) != 0)
        return;
    if ((EF_U8(widget + 0x85u) & 0x1fu) != 0)
        unselect_other_icons(EF_U32(0x0041edfcu + (uint32_t)EF_U8(widget + 0x50u) * 4u), widget);
    EF_U8(widget + 0x1du) |= 1u;
    draw_gui_icon(widget);
}

/* 0xa7328, 76 bytes. Toggle flag bit 0 at +0x1d and propagate it. */
void toggle_gui_icon(ef_addr32 object)
{
    EF_U8(object + 0x1du) = (uint8_t)((EF_U8(object + 0x1du) & 0xfeu) | ((EF_U8(object + 0x1du) & 1u) == 0));
    if ((EF_U8(object + 0x1du) & 1u) && (EF_U8(object + 0x85u) & 0x1fu))
        unselect_other_icons(EF_U32(0x0041edfcu + (uint32_t)EF_U8(object + 0x50u) * 4u), object);
    draw_gui_icon(object);
}

/* 0xa7380, 28 bytes. When non-null with bit 0 of byte +0x1d, clear that bit
 * and call 0xa6d00(widget). */
void unselect_gui_icon(ef_addr32 widget)
{
    if (widget != 0 && (EF_U8(widget + 0x1du) & 1u)) {
        EF_U8(widget + 0x1du) = (uint8_t)(EF_U8(widget + 0x1du) & 0xfeu);
        draw_gui_icon(widget);
    }
}

/* 0xa739c, 48 bytes. Set bit 6 of byte +0x1d from DL bit 0; unless byte
 * 0x41f2e5 is set call 0xa5ef8(byte +0x50). */
void disable_gui_icon(ef_addr32 widget, uint8_t value)
{
    if (widget != 0) {
        uint8_t flags = (uint8_t)((EF_U8(widget + 0x1du) & 0xbfu) | ((value & 1u) << 6));
        EF_U8(widget + 0x1du) = flags;
        if (g_gui_in_window_routine == 0)
            draw_gui_window(EF_U8(widget + 0x50u));
    }
}

/* 0xa7408, 44 bytes. For each child without the low five bits of +0x8c call
 * 0xa739c(child, DL). */
void disable_window_icons(ef_addr32 parent, uint8_t value)
{
    ef_addr32 child = EF_U32(parent + 0x91u);
    while (child != 0) {
        if ((EF_U8(child + 0x8cu) & 0x1fu) == 0)
            disable_gui_icon(child, value);
        child = EF_U32(child + 0x21u);
    }
}

/* 0xa7434, 37 bytes. Clear the dirty bit on every child with bit 0 of +0x1d. */
void unselect_window_icons(ef_addr32 parent)
{
    if (parent != 0) {
        ef_addr32 child = EF_U32(parent + 0x91u);
        while (child != 0) {
            if (EF_U8(child + 0x1du) & 1u)
                unselect_gui_icon(child);
            child = EF_U32(child + 0x21u);
        }
    }
}
