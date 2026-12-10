/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define DEBRIEF_DIALOG  0x00180728u
#define PERFORMANCE    0x0018093cu
#define FORMAT_NUMBER  0x00180608u
#define FORMAT_PERCENT 0x00180948u
#define FORMAT_STRING  0x00180afcu
#define STATUS_MISSING 0x0013210au
#define STATUS_ACTIVE  0x00132113u
#define WIDGET_SLOT_LABEL 0x3fu
#define WIDGET_Y_OFFSET   0x45u

enum {
    ROLE_ESCORT = 0,
    ROLE_WILD_WEASEL = 1,
    ROLE_STRIKE = 2,
    ROLE_INTERCEPT = 3,
    ROLE_ECM_ESCORT = 5,
    ROLE_REFUEL = 6,
    ROLE_AWACS = 7,
    ROLE_JSTAR = 8,
    ROLE_MOVING_TARGET_STRIKE = 11
};

/* Keep the guest's x87 integer conversion, including the indefinite
 * result if the match ratio is nonfinite. */
static int32_t truncate_score(double value);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux truncate_score = \
    "call truncate_9d72c" \
    "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_score(double value)
{
    if (!(value > -2147483649.0 && value < 2147483648.0))
        return (-2147483647 - 1);
    return (int32_t)value;
}
#endif

static int16_t score_fraction(uint8_t completed, uint8_t total, double scale)
{
    if (total == 0)
        return 0;
    return (int16_t)truncate_score((double)completed / total * scale);
}

static int is_local_player(int16_t member)
{
    return g_world_grid_mode == 0 && member == 0
        && g_debrief_player_group == g_debrief_group;
}

static void show_debrief_value(ef_addr32 dialog, ef_addr32 name,
                               ef_addr32 text, ef_addr32 format,
                               const int16_t *value)
{
    ef_addr32 field = find_widget_checked_a78bc(dialog, name);
    guest_sprintf_a4342(text, format, (int32_t)*value);
    show_widget_a7588(field, text);
}

/* 0x0000cccc, 1475 bytes. Redraw the selected member's player name,
 * mission outcome, score, aircraft and role in the campaign debrief. */
uint32_t gpwRedrawRoute(ef_addr32 widget)
{
    char buffer[40];
    ef_addr32 text = (ef_addr32)(uintptr_t)buffer;
    int16_t member = (int16_t)(parse_int(widget + WIDGET_SLOT_LABEL) - 1u);
    ef_addr32 dialog, field;
    int16_t score = 0;
    int16_t group;
    int16_t player;

    g_debrief_player_slot = (uint16_t)(g_debrief_first_slot + member);
    dialog = find_named_or_abort_a46cc(DEBRIEF_DIALOG);
    if (g_custom_player_mode == 1) {
        resize_widget_a520c(dialog, EF_S16(dialog + WIDGET_Y_OFFSET), 0xc9, 0);
        player = g_debrief_custom_player[(int16_t)g_debrief_player_slot];
        field = find_widget_checked_a78bc(dialog, 0x00180aecu); /* player */
        show_widget_a7588(field, player == 0 ? 0x0013111bu
                         : (ef_addr32)(uintptr_t)g_custom_player_names[player - 1]);
    } else {
        resize_widget_a520c(dialog, EF_S16(dialog + WIDGET_Y_OFFSET), 0xaf, 0);
    }

    group = (int16_t)g_debrief_group;
    switch (g_debrief_roles[group]) {
    case ROLE_ESCORT:
        score = (int16_t)truncate_score(
            (double)g_match_ratio * 3.0 * 0.25 + g_debrief_enemy_count[member] * 10);
        break;
    case ROLE_WILD_WEASEL:
        score = score_fraction(g_debrief_role1_completed[member],
                               g_debrief_role1_total[member], 50.0);
        score = (int16_t)(score + g_debrief_role1_completed[member] * 10);
        break;
    case ROLE_STRIKE:
        score = g_debrief_destroyed_percent[member];
        break;
    case ROLE_INTERCEPT:
    case ROLE_ECM_ESCORT:
        score = score_fraction(g_debrief_role35_completed[member],
                               g_debrief_role35_total[member], 50.0);
        score = (int16_t)(score + g_debrief_enemy_count[member] * 10);
        break;
    case ROLE_REFUEL:
    case ROLE_AWACS:
    case ROLE_JSTAR:
        score = g_debrief_missing[member] == 1 ? 0 : 70;
        score = (int16_t)(score + g_debrief_enemy_count[member] * 5);
        break;
    case ROLE_MOVING_TARGET_STRIKE:
        score = score_fraction(g_debrief_role11_completed[member],
                               g_debrief_role11_total[member], 70.0);
        score = (int16_t)(score + g_debrief_additional[member] * 10);
        break;
    }

    if (score > 100)
        score = 100;
    field = find_widget_checked_a78bc(dialog, 0x00180af4u); /* status */
    if (g_debrief_missing[member] == 1) {
        score = (int16_t)(score - 20);
        guest_sprintf_a4342(text, FORMAT_STRING, STATUS_MISSING);
    } else {
        guest_sprintf_a4342(text, FORMAT_STRING, STATUS_ACTIVE);
        if (g_player_airborne == 0 && is_local_player(member))
            score = (int16_t)(score - 10);
    }
    if (g_campaign_ended != 0 && is_local_player(member)) {
        score = (int16_t)(score + 10);
        guest_sprintf_a4342(text, FORMAT_STRING, STATUS_ACTIVE);
    }
    show_widget_a7588(field, text);

    if (g_player_landed == 0 && is_local_player(member))
        score = 0;
    if (score < 0)
        score = 0;
    else if (score > 100)
        score = 100;

    if (g_performance_display != 0 && g_debrief_performance_pending != 0
        && member == 0 && g_debrief_player_group == g_debrief_group) {
        g_performance_value = (uint8_t)truncate_score(
            (g_performance_value * 3.0 + score) * 0.25);
        field = find_named_or_abort_a46cc(PERFORMANCE);
        field = find_widget_checked_a78bc(field, PERFORMANCE);
        guest_sprintf_a4342(text, FORMAT_PERCENT, (int32_t)g_performance_value);
        show_widget_a7588(field, text);
        g_debrief_performance_pending = 0;
    }

    show_debrief_value(dialog, 0x00180b00u, text, FORMAT_NUMBER,
                       &g_debrief_enemy_count[member]);
    show_debrief_value(dialog, 0x00180b08u, text, FORMAT_PERCENT,
                       &g_debrief_destroyed_percent[member]);
    show_debrief_value(dialog, 0x00180b14u, text, FORMAT_NUMBER,
                       &g_debrief_additional[member]);
    show_debrief_value(dialog, 0x00180b20u, text, FORMAT_PERCENT, &score);
    field = find_widget_checked_a78bc(dialog, 0x00180b28u); /* aircraft */
    group = (int16_t)g_debrief_group;
    guest_sprintf_a4342(text, FORMAT_STRING, g_text_strings[g_debrief_aircraft[group]]);
    show_widget_a7588(field, text);
    field = find_widget_checked_a78bc(dialog, 0x001805c4u); /* role */
    group = (int16_t)g_debrief_group;
    guest_sprintf_a4342(text, g_debrief_role_strings[(int16_t)g_debrief_roles[group]]);
    return show_widget_a7588_r(field, text);
}
