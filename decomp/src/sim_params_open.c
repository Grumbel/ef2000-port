/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* "Parameters" button of the simulator-type dialog. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"


static uint16_t widget_checked(ef_addr32 dialog, ef_addr32 name)
{
    return (EF_U8(find_widget_checked_a78bc(dialog, name) + 0x1du) & 1u) != 0 ? 1u : 0u;
}

/* 0x7c770, 775 bytes. Read the selections of the simulator-type dialog
 * (0x187e90) and open the follow-up page. Three row and three column
 * buttons (0x187e98/0x187ea4/0x187eac and 0x187eb4/0x187ebc/0x187ec4)
 * select the scenario byte 0x12583b (last matching pair wins, as in
 * 0x7cf64), which is also stored under key 0x187ee0. Further buttons set
 * the skill byte 0x1264e2 (0, 6, 9), the mode byte 0x15b7e4 (0, 2) and
 * the flags 0x12b024 and 0x1f6f4e. Then the session state is reset, and
 * either a named page is queued (0x187f1c in mode 1, 0x187f24 when
 * 0x12b024 is set) or the parameter dialog 0x187f2c is activated. */
void open_simulator_parameters_7c770(void)
{
    ef_addr32 dialog;
    ef_addr32 params;
    uint16_t row0 = 0;
    uint16_t row1 = 0;
    uint16_t row2 = 0;
    uint16_t col0 = 0;
    uint16_t col1 = 0;
    uint16_t col2 = 0;

    g_sim_debrief_group = 0;
    dialog = find_named_or_abort_a46cc(0x00187e90u);
    if (dialog != 0) {
        if (widget_checked(dialog, 0x00187e98u))
            row0 = 1;
        if (widget_checked(dialog, 0x00187ea4u))
            row1 = 1;
        if (widget_checked(dialog, 0x00187eacu))
            row2 = 1;
        if (widget_checked(dialog, 0x00187eb4u))
            col0 = 1;
        if (widget_checked(dialog, 0x00187ebcu))
            col1 = 1;
        if (widget_checked(dialog, 0x00187ec4u))
            col2 = 1;
        if (row0 != 0 && col0 != 0)
            g_marker_selection_value = 9;
        if (row0 != 0 && col1 != 0)
            g_marker_selection_value = 7;
        if (row0 != 0 && col2 != 0)
            g_marker_selection_value = 8;
        if (row1 != 0 && col0 != 0)
            g_marker_selection_value = 3;
        if (row1 != 0 && col1 != 0)
            g_marker_selection_value = 1;
        if (row1 != 0 && col2 != 0)
            g_marker_selection_value = 2;
        if (row2 != 0 && col0 != 0)
            g_marker_selection_value = 6;
        if (row2 != 0 && col1 != 0)
            g_marker_selection_value = 4;
        if (row2 != 0 && col2 != 0)
            g_marker_selection_value = 5;
        if (widget_checked(dialog, 0x00187ed0u))
            g_combat_skill_level = 0;
        if (widget_checked(dialog, 0x00187eccu))
            g_combat_skill_level = 6;
        if (widget_checked(dialog, 0x00187ed8u))
            g_combat_skill_level = 9;
    }
    EF_U32(lookup_key_a7ec4(0x00187ee0u)) = g_marker_selection_value;
    if (widget_checked(dialog, 0x00187ee8u))
        g_mission_difficulty = 0;
    if (widget_checked(dialog, 0x00187eecu))
        g_mission_difficulty = 2;
    copy_last_token_abe44((uint16_t)g_training_mission_flag != 0 ? 0x00187ef4u : 0x00187efcu);
    g_frontend_connection_mode = 2;
    g_player_mission_group = 0;
    g_player_mission_target = 0;
    g_sim_scenario_texture = 0;
    g_map_sprite_sheet = 0;
    g_player_mission_flight = 0;
    if (widget_checked(dialog, 0x00187f04u))
        EF_U8(0x0012b024u) = 1;
    g_sim_session_active = 0;
    if (widget_checked(dialog, 0x00187f10u))
        g_sim_session_active = 1;
    if (g_socket_pending_ready == 1) {
        g_plane_window_redrawn = 0;
        set_pending_name_ac7a8(0x00187f1cu);
        return;
    }
    if (EF_U8(0x0012b024u) != 0) {
        g_ui_reset_flag = 0;
        set_pending_name_ac7a8(0x00187f24u);
        return;
    }
    g_plane_window_redrawn = 0;
    params = find_named_or_abort_a46cc(0x00187f2cu);
    refresh_all_widgets_a4c84();
    activate_widget_a4cb4(EF_U8(params + 0x10u));
    clear_word_41eeda();
    g_frontend_pending_latch = 0x64;
}
