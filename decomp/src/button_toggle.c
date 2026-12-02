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
#define CURRENT_BUTTON     0x00122880u /* word: button whose handler runs */

#define BUTTON_LOCKED      0x08u

/* 0x12d90, 126 bytes. Toggle button SLOT of page PAGE: unless it is
 * locked, flip its state, redraw it, refresh its group and run its
 * handler with the current-button word set to its index. The word is
 * restored afterwards. Index -1 does nothing. */
void toggle_page_button(int16_t slot, int16_t page)
{
	uint16_t saved = EF_U16(CURRENT_BUTTON);
	int16_t index = (int16_t)(slot + EF_U16(BUTTON_PAGE_BASE + (uint32_t)(int32_t)page * 2u));

	if (index != -1) {
		ef_addr32 rec = BUTTON_RECORDS + (uint32_t)(int32_t)index * BUTTON_SIZE;

		if ((EF_U8(rec + BUTTON_FLAGS) & BUTTON_LOCKED) == 0u) {
			ef_addr32 handler;

			EF_U8(rec + BUTTON_STATE) = (uint8_t)(1u - EF_U8(rec + BUTTON_STATE));
			draw_button_11e7c(index);
			refresh_group_entries_12210(index);
			handler = EF_U32(rec + BUTTON_CALLBACK);
			EF_U16(CURRENT_BUTTON) = (uint16_t)index;
			if (handler != 0u)
				guest_callptr0_x(handler);
		}
	}
	EF_U16(CURRENT_BUTTON) = saved;
}
