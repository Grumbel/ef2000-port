/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Animated event markers on the campaign map. Each entry of the tactical
 * event ring (appended by 0x41f64) plays an eight-frame 14x14 animation
 * from the map sprite sheet, one frame per map redraw, and switches
 * itself off after the last frame. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define RING_ENTRIES   20
#define MARKER_PIXELS  14
#define MARKER_FRAMES  8
#define MAP_HEIGHT     400
#define SHEET_STRIDE   0x280

/* Sheet rows of the two marker kinds; kind 0 uses the first. */
#define ROW_KIND_ZERO  100
#define ROW_OTHER      97

/* Sheet columns per animation frame; the first and last frames repeat. */
static const int16_t frame_column[2][MARKER_FRAMES] = {
	{ 0x106, 0x106, 0x114, 0x122, 0x12d, 0x138, 0x143, 0x143 },
	{ 0x193, 0x193, 0x19e, 0x1aa, 0x1b5, 0x1c0, 0x1cb, 0x1cb },
};

/* 0x42004  size 0x13d  Draw and advance the campaign map's event markers. */
void draw_map_event_markers_42004(void)
{
	int16_t i;

	for (i = 0; i < RING_ENTRIES; i++) {
		ef_tactical_ring_entry *entry = &g_tactical_ring[i];
		int16_t row;
		int16_t column;
		int other;

		if (entry->enabled == 0)
			continue;

		/* The original reuses a stale column for frames above 7, which
		 * the ring never holds; those draw the last frame here. */
		other = entry->kind != 0;
		row = other ? ROW_OTHER : ROW_KIND_ZERO;
		column = frame_column[other][entry->frame < MARKER_FRAMES ? entry->frame : MARKER_FRAMES - 1];
		draw_scaled_sprite_ca620(g_map_sprite_sheet + (uint32_t)((int32_t)row * SHEET_STRIDE + column),
				(uint32_t)(int32_t)(int16_t)(entry->x - 6),
				(uint32_t)(int32_t)(int16_t)(MAP_HEIGHT - entry->y - 5),
				MARKER_PIXELS, MARKER_PIXELS, SHEET_STRIDE);

		if (entry->frame == MARKER_FRAMES - 1)
			entry->enabled = 0;
		else
			entry->frame++;
	}
}
