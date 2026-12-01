/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The "SMART VIEW-FILTER" banner of the in-flight aid view. While the
 * aid's countdown runs it draws the filter caption, and when it expires
 * the aid restarts its group selection (aid_group.c, 0x1f64, 0x20ec). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define AID_HELD          EF_U8(0x00196ff1u)  /* the current object is held */
#define AID_FILTER        EF_U8(0x00196fe9u)  /* 0 squadron .. 5 all aircraft */
#define AID_COUNTDOWN     EF_U16(0x00196feau) /* int16, banner shown while >= 0 */
#define AID_SCAN_FIRST    EF_U16(0x00196fecu)
#define AID_REQUEST       EF_U16(0x00196feeu)
#define AID_CHANGED       EF_U8(0x00196ff0u)
#define AID_PRIORITY      EF_U8(0x0019707fu)
#define AID_SITUATION     EF_U8(0x00197080u)
#define AID_MESSAGE_TIME  EF_U16(0x00197089u)
#define AID_NEXT_CHECK    EF_U32(0x0019708bu)
#define TEXT_SHADOW       EF_U8(0x00127b1au)  /* one-shot drop shadow, cleared by 0x48c90 */

#define SITUATION_START   0x1a

#define TEXT_HELD         0x001320f6u /* "CURRENT OBJECT HELD" */
#define TEXT_SMART_FILTER 0x0013200bu /* "SMART VIEW-FILTER" */

/* Captions per AID_FILTER value. */
#define TEXT_SQUADRON     0x0013201du /* "IHRE STAFFEL" */
#define TEXT_MISSION      0x0013202au /* "IHR EINSATZ" */
#define TEXT_FRIENDLY     0x00132036u /* "VERBUENDETE MASCHINEN" */
#define TEXT_ENEMY        0x0013205eu /* "GEGNERISCHE MASCHINEN" */
#define TEXT_NEUTRAL      0x0013204bu /* "NEUTRALE MASCHINEN" */
#define TEXT_ALL          0x00132074u /* "SAEMTLICHE FLUGZEUGE" */

#define COLOUR_TITLE      12u
#define COLOUR_CAPTION    7u
#define CAPTION_CENTRE    0xa0

/* 0x3ea8  size 0x168  Draw the aid view-filter banner and restart the
 * aid selection when its countdown expires. */
void draw_aid_filter_banner_3ea8(void)
{
	char caption[0x50];
	ef_addr32 text;
	int16_t width;
	int16_t countdown;

	if (AID_HELD != 0) {
		formatted_width_48d5c(TEXT_HELD);
		TEXT_SHADOW = 1;
		draw_shadowed_text_48c90(COLOUR_TITLE, 0x82, 1, TEXT_HELD);
	}
	if ((int16_t)AID_COUNTDOWN < 0)
		return;

	countdown = (int16_t)(AID_COUNTDOWN - g_simulation_tick_step);
	AID_COUNTDOWN = (uint16_t)countdown;
	if (countdown < 0) {
		AID_PRIORITY = 0;
		AID_SITUATION = SITUATION_START;
		AID_SCAN_FIRST = 1;
		AID_REQUEST = 1;
		AID_MESSAGE_TIME = 0;
		AID_NEXT_CHECK = 0;
		select_aid_group_2e04();
		select_active_entry_1f64();
		select_aid_message_20ec();
		if (AID_CHANGED != 0) {
			AID_REQUEST = 0;
			AID_SCAN_FIRST = 0;
			reset_selection_3cf0();
		}
	}

	TEXT_SHADOW = 1;
	draw_shadowed_text_48c90(COLOUR_TITLE, 0x7e, 0x6c, TEXT_SMART_FILTER);

	/* The original leaves the buffer uninitialized for filters above 5,
	 * which the game never sets; this draws an empty caption instead. */
	text = 0;
	switch (AID_FILTER) {
	case 0: text = TEXT_SQUADRON; break;
	case 1: text = TEXT_MISSION; break;
	case 2: text = TEXT_FRIENDLY; break;
	case 3: text = TEXT_ENEMY; break;
	case 4: text = TEXT_NEUTRAL; break;
	case 5: text = TEXT_ALL; break;
	}
	caption[0] = 0;
	if (text != 0)
		guest_sprintf_a4342((ef_addr32)(uintptr_t)caption, text);
	width = (int16_t)formatted_width_48d5c((ef_addr32)(uintptr_t)caption);
	TEXT_SHADOW = 1;
	draw_shadowed_text_48c90(COLOUR_CAPTION, (int16_t)(CAPTION_CENTRE - width / 2), 0x74,
			(ef_addr32)(uintptr_t)caption);
}
