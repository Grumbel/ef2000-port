/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The mode chosen on the start screen. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x45a4, 401 bytes. Read the default record and derive the chord mode from its two fields. */
void select_mode_from_record_45a4(void)
{
    uint8_t path[0x50];
    int16_t first = 0;
    int16_t third = 0;
    int16_t category = 0;
    int16_t fourth = 0;
    uint16_t group_a = 0;
    uint16_t group_b = 0;
    uint16_t group_c = 0;
    uint16_t sel_d = 0;
    uint16_t sel_e = 0;
    uint16_t sel_f = 0;

    build_default_path_9c980(ef_guest_address(path));
    guest_fn_9ca57(ef_guest_address(path), 0x0017f6a4u);
    guest_fn_9ca57(ef_guest_address(path), 0x00125828u);
    read_four_words_105a4(ef_guest_address(&first), ef_guest_address(&category),
                   ef_guest_address(&third), ef_guest_address(&fourth),
                   ef_guest_address(path));
    if ((category >= 5 && category < 8) || (category > 0x13 && category <= 0x15))
        group_a = 1;
    else if (category >= 8 && category <= 0x13)
        group_b = 1;
    else
        group_c = 1;
    if (fourth == 2)
        sel_d = 1;
    else if (fourth == 1)
        sel_e = 1;
    else
        sel_f = 1;
    if (group_a && sel_d) g_marker_selection_value = 9;
    if (group_a && sel_e) g_marker_selection_value = 7;
    if (group_a && sel_f) g_marker_selection_value = 8;
    if (group_b && sel_d) g_marker_selection_value = 3;
    if (group_b && sel_e) g_marker_selection_value = 1;
    if (group_b && sel_f) g_marker_selection_value = 2;
    if (group_c && sel_d) g_marker_selection_value = 6;
    if (group_c && sel_e) g_marker_selection_value = 4;
    if (group_c && sel_f) g_marker_selection_value = 5;
}

/* 0x4738, 321 bytes. Reset the menu: read the clicked mode widget, load the record and refresh. */
void reset_menu_state_4738(void)
{
    ef_addr32 root;
    int32_t index;

    root = find_named_or_abort_a46cc(0x0017f6acu);
    if ((EF_U8(guest_select_dialog_widget(root, 0x0017f6b8u) + 0x1du) & 1u) != 0)
        g_difficulty_word = 1;
    root = find_named_or_abort_a46cc(0x0017f6acu);
    if ((EF_U8(guest_select_dialog_widget(root, 0x0017f6c0u) + 0x1du) & 1u) != 0)
        g_difficulty_word = 2;
    root = find_named_or_abort_a46cc(0x0017f6acu);
    if ((EF_U8(guest_select_dialog_widget(root, 0x0017f6c4u) + 0x1du) & 1u) != 0)
        g_difficulty_word = 3;
    /* ORIGINAL BUG: the word at 0x121e44 is written but its high word (0x121e46) is read. */
    index = g_arcade_mission - 1;
    copy_string_9d749(0x00125828u, g_difficulty_row_pool + (uint32_t)(index * 0x4c) + 0x3au);
    select_mode_from_record_45a4();
    EF_U32(lookup_key_a7ec4(0x0017f6ccu)) = g_marker_selection_value;
    copy_last_token_abe44(0x0017f6d4u);
    g_frontend_connection_mode = 1;
    g_player_mission_group = 0;
    g_player_mission_flight = 0;
    g_sim_scenario_texture = 0;
    g_map_sprite_sheet = 0;
    g_plane_window_redrawn = 0;
    g_player_mission_target = 0;
    if (g_network_session_ready == 1) {
        guest_fn_ac7a8(0x0017f6dcu);
    } else {
        refresh_all_widgets_a4c84();
        guest_fn_aca88();
        guest_fn_a4d90(0x0017f6e4u);
        g_frontend_pending_latch = 0x64;
    }
    g_sim_scenario_texture = 0;
    g_player_has_flown = 0;
}

/* 0x5488, 389 bytes. Pick the mode value from which row/column button pair is pressed. */
void select_chord_mode_5488(void)
{
    ef_addr32 root = find_named_or_abort_a46cc(0x0017f7f8u);
    int16_t a = (EF_U8(guest_select_dialog_widget(root, 0x0017f860u) + 0x1du) & 1u) != 0;
    int16_t b = (EF_U8(guest_select_dialog_widget(root, 0x0017f80cu) + 0x1du) & 1u) != 0;
    int16_t c = (EF_U8(guest_select_dialog_widget(root, 0x0017f86cu) + 0x1du) & 1u) != 0;
    int16_t d = (EF_U8(guest_select_dialog_widget(root, 0x0017f874u) + 0x1du) & 1u) != 0;
    int16_t e = (EF_U8(guest_select_dialog_widget(root, 0x0017f87cu) + 0x1du) & 1u) != 0;
    int16_t f = (EF_U8(guest_select_dialog_widget(root, 0x0017f810u) + 0x1du) & 1u) != 0;

    if (a && d) g_marker_selection_value = 9;
    if (a && e) g_marker_selection_value = 7;
    if (a && f) g_marker_selection_value = 8;
    if (b && d) g_marker_selection_value = 3;
    if (b && e) g_marker_selection_value = 1;
    if (b && f) g_marker_selection_value = 2;
    if (c && d) g_marker_selection_value = 6;
    if (c && e) g_marker_selection_value = 4;
    if (c && f) g_marker_selection_value = 5;
    EF_U32(lookup_key_a7ec4(0x0017f6ccu)) = g_marker_selection_value;
}
