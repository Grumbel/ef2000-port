/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define PAUSED_TEXT   0x00185c74u
#define SCORE_FORMAT  0x00185c7cu
#define PLAYER_LABEL  EF_LOCALIZED(0x0012ff09u)
#define KILLS_LABEL   EF_LOCALIZED(0x0012ff11u)
#define LOSSES_LABEL  EF_LOCALIZED(0x0012ff1bu)
#define SCORE_LABEL   EF_LOCALIZED(0x00132787u)
#define GREEN_LABEL   EF_LOCALIZED(0x0013278eu)
#define RED_LABEL     EF_LOCALIZED(0x001327a3u)

#define SOLO_MODE 1
#define BASES_MODE 3
#define GREEN 2
#define RED 12
#define WHITE 15

static void set_scoreboard_viewport(void)
{
    latch_values_ce328(0, g_video_width - 1u, 0, g_video_height - 1u);
    store_four_dwords_17cf9c(0, g_video_width - 1u, 0, g_video_height - 1u);
}

static int16_t measure_label(ef_addr32 text, int16_t y)
{
    g_tactical_text_shadow = 1;
    return (int16_t)formatted_width_48d5c(text, (int32_t)y, text);
}

static void draw_label(uint32_t color, int16_t x, int16_t y, ef_addr32 text)
{
    g_tactical_text_shadow = 1;
    draw_shadowed_text_48c90(color, x, y, text);
}

static void draw_score(uint32_t color, int16_t x, int16_t y, int32_t score)
{
    g_tactical_text_shadow = 1;
    draw_shadowed_text_48c90(color, x, y, SCORE_FORMAT, score);
}

static ef_addr32 player_name(int16_t player)
{
    return ef_guest_address(g_custom_player_names[player]);
}

static void draw_pause_status(void)
{
    int16_t player, y, width;
    uint16_t elapsed = g_simulation_tick_step;

    for (player = 0; player < 8; ++player) {
        uint8_t timer = g_player_pause_timer[player];

        if (timer != 0)
            g_player_pause_timer[player] = elapsed < timer ? (uint8_t)(timer - elapsed) : 0;
    }
    if (g_linked_session != 0) {
        g_scoreboard_caption[0] = '\0';
        g_scoreboard_y = 40;
        g_scoreboard_timer = 150;
    } else if (g_network_game == 0) {
        width = measure_label(PAUSED_TEXT, 100);
        draw_shadowed_text_48c90(RED, (320 - width) >> 1, 100, PAUSED_TEXT);
    } else {
        set_scoreboard_viewport();
        y = (int16_t)((200 - 10 * (int32_t)g_tactical_lookup_count) >> 1);
        for (player = 0; player < g_tactical_lookup_count; ++player, y += 10) {
            ef_addr32 name = player_name(player);
            width = measure_label(name, y);
            draw_shadowed_text_48c90(WHITE, (int16_t)(155 - width), y, name);
            g_tactical_text_shadow = 1;
            if (g_player_pause_timer[player] != 0)
                draw_shadowed_text_48c90(RED, 165, y, PAUSED_TEXT);
        }
    }
}

/* 0x5795c, 1739 bytes. Draw pause indicators and the temporary multiplayer
 * score table. Scores are signed for display, with 16-bit team totals. */
void draw_multiplayer_scoreboard_5795c(uint8_t paused)
{
    int16_t player, y, width;
    int16_t losses, kills;
    int32_t score;
    unsigned color;
    ef_addr32 caption = ef_guest_address(g_scoreboard_caption);

    if (paused != 0)
        draw_pause_status();
    else if (g_scoreboard_cooldown != 0) {
        int32_t elapsed = g_simulation_tick_step;
        int32_t remaining = g_scoreboard_cooldown;
        g_scoreboard_cooldown = (int16_t)(remaining > elapsed ? remaining - elapsed : 0);
    }

    if (g_scoreboard_timer == 0)
        return;

    set_scoreboard_viewport();
    y = g_scoreboard_y;
    color = g_scoreboard_red_caption != 0 || g_kots_mode == SOLO_MODE ? RED : GREEN;
    width = measure_label(caption, y);
    draw_shadowed_text_48c90(color, (320 - width) >> 1, y, caption);

    y += 20;
    draw_label(WHITE, 50, y, PLAYER_LABEL);
    draw_label(WHITE, 160, y, KILLS_LABEL);
    if (g_kots_mode == SOLO_MODE) {
        draw_label(WHITE, 270, y, LOSSES_LABEL);
    } else {
        draw_label(WHITE, 215, y, LOSSES_LABEL);
        draw_label(WHITE, 270, y, SCORE_LABEL);
    }

    g_scoreboard_team_points[0] = 0;
    g_scoreboard_team_points[1] = 0;
    for (player = 0, y += 10; player < g_tactical_lookup_count; ++player, y += 10) {
        unsigned side = g_kots_base_side_mirror[player] != 0;

        losses = g_scoreboard_losses[player];
        kills = g_scoreboard_kills[player];
        score = 2 * (int32_t)kills + g_scoreboard_bonus[player]
            - (g_kots_mode == BASES_MODE ? 2 : 1) * (int32_t)losses;
        g_scoreboard_team_points[side] = (uint16_t)(g_scoreboard_team_points[side] + score);

        g_tactical_text_shadow = 1;
        if (g_player_pause_timer[player] != 0)
            draw_shadowed_text_48c90(WHITE, 20, y, PAUSED_TEXT);
        color = side ? RED : GREEN;
        draw_label(color, 50, y, player_name(player));
        draw_score(color, 160, y, kills);
        if (g_kots_mode == SOLO_MODE) {
            draw_score(color, 270, y, losses);
        } else {
            draw_score(color, 215, y, losses);
            draw_score(color, 270, y, score);
        }
    }

    if (g_kots_mode != SOLO_MODE) {
        y += 10;
        draw_label(GREEN, 50, y, GREEN_LABEL);
        draw_score(GREEN, 160, y, (int16_t)g_scoreboard_team_points[0]);
        y += 10;
        draw_label(RED, 50, y, RED_LABEL);
        draw_score(RED, 160, y, (int16_t)g_scoreboard_team_points[1]);
    }

    g_scoreboard_y = (int16_t)(g_scoreboard_y - 4 * (int32_t)g_simulation_tick_step);
    if (g_scoreboard_timer > 100 && g_scoreboard_y < 40)
        g_scoreboard_y = 40;
    g_scoreboard_timer = (int16_t)(g_scoreboard_timer - g_simulation_tick_step);
    if (g_scoreboard_timer < 0)
        g_scoreboard_timer = 0;
}
