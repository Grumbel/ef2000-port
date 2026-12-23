/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Presenting a frame with the software mouse cursor (0xc9fc4). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define CURSOR_SPRITES       0x0013728du
#define SPRITE_SIZE          25u
#define SPRITE_SOURCE_X      0x2u    /* int16 */
#define SPRITE_SOURCE_Y      0x4u
#define SPRITE_WIDTH         0x6u
#define SPRITE_HEIGHT        0x8u
#define FADE_PALETTE         0x004195d0u
#define SPRITE_STRIDE        0x100u

struct clip_rect {
	int16_t left, top, width, height;
};

static int cursor_shown(void)
{
	return g_named_entry_enabled != 0u && g_cursor_index != 0u;
}

/* 0xc9fc4, 439 bytes. Run the pending handlers; while the cursor is
 * shown save the screen under it (clipped to the screen edge) and draw
 * its sprite clipped to the screen, flip the page, run a pending palette
 * fade, then put the saved screen back so the next frame draws on a
 * clean page. */
void present_frame_c9fc4(void)
{
	struct clip_rect screen;
	ef_addr32 sprite;
	uint16_t width = 0, height = 0;

	screen.left = 0;
	screen.top = 0;
	run_pending_handlers_a61b0();
	if (cursor_shown()) {
		screen.width = (int16_t)g_video_width;
		screen.height = (int16_t)g_video_height;
		width = g_cursor_width;
		height = g_cursor_height;
		if ((int32_t)(int16_t)(uint16_t)g_pointer_x + (int16_t)width > (int32_t)g_video_width)
			width = (uint16_t)(g_video_width - (uint16_t)g_pointer_x);
		if ((int32_t)(int16_t)(uint16_t)g_pointer_y + (int16_t)height > (int32_t)g_video_height)
			height = (uint16_t)(g_video_height - (uint16_t)g_pointer_y);
		get_screen_rows_eb1f0((uint16_t)g_pointer_x, (uint16_t)g_pointer_y, width, height, get_work_frame_b());
		sprite = CURSOR_SPRITES + (uint32_t)g_cursor_index * SPRITE_SIZE;
		blit_bitmap_clipped_ca290(g_ui_style_bitmap_source, ef_guest_address(&screen),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_SOURCE_X),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_SOURCE_Y),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_WIDTH),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_HEIGHT),
		                          (uint32_t)(int32_t)(int16_t)(uint16_t)g_pointer_x, (uint32_t)(int32_t)(int16_t)(uint16_t)g_pointer_y,
		                          SPRITE_STRIDE);
	}
	flip_video_page();
	if (g_fade_in_pending != 0u) {
		g_fade_in_pending = 0;
		fade_palette_in_de580(FADE_PALETTE);
	}
	if (cursor_shown())
		put_screen_rows_eb050((uint16_t)g_pointer_x, (uint16_t)g_pointer_y, width, height, get_work_frame_b());
}

/* 0xab954. Show the finished frame (0xc9fc4). */
uint32_t gui_present_frame(uint32_t a)
{
    return guest_tail_c9fc4(a);
}

/* 0xc9ec4. Clear the screen buffer (0xdc2c0). */
void gui_clear_screen(void)
{
    guest_tail_dc2c0();
}

/* 0xca17c, 74 bytes. */
void redraw_ca17c(void)
{
    g_gui_direct_draw = 1;
    clear_screen_buffer();
    if (g_fade_in_pending != 0)
        set_black_palette_d65e8();
    else
        apply_palette_d663c(0x004195d0u);
    redraw_entries_a6038();
    g_ui_state_byte_13725d = 0;
    g_gui_direct_draw = 0;
    run_entry_callbacks_abde4();
    present_frame_c9fc4();
}
