/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

enum {
    SLOT_GROUP_SIZE = 18,
    SLOT_GROUP_END = -1
};

#ifndef EF_DECOMP_NATIVE
extern uint8_t g_runtime_slot_records[54][29];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint16_t g_current_button;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_runtime_slot_groups[28];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_entry_lock_mode;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_stores_panel;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_map_panel;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_radar_panel;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_entry_retains_lock;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_radar_range_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_scroll_default_text[17];
#endif

static uint8_t *active_slot_flag(void)
{
    return &g_runtime_slot_records[(int16_t)g_current_button][0];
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
        g_radar_page_enabled = 1;
        *active_slot_flag() = 1;
        g_cockpit_stores_panel = 2;
        select_runtime_slot_group(1, 1);
        return;
    }
    g_radar_page_enabled = *active_slot_flag();
    select_runtime_slot_group(g_radar_page_enabled != 0, 1);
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
    set_runtime_slot_flag((int16_t)g_current_button, 0);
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
        set_runtime_slot_flag((int16_t)g_current_button, 0);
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
                        ef_guest_address(g_scroll_default_text));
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

/* Cockpit MFD buttons. Each callback runs once with
 * g_runtime_reinitializing_slots set to restore its default, and
 * otherwise when its button is pressed; *active_slot_flag() is the
 * button's latched state. */

#ifndef EF_DECOMP_NATIVE
extern uint8_t g_mfd_attitude_ball[3];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_mfd2_enabled;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_mfd3_enabled;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tiald_fov_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tiald_fov_codes[3];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_range_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_show_ground_contacts;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_tactical_show_air_contacts;
#endif

enum {
    ENTRY_LOCK_FLAGS = 0x22,
    LOCK_FOV_MASK = 0x0c,
    LOCK_FIELD_OF_VIEW = 0x02,
    LOCK_TRACK_MASK = 0x70,
    LOCK_TRACK_COARSE = 0x30,
    LOCK_TRACK_FINE = 0x40,
    LOCK_LASER = 0x80,
    OBJECT_ECM = 0x141,
    TIALD_FOV_COUNT = 3,
    JTIDS_MAX_RANGE = 6,
    DASS_MAX_RANGE = 3
};

static void release_active_slot(void)
{
    set_runtime_slot_flag((int16_t)g_current_button, 0);
}

/* The TIALD buttons work only while the tactical entry keeps its lock. */
static int tiald_unavailable(void)
{
    return g_runtime_reinitializing_slots || !g_tactical_entry_retains_lock;
}

static uint8_t *entry_lock_flags(void)
{
    return &EF_U8(g_active_entry_block + ENTRY_LOCK_FLAGS);
}

/* 0x130a0. REICHWEITE VERRINGERN: step the radar range down. */
void decrease_cockpit_range(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_range_index = 0;
        *active_slot_flag() = 0;
        return;
    }
    if (g_cockpit_range_index != 0) {
        if (g_cockpit_range_toggle_enabled)
            toggle_page_button(4, 0);
        g_cockpit_range_index = (int8_t)(g_cockpit_range_index - 1);
    }
    release_active_slot();
}

/* 0x12f9c. AUTOM. REICHWEITENEINSTELLUNG: automatic radar range. */
void select_auto_range(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_range_toggle_enabled = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_cockpit_range_toggle_enabled = *active_slot_flag();
}

