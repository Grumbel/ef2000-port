/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/view_entry_transition.h"

/* Window records in g_widget_pointer_table. */
#define WINDOW_GROUP 0x10u     /* byte: group shared by linked windows */
#define WINDOW_LINK_GROUP 0x11u /* byte: group a linked window follows */
#define WINDOW_STATE 0x3au     /* byte: bit 1 hidden/fixed, bit 4 locked */
#define WINDOW_FLAGS 0x3bu     /* byte: bit 4 moves its linked windows */
#define WINDOW_LINK_X 0x3du    /* word: offset of a linked window */
#define WINDOW_LINK_Y 0x3fu
#define WINDOW_X 0x41u         /* word: position */
#define WINDOW_Y 0x43u
#define WINDOW_MODE 0xc4u      /* byte: bits 1-2 refresh mode */

/* Grab offset of the pointer within the window being dragged. */
#define DRAG_OFFSET_X EF_S16(0x0041f2d9u)
#define DRAG_OFFSET_Y EF_S16(0x0041f2dbu)
#define POINTER_Y EF_S16(0x0041eefcu)
#define POINTER_X EF_S16(0x0041eefeu)

static ef_addr32 widget_window(uint8_t id)
{
    return EF_U32(0x0041edfcu + (uint32_t)id * 4u);
}

/* 0xa5400, 129 bytes. Move WINDOW (EAX; nothing when 0) to (X, Y) (DX,
 * BX) through 0xa5484; when its flag 0x10 is set, also move every other
 * window 1..count (word 0x41eed8) that follows its group and is not
 * fixed, keeping that window's own offset, then redraw the entries. */
void move_window_group_a5400(ef_addr32 window, int16_t x, int16_t y)
{
    uint16_t index;

    if (window == 0u)
        return;
    move_widget_a5484(window, x, y);
    for (index = 1u; (EF_U8(window + WINDOW_FLAGS) & 0x10u) != 0u &&
                     index <= g_ui_state_word_41eed8; ++index) {
        ef_addr32 linked = EF_U32(0x0041edfcu + (uint32_t)index * 4u);

        if (linked == 0u || EF_U8(linked + WINDOW_LINK_GROUP) != EF_U8(window + WINDOW_GROUP) ||
            (EF_U8(linked + WINDOW_STATE) & 2u) != 0u)
            continue;
        move_widget_a5484(linked,
                          (int16_t)(EF_U16(window + WINDOW_X) + EF_U16(linked + WINDOW_LINK_X)),
                          (int16_t)(EF_U16(window + WINDOW_Y) + EF_U16(linked + WINDOW_LINK_Y)));
    }
    redraw_entries_a6038();
}

static int refreshable_window(ef_addr32 window)
{
    uint8_t mode = EF_U8(window + WINDOW_MODE) & 6u;

    return mode == 0u || mode == 2u;
}

/* 0xe1d14, 213 bytes. Default view-entry callback (stored by the GUI
 * definition reader at 0x41ed49). Event flag 0x10 refreshes the entry's
 * window through 0xa4b08, else event flag 0x1000 refreshes it through
 * 0xa4b5c, in both cases only for refresh modes 0 and 2 and followed by
 * 0xa5a68. Event flag 0x40 drags a movable window (state bit 1) to the
 * pointer minus the grab offset. */
void default_view_entry_e1d14(ef_addr32 address)
{
    const ef_view_entry *entry = ef_guest_memory_ptr(address);
    uint16_t events = entry->event_flags;
    ef_addr32 window = widget_window(entry->owner_id);

    if ((events & 0x10u) != 0u && refreshable_window(window)) {
        refresh_flagged_object_a4b08(window);
        update_entities_a5a68();
    } else if ((events & 0x1000u) != 0u && refreshable_window(window)) {
        refresh_widget_a4b5c(window);
        update_entities_a5a68();
    }
    if ((events & 0x40u) != 0u && (EF_U8(window + WINDOW_STATE) & 2u) != 0u)
        move_window_group_a5400(window, (int16_t)(POINTER_X + DRAG_OFFSET_X),
                                (int16_t)(POINTER_Y + DRAG_OFFSET_Y));
}
