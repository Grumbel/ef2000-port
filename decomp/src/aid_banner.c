/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The "SMART VIEW-FILTER" banner of the in-flight aid view. While the
 * aid's countdown runs it draws the filter caption, and when it expires
 * the aid restarts its group selection (aid_group.c, 0x1f64, 0x20ec). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define AID_FILTER        EF_U8(0x00196fe9u)  /* 0 squadron .. 5 all aircraft */

#define SITUATION_START   0x1a

#define TEXT_HELD         EF_LOCALIZED(0x001320f6u) /* "CURRENT OBJECT HELD" */
#define TEXT_SMART_FILTER EF_LOCALIZED(0x0013200bu) /* "SMART VIEW-FILTER" */

/* Captions per AID_FILTER value. */
#define TEXT_SQUADRON     EF_LOCALIZED(0x0013201du) /* "IHRE STAFFEL" */
#define TEXT_MISSION      EF_LOCALIZED(0x0013202au) /* "IHR EINSATZ" */
#define TEXT_FRIENDLY     EF_LOCALIZED(0x00132036u) /* "VERBUENDETE MASCHINEN" */
#define TEXT_ENEMY        EF_LOCALIZED(0x0013205eu) /* "GEGNERISCHE MASCHINEN" */
#define TEXT_NEUTRAL      EF_LOCALIZED(0x0013204bu) /* "NEUTRALE MASCHINEN" */
#define TEXT_ALL          EF_LOCALIZED(0x00132074u) /* "SAEMTLICHE FLUGZEUGE" */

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

	if (g_aid_group_timer_hold != 0) {
		formatted_width_48d5c(TEXT_HELD);
		g_tactical_text_shadow = 1;
		draw_shadowed_text_48c90(COLOUR_TITLE, 0x82, 1, TEXT_HELD);
	}
	if (g_aid_banner_countdown < 0)
		return;

	countdown = (int16_t)((uint16_t)g_aid_banner_countdown - g_simulation_tick_step);
	g_aid_banner_countdown = (int16_t)countdown;
	if (countdown < 0) {
		g_aid_priority = 0;
		g_aid_situation = SITUATION_START;
		g_aid_selector_ticks = 1;
		g_aid_group_ticks = 1;
		g_aid_selector_interval = 0;
		g_aid_group_interval = 0;
		select_aid_group_2e04();
		select_active_entry_1f64();
		select_aid_message_20ec();
		if (g_aid_reset_pending != 0) {
			g_aid_group_ticks = 0;
			g_aid_selector_ticks = 0;
			reset_selection_3cf0();
		}
	}

	g_tactical_text_shadow = 1;
	draw_shadowed_text_48c90(COLOUR_TITLE, 0x7e, 0x6c, TEXT_SMART_FILTER);

	/* The original leaves the buffer uninitialized for filters above 5,
	 * which the game never sets; this draws an empty caption instead. */
	text = 0;
	switch (g_aid_filter) {
	case 0: text = TEXT_SQUADRON; break;
	case 1: text = TEXT_MISSION; break;
	case 2: text = TEXT_FRIENDLY; break;
	case 3: text = TEXT_ENEMY; break;
	case 4: text = TEXT_NEUTRAL; break;
	case 5: text = TEXT_ALL; break;
	}
	caption[0] = 0;
	if (text != 0)
		guest_sprintf_a4342(ef_guest_address(caption), text);
	width = (int16_t)formatted_width_48d5c(ef_guest_address(caption));
	g_tactical_text_shadow = 1;
	draw_shadowed_text_48c90(COLOUR_CAPTION, (int16_t)(CAPTION_CENTRE - width / 2), 0x74,
			ef_guest_address(caption));
}