/* 0x13188. PRIORITAET. */
void select_radar_priority(void)
{
    if (g_runtime_reinitializing_slots) {
        g_radar_priority_mode = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_radar_priority_mode = *active_slot_flag();
}

/* 0x13148. ZIELDATEN: momentary target data refresh. */
void show_target_data(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    refresh_for_mode_65a50();
    release_active_slot();
}

/* 0x12fec. SEA EAGLE. */
void select_sea_eagle(void)
{
    if (g_runtime_reinitializing_slots) {
        g_radar_surface_mode = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_radar_surface_mode = *active_slot_flag();
}

/* 0x13108. L/L-RAKETE: momentary air-to-air missile selection. */
void select_air_to_air_missile(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    switch_player_mode_17f10();
    release_active_slot();
}

/* 0x131d8. HOEHENRADAR. */
void select_height_radar(void)
{
    if (g_runtime_reinitializing_slots) {
        g_radar_scan_mode = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_radar_scan_mode = *active_slot_flag() != 0;
}

/* 0x13234. ABSCHNITTSRADAR. */
void select_sector_radar(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    g_radar_scan_mode = *active_slot_flag() ? 2 : 0;
}

/* 0x1332c. HORIZONTKUGEL on the first MFD. */
void select_mfd1_attitude_ball(void)
{
    if (g_runtime_reinitializing_slots) {
        g_mfd_attitude_ball[0] = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_mfd_attitude_ball[0] = *active_slot_flag();
}

/* 0x1337c. ZOOM. */
void select_radar_zoom(void)
{
    if (g_runtime_reinitializing_slots) {
        g_radar_zoom = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_radar_zoom = *active_slot_flag();
}

/* 0x132f8. BLICK NACH UNTEN. */
void select_view_down(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    g_cockpit_tilt_index = 2;
}

/* 0x132c0. BLICK NACH VORN, the default view. */
void select_view_forward(void)
{
    if (g_runtime_reinitializing_slots)
        *active_slot_flag() = 1;
    g_cockpit_tilt_index = 1;
}

/* 0x1328c. BLICK NACH OBEN. */
void select_view_up(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    g_cockpit_tilt_index = 0;
}

/* 0x133cc. MFD EIN/AUS for the second MFD. */
void toggle_mfd2(void)
{
    if (g_runtime_reinitializing_slots) {
        g_mfd2_enabled = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_mfd2_enabled = *active_slot_flag();
}

/* 0x1341c. TIALD-KAMERA: cycle the camera field of view. */
void cycle_tiald_camera(void)
{
    uint8_t *flags;

    release_active_slot();
    if (tiald_unavailable()) {
        g_tiald_fov_index = 0;
        return;
    }
    g_tiald_fov_index = (uint8_t)((g_tiald_fov_index + 1u) % TIALD_FOV_COUNT);
    flags = entry_lock_flags();
    *flags = (uint8_t)((*flags & ~LOCK_FOV_MASK)
        | ((g_tiald_fov_codes[g_tiald_fov_index] & 3u) << 2));
}

/* 0x134a0. TIALD-SICHTBEREICH. */
void select_tiald_field_of_view(void)
{
    uint8_t *flags;

    if (tiald_unavailable()) {
        release_active_slot();
        return;
    }
    flags = entry_lock_flags();
    *flags = (uint8_t)((*flags & ~LOCK_FIELD_OF_VIEW)
        | (*active_slot_flag() ? LOCK_FIELD_OF_VIEW : 0));
}

/* 0x135cc. TIALD-ZIELVERFOLGUNG - FEINEINSTELLUNG: switch between
 * coarse (3) and fine (4) tracking. */
void toggle_tiald_fine_tracking(void)
{
    uint8_t *flags;

    if (tiald_unavailable()) {
        release_active_slot();
        g_entry_lock_mode = 0;
        return;
    }
    if (g_entry_lock_mode == 4) {
        flags = entry_lock_flags();
        *flags = (uint8_t)((*flags & ~LOCK_TRACK_MASK) | LOCK_TRACK_FINE);
        g_entry_lock_mode = 3;
        return;
    }
    if (g_entry_lock_mode == 3) {
        flags = entry_lock_flags();
        *flags = (uint8_t)((*flags & ~LOCK_TRACK_MASK) | LOCK_TRACK_COARSE);
        g_entry_lock_mode = 4;
    }
    release_active_slot();
}

/* 0x13664. TIALD-LASER. */
void select_tiald_laser(void)
{
    uint8_t *flags;

    if (tiald_unavailable()) {
        release_active_slot();
        return;
    }
    flags = entry_lock_flags();
    *flags = (uint8_t)((*flags & ~LOCK_LASER) | (*active_slot_flag() ? LOCK_LASER : 0));
}

/* 0x13988. KARTE: show the moving map on the second MFD. */
void select_cockpit_map(void)
{
    if (g_runtime_reinitializing_slots) {
        g_tactical_compact_display = 1;
        *active_slot_flag() = 1;
    } else {
        g_tactical_compact_display = *active_slot_flag();
    }
    g_cockpit_map_panel = 11;
    select_runtime_slot_group(2, 2);
}

/* 0x13a00. KARTENZOOM. */
void select_cockpit_map_zoom(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_map_scale_option = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_cockpit_map_scale_option = *active_slot_flag();
}

/* 0x13c0c. WEGMARKEN: draw the route waypoints. */
void select_map_waypoints(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_route_option_a = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_cockpit_route_option_a = *active_slot_flag();
}

/* 0x13c5c. ZIEL: draw the target. */
void select_map_target(void)
{
    if (g_runtime_reinitializing_slots) {
        g_cockpit_route_option_b = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_cockpit_route_option_b = *active_slot_flag();
}

enum {
    STATION_COUNT = 20,
    WEAPON_CATEGORY_LASER_GUIDED = 3,
    OBJECT_STATIONS = 0x198,
    OBJECT_SELECTED_STATION = 0x1d7,
    ENTRY_FLAGS_HIGH = 0x23,
    ENTRY_POSITION_VALID = 0x10,
    TIALD_NEAR_RANGE = 0x2c79,
    TIALD_PROJECTION = 0x11ca
};

static uint8_t station_weapon_category(ef_addr32 object, int16_t station)
{
    int8_t type = (int8_t)EF_U8(object + OBJECT_STATIONS + (uint32_t)(station * 3) + 3u);

    return EF_U8(0x0012bc97u + (uint32_t)(type * 0x91));
}

/* 0x136d4. Select a laser-guided station and aim the TIALD at the next
 * waypoint, or a fixed distance ahead when the waypoint is far away. */
uint8_t aim_tiald_at_waypoint(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(g_watched_unit);
    int16_t station;
    int32_t point[3];
    int16_t angles[2];
    ef_addr32 entry;
    uint8_t waypoint;

    if (object == 0)
        return 0;
    station = (int8_t)EF_U8(object + OBJECT_SELECTED_STATION);
    if (station_weapon_category(object, station) != WEAPON_CATEGORY_LASER_GUIDED)
        station = next_station_of_category(WEAPON_CATEGORY_LASER_GUIDED);
    g_cockpit_mode = 4;
    g_key_bindings_ready = 1;
    set_secondary_object_byte((uint8_t)station);

    entry = g_active_entry_block;
    if (EF_U8(entry + ENTRY_LOCK_FLAGS) & LOCK_LASER)
        return 1;
    waypoint = EF_FLIGHT_GROUP(g_active_group)->waypoint;
    waypoint_position_84e3c(ef_guest_address(point),
        (uint32_t)(int32_t)g_watched_unit, waypoint);
    if (approx_length_b3988((uint32_t)(point[0] - g_player_x),
            (uint32_t)(point[1] - g_player_y)) < TIALD_NEAR_RANGE) {
        point[2] = point[1];
    } else {
        angles[0] = 0;
        angles[1] = g_view_heading;
        point[0] = g_player_x;
        point[2] = g_player_y;
        point[1] = 0;
        advance_position_cef3c((uint32_t)(uintptr_t)point, (uint32_t)(uintptr_t)angles,
            TIALD_PROJECTION);
    }
    point[1] = -(int32_t)cell_distance_at_7b16c(
        (uint32_t)(int32_t)(int16_t)(g_scene_metric_ref_packed >> 16), point[0], point[2]);
    EF_S32(entry) = (int32_t)((uint32_t)point[0] << 8);
    EF_S32(entry + 4u) = (int32_t)((uint32_t)point[1] << 8);
    EF_U8(entry + ENTRY_FLAGS_HIGH) |= ENTRY_POSITION_VALID;
    EF_S32(entry + 8u) = (int32_t)((uint32_t)point[2] << 8);
    return 1;
}

/* 0x13854. TIALD: take the pod into use, or hand its buttons back. */
void select_tiald(void)
{
    if (g_runtime_reinitializing_slots) {
        g_tactical_entry_retains_lock = 0;
        *active_slot_flag() = 0;
        return;
    }
    g_tactical_entry_retains_lock = *active_slot_flag();
    if (!g_tactical_entry_retains_lock) {
        toggle_page_button(1, 1);
        toggle_page_button(2, 1);
        toggle_page_button(3, 1);
        toggle_page_button(4, 1);
        toggle_page_button(5, 1);
        return;
    }
    if (unit_has_slot_84a80(g_watched_unit) == 1) {
        if (aim_tiald_at_waypoint())
            return;
        release_active_slot();
        g_tactical_entry_retains_lock = 0;
        return;
    }
    g_tactical_entry_retains_lock = 0;
    release_active_slot();
}

/* 0x13cac. HORIZONTKUGEL on the second MFD. */
void select_mfd2_attitude_ball(void)
{
    if (g_runtime_reinitializing_slots) {
        g_mfd_attitude_ball[1] = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_mfd_attitude_ball[1] = *active_slot_flag();
}

/* 0x13abc. JTIDS-REICHWEITE ERHOEHEN. */
void increase_jtids_range(void)
{
    if (g_runtime_reinitializing_slots) {
        g_tactical_range_index = JTIDS_MAX_RANGE;
        *active_slot_flag() = 0;
        return;
    }
    if (g_tactical_range_index < JTIDS_MAX_RANGE)
        g_tactical_range_index++;
    release_active_slot();
}

/* 0x13b18. JTIDS-REICHWEITE VERRINGERN. */
void decrease_jtids_range(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    if (g_tactical_range_index != 0)
        g_tactical_range_index--;
    release_active_slot();
}

/* 0x13bbc. JTIDS - NUR LUFTZIELE. */
void select_jtids_air_contacts(void)
{
    if (g_runtime_reinitializing_slots) {
        g_tactical_show_air_contacts = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_tactical_show_air_contacts = *active_slot_flag();
}

/* 0x13b6c. JTIDS - NUR BODENZIELE. */
void select_jtids_ground_contacts(void)
{
    if (g_runtime_reinitializing_slots) {
        g_tactical_show_ground_contacts = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_tactical_show_ground_contacts = *active_slot_flag();
}

/* 0x13cfc. MFD EIN/AUS for the third MFD. */
void toggle_mfd3(void)
{
    if (g_runtime_reinitializing_slots) {
        g_mfd3_enabled = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_mfd3_enabled = *active_slot_flag();
}

/* 0x13eb4. DASS-REICHWEITE ERHOEHEN. */
void increase_dass_range(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    if (g_radar_range_index < DASS_MAX_RANGE)
        g_radar_range_index++;
    release_active_slot();
}

/* 0x13f08. DASS-REICHWEITE VERRINGERN. */
void decrease_dass_range(void)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    if (g_radar_range_index != 0)
        g_radar_range_index--;
    release_active_slot();
}

/* 0x14ba0. ECM: latch the button and copy it to the player object. */
void select_ecm(void)
{
    ef_addr32 object;

    if (g_runtime_reinitializing_slots) {
        g_ecm_enabled = 0;
        *active_slot_flag() = 0;
    } else {
        g_ecm_enabled = *active_slot_flag();
    }
    object = lookup_filtered_indexed_object(g_watched_unit);
    if (object != 0)
        EF_U8(object + OBJECT_ECM) = g_ecm_enabled;
}

/* Third-MFD pages; the radar-panel byte selects which one is drawn. */
static void show_third_mfd_page(uint8_t panel, uint16_t group)
{
    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    g_cockpit_radar_panel = panel;
    select_runtime_slot_group(group, 3);
}

/* 0x13dd4. TRIEBWERKE. */
void show_engine_page(void) { show_third_mfd_page(1, 0); }

/* 0x13d4c. ZULADUNG. */
void show_stores_page(void) { show_third_mfd_page(4, 0); }

/* 0x13f5c. FUEL. */
void show_fuel_page(void) { show_third_mfd_page(9, 0); }

/* 0x13f9c. AUTOPILOT-SETUP. */
void show_autopilot_page(void) { show_third_mfd_page(8, 5); }

/* 0x14c0c. HORIZONTKUGEL on the third MFD. */
void select_mfd3_attitude_ball(void)
{
    if (g_runtime_reinitializing_slots) {
        g_mfd_attitude_ball[2] = 1;
        *active_slot_flag() = 1;
        return;
    }
    g_mfd_attitude_ball[2] = *active_slot_flag();
}
