/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/campaign_targets.h"
#include "ef_structs/widget_links.h"

#define NAME_MISSION_SELECT 0x00180550u
#define NAME_ONE            0x00180580u
#define NAME_TARGET_ZOOM    0x001805fcu
#define NAME_DEBRIEF        0x00180728u
#define DEFAULT_MAP_IMAGE   0x00180740u
#define NAME_MAP_MODES      0x0018077cu
#define DEFAULT_MISSION     0x00180818u
#define NAME_TARGET         0x00180848u
#define NAME_MAP            0x00180850u
#define NAME_TIME_ADJUST    0x00180880u
#define NAME_VIEW_EIGHT     0x0018088cu
#define NAME_PERFORMANCE    0x0018093cu
#define PERCENT_FORMAT      0x00180948u
#define NAME_PICK_OPTION    0x00180950u
#define NAME_TIME_DISPLAY   0x0018095cu
#define NAME_TIME_TEXT      0x00180968u
#define TIME_FORMAT         0x00180974u

#define WIDGET_Y            0x45u
#define MAP_WIDGET_OFFSET   0x9fu
#define MAP_MARKER_COUNT    0x1cu
#define MAP_MARKERS         0x20u
#define GROUP_ENTRIES       0x13u
#define GROUP_ENTRY_SIZE    0x7cu

static uint32_t widget_id(ef_addr32 widget)
{
    return EF_U8(widget + offsetof(ef_widget_link, id));
}

static ef_addr32 find_child(ef_addr32 parent, ef_addr32 child)
{
    return find_widget_checked_a78bc(find_named_or_abort_a46cc(parent), child);
}

static void prepare_loaded_campaign(void)
{
    int16_t i;

    if (g_reference_copy_mode == 1) {
        for (i = 0; i < g_campaign_launch_group_count; ++i) {
            ef_addr32 group = g_campaign_launch_group;
            ef_addr32 entries;

            if (group == 0)
                continue;
            entries = EF_U32(group + GROUP_ENTRIES);
            if (entries != 0)
                EF_U8(entries + i * GROUP_ENTRY_SIZE) = 0;
        }
    }

    g_tactical_action_enabled = 0;
    g_campaign_render_flags &= 0x7f;
    release_parser_buffers();
    g_target_view_mode = 0;
    g_campaign_target_refresh_mode = 0;
    g_route_target_slot = -1;
    if (g_campaign_conflict == 0 && g_campaign_load_mode == 0) {
        for (i = 0; i < (int16_t)g_debrief_player_group; ++i)
            g_campaign_previous_slots = (uint16_t)(g_campaign_previous_slots + g_match_group_sizes[i]);
        g_campaign_external_slot = (uint16_t)(g_campaign_previous_slots + g_external_grid_count);
        update_sound_chain_9ab30();
        rebuild_tables_ca7e0();
        advance_counters_b0404();
    } else {
        reset_words_45694();
        g_runtime_input_byte_c = 0;
        g_campaign_start_minutes = 0;
    }
    g_campaign_session_time = get_time_seconds_a4574(0) | 1u;
    set_patch_dword_a45e4(0, 0, 0, 0, g_campaign_session_time);
    initialize_global_node_state();
}

static void refresh_loaded_missions(void)
{
    ef_addr32 widget;
    int16_t height;

    fill_mission_list_94fc();
    g_target_group_index = g_campaign_target_choices[0].group;
    g_target_member_index = g_campaign_target_choices[0].member;
    g_reference_mirror[3] = 0;
    g_ui_alternate_message = 0;
    g_reference_mirror[2] = (uint8_t)g_target_member_index;
    g_reference_copy_mode = 0;
    EF_U16(ef_guest_address(g_reference_mirror)) = (uint16_t)g_target_group_index;
    fill_mission_overview_9820();
    fill_mission_brief_9ea0();
    show_preview_picture_41314(DEFAULT_MAP_IMAGE);
    memcpy_dc832(ef_guest_address(g_campaign_map_filename), DEFAULT_MAP_IMAGE, 10);

    widget = find_named_or_abort_a46cc(NAME_PICK_OPTION);
    height = g_runtime_input_byte_c != 0 ? 0xa4 : 0x90;
    resize_widget_a520c(widget, EF_S16(widget + WIDGET_Y), height, 0);
    if (g_runtime_input_byte_c != 0) {
        const ef_war_track_point *last;

        refresh_flagged_object_a4b08(find_named_or_abort_a46cc(NAME_MAP));
        activate_widget_a4cb4(widget_id(find_named_or_abort_a46cc(NAME_DEBRIEF)));
        last = &g_war_track[g_war_track_count - 1];
        g_war_end_minute = last->minute;
        g_war_end_hour = last->hour;
        layout_slot_widgets_c768((uint32_t)(int32_t)(int16_t)g_debrief_player_group);
        g_debrief_group = g_debrief_player_group;
        clear_word_tables_92f0();
        draw_page_entries_c8e8();
        update_match_ratio_c964();
        run_named_widget_a5bc();
    }
}

