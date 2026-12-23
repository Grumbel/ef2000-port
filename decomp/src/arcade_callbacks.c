/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Arcade-mode GUI callbacks: high-score name entry and the base
 * selection of the "kots" dialog. Plain Watcom register ABI. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/widget_links.h"

/* 0x4c50, 162 bytes. Accept the high-score name: copy the text of
 * "nametext" in the "entername" dialog into the name of the new entry
 * (rank in word 0x121e48), substitute "Jemand" for an empty name, save
 * and redisplay the table and switch to the "arcade" screen. The rank is
 * read again for each use, as in the original. */
void InitArcade(void)
{
    copy_string_9d749(ef_guest_address(g_hiscore_table[g_hiscore_new_rank].name),
                      first_link_a75fc(find_widget_checked_a78bc(
                          find_named_or_abort_a46cc(0x0017f714u),  /* "entername" */
                          0x0017f7dcu)));                          /* "nametext" */
    if (strlen_ds(ef_guest_address(g_hiscore_table[g_hiscore_new_rank].name)) == 0u)
        copy_string_9d749(ef_guest_address(g_hiscore_table[g_hiscore_new_rank].name),
                          0x00130be8u);                            /* "Jemand" */
    hiscore_save_42a4();
    hiscore_refresh_display_40dc(0u);
    set_pending_name_ac7a8(0x0017f79cu);                           /* "arcade" */
}

/* 0x4d4c, 199 bytes, click callback of the arcade difficulty buttons
 * (WIDGET name at +0x3f): "rookie", "pro" and anything else select
 * levels 1, 2 and 3 with the score files "arcroo.txt", "arcpro.txt" and
 * "arctop.txt". The level is stored as a word over the difficulty byte.
 * Then reload the difficulty rows (0x7bee8), hand the selected 76-byte
 * row's text to the "summary" dialog and redraw it. */
void gpwAcceptHiscore(ef_addr32 widget)
{
    ef_addr32 name = widget + 0x3fu;
    ef_addr32 file;
    ef_addr32 dialog;
    uint32_t i;

    if (guest_strcmp(name, 0x0017f6b8u) == 0) {          /* "rookie" */
        g_difficulty_word = 1u;
        file = 0x0017f7b8u;                              /* "arcroo.txt" */
    } else if (guest_strcmp(name, 0x0017f6c0u) == 0) {   /* "pro" */
        g_difficulty_word = 2u;
        file = 0x0017f7c4u;                              /* "arcpro.txt" */
    } else {
        g_difficulty_word = 3u;
        file = 0x0017f7d0u;                              /* "arctop.txt" */
    }
    for (i = 0; i < 11u; ++i)                           /* "arcXXX.txt" and NUL */
        g_score_file_name[i] = EF_U8(file + i);
    guest_fn_7bee8_x(0x00121e40u);
    dialog = find_named_or_abort_a46cc(0x0017f7a4u);    /* "summary" */
    set_session_text_7c4fc(g_difficulty_row_pool + 0x28u +
                               (uint32_t)(((int32_t)g_arcade_mission - 1) * 76),
                           dialog);
    redraw_item_a5ef8(EF_U8(dialog + 0x10u));
}

/* The DOS copy uses ES for the configuration destination and retains DF. */
#ifdef __WATCOMC__
static void copy_kots_config(ef_addr32 destination, ef_addr32 source);
#pragma aux copy_kots_config = "movsd" "movsd" "movsw" "movsb" \
    parm [edi] [esi] modify exact [edi esi]
#endif

