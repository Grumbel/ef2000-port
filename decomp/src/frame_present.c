/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Presenting a frame with the software mouse cursor (0xc9fc4). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define CURSOR_INDEX         EF_U16(0x0041eedcu)   /* entry of the 25-byte cursor sprites */
#define CURSOR_X             EF_U16(0x0041eefeu)
#define CURSOR_Y             EF_U16(0x0041eefcu)
#define CURSOR_WIDTH         EF_U16(0x0041eed4u)
#define CURSOR_HEIGHT        EF_U16(0x0041eec8u)
#define CURSOR_SPRITES       0x0013728du
#define SPRITE_SIZE          25u
#define SPRITE_SOURCE_X      0x2u    /* int16 */
#define SPRITE_SOURCE_Y      0x4u
#define SPRITE_WIDTH         0x6u
#define SPRITE_HEIGHT        0x8u
#define FADE_PENDING         EF_U8(0x0015b5fau)
#define FADE_PALETTE         0x004195d0u
#define SPRITE_STRIDE        0x100u

struct clip_rect {
	int16_t left, top, width, height;
};

static int cursor_shown(void)
{
	return g_named_entry_enabled != 0u && CURSOR_INDEX != 0u;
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
		width = CURSOR_WIDTH;
		height = CURSOR_HEIGHT;
		if ((int32_t)(int16_t)CURSOR_X + (int16_t)width > (int32_t)g_video_width)
			width = (uint16_t)(g_video_width - CURSOR_X);
		if ((int32_t)(int16_t)CURSOR_Y + (int16_t)height > (int32_t)g_video_height)
			height = (uint16_t)(g_video_height - CURSOR_Y);
		get_screen_rows_eb1f0(CURSOR_X, CURSOR_Y, width, height, get_global_c382c());
		sprite = CURSOR_SPRITES + (uint32_t)CURSOR_INDEX * SPRITE_SIZE;
		blit_bitmap_clipped_ca290(g_ui_style_bitmap_source, (ef_addr32)(uintptr_t)&screen,
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_SOURCE_X),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_SOURCE_Y),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_WIDTH),
		                          (uint32_t)(int32_t)EF_S16(sprite + SPRITE_HEIGHT),
		                          (uint32_t)(int32_t)(int16_t)CURSOR_X, (uint32_t)(int32_t)(int16_t)CURSOR_Y,
		                          SPRITE_STRIDE);
	}
	toggle_page_dc250();
	if (FADE_PENDING != 0u) {
		FADE_PENDING = 0;
		fade_palette_in_de580(FADE_PALETTE);
	}
	if (cursor_shown())
		put_screen_rows_eb050(CURSOR_X, CURSOR_Y, width, height, get_global_c382c());
}
