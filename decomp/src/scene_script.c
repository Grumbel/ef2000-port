/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Stepping the script records of a scene. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define SCENE_VIEW_MATRIX 0x0012dbecu /* g_scene_view_matrix */

/* 0x975f0, 363 bytes: advance a scene script record by one step. The step
 * counter (+8) is incremented and +6 cleared; the old value selects the
 * step (a CS-prefixed jump table in the original):
 *   0  event 0x41 and message 0x0b for the unit named at +0x4c,
 *   1  event 0x24, vector +0x3c = (0, 10000, 0), +0x48 = -0.001f,
 *   2  vector +0x3c = (0, 1000, 0), +0x48 = -0.5f, message 3 for the page,
 *   3  compare the record's height (+0x10) with the ground under it: within
 *      10000 units the camera stays on the scene, otherwise the view is
 *      reset to the standard orientation; either way 32 shake ticks,
 *   5  mark the script finished and return 1.
 * Every other step returns 0. */
uint32_t step_scene_script_975f0(ef_addr32 record)
{
	uint16_t step = EF_U16(record + 8u);
	ef_addr32 unit;
	uint32_t ground;

	EF_U16(record + 6u) = 0;
	EF_U16(record + 8u) = (uint16_t)(step + 1u);
	switch (step) {
	case 0:
		record_scene_event(0x41);
		unit = lookup_filtered_indexed_object(EF_S16(record + 0x4cu));
		if (unit != 0)
			run_page_text_9e508(EF_S16(unit + 0x20u), 0x0bu);
		break;
	case 1:
		record_scene_event(0x24);
		store_triple_ea864(record + 0x3cu, 0, 10000u, 0);
		EF_U32(record + 0x48u) = 0xba83126fu;
		break;
	case 2:
		store_triple_ea864(record + 0x3cu, 0, 1000u, 0);
		EF_U32(record + 0x48u) = 0xbf000000u;
		run_page_text_9e508(g_view_data_page, 3u);
		break;
	case 3:
		ground = cell_distance_at_7b16c(0, EF_S32(record + 0x0cu) >> 8,
			EF_S32(record + 0x14u) >> 8) << 8;
		if ((int32_t)(EF_U32(record + 0x10u) + 1u + ground) > -10000) {
			g_view_scene_camera = 1;
		} else {
			g_view_scene_camera = 0;
			g_view_snap_frames = 1;
			set_identity_matrix(SCENE_VIEW_MATRIX);
			update_scene_angle_first(SCENE_VIEW_MATRIX, 0xc000u);
			update_scene_angle_second(SCENE_VIEW_MATRIX, 0xc001u);
		}
		g_view_shake_ticks = 0x20;
		break;
	case 5:
		g_flight_finished = 1;
		return 1;
	}
	return 0;
}

/* 0x9783c, 16 bytes. Word +6 = 0, word +8 = EDX - 1, tail call 0x975f0. */
uint32_t reset_record_range(ef_addr32 record, uint32_t count)
{
    EF_U16(record + 6u) = 0;
    EF_U16(record + 8u) = (uint16_t)(count - 1u);
    return guest_record_tail(record);
}

/* 0x978e8, 44 bytes. If word +0xa is set: when the signed high word of
 * dword +6 is at most 2, run 0x979c8 and 0x97914; always run 0x97950. */
void update_record_978e8(ef_addr32 record)
{
    if (EF_U16(record + 0xau) != 0) {
        if ((EF_S32(record + 6u) >> 16) <= 2) {
            apply_drag_979c8(record);
            add_scaled_vector_97914(record);
        }
        integrate_motion_97950(record);
    }
}
