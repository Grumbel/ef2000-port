/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Releasing the drag chute. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x1851c, 96 bytes. Fire the one-shot action when the idle conditions hold. */
void fire_idle_action_1851c(void)
{
    if (g_campaign_ended != 0 || g_flight_frozen != 0 || g_flight_input_blocked != 0)
        return;
    if (g_player_lost != 0)
        return;
    if (g_drag_chute_fitted != 1 || g_drag_chute_open != 1)
        return;
    g_drag_chute_open = 0;
    g_drag_chute_released = 1;
    claim_ui_slot_801e4(4, 1, 1);
}