/* 0x4f18. Set up solo play and populate the eight lobby rows. */
void select_kots_team_4f18(void)
{
    enum kots_widget_column {
        TEAM, BASE, PLAYER, ASSIGNED_TEAM, ASSIGNED_BASE, COLUMN_COUNT
    };
    ef_addr32 columns[COLUMN_COUNT];
    ef_addr32 root;
    unsigned row, column;

    g_kots_mode = 1u;
    root = find_named_or_abort_a46cc(ef_guest_address(g_kots_dialog_name));
    enable_widget_a72d8(find_widget_checked_a78bc(root, ef_guest_address(g_kots_solo_name)));
    enable_widget_a72d8(find_widget_checked_a78bc(root, ef_guest_address(g_kots_day_name)));
    enable_widget_a72d8(find_widget_checked_a78bc(root, ef_guest_address(g_kots_good_name)));
#ifdef __WATCOMC__
    copy_kots_config(ef_guest_address(g_config_file_name),
                     ef_guest_address(g_kots_custom_config));
#else
    for (row = 0; row < sizeof(g_kots_custom_config); ++row)
        g_config_file_name[row] = g_kots_custom_config[row];
#endif

    columns[TEAM] = find_widget_checked_a78bc(root, ef_guest_address(g_kots_team_widget_name));
    columns[BASE] = find_widget_checked_a78bc(root, ef_guest_address(g_kots_base_widget_name));
    columns[PLAYER] = find_widget_checked_a78bc(root, ef_guest_address(g_kots_player_widget_name));
    columns[ASSIGNED_TEAM] = find_widget_checked_a78bc(root, ef_guest_address(g_kots_assigned_team_widget_name));
    columns[ASSIGNED_BASE] = find_widget_checked_a78bc(root, ef_guest_address(g_kots_assigned_base_widget_name));

    for (row = 0; row < 8u; ++row) {
        if ((int)row < g_tactical_lookup_count) {
            set_widget_bit6(columns[TEAM], 1u);
            set_widget_bit6(columns[BASE], 0u);
            set_widget_bit6(columns[PLAYER], 0u);
            set_widget_bit6(columns[ASSIGNED_TEAM], 0u);
            set_widget_bit6(columns[ASSIGNED_BASE], 1u);
            show_widget_a7588(columns[ASSIGNED_TEAM], ef_guest_address(g_kots_unspecified_text));
            g_kots_base_side[row] = (uint8_t)(g_tactical_lookup_count / 2 <= (int)row);
            g_kots_base_side_mirror[row] = (uint8_t)(g_tactical_lookup_count / 2 <= (int)row);
            g_kots_home_base_choice[row] = 0u;
            show_widget_a7588(columns[BASE], g_kots_side_bases[g_kots_home_base_choice[row]].name);
            show_widget_a7588(columns[PLAYER], g_session_roster_entries[row]);
        } else {
            for (column = 0; column < COLUMN_COUNT; ++column)
                set_widget_bit6(columns[column], 1u);
        }

        for (column = 0; column < COLUMN_COUNT; ++column) {
            const ef_widget_link *widget = ef_guest_memory_ptr(columns[column]);
            columns[column] = widget->next;
        }
    }
}

/* 0x5110, 194 bytes, click callback of the base buttons of the "kots"
 * dialog; the WIDGET name (+0x43) holds the base number from 1. Unless
 * the dialog is locked (mode byte 1), advance the base's side and its
 * mirror byte, wrapping both to 0 at 2, label the button with the side
 * name ("GRUN"/"ROT"), relabel the matching "abase<n>" widget with that
 * side's home base, and redraw the dialog. */
void kotsClickBase(ef_addr32 widget)
{
    char name[20];
    int16_t base;

    if (g_kots_mode == 1u)
        return;
    base = (int16_t)(guest_convert_parser_integer(widget + 0x43u) - 1);
    ++g_kots_base_side[base];
    ++g_kots_base_side_mirror[base];
    if (g_kots_base_side[base] >= 2u) {
        g_kots_base_side[base] = 0u;
        g_kots_base_side_mirror[base] = 0u;
    }
    show_widget_a7588(widget, g_kots_side_labels[g_kots_base_side[base]]);
    guest_sprintf_a4342(ef_guest_address(name), 0x0017f84cu, (int32_t)base + 1); /* "abase%d" */
    show_widget_a7588(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x0017f7f8u), /* "kots" */
                                                ef_guest_address(name)),
                      g_kots_side_bases[g_kots_base_side[base]].name);
    apply_a5ef8_a6018(0x0017f7f8u);
}

