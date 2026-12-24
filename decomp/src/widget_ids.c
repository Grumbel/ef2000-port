/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The table of open widgets. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4640, 53 bytes. Find a word in the 0x41eda8 id table; returns its index, or a cleared low byte. */
uint32_t find_window_order_index(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t i = 0;

    while (i < count) {
        if (id == EF_U16(0x0041eda8u + (uint32_t)i * 2u))
            return i;
        i++;
    }
    return (uint32_t)i & 0xff00u;
}

/* 0xa4718, 129 bytes. Remove an object id from the id table and clear its flag 4. */
void hide_gui_window(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t i;

    if (id == 0 || id > count)
        return;
    {
        ef_addr32 object = EF_U32(0x0041edfcu + (uint32_t)id * 4u);

        EF_U8(object + 0x3bu) = (uint8_t)(EF_U8(object + 0x3bu) & 0xfbu);
    }
    for (i = 0; i < count; i++) {
        if (id != EF_U16(0x0041eda8u + (uint32_t)i * 2u))
            continue;
        while ((int32_t)i < (int32_t)count - 1) {
            EF_U16(0x0041eda8u + (uint32_t)i * 2u) = EF_U16(0x0041edaau + (uint32_t)i * 2u);
            i++;
        }
        EF_U16(0x0041eda6u + (uint32_t)count * 2u) = 0;
        break;
    }
}

/* 0xa479c, 131 bytes. Add a flagged object id to the first free slot of the id table. */
void show_gui_window_in_front(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    ef_addr32 object;
    uint16_t i;

    if (id == 0 || id > count)
        return;
    object = EF_U32(0x0041edfcu + (uint32_t)id * 4u);
    if ((EF_U8(object + 0x3bu) & 8u) == 0)
        return;
    EF_U8(object + 0x3bu) = (uint8_t)(EF_U8(object + 0x3bu) | 4u);
    for (i = 0; i < count; i++) {
        if (id == EF_U16(0x0041eda8u + (uint32_t)i * 2u))
            return;
    }
    for (i = 0; i < count; i++) {
        if (EF_U16(0x0041eda8u + (uint32_t)i * 2u) == 0) {
            EF_U16(0x0041eda8u + (uint32_t)i * 2u) = id;
            return;
        }
    }
}

/* 0xa4820, 137 bytes. Push a flagged object id to the front of the id table. */
void show_gui_window_at_back(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    ef_addr32 object;
    uint16_t i;

    if (id == 0 || id > count)
        return;
    object = EF_U32(0x0041edfcu + (uint32_t)id * 4u);
    if ((EF_U8(object + 0x3bu) & 8u) == 0)
        return;
    EF_U8(object + 0x3bu) = (uint8_t)(EF_U8(object + 0x3bu) | 4u);
    for (i = 0; i < count; i++) {
        if (id == EF_U16(0x0041eda8u + (uint32_t)i * 2u))
            return;
    }
    for (i = (uint16_t)(count - 1u); i > 0; i--)
        EF_U16(0x0041eda8u + (uint32_t)i * 2u) = EF_U16(0x0041eda6u + (uint32_t)i * 2u);
    EF_U16(0x0041eda8u) = id;
}

/* 0xa4b08, 66 bytes. Refresh the list for an object that is flagged and not owned. */
void bring_gui_window_to_front(ef_addr32 object)
{
    if (object == 0)
        return;
    if (EF_U16(0x0041eda8u) == 0 || EF_U16(0x0041edaau) == 0)
        return;
    if (EF_U8(object + 0x11u) != 0)
        return;
    if ((EF_U8(object + 0x3bu) & 4u) == 0)
        return;
    hide_window_family(EF_U8(object + 0x10u));
    show_window_family_in_front(EF_U8(object + 0x10u));
    draw_all_gui_windows();
}

/* 0xa4cb4, 217 bytes. Activate widget slot idx: run its callback and queue it for redraw. */
void open_gui_window(uint16_t index)
{
    ef_addr32 widget, on_open;

    if (index == 0 || index > g_gui_windows_counted)
        return;
    if ((EF_U8(EF_U32(0x0041edfcu + (uint32_t)index * 4u) + 0x3bu) & 4u) != 0)
        return;
    hide_window_family(index);
    widget = EF_U32(0x0041edfcu + (uint32_t)index * 4u);
    on_open = EF_U32(widget + 0xb9u);
    if (on_open != 0)
        guest_callptr_eax_x(on_open, widget);
    show_window_family_in_front(index);
    if (EF_U8(EF_U32(0x0041edfcu + (uint32_t)index * 4u) + 0xc1u) == 1) {
        uint16_t count;

        EF_U8(0x0041f2e0u) = 1;
        count = g_open_menu_count;
        g_open_menu_count = (uint16_t)(count + 1u);
        EF_U16(0x0041ed84u + (uint32_t)count * 2u) = index;
        if (g_open_menu_count > 0x10)
            guest_fatal_arg(0x0018cfc8u, 0x10);
    }
    g_gui_direct_draw = 1;
    draw_gui_window(index);
    g_ui_state_byte_13725d = 0;
    g_gui_direct_draw = 0;
}

/* 0xa4e14, 86 bytes. Rebuild the id table from the objects that are flagged and not kind 1. */
void rebuild_gui_window_order(void)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t id;
    uint32_t out = 0;

    for (id = 1; id <= count; id++) {
        ef_addr32 object = EF_U32(0x0041edfcu + (uint32_t)id * 4u);

        if (EF_U8(object + 0xc1u) != 1 && (EF_U8(object + 0x3bu) & 4u) != 0) {
            EF_U16(0x0041eda8u + (uint32_t)(uint16_t)out * 2u) = id;
            out++;
        }
    }
    g_gui_windows_counted = count;
}

/* 0xa4e6c, 41 bytes. Clear the 42-entry id table. */
void clear_gui_window_order(void)
{
    uint16_t i;

    for (i = 0; i < 0x2a; i++)
        EF_U16(0x0041eda8u + (uint32_t)i * 2u) = 0;
}

/* 0xa61b0, 58 bytes. Run the pending handler for every listed object that has one set. */
void update_all_gui_windows(void)
{
    uint32_t i;

    for (i = 0;; i++) {
        uint16_t id = EF_U16(0x0041eda8u + i * 2u);
        ef_addr32 obj;

        if (id == 0)
            return;
        obj = EF_U32(0x0041edfcu + (uint32_t)id * 4u);
        if (EF_U32(obj + 0xb5u) != 0)
            guest_fn_a60a8_x(obj);
    }
}

/* 0xf1d54, 60 bytes. Apply the stored selection when the pending-input bit is set. */
void close_menu_on_outside_click(void)
{
    if (EF_U16(0x0041f284u) != 0)
        return;
    if (EF_U16(0x0041f290u) != 0)
        return;
    if (g_open_menu_count == 0)
        return;
    if ((g_gui_pointer[39] & 0x10) == 0)
        return;
    close_gui_window(EF_U16(0x0041ed84u));
}
