/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define DEBRIEF_SCREEN       0x00187c90u /* "debrief" */
#define CUSTOM_PLAYER_NAMES  0x001a62f0u /* 17-byte names */

#define WIDGET_NUMBER        0x3fu /* text */
#define WIDGET_Y             0x45u /* word */

#define DEBRIEF_SCORE_MAX    100

/* 0x7bc40, 679 bytes. Fill the debrief panel for the member named by
 * widget's number: the player name (custom games) and panel height, then
 * the unit tally of that member. The overall score is four points per
 * kill plus the group's destruction percentage, less 20 when the member
 * is missing and 15 without a landing that the mission asks for, clamped to
 * 0..100. With a single goal to land, take off or refuel, its percentage is
 * the score. */
void show_debrief_status_7bc40(ef_addr32 widget)
{
    char text[40];
    int16_t losses = 0;
    int16_t kills = 0;
    int16_t percent = 0;
    int16_t additional = 0;
    int16_t missing = 0;
    int16_t member, player, score;
    ef_mission_goal *goal = 0;
    ef_addr32 screen, status;

    if (g_mission_goals != 0)
        goal = EF_MISSION_GOALS->goals != 0 ? EF_MISSION_GOAL(0) : 0;
    member = (int16_t)(parse_int(widget + WIDGET_NUMBER) - 1);
    player = g_sim_debrief_group != 0 ? (int16_t)(member + 4) : member;

    screen = find_named_or_abort_a46cc(DEBRIEF_SCREEN);
    if (g_custom_player_mode == 1) {
        resize_widget_a520c(screen, (uint32_t)(int32_t)(int16_t)EF_U16(screen + WIDGET_Y), 0xc9, 0);
        if ((int32_t)player <= (int32_t)g_network_player_count - 1)
            show_widget_a7588(find_widget_checked_a78bc(screen, 0x00187c9cu),
                              CUSTOM_PLAYER_NAMES + (uint32_t)((int32_t)player * 17));
        else
            show_widget_a7588(find_widget_checked_a78bc(screen, 0x00187c9cu), 0x0013111bu); /* "Computer" */
    } else {
        resize_widget_a520c(screen, (uint32_t)(int32_t)(int16_t)EF_U16(screen + WIDGET_Y), 0xaf, 0);
    }

    tally_pilot_results(0, (int16_t)g_sim_debrief_group, member, ef_guest_address(&kills),
                             ef_guest_address(&losses), ef_guest_address(&percent),
                             ef_guest_address(&additional), ef_guest_address(&missing));
    if (member == 0)
        g_debrief_percent = (int16_t)percent;
    percent = g_debrief_percent;

    score = (int16_t)(kills * 4 + percent);
    if (missing == 1)
        score = (int16_t)(score - 20);
    if (landing_goal_unmet())
        score = (int16_t)(score - 15);
    if (score > DEBRIEF_SCORE_MAX)
        score = DEBRIEF_SCORE_MAX;
    else if (score < 0)
        score = 0;

    if (goal != 0 && (goal->kind == EF_GOAL_LANDED || goal->kind == EF_GOAL_TAKEN_OFF || goal->kind == EF_GOAL_REFUEL)
        && EF_MISSION_GOALS->count == 1)
        score = g_tally_member_lost != 0 ? 0 : (int16_t)goal->done;

    screen = find_named_or_abort_a46cc(DEBRIEF_SCREEN);
    status = find_widget_checked_a78bc(screen, 0x00187ca4u); /* "status" */
    guest_sprintf_a4342(ef_guest_address(text), 0x00187cacu, /* "%s" */
                        missing == 1 ? 0x0013210au : 0x00132113u); /* "VERMISST" / "AKTIV" */
    show_widget_a7588(status, ef_guest_address(text));
    guest_sprintf_a4342(ef_guest_address(text), 0x00187cb0u, (int32_t)kills); /* "%d" */
    apply_to_widget_a75b4(screen, 0x00187cb4u, ef_guest_address(text)); /* "nenemy" */
    guest_sprintf_a4342(ef_guest_address(text), 0x00187cbcu, (int32_t)percent); /* "%d%%" */
    apply_to_widget_a75b4(screen, 0x00187cc4u, ef_guest_address(text)); /* "destpercent" */
    guest_sprintf_a4342(ef_guest_address(text), 0x00187cb0u, (int32_t)additional);
    apply_to_widget_a75b4(screen, 0x00187cd0u, ef_guest_address(text)); /* "additional" */
    guest_sprintf_a4342(ef_guest_address(text), 0x00187cbcu, (int32_t)score);
    apply_to_widget_a75b4(screen, 0x00187cdcu, ef_guest_address(text)); /* "overall" */
}

/* 0x7bc00, 61 bytes. Switch the debriefing between the two groups
 * (g_sim_debrief_group) and show the status (0x7bc40) in widget "1" of the
 * "debrief" dialog. */
void toggle_debrief_group(void)
{
    g_sim_debrief_group = (uint16_t)(1 - g_sim_debrief_group);
    guest_fn_c768_w((int16_t)g_sim_debrief_group);
    show_debrief_status_7bc40(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00187c90u), 0x00187c98u));
}

/* 0x7cc38, 35 bytes. Reset via 0xc768, then run 0x7bc40 on a named widget. */
void run_named_widget_7cc38(void)
{
    guest_fn_c768_w(0);
    show_debrief_status_7bc40(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00187c90u), 0x00187c98u));
}