static void refresh_map_layer_options(void)
{
    /* Automatic, so native builds can take the mapped flag addresses. */
    const struct {
        ef_addr32 name;
        const int16_t *shown;
    } layers[] = {
        { 0x00180788u, &g_map_show_nato },
        { 0x00180790u, &g_map_show_russian },
        { 0x00180798u, &g_map_show_neutral },
        { 0x001807a0u, &g_map_show_airdef },
        { 0x001807a8u, &g_map_show_airsup },
        { 0x001807b0u, &g_map_show_navy },
        { 0x001807b8u, &g_map_show_comms },
        { 0x001807c0u, &g_map_show_supply },
        { 0x001807c8u, &g_map_show_polit },
    };
    unsigned i;

    for (i = 0; i < sizeof(layers) / sizeof(layers[0]); ++i) {
        ef_addr32 widget = find_child(NAME_MAP_MODES, layers[i].name);

        if (*layers[i].shown != 0)
            enable_widget_a72d8(widget);
        else
            clear_widget_dirty(widget);
    }
}

/* Preserve the x87 conversion of a map coordinate to an integer,
 * including the indefinite result for out-of-range values. */
static int32_t truncate_map_index(double value);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux truncate_map_index = \
    "call truncate_9d72c" \
    "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_map_index(double value)
{
    if (!(value > -2147483649.0 && value < 2147483648.0))
        return (-2147483647 - 1);
    return (int32_t)value;
}
#endif

static void save_loaded_map_position(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(NAME_MAP);
    int16_t i;

    EF_U16(ef_guest_address(&g_frontend_selected_pair)) =
        (uint16_t)truncate_map_index(((*(const double *)ef_guest_memory_ptr(widget + MAP_WIDGET_OFFSET)) + g_campaign_map_index_bias)
                                      * g_campaign_map_index_scale + 1.0);
    if (g_current_map_record != 0) {
        for (i = 0; i < EF_S16(g_current_map_record + MAP_MARKER_COUNT); ++i) {
            const ef_campaign_map_marker *markers = (const ef_campaign_map_marker *)
                ef_guest_memory_ptr(EF_U32(g_current_map_record + MAP_MARKERS));
            g_saved_marker_positions[i].x = markers[i].x;
            g_saved_marker_positions[i].y = markers[i].y;
        }
    }
}

/* 0xbfcc, 1477 bytes. Load or resume the campaign, refresh the mission and
 * map widgets, rebuild completion records and snapshot the map markers. */
void load_saved_campaign_bfcc(void)
{
    char buffer[64];
    ef_addr32 text = ef_guest_address(buffer);
    ef_addr32 dialog, widget;

    g_map_zoom_mode = 0;
    if (g_ui_alternate_message != 6)
        prepare_loaded_campaign();

    g_reference_copy_mode = 0;
    g_ui_alternate_message = 0;
    g_camera_view_keep_target_yaw = 1;
    init_screen_413b0();
    if (g_performance_display != 0) {
        dialog = find_named_or_abort_a46cc(NAME_PERFORMANCE);
        widget = find_widget_checked_a78bc(dialog, NAME_PERFORMANCE);
        guest_sprintf_a4342(text, PERCENT_FORMAT, (int32_t)g_performance_value);
        show_widget_a7588(widget, text);
        activate_widget_a4cb4(widget_id(dialog));
    }

    refresh_loaded_missions();
    g_frontend_connection_mode = 3;
    guest_sprintf_a4342(ef_guest_address(g_config_file_name), DEFAULT_MISSION);
    refresh_map_layer_options();
    enable_widget_a72d8(find_child(NAME_MISSION_SELECT, NAME_ONE));
    enable_widget_a72d8(find_child(NAME_TARGET_ZOOM, NAME_TARGET));

    widget = find_child(NAME_TIME_DISPLAY, NAME_TIME_TEXT);
    guest_sprintf_a4342(text, TIME_FORMAT, 0, (int32_t)g_campaign_hour,
                       (int32_t)g_campaign_minute, 0);
    show_widget_a7588(widget, text);
    clear_widget_words_a56f8(find_named_or_abort_a46cc(NAME_MISSION_SELECT));
    apply_a5ef8_a6018(NAME_MISSION_SELECT);

    set_word_41eeda();
    release_pointer_b1a3c(ef_guest_address(&g_completion_entries));
    g_completion_entries = alloc_completion_array_b00d0(
        ef_guest_address(&g_group_list_head), ef_guest_address(&g_completion_entry_limit));
    set_word_41eeda();

    if (g_target_window_open == 0 && g_runtime_input_byte_c == 0) {
        if ((int16_t)max_difference_50770() > g_tactical_lookup_count) {
            refresh_widget_507dc();
        } else {
            find_child(NAME_TIME_ADJUST, NAME_VIEW_EIGHT);
            gpwClosePilots();
        }
    }
    save_loaded_map_position();
}
