/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The text-mode choice menu of the start-up data check. */

#include "ef_abi.h"
#include "ef_mem.h"

/* A menu: a pointer to the item strings, the item count and an optional
 * title string. */
#define MENU_ITEMS 0x00u
#define MENU_COUNT 0x08u /* word */
#define MENU_TITLE 0x0au

#define KEY EF_U8(0x0041f833u)
#define CURSOR_Y EF_S16(0x00425fc6u)
#define CURSOR_X EF_S16(0x00425fc8u)
#define VERBOSE EF_U8(0x0041f7bau)
#define MESSAGE_HOOK EF_U32(0x00132a74u)
#define MESSAGE_LEAVING 0x001822c4u /* "Returning to dos" */

#define MENU_PALETTE 0x001251b0u
#define PALETTE_DEST 0x0019b3a0u

#define KEY_QUIT 0x10u   /* Q */
#define KEY_ENTER 0x1cu
#define KEY_DOWN 0x71u
#define KEY_UP 0x79u

#define CENTRE_X 0xa0
#define TITLE_Y 5u
#define LINE_HEIGHT 10
#define HIT_HEIGHT 6
#define COLOUR_TEXT 0xd7u
#define COLOUR_SELECTED 0x9fu
#define COLOUR_BAR 0x0eu

static int16_t half_width(ef_addr32 text)
{
	return (int16_t)((int16_t)text_width_raw_dd650(text) / 2);
}

static ef_addr32 item(ef_addr32 menu, int16_t i)
{
	return EF_U32(EF_U32(menu + MENU_ITEMS) + (uint32_t)((int32_t)i * 4));
}

/* 0x27d18, 721 bytes. Show MENU (EAX) centred on the screen with the
 * selected item on a bar and wait for a choice: Down/Up move the
 * selection, a click on an item selects it and closes the menu after one
 * more frame, Enter closes it. Enter and Q print "Returning to dos" when
 * verbose. Returns the selected item. */
uint16_t run_choice_menu_27d18(ef_addr32 menu)
{
	ef_addr32 title;
	int16_t selection;
	int16_t waiting;
	int16_t running;
	int16_t top;
	int16_t y;
	int16_t x;
	int16_t half;
	int16_t i;
	uint8_t buttons;

	running = 1;
	selection = 0;
	waiting = 1;
	set_param_block_dd9e4(MENU_PALETTE, PALETTE_DEST, 4u, 4u, 0x0cu, 9u, 0u, 0u);
	top = (int16_t)((EF_U32(menu + MENU_TITLE) == 0u ? 100 : 120) - EF_S16(menu + MENU_COUNT) * 5);
	half = 0;

	while (running != 0) {
		y = top;
		call_e9a24_c3888();
		title = EF_U32(menu + MENU_TITLE);
		if (title != 0u)
			draw_text_small_dd6a0(COLOUR_TEXT, (uint32_t)(int32_t)(int16_t)(CENTRE_X - half_width(title)),
			                      TITLE_Y, title);
		for (i = 0; i < EF_S16(menu + MENU_COUNT); i++) {
			half = half_width(item(menu, i));
			x = (int16_t)(CENTRE_X - half);
			if (i == selection) {
				fill_rect_ceccc(COLOUR_BAR, 0x9e - half, y - 2, half + 0xa2, y + 7);
				draw_text_small_dd6a0(COLOUR_SELECTED, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, item(menu, i));
			} else {
				draw_text_small_dd6a0(COLOUR_TEXT, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, item(menu, i));
			}
			y = (int16_t)(y + LINE_HEIGHT);
		}
		toggle_page_dc250();
		select_buffer_15b758();

		KEY = 0;
		save_and_draw_block_dd8dc();
		do {
			run_shutdown_pair_dd8d0();
			buttons = (uint8_t)(mouse_read_buttons_ce064() & 1u);
			wait_vsync_dc2e0();
		} while (KEY == 0u && buttons == 0u && waiting != 0);
		if (waiting == 0)
			running = 0;
		leave_scroll_mode_c39ac();

		if (buttons != 0u) {
			poll_mouse_ddae0();
			y = top;
			for (i = 0; i < EF_S16(menu + MENU_COUNT); i++) {
				if (CURSOR_X >= CENTRE_X - half && CURSOR_X <= half + CENTRE_X && y <= CURSOR_Y &&
				    CURSOR_Y <= y + HIT_HEIGHT) {
					selection = i;
					i = EF_S16(menu + MENU_COUNT);
					waiting--;
				}
				y = (int16_t)(y + LINE_HEIGHT);
			}
		}

		switch (KEY) {
		case KEY_UP:
			if (selection != 0)
				selection--;
			break;
		case KEY_DOWN:
			if (selection < EF_S16(menu + MENU_COUNT) - 1)
				selection++;
			break;
		case KEY_ENTER:
			running = 0;
			/* fall through */
		case KEY_QUIT:
			if (VERBOSE != 0u)
				guest_callptr1_x(MESSAGE_HOOK, MESSAGE_LEAVING);
			break;
		}
		KEY = 0;
	}
	return (uint16_t)selection;
}
