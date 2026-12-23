/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Score adjustments and the way to the high-score screen. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x4430, 369 bytes. Apply price/score adjustments to dword 0x1970a0. SEL (AX) 0: find every entry of the 26-byte table at 0x121654 (37 entries; word +0 equal to ID, EDX) and add its dword (+2) times (2 - LEVEL, BL) to the total (negated when MODE, ECX, is 1), reporting each with the text 0x130b9d (name from the table at 0x132dd0, amount) through 0x78aa8. SEL 2: the same with the 40-entry table 0x121a18 and the names 0x1334f4 (index < 27) or 0x1333d4. SEL 3: add (2 - byte 0x197c2f) * 1000. */
void apply_total_adjustment_4430(uint32_t sel, uint32_t id, uint32_t level, uint32_t mode)
{
	uint8_t buf[0x50];
	ef_addr32 bufp = ef_guest_address(buf);
	int32_t i, v;
	uint16_t sid = (uint16_t)id;
	uint8_t lvl = (uint8_t)level;

	switch ((uint16_t)sel) {
	case 0:
		for (i = 0; i < 0x25; i++) {
			uint32_t row = 0x00121654u + (uint32_t)(i * 0x1a);
			if (EF_U16(row) != sid)
				continue;
			v = (int32_t)EF_U32(row + 2u) * (2 - (int32_t)lvl);
			if ((int16_t)mode == 1)
				v = -v;
			g_hiscore_current = g_hiscore_current + (uint32_t)v;
			guest_fn_a4342_va(bufp, 0x00130b9du, EF_U32(0x00132dd0u + (uint32_t)(i * 4)), (uint32_t)v);
			configure_navigation_record(bufp);
		}
		break;
	case 2:
		for (i = 0; i < 0x28; i++) {
			uint32_t row = 0x00121a18u + (uint32_t)(i * 0x1a);
			if (EF_U16(row) != sid)
				continue;
			v = (int32_t)EF_U32(row + 2u) * (2 - (int32_t)lvl);
			if ((int16_t)mode == 1)
				v = -v;
			g_hiscore_current = g_hiscore_current + (uint32_t)v;
			guest_fn_a4342_va(bufp, 0x00130b9du,
			    EF_U32((i < 0x1b ? 0x001334f4u : 0x001333d4u) + (uint32_t)(i * 4)), (uint32_t)v);
			configure_navigation_record(bufp);
		}
		break;
	case 3:
		g_hiscore_current = g_hiscore_current + (uint32_t)((2 - (int32_t)g_hit_was_unguided) * 1000);
		break;
	default:
		break;
	}
}

/* 0x487c, 206 bytes. Select the first entry of the table named 0x17f6f0: look its number up (0x433c; failure reported through the error hook with 0x17f6f4), store it in word 0x121e48, copy byte 0x121e44 to byte +0 of the 25-byte row at 0x1970b8 + 25 * number, run 0x40dc(0) and 0x42a4, apply the texts 0x17f714 and 0x17f648 (0xa4d90), format the one-based number with 0x17f720 into a buffer, look the widget of that name up in the dialog returned for 0x17f648 (0xa78bc) and enable it (0xa72d8), apply 0x17f728 and 0x17f734 (0xa4db0) and 0x17f740 (0xa4d90), then bind the widget named 0x17f74c in that dialog to the text 0x130bac (0xa7588). */
void select_first_entry_487c(void)
{
	char buf[0x28];
	int16_t num;
	uint32_t dlg, widget;

	num = (int16_t)guest_fn_433c_x(0x0017f6f0u);
	g_hiscore_new_rank = (uint16_t)num;
	if (num < 0)
		guest_callptr1_x(g_gui_error_hook, 0x0017f6f4u);
	num = g_hiscore_new_rank;
	EF_U8(0x001970b8u + (uint32_t)((int32_t)num * 25)) = g_difficulty;
	guest_fn_40dc_x(0u);
	guest_fn_42a4_x();
	apply_a4cb4_a4d90(0x0017f714u);
	dlg = apply_a4cb4_a4d90(0x0017f648u);
	guest_sprintf_a4342(ef_guest_address(buf), 0x0017f720u, (uint32_t)((int32_t)num + 1));
	widget = find_widget_checked_a78bc(dlg, ef_guest_address(buf));
	enable_widget_a72d8(widget);
	apply_a4b80_a4db0(0x0017f728u);
	apply_a4b80_a4db0(0x0017f734u);
	dlg = apply_a4cb4_a4d90(0x0017f740u);
	widget = find_widget_checked_a78bc(dlg, 0x0017f74cu);
	guest_bind_dialog_widget(widget, 0x00130bacu);
}

/* 0x4e14, 260 bytes. Enter the high-score screen: load the table, pick the arcade text file for the difficulty and enable the summary widgets. */
void enter_hiscore_screen_4e14(void)
{
	ef_addr32 root, widget, src, node;
	uint32_t i;

	g_animation_step_due = 1u;
	guest_fn_41fc_x();
	guest_fn_42a4_x();
	g_flight_world_active = 1u;
	release_parser_buffers();
	g_hiscore_current = 0u;
	g_arcade_mission = 1u;
	apply_a4cb4_a4d90(0x0017f648u);
	switch ((int16_t)g_difficulty_word) {
	case 1:
		root = find_named_or_abort_a46cc(0x0017f6acu);
		widget = find_widget_checked_a78bc(root, 0x0017f6b8u);
		src = 0x0017f7b8u;
		break;
	case 2:
		root = find_named_or_abort_a46cc(0x0017f6acu);
		widget = find_widget_checked_a78bc(root, 0x0017f6c0u);
		src = 0x0017f7c4u;
		break;
	default:
		root = find_named_or_abort_a46cc(0x0017f6acu);
		widget = find_widget_checked_a78bc(root, 0x0017f6c4u);
		src = 0x0017f7d0u;
		break;
	}
	for (i = 0; i < 11u; i++)
		EF_U8(0x001f8fc8u + i) = EF_U8(src + i);
	enable_widget_a72d8(widget);
	root = find_named_or_abort_a46cc(0x0017f7e8u);
	widget = find_widget_checked_a78bc(root, 0x0017f7f4u);
	enable_widget_a72d8(widget);
	guest_fn_7bee8_x(0x00121e40u);
	node = find_named_or_abort_a46cc(0x0017f7a4u);
	EF_U16(node + 0xd6u) = 0u;
	set_session_text_7c4fc(g_difficulty_row_pool + 0x28u, node);
	redraw_item_a5ef8(EF_U8(node + 0x10u));
	guest_fn_40dc_x(0u);
}
