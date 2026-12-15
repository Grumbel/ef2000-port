/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

enum {
    SLOT_GROUP_SIZE = 18,
    SLOT_GROUP_END = -1
};

extern uint8_t g_runtime_slot_records[54][29];
extern uint16_t g_runtime_active_slot_index;
extern uint8_t g_runtime_reinitializing_slots;
extern int16_t g_runtime_slot_groups[28];
extern uint8_t g_cockpit_alert_enabled;
extern uint8_t g_cockpit_radar_page_enabled;
extern uint8_t g_entry_lock_mode;
extern uint8_t g_cockpit_stores_panel;
extern uint8_t g_cockpit_map_panel;
extern uint8_t g_cockpit_radar_panel;
extern uint8_t g_cockpit_range_toggle_enabled;
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_entry_retains_lock;
#endif
#ifndef EF_DECOMP_NATIVE
extern int8_t g_cockpit_range_index;
#endif
extern ef_addr32 g_active_entry_block;
extern uint8_t g_radar_range_index;
extern uint16_t g_scroll_text_column;
extern uint16_t g_scroll_text_row;
extern ef_addr32 g_scroll_text_cursor;
extern ef_addr32 g_scroll_last_text;
extern uint16_t g_scroll_text_queue_count;
extern uint8_t g_scroll_default_text[17];

static uint8_t *active_slot_flag(void)
{
    return &g_runtime_slot_records[(int16_t)g_runtime_active_slot_index][0];
}

/* 0x122a0. Clear a page's secondary highlights, then redraw one group. */
void select_runtime_slot_group(uint16_t group, int16_t page)
{
    int16_t index = (int16_t)((page - 1) * SLOT_GROUP_SIZE);
    int32_t end = page * SLOT_GROUP_SIZE;
    int16_t slot;

    while (index < end) {
        g_runtime_slot_records[index][13] = 0;
        draw_button_11e7c(index);
        index = (int16_t)(index + 1);
    }
    if (group == 0)
        return;

    index = 0;
    while (--group != 0) {
        while (g_runtime_slot_groups[index] != SLOT_GROUP_END)
            index = (int16_t)(index + 1);
        index = (int16_t)(index + 1);
    }
    while ((slot = g_runtime_slot_groups[index]) != SLOT_GROUP_END) {
        g_runtime_slot_records[slot][13] = 1;
        draw_button_11e7c(slot);
        index = (int16_t)(index + 1);
    }
}

/* 0x12f18. Restore or apply the cockpit stores panel selection. */
void select_cockpit_stores_panel(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_alert_enabled = 1;
        *active_slot_flag() = 1;
        g_cockpit_stores_panel = 2;
        select_runtime_slot_group(1, 1);
        return;
    }
    g_cockpit_alert_enabled = *active_slot_flag();
    select_runtime_slot_group(g_cockpit_alert_enabled != 0, 1);
    g_cockpit_stores_panel = 2;
}

/* 0x1303c. Step the cockpit range once and release the momentary button. */
void step_cockpit_range(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    if (g_cockpit_range_index != 4) {
        if (g_cockpit_range_toggle_enabled)
            toggle_page_button(4, 0);
        g_cockpit_range_index = (int8_t)(g_cockpit_range_index + 1);
    }
    set_runtime_slot_flag((int16_t)g_runtime_active_slot_index, 0);
}

typedef struct {
    uint8_t preceding_fields[0x22];
    uint8_t lock_flags;
} ef_entry_lock_fields;

EF_STATIC_ASSERT(entry_lock_flags_offset, offsetof(ef_entry_lock_fields, lock_flags) == 0x22);

/* 0x13510. Apply the entry lock mode to the current record. */
void select_entry_lock_mode(void)
{
    ef_entry_lock_fields *entry;

    if (g_runtime_reinitializing_slots || !g_tactical_entry_retains_lock) {
        set_runtime_slot_flag((int16_t)g_runtime_active_slot_index, 0);
        g_entry_lock_mode = 0;
        return;
    }
    entry = ef_guest_memory_ptr(g_active_entry_block);
    entry->lock_flags &= 0x8fu;
    entry->lock_flags |= *active_slot_flag() ? 0x30u : 0x20u;
    if ((entry->lock_flags & 0x70u) == 0x30u) {
        g_entry_lock_mode = 4;
        return;
    }
    g_entry_lock_mode = 0;
    toggle_page_button(4, 1);
}

/* 0x13a50. Apply the map-centering button to the moving-map panel. */
void select_cockpit_map_centering(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_map_centered = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_cockpit_map_centered = *active_slot_flag();
    if (g_cockpit_map_centered)
        select_runtime_slot_group(3, 2);
    g_cockpit_map_panel = 11;
}

/* 0x1f910. Reset the scrolling text box, restoring its last queued text. */
void reset_cockpit_scroll_text(void)
{
    highlight_widget_22e98(2);
    g_scroll_text_cursor = 0;
    g_scroll_text_row = 0;
    g_scroll_text_column = 0;
    if (!g_scroll_text_queue_count)
        push_event_1f878(g_scroll_last_text ? g_scroll_last_text :
                        (ef_addr32)(uintptr_t)g_scroll_default_text);
}

/* 0x13d8c. Open the scrolling text panel and clear its radar-page highlights. */
void select_cockpit_text_panel(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    g_cockpit_radar_panel = 3;
    reset_cockpit_scroll_text();
    select_runtime_slot_group(0, 3);
}

/* 0x13e14. Toggle radar page controls or restore them during slot refresh. */
void select_cockpit_radar_panel(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_radar_panel = 7;
        g_cockpit_radar_page_enabled = 1;
        *active_slot_flag() = 1;
        select_runtime_slot_group(4, 3);
        g_radar_range_index = 0;
        return;
    }
    if (g_cockpit_radar_panel == 7 || !g_scene_transition_flags)
        g_cockpit_radar_page_enabled = (uint8_t)(1 - g_cockpit_radar_page_enabled);
    select_runtime_slot_group(g_cockpit_radar_page_enabled ? 4 : 0, 3);
    g_cockpit_radar_panel = 7;
}
