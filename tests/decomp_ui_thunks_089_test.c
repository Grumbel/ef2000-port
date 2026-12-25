/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "ef_ui_thunks_089.h"
#include "ef_globals.h"

#include <assert.h>
#include <stdint.h>

static unsigned calls;
static uint32_t last_target;
const char g_quit_confirmation_name[5] = "test";
const char g_quit_notice_text[1] = "";

ef_addr32 open_named_gui_window(ef_addr32 name)
{
    assert(calls++ == 0);
    assert(name == (ef_addr32)(uintptr_t)g_quit_confirmation_name);
    return 0x400u;
}

void confine_pointer_to_window(ef_addr32 widget)
{
    assert(calls++ == 1);
    assert(widget == 0x400u);
}

void rewrite_settings_830b8(void)
{
    assert(calls++ == 0);
}

void report_fatal_ac7c8(uint32_t text)
{
    assert(calls++ == 1);
    assert(text == (ef_addr32)(uintptr_t)g_quit_notice_text);
}

static void test_quit_wrappers(void)
{
    calls = 0;
    QuitEF2000();
    assert(calls == 2);

    calls = 0;
    QuitEF2000Yes();
    assert(calls == 2);
}

#define RECOVERED_VOID_JUMPS(X) \
    X(guiStartupHelp, open_help_window, 0xabc98u) \
    X(guiClosedownHelp, close_help_window, 0xabce8u) \
    X(gnMainLoop, update_mission_page_34f94, 0x34f94u) \
    X(gnStartup, start_session_34ca4, 0x34ca4u) \
    X(gnClosedown, end_session_34e18, 0x34e18u) \
    X(gnSetNonEntryFlag, host_refuse_new_players, 0x33750u) \
    X(rxmissStartup, reset_network_pages, 0x35144u) \
    X(rxmissMainloop, step_menu_screen_35590, 0x35590u) \
    X(rxmissClosedown, start_screen_357a4, 0x357a4u) \
    X(txmissStartup, prepare_briefing_file_35cfc, 0x35cfcu) \
    X(txmissMainloop, step_setup_screen_36f84, 0x36f84u) \
    X(txmissClosedown, reset_list_view_3711c, 0x3711cu) \
    X(InitPickweap, rebuild_tactical_screen_69fac, 0x69facu) \
    X(gpwUseDefaults, copy_table_689f0, 0x689f0u) \
    X(gpwGenerateCampaign, start_conflict_dialog, 0x40e20u) \
    X(InitPickMiss, show_main_widgets_7cc5c, 0x7cc5cu) \
    X(InitSim2, run_named_widget_7cc38, 0x7cc38u) \
    X(gpwArcadeAccepted, reset_menu_state_4738, 0x4738u) \
    X(gpwContinueArcade, select_entry_4bf8, 0x4bf8u) \
    X(InitMainMenu, setup_dialog_41028, 0x41028u) \
    X(InitArcade, enter_hiscore_screen_4e14, 0x4e14u) \
    X(gpwExitCampaign, finish_trace_c594, 0xc594u) \
    X(gpwCloseTargetView, apply_two_a4b80_b544, 0xb544u) \
    X(gpwOpenDebrief, refresh_status_widgets_d550, 0xd550u) \
    X(gpwCloseDebrief, emit_and_advance_d628, 0xd628u) \
    X(mdMainloop, show_campaign_result, 0x42e8cu) \
    X(sumgengraph, draw_total_loss_graph, 0x99ee4u) \
    X(sumaircraftgraph, draw_plane_loss_graph, 0x99fe0u) \
    X(sumgroundgraph, draw_ground_loss_graph, 0x9a0dcu) \
    X(sumstaticgraph, draw_area_loss_graph, 0x9a1d8u) \
    X(sumdrawkey, draw_summary_key_9bba4, 0x9bba4u) \
    X(sumgencamp, show_campaign_generation, 0x9bcf8u) \
    X(opengamesell, show_game_list, 0x34298u) \
    X(openservicesell, show_notice_34390, 0x34390u) \
    X(simNextFlight, toggle_debrief_group, 0x7bc00u) \
    X(WarWonLostStartup, bind_page_widgets_42f7c, 0x42f7cu) \
    X(simrecallmiss, update_flight_options_widgets, 0x7e2a8u) \
    X(InitCustom, finish_enemy_selection_7ccdc, 0x7ccdcu) \
    X(AcceptCustom, close_simulator_7d2f8, 0x7d2f8u) \
    X(gpwMissionAccepted, open_simulator_parameters_7c770, 0x7c770u) \
    X(InitArcade2, select_arcade_level_494c, 0x494cu) \
    X(kotsInitKOTS, select_kots_team_4f18, 0x4f18u) \
    X(kotsAccept, initialize_campaign_5630, 0x5630u) \
    X(InitCampaign, load_saved_campaign_bfcc, 0xbfccu) \
    X(gpwFlyMission, exit_campaign_b1e0, 0xb1e0u) \
    X(gpwshowsummaryinfo, open_directplay_settings_98bec, 0x98becu)

#define STUB_TARGET(name, target, address) \
    void target(void) { ++calls; last_target = address; }
RECOVERED_VOID_JUMPS(STUB_TARGET)
#undef STUB_TARGET

uint32_t call_b1a10_1379bc(void)
{
    ++calls;
    return 0x12345678u;
}

static void test_recovered_jumps(void)
{
#define CHECK_TARGET(name, target, address) \
    calls = 0; \
    name(); \
    assert(calls == 1); \
    assert(last_target == address);
    RECOVERED_VOID_JUMPS(CHECK_TARGET)
#undef CHECK_TARGET

    calls = 0;
    assert(gpwExitSimulator() == 0x12345678u);
    assert(calls == 1);
}

int main(void)
{
    test_recovered_jumps();
    test_quit_wrappers();

    calls = 0;
    gpwCampAccepted();
    gpwAlterSize();
    assert(calls == 0);
    return 0;
}
