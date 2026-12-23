/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* The graphs of the losses after each event, one line for each side. */

enum { COLOUR_NATO = 3, COLOUR_NEUTRAL = 4, COLOUR_ENEMY = 1 };

/* Draw a line of COLOUR from row INDEX - 1 to row INDEX of LOSSES. */
static void draw_graph_step(uint32_t colour, const int16_t *losses, int16_t index, int16_t x, int16_t y)
{
    int32_t from = (int16_t)(losses[index - 1] + 100);
    int32_t to = (int16_t)(losses[index] + 100);

    guest_fn_c95ac_x(colour, (uint32_t)(int32_t)x, (uint32_t)from, (uint32_t)(int32_t)y, (uint32_t)to);
}

/* Draw the rows of HISTORY up to row *LAST, 10 points apart. */
static void draw_loss_graph(int16_t (*history)[20], const int16_t *last)
{
    int16_t x = 0;
    int16_t index;

    for (index = 1; index <= *last; index++) {
        draw_graph_step(COLOUR_NATO, history[0], index, x, (int16_t)(x + 10));
        draw_graph_step(COLOUR_NEUTRAL, history[1], index, x, (int16_t)(x + 10));
        draw_graph_step(COLOUR_ENEMY, history[2], index, x, (int16_t)(x + 10));
        x = (int16_t)(x + 10);
    }
}

/* 0x99ee4, 251 bytes. The graph of all losses. */
void draw_total_loss_graph(void)
{
    draw_loss_graph(g_total_loss_history, &g_tally_history_count);
}

/* 0x99fe0, 251 bytes. The graph of the lost aircraft. */
void draw_plane_loss_graph(void)
{
    draw_loss_graph(g_plane_loss_history, &g_plane_history_count);
}

/* 0x9a0dc, 251 bytes. The graph of the lost ground units. */
void draw_ground_loss_graph(void)
{
    draw_loss_graph(g_ground_loss_history, &g_ground_history_count);
}

/* 0x9a1d8, 251 bytes. The graph of the destroyed target areas. */
void draw_area_loss_graph(void)
{
    draw_loss_graph(g_area_loss_history, &g_area_history_count);
}
