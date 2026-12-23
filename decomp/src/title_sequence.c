/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The title sequence. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x97dcc (412 bytes): play the data-file driven title sequence.
 * Nothing happens unless the file at 0x15b7e7 checks out.  The two records
 * read through 0xeac48 are pumped (0xeab44) until they finish, then the
 * file is opened again and the frames are shown at a 4-tick pace until the
 * key flag 0x41f833 or the frame callback 0xe3ad0 ends the loop. */
void show_title_sequence_97dcc(void)
{
	uint32_t ticks;
	uint32_t now;
	uint16_t pending;
	uint16_t toggle;
	uint8_t running;

	if (!check_data_file_e3b7c(0x0015b7e7u))
		return;
	reset_engine_e4264();
	set_black_palette_d65e8();
	EF_U32(0x00214564u) = 0x0012dce6u;
	EF_U32(0x00214568u) = 0x0012dceau;
	EF_U32(0x00214570u) = 0x0012dcecu;
	if ((uint16_t)guest_fn_eac48_x(5, 0x00214560u) == 0) {
		fade_palette_in_de580(0x00425c8cu);
		do {
			pending = (uint16_t)pump_records_eab44();
			load_buffer_from_frame_a();
			flip_video_page();
		} while (pending != 0);
	}
	release_pending_handle_eae10();
	EF_U32(0x00214564u) = 0x0012dce0u;
	if ((uint16_t)guest_fn_eac48_x(5, 0x00214560u) == 0) {
		fade_palette_in_de580(0x00425c8cu);
		do {
			pending = (uint16_t)pump_records_eab44();
			load_buffer_from_frame_a();
			flip_video_page();
		} while (pending != 0);
	}
	release_pending_handle_eae10();
	init_pattern_display_e4188();
	update_box_view_97d10(0, 0x13f, 0, 0xc7);
	update_view_scale_dc314();
	if (open_resource_file_e378c(0x0015b7e7u)) {
		clear_screen_buffer();
		flip_video_page();
		apply_palette_d663c(0x00425190u);
		toggle = 0;
		g_key_scancode = 0;
		ticks = sample_tick_counter();
		do {
			reset_view_c4105();
			running = reload_halfword_table_e3ad0();
			guest_fn_d86e0_x(EF_U16(0x001590a8u), EF_U16(0x001590b0u));
			toggle = (uint16_t)~toggle;
			guest_fn_c4167_x();
			if (toggle != 0)
				draw_pair_97d90(0x11c, 0, 0x0012fc24u);
			flip_video_page();
			do {
				now = sample_tick_counter();
			} while ((int32_t)(now - ticks) < 4);
			ticks = now;
			if (g_key_scancode != 0)
				running = 0;
		} while (running != 0);
		release_saved_handle_e3b58();
	}
	reset_engine_e4264();
	init_pattern_display_e4188();
	update_view_scale_dc314();
}

/* 0x97d90, 48 bytes. 0xe30e0 at (0, x+1, y+1) and (6, x, y), with ECX = EBX. */
void draw_pair_97d90(int16_t x, int16_t y, uint32_t extra)
{
    draw_text_e30e0(0, (int32_t)x + 1, (int32_t)y + 1, extra);
    draw_text_e30e0(6, (int32_t)x, (int32_t)y, extra);
}
