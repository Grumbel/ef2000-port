/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Menu button toggle (0x12d90). Buttons are 29-byte records at 0x121fb4;
 * each menu page starts at the record index held in the word table
 * 0x121ec8. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define BUTTON_PAGE_BASE   0x00121ec8u /* words: first record index per page */
#define BUTTON_RECORDS     0x00121fb4u /* 29-byte records */
#define BUTTON_SIZE        29u
#define BUTTON_STATE       0x00u       /* byte: 0/1 toggle state */
#define BUTTON_FLAGS       0x0eu       /* byte: bit 3 = locked */
#define BUTTON_CALLBACK    0x19u       /* dword: handler or 0 */

#define BUTTON_LOCKED      0x08u

/* 0x12d90, 126 bytes. Toggle button SLOT of page PAGE: unless it is
 * locked, flip its state, redraw it, refresh its group and run its
 * handler with the current-button word set to its index. The word is
 * restored afterwards. Index -1 does nothing. */
void toggle_page_button(int16_t slot, int16_t page)
{
	uint16_t saved = g_current_button;
	int16_t index = (int16_t)(slot + EF_U16(BUTTON_PAGE_BASE + (uint32_t)(int32_t)page * 2u));

	if (index != -1) {
		ef_addr32 rec = BUTTON_RECORDS + (uint32_t)(int32_t)index * BUTTON_SIZE;

		if ((EF_U8(rec + BUTTON_FLAGS) & BUTTON_LOCKED) == 0u) {
			ef_addr32 handler;

			EF_U8(rec + BUTTON_STATE) = (uint8_t)(1u - EF_U8(rec + BUTTON_STATE));
			draw_button_11e7c(index);
			refresh_group_entries_12210(index);
			handler = EF_U32(rec + BUTTON_CALLBACK);
			g_current_button = (uint16_t)index;
			if (handler != 0u)
				guest_callptr0_x(handler);
		}
	}
	g_current_button = saved;
}

/* 0x12210, 142 bytes. Refresh a group's entries: its flagged head, then every member from the cx-th list on. */
void refresh_group_entries_12210(int16_t group)
{
    ef_addr32 rec = (uint32_t)(int32_t)group * 29u;
    int16_t n = (int8_t)EF_U8(rec + 0x00121fc0u);
    int16_t skip;
    int32_t bx;

    if (n == 0)
        return;
    skip = (int16_t)(n - 1);
    if ((EF_U16(rec + 0x00121fc2u) & 2u) != 0 && EF_U8(rec + 0x00121fb4u) == 0)
        guest_fn_11d20_x(group, 1);
    bx = 0;
    if (skip != 0) {
        do {
            int32_t v = EF_S32(0x00121f0cu + (uint32_t)(int32_t)(int16_t)bx * 2u) >> 16;

            bx++;
            if (v == -1)
                skip--;
        } while (skip != 0);
    }
    for (;;) {
        int32_t v = EF_S32(0x00121f0cu + (uint32_t)(int32_t)(int16_t)bx * 2u) >> 16;

        if (v == -1)
            break;
        bx++;
        guest_fn_11d20_x(v, 0);
    }
}

/* 0x13950, 55 bytes. */
void run_12d90_pair_13950(void)
{
    uint8_t saved = g_tactical_entry_retains_lock;

    g_tactical_entry_retains_lock = 0;
    toggle_page_button(3, 1);
    toggle_page_button(4, 1);
    g_tactical_entry_retains_lock = saved;
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x18118, 154 bytes. Raise or lower the landing gear in flight, unless it is damaged; it is not lowered above 150 m/s. */
void toggle_landing_gear_18118(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);

    if (unit == 0 || g_campaign_ended != 0 || g_flight_frozen != 0 || g_flight_input_blocked != 0
        || g_player_lost != 0 || g_scene_selection_inhibited != 0 || g_player_on_ground != 0)
        return;
    if (EF_U8(unit + 0x197u) > 0x32 || EF_U8(unit + 0x195u) >= 0x64)
        return;
    if (EF_F64(unit + 0x91u) > 150.0 && g_landing_gear_down == 0)
        return;
    g_landing_gear_down = (uint8_t)(1 - g_landing_gear_down);
}
