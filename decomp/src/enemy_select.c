/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resetting the custom-mission dialogs after the enemy selection is
 * built (0x7ccdc). */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define REPLAY_WINDOW_OPEN   EF_U8(0x0012b052u)
#define ENEMY_TYPES          0x0012afdcu   /* int16 unit type per enemy entry */
#define ENEMY_ENTRIES        36
#define TYPE_NAMES           0x00132dd0u   /* string pointer per unit type */
#define FULL_ARMAMENT_TEXT   0x00131eebu
#define MEDIUM_ALTITUDE_TEXT 0x00131f0bu
#define GLOBAL_TEXT_SIZE     EF_U16(0x001f8fdcu)
#define GLOBAL_TEXT_ID       EF_U16(0x001f8fd8u)
#define CUSTOM_PENDING_A     EF_U8(0x001f9004u)
#define CUSTOM_PENDING_B     EF_U8(0x001f9008u)
#define SLOTS                5

/* Activate the widget named NAME. */
static void activate_named(ef_addr32 name)
{
	activate_widget_a4cb4(EF_U8(find_named_or_abort_a46cc(name) + 0x10u));
}

/* Check the entry NAME of the "custom" dialog DIALOG. */
static void check_entry(ef_addr32 dialog, ef_addr32 name)
{
	guest_fn_a72d8(find_widget_checked_a78bc(dialog, name));
}

/* 0x7ccdc, 648 bytes. Activate the "network" widget in network mode and
 * "replaywin" while a replay window is open, label the 36 entries of the
 * enemy selection list with their unit type names, check the default
 * custom-mission options (glacier, 12 nm, day, good weather, pro,
 * head-on, medium skill, slot 1) and title the five slot lines, then set
 * all slots to type 0 with full armament, medium skill and no aircraft
 * except one each in the first two (the first takes the tactical lookup
 * count in network mode), select the first slot and use the
 * "custom.cfg" configuration. */
void finish_enemy_selection_7ccdc(void)
{
	char text[0x44];
	ef_addr32 dialog, entry;
	int16_t i;

	g_page_value_updates_enabled = 1;
	if (g_custom_player_mode == 1u)
		activate_named(0x00187f74u);                          /* "network" */
	if (REPLAY_WINDOW_OPEN != 0u)
		activate_named(0x00187f7cu);                          /* "replaywin" */

	entry = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00187f88u), 0x00187c98u); /* "enemysel", "1" */
	for (i = 0; i < ENEMY_ENTRIES; ++i) {
		if (entry == 0u)
			continue;
		show_widget_a7588(entry, EF_U32(TYPE_NAMES + (uint32_t)((int32_t)EF_S16(ENEMY_TYPES + (uint32_t)(i * 2)) * 4)));
		entry = EF_U32(entry + 0x21u);
	}

	dialog = find_named_or_abort_a46cc(0x00187f94u);              /* "custom" */
	check_entry(dialog, 0x00187f9cu);                             /* "glacier" */
	check_entry(dialog, 0x00187fa4u);                             /* "12nm" */
	check_entry(dialog, 0x00187facu);                             /* "day" */
	check_entry(dialog, 0x00187fb0u);                             /* "good" */
	check_entry(dialog, 0x00187eccu);                             /* "pro" */
	check_entry(dialog, 0x00187fb8u);                             /* "headon" */
	check_entry(dialog, 0x00187fc0u);                             /* "medium" */
	check_entry(dialog, 0x00187fc8u);                             /* "slot1" */

	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x00187fd0u,  /* "1 EF2000 EuroFighter %s %s" */
	                    FULL_ARMAMENT_TEXT, MEDIUM_ALTITUDE_TEXT);
	show_widget_a7588(find_widget_checked_a78bc(dialog, 0x00187fc8u), (ef_addr32)(uintptr_t)text); /* "slot1" */
	show_widget_a7588(find_widget_checked_a78bc(dialog, 0x00187fecu), (ef_addr32)(uintptr_t)text); /* "slot2" */
	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x00187ff4u,  /* "0 EF2000 EuroFighter %s %s" */
	                    FULL_ARMAMENT_TEXT, MEDIUM_ALTITUDE_TEXT);
	show_widget_a7588(find_widget_checked_a78bc(dialog, 0x00188010u), (ef_addr32)(uintptr_t)text); /* "slot3" */
	show_widget_a7588(find_widget_checked_a78bc(dialog, 0x00188018u), (ef_addr32)(uintptr_t)text); /* "slot4" */
	show_widget_a7588(find_widget_checked_a78bc(dialog, 0x00188020u), (ef_addr32)(uintptr_t)text); /* "slot5" */

	guest_fn_a72d8(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00187f88u), 0x00187c98u)); /* "enemysel", "1" */
	GLOBAL_TEXT_ID = (uint16_t)call_9de08_9ddfc(0x00188028u);   /* "efa_glob" */
	GLOBAL_TEXT_SIZE = 0xdac;
	g_custom_slot = 0;
	for (i = 0; i < SLOTS; ++i) {
		g_custom_slot_type[i] = 0;
		g_custom_slot_guns_only[i] = 0;
		g_custom_slot_count[i] = 0;
		g_custom_slot_skill[i] = 1;
	}
	g_custom_slot_count[1] = 1;
	g_custom_slot_count[0] = 1;
	if (g_custom_player_mode == 1u)
		g_custom_slot_count[0] = (uint8_t)g_tactical_lookup_count;
	simNextFlight(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00188034u), 0x00187fc8u)); /* "Custom", "slot1" */
	memcpy(g_config_file_name, "custom.cfg", 11);
	CUSTOM_PENDING_B = 0;
	CUSTOM_PENDING_A = 0;
}
