/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* For each callback, check the original call sites and use the named
 * declaration that matches the callee's registers and stack arguments.
 * Bind unrecovered targets in ef_abi.h and keep reads that occur after a
 * callback, since the callback can change the selection. */

/* 0x4c610, 37 bytes: 16-bit map selection toggles as 1 - old. */
void mp_cycle_map_4c610(void)
{
    uint16_t mode = g_map_marker_labels_shown;

    g_map_markers_changed = 1u;
    g_planner_map_changed = 1u;
    g_map_marker_labels_shown = (uint16_t)(1u - mode);
}

/* 0x4bc40, 62 bytes: dispatch zoom by the map's one-based mode. */
void mp_zoom_in_map_4bc40(ef_addr32 widget)
{
    /* Each original CMP loads the byte again after a possible callback. */
    if (g_planner_mode == 1u)
        update_marker_4bc80(widget);
    if (g_planner_mode == 2u)
        check_flags_4be88(widget);
    if (g_planner_mode == 4u)
        adjust_route_view_4dcd8(widget);
}

/* 0x4bec0, 45 bytes: dirty or mode-selected map needs redraw. */
/* The widget arrives in EAX, but neither this body nor mpMapSelect reads it. */
void mp_redraw_map_4bec0(void)
{
    if (g_planner_map_changed || g_planner_flags_mode) {
        draw_active_marker_e5088();
        mp_map_select_4bef0();
        g_planner_map_changed = 0u;
    }
}

/* 0x4bef0, 42 bytes: redraw map layers and, for mode 4, height widgets. */
void mp_map_select_4bef0(void)
{
    /* Original EBX/EAX/EDX: 137960, 137980, 137988. */
    draw_map_layers_4bf1c(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_targets),
        ef_guest_address(&g_campaign_groups));
    if (g_planner_mode == 4u)
        draw_route_overlay_4e360();
}

static void increment_three_way_flag(uint32_t address)
{
    uint8_t value = EF_U8(address);

    g_map_markers_changed = 1u;
    g_planner_map_changed = 1u;
    value = (uint8_t)(value + 1u);
    EF_U8(address) = value;
    if (value == 3u)
        EF_U8(address) = 0u;
}

/* 0x4c638, 50 bytes: EWR overlay cycles 0,1,2 (other bytes wrap). */
void mp_ewr_coverage_4c638(void)
{
    increment_three_way_flag(0x1a559du);
}

/* 0x4c66c, 50 bytes: flags overlay has its own three-way state. */
void mp_toggle_flags_4c66c(void)
{
    increment_three_way_flag(0x1a559eu);
}

/* 0x4dae8, 100 bytes: clear the selected route only if it is unlocked,
 * there is an active object and the selected index is not 0xff. */
void mp_clear_wp_route_4dae8(void)
{
    uint8_t index;
    uint8_t item;
    ef_addr32 node;
    if (g_tactical_reset_mode == 0u) {
        update_dialog_bindings(0x132351u, 0x132373u);
        return;
    }
    if (g_assignment_selected_record == 0u)
        return;
    index = g_planner_flight_cursor;
    item = EF_U8(0x1a5544u + index);
    if (item == 0xffu)
        return;
    g_assignment_current_byte = item;
    node = find_named_or_abort_a46cc(0x184b1cu);
    clear_children_dirty(node);
    /* Clearing the children can change the selection. */
    index = g_planner_flight_cursor;
    enable_widget_a72d8(EF_U32(0x1a5558u + 4u * index));
}

/* 0x4e768, 79 bytes: reset 24 waypoint heights to 1000; entry zero
 * remains untouched. The original redraw uses EAX=0 and 0x4e7b8. */
void mp_redraw_wp_heights_4e768(void)
{
    uint32_t i;
    g_planner_map_changed = 1u;
    for (i = 1u; i < 25u; ++i) {
        EF_U8(0x1a5672u + i) = 0x11u;
        EF_U32(0x1a560au + i * 4u) = 1000u;
    }
    g_route_selected_slot = 1u;
    g_tactical_status_changed = 0u;
    EF_U8(0x1a5709u) = 0u;
    show_waypoint_height(0u);
}

/* 0x4eb78, 19 bytes: this named 'IncSpeed' callback toggles zoom mode. */
uint32_t mp_inc_speed_4eb78(void)
{
    uint8_t mode = g_planner_height_zoom != 1u;
    g_planner_height_zoom = mode;
    return mode;
}

/* 0x4ec14, 46 bytes: speed adds 60 with 16-bit wrapping first and only
 * then checks against 900. This deliberately retains the wrap behavior. */
void mp_dec_speed_4ec14(void)
{
    uint16_t speed = (uint16_t)(g_route_speed + 60u);
    g_route_speed = speed;
    if (speed > 900u)
        g_route_speed = 900u;
    update_route_summary();
}

/* 0x4be88, 56 bytes. */
void check_flags_4be88(ef_addr32 object)
{
    uint16_t flags = EF_U16(object + 0xa7u);

    if ((flags & 0x1000u) != 0)
        return;
    if ((flags & 0x10u) == 0)
        return;
    guest_fn_4ce4c(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_targets));
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x4c6a0, 119 bytes. Zoom the active map widget out by 0.2 while below 4.0
 * and publish the resulting zoom level as a float. */
void mp_zoom_out_map_4c6a0(void)
{
    ef_addr32 map = find_named_or_abort_a46cc(g_planner_mode == 0u ? 0x00184c38u : 0x00184a40u);

    if (EF_F64(map + 0x9fu) < 4.0) {
        set_record_scale_a56b0(map, EF_F64(map + 0x9fu) + 0.2);
        set_record_offsets_a5508(map, 0xc8, 0xc8);
    }
    *(float *)ef_guest_memory_ptr(0x001a53dfu) = (float)((EF_F64(map + 0x9fu) + (-1.0)) * 0.5 + 1.0);
}

/* 0x4c718, 115 bytes. Zoom the active map widget in by 0.2 while above 1.0
 * and publish the resulting zoom level as a float. */
void mp_strike_list_selected_4c718(void)
{
    ef_addr32 map = find_named_or_abort_a46cc(g_planner_mode == 0u ? 0x00184c38u : 0x00184a40u);

    if (1.0 < EF_F64(map + 0x9fu)) {
        set_record_scale_a56b0(map, EF_F64(map + 0x9fu) + (-0.2));
        set_record_offsets_a5508(map, 0xc8, 0xc8);
    }
    *(float *)ef_guest_memory_ptr(0x001a53dfu) = (float)((EF_F64(map + 0x9fu) + (-1.0)) * 0.5 + 1.0);
}