/* 0x522c, 601 bytes, accept callback of the "kots" setup dialog. For
 * each of the count-word (0x1357b0) rows, walk the team1/ateam1/base1/
 * abase1 widget chains (+0x21) together while team1 and ateam1 rows
 * exist: "soloplay" shows team1 and abase1 with team "Keine Angaben";
 * "teamplay" shows ateam1 and abase1 with the row's side label; any
 * other name shows ateam1 and base1 with the side label and the side's
 * home base. The chosen mode 1/2/3 is stored in the kots mode byte. */
void kotsAccept(ef_addr32 widget)
{
    ef_addr32 team = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x0017f7f8u), 0x0017f824u);  /* "kots", "team1" */
    ef_addr32 ateam = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x0017f7f8u), 0x0017f83cu); /* "ateam1" */
    ef_addr32 base = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x0017f7f8u), 0x0017f82cu);  /* "base1" */
    ef_addr32 abase = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x0017f7f8u), 0x0017f844u); /* "abase1" */
    ef_addr32 name = widget + 0x3fu;
    uint8_t mode;
    int16_t i;

    if (guest_strcmp(name, 0x0017f800u) == 0)              /* "soloplay" */
        mode = 1u;
    else if (guest_strcmp(name, 0x0017f854u) == 0)         /* "teamplay" */
        mode = 2u;
    else
        mode = 3u;
    for (i = 0; i < g_tactical_lookup_count; ++i) {
        uint8_t side;

        if (team == 0u || ateam == 0u)
            continue;
        side = g_kots_base_side[i];
        set_widget_bit6(team, mode == 1u);
        set_widget_bit6(ateam, mode != 1u);
        set_widget_bit6(base, mode == 3u);
        set_widget_bit6(abase, mode != 3u);
        show_widget_a7588(team, mode == 1u ? 0x0012f69du      /* "Keine Angaben" */
                                           : g_kots_side_labels[side]);
        if (mode == 3u)
            show_widget_a7588(abase, g_kots_side_bases[side].name);
        team = EF_U32(team + 0x21u);
        ateam = EF_U32(ateam + 0x21u);
        base = EF_U32(base + 0x21u);
        abase = EF_U32(abase + 0x21u);
    }
    g_kots_mode = mode;
}

/* 0x494c, 323 bytes, behind the "gpwSelectLevel" thunk: end of an arcade mission. Show the
 * score; if the player was lost (0x11770 finds the player entry) or the
 * mission goal was not met, open the high scores and either take a new
 * entry or report the lost aircraft. Otherwise advance to the next
 * mission, wrapping after twelve to the next difficulty or, after the
 * last one, to the final screen. */
void select_arcade_level_494c(void)
{
    char text[40];
    ef_addr32 widget;

    widget = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x0017f75cu), /* "score" */
                                       0x0017f764u);                          /* "scoreval" */
    guest_sprintf_a4342(ef_guest_address(text), 0x0012f65eu,              /* "Punktestand %0.8d" */
                        (uint32_t)g_hiscore_current);
    show_widget_a7588(widget, ef_guest_address(text));
    if ((uint16_t)unit_was_destroyed(0u, 0u, 0u) != 0u || g_arcade_mission_won == 0u) {
        hiscore_load_41fc();
        apply_a4cb4_a4d90(0x0017f770u);                                       /* "Hiscores" */
        if (hiscore_qualifies() != 0u) {
            select_first_entry_487c();
        } else {
            widget = find_widget_checked_a78bc(apply_a4cb4_a4d90(0x0017f740u), /* "gameoverwin" */
                                               0x0017f74cu);                  /* "gameovertext" */
            show_widget_a7588(widget, 0x00130bceu);    /* "Ihr Flugzeug ist zerstört" */
            apply_a4b80_a4db0(0x0017f734u);            /* "Arcadewin" */
            apply_a4cb4_a4d90(0x0017f77cu);            /* "Arcadewin2" */
        }
    } else if (g_arcade_mission == 12) {
        refresh_all_widgets_a4c84();
        if ((int16_t)g_difficulty_word == 3) {
            apply_a4cb4_a4d90(0x0017f790u);            /* "topendgame" */
        } else {
            apply_a4cb4_a4d90(0x0017f788u);            /* "endgame" */
            g_arcade_mission = 1;
            ++g_difficulty_word;
        }
    } else {
        ++g_arcade_mission;
        show_next_arcade_mission();
    }
    release_pointer_b1a10(0x001379bcu);
}

