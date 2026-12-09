/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The stores page of a cockpit display: the aircraft's outline with its
 * weapon stations and the countermeasure and gun counts. */

#include "ef_abi.h"
#include "ef_mem.h"

#define CURRENT_INDEX EF_S16(0x001f71cau) /* high word of 0x1f71c8 */

/* Display boxes, 10 bytes each at 0x127a98. */
#define BOX(index) (0x00127a98u + (uint32_t)((int32_t)(index) * 10))
#define BOX_X 0x00u      /* int16, centre */
#define BOX_Y 0x02u      /* int16, centre */
#define BOX_WIDTH 0x04u  /* int16 */
#define BOX_HEIGHT 0x06u /* int16 */
#define BOX_SLOT 0x08u   /* int8, text slot or -1 */
#define BOX_LARGE 0x09u  /* byte, nonzero on a full-size display */

/* The aircraft symbol, a font of one glyph. */
#define AIRCRAFT_GLYPH 0x00123020u
#define GLYPH_WIDTH EF_U8(0x00123020u)
#define GLYPH_HEIGHT EF_U8(0x00123021u)

/* Object record fields. */
#define OBJECT_STATIONS 0x19bu /* three bytes per station: */
#define STATION_TYPE 0x00u     /* int8 weapon type */
#define STATION_COUNT 0x01u    /* word */
#define OBJECT_GUN 0x1d5u      /* int16 rounds */
#define OBJECT_SELECTED 0x1d7u /* int8, selected station */
#define OBJECT_CHAFF 0x1d8u    /* int16 */
#define OBJECT_FLARES 0x1dau   /* int16 */
#define STATIONS 13

#define WEAPON_NAME(type) EF_U32(0x0012bc68u + (uint32_t)(int32_t)(type) * 0x91u)

/* Countermeasure stocks to warn below. */
#define CHAFF_STOCK EF_S16(0x0012d7b0u)
#define FLARE_STOCK EF_S16(0x0012d7aeu)

#define COLOUR_BOX 3u
#define COLOUR_GLYPH 7u
#define COLOUR_TEXT 7u
#define COLOUR_LOW 12u
#define COLOUR_NAME 2u
#define COLOUR_SELECTED 12u
#define COLOUR_STATION 2u

static uint32_t level_colour(int32_t value, int32_t low)
{
	return value > low ? COLOUR_TEXT : COLOUR_LOW;
}

/* 0x1e7c0, 1070 bytes. Draw the stores page into display box INDEX (AX)
 * for the current object: clear the box, draw the aircraft symbol (twice
 * more offset by a pixel on a small display) and an icon per loaded
 * station, the selected one highlighted. A full-size display also lists
 * the chaff, flare and gun counts, each in the warning colour when low,
 * and the selected weapon's name, and gets its label. */
void draw_stores_page_1e7c0(int16_t index)
{
	ef_addr32 box;
	ef_addr32 object;
	ef_addr32 station;
	ef_addr32 name;
	int16_t x, y, width, height;
	int16_t text_x, text_y;
	int32_t left, right, top, bottom;
	int32_t glyph_x, glyph_y;
	int32_t lines;
	int16_t i;

	box = BOX(index);
	x = EF_S16(box + BOX_X);
	y = EF_S16(box + BOX_Y);
	width = EF_S16(box + BOX_WIDTH);
	text_x = (int16_t)(x - ((width - (int32_t)GLYPH_WIDTH) >> 1) + 3);
	text_y = (int16_t)(y + 4);
	height = EF_S16(box + BOX_HEIGHT);
	name = 0;
	object = lookup_filtered_indexed_object(CURRENT_INDEX);
	if (object == 0u)
		return;
	if ((int8_t)EF_U8(box + BOX_SLOT) != -1) {
		uint32_t slot = get_text_slot_cd7f0((int8_t)EF_U8(box + BOX_SLOT));

		if (slot == 0u)
			return;
		enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
	}

	left = x - (width >> 1);
	right = x + (width >> 1);
	top = y - (height >> 1);
	bottom = y + (height >> 1);
	fill_rect_ceccc(COLOUR_BOX, left, top, right, bottom);
	latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
	store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);

	glyph_x = text_x - ((int16_t)GLYPH_WIDTH >> 1);
	glyph_y = text_y - ((int16_t)GLYPH_HEIGHT >> 1);
	if (EF_U8(box + BOX_LARGE) == 0u) {
		draw_mono_glyph_cf7c4(AIRCRAFT_GLYPH, (uint32_t)glyph_y, (uint32_t)(glyph_x + 1), COLOUR_GLYPH);
		draw_mono_glyph_cf7c4(AIRCRAFT_GLYPH, (uint32_t)(glyph_y + 1), (uint32_t)(glyph_x + 1), COLOUR_GLYPH);
	}
	draw_mono_glyph_cf7c4(AIRCRAFT_GLYPH, (uint32_t)glyph_y, (uint32_t)glyph_x, COLOUR_GLYPH);

	for (i = 0; i < STATIONS; i++) {
		station = object + OBJECT_STATIONS + (uint32_t)(i * 3);
		if (EF_U16(station + STATION_COUNT) == 0u)
			continue;
		if ((int16_t)(int8_t)EF_U8(object + OBJECT_SELECTED) == i) {
			draw_icon_1e6f0(COLOUR_SELECTED, EF_U8(box + BOX_LARGE),
			                (uint32_t)(int32_t)(int8_t)EF_U8(station + STATION_TYPE), (uint32_t)(int32_t)i,
			                (uint32_t)(int32_t)text_x, (uint32_t)(int32_t)text_y);
			name = WEAPON_NAME((int8_t)EF_U8(station + STATION_TYPE));
		} else {
			draw_icon_1e6f0(COLOUR_STATION, EF_U8(box + BOX_LARGE),
			                (uint32_t)(int32_t)(int8_t)EF_U8(station + STATION_TYPE), (uint32_t)(int32_t)i,
			                (uint32_t)(int32_t)text_x, (uint32_t)(int32_t)text_y);
		}
	}
	if (EF_U8(box + BOX_LARGE) == 0u)
		return;

	lines = ((width >> 1) * 5) / 6; /* first line above the centre */
	draw_formatted_text_mode_48bb0(level_colour(CHAFF_STOCK, 5), 1u, (int16_t)(x + 15), (int16_t)(y - lines + 15),
	                               0x00181aa0u /* "CHF %hd" */, (int32_t)EF_S16(object + OBJECT_CHAFF));
	draw_formatted_text_mode_48bb0(level_colour(FLARE_STOCK, 5), 1u, (int16_t)(x + 15), (int16_t)(y - lines + 25),
	                               0x00181aa8u /* "FLR %hd" */, (int32_t)EF_S16(object + OBJECT_FLARES));
	draw_formatted_text_mode_48bb0(level_colour(EF_S16(object + OBJECT_GUN), 100), 1u, (int16_t)(x + 15),
	                               (int16_t)(y - lines + 35), 0x00181ab0u /* "GUN %hd" */,
	                               (int32_t)EF_S16(object + OBJECT_GUN));
	if (name != 0u)
		draw_formatted_text_mode_48bb0(COLOUR_NAME, 1u, (int16_t)(x + 15), (int16_t)(y - lines + 45),
		                               0x00181ab8u /* "%s" */, name);
	label_box_5fc80((uint32_t)(int32_t)index);
}