/* 0x4aa0, 299 bytes. Refresh the summary and select the arcade score file. */
void show_next_arcade_mission(void)
{
    char title[40];
    ef_addr32 title_addr = ef_guest_address(title);
    ef_addr32 summary, mission_text, difficulty_text, score_file = 0;
    unsigned i;

    load_ui_mission_list_7bee8(ef_guest_address(&g_difficulty_row_pool));
    summary = apply_a4cb4_a4d90(0x0017f7a4u);  /* "summary" */
    ((ef_widget_link *)ef_guest_memory_ptr(summary))->summary_state = 0;
    set_session_text_7c4fc(g_difficulty_row_pool + 0x28u +
                        (uint32_t)(((int32_t)g_arcade_mission - 1) * 76),
                        summary);
    redraw_item_a5ef8(((ef_widget_link *)ef_guest_memory_ptr(summary))->id);
    apply_a4cb4_a4d90(0x0017f734u);  /* "Arcadewin" */
    mission_text = find_widget_checked_a78bc(apply_a4cb4_a4d90(0x0017f728u),
                                            0x0017f7acu);  /* "missiontext" */
    guest_sprintf_a4342(title_addr, 0x0012f670u, (int32_t)g_arcade_mission);

    switch (g_difficulty_word) {
    case 1:
        difficulty_text = 0x0012f631u;  /* "Rookie" */
        score_file = 0x0017f7b8u;
        break;
    case 2:
        difficulty_text = 0x0012f638u;  /* "Profi" */
        score_file = 0x0017f7c4u;
        break;
    case 3:
        difficulty_text = 0x0012f63eu;  /* "Topgun" */
        score_file = 0x0017f7d0u;
        break;
    default:
        difficulty_text = 0x0012f645u;  /* Unknown difficulty */
        break;
    }
    strcat_9ca57(title_addr, difficulty_text);
    if (score_file != 0) {
        for (i = 0; i < 11u; ++i)
            g_score_file_name[i] = EF_U8(score_file + i);
    }
    show_widget_a7588(mission_text, title_addr);
}

/* 0x4a90, 16 bytes. Close the endgame dialog, then continue at 0x4aa0. */
void arcEndgameAccept(ef_addr32 widget)
{
    const ef_widget_link *button = ef_guest_memory_ptr(widget);
    const ef_widget_link *dialog = ef_guest_memory_ptr(button->parent);
    close_widget_a4b80(dialog->id);
    show_next_arcade_mission();
}

/* 0x51d4, 86 bytes. Cycle the toggle byte selected by the number parsed from
 * widget+0x43 (0 or 1, wrapping at 2) and show the widget with the matching
 * text from the 8-byte-stride table at 0x121e30. */
void kots_click_play_type_51d4(ef_addr32 widget)
{
    int16_t idx = (int16_t)(parse_int(widget + 0x43u) - 1);
    uint8_t *slot = (uint8_t *)ef_guest_memory_ptr(0x00197090u + (uint32_t)(int32_t)idx);

    *slot = (uint8_t)(*slot + 1u);
    if (*slot >= 2u) {
        *slot = 0u;
    }
    show_widget_a7588(widget, EF_U32(0x00121e30u + (uint32_t)*slot * 8u));
}

/* 0x4bf8, 87 bytes. */
void select_entry_4bf8(void)
{
    int32_t index;
    ef_addr32 slot;
    guest_fn_e710();
    index = g_arcade_mission - 1;
    copy_string_9d749(0x00125828u, (uint32_t)index * 76u + g_difficulty_row_pool + 0x3au);
    guest_fn_45a4();
    slot = lookup_key_a7ec4(0x0017f6ccu);
    EF_U32(slot) = g_marker_selection_value;
    guest_fn_aca88();
}
