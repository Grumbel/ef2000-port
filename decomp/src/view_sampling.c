/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The ground colour under a point, sampled from a rendered view. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x39548: classify the view sample at a fixed-point position and return a table value. */
int16_t classify_view_sample_39548(ef_addr32 p, int16_t d, int16_t m)
{
	int32_t x, z, cell;
	int16_t y16, t, si, di;
	uint16_t du = (uint16_t)d;

	if (m == 1) {
		if (d == 1)
			return (int16_t)EF_U16(0x00425bdeu);
		return -1;
	}
	x = (int32_t)EF_U32(p) >> 8;
	y16 = (int16_t)((int32_t)EF_U32(p + 4u) >> 8);
	z = (int32_t)EF_U32(p + 8u) >> 8;
	if (m == 3) {
		if (d == 1)
			return (int16_t)EF_U16(0x00425bdeu);
		update_proximity_39874((uint16_t)x, (uint32_t)(int32_t)y16, (uint16_t)z);
		return (int16_t)EF_U16(0x00425be6u);
	}
	cell = (int16_t)read_plane_cell((uint32_t)((int32_t)g_scene_metric_ref_packed >> 16),
	                               (int32_t)EF_U32(p) >> 19, (int32_t)EF_U32(p + 8u) >> 19);
	if (cell == -1)
		return -1;
	t = (int16_t)centre_view_sample_39744(cell, (uint16_t)x, (int32_t)y16, (uint16_t)z);
	si = -1;
	di = -1;
	if (t >= 0xb0 && t <= 0xdf)
		si = 3;
	if (t >= 0x20 && t <= 0x4f)
		si = 0;
	if (t >= 0x70 && t <= 0x8f)
		si = 2;
	if (du == 1u) {
		if (si == 0)
			di = (int16_t)EF_U16(0x00425beau);
		if (si == 3)
			di = (int16_t)EF_U16(0x00425beeu);
		if (si == 2)
			di = (int16_t)EF_U16(0x00425bd4u);
	} else if (du == 4u) {
		if (si == 0 || si == 3)
			di = g_projectile_ground_event;
		if (si == 2)
			di = (int16_t)EF_U16(0x00425bdau);
	} else {
		if (si == 0) {
			di = (int16_t)EF_U16(0x00425becu);
			update_proximity_39874((uint16_t)x, (uint32_t)(int32_t)y16, (uint16_t)z);
		}
		if (si == 3) {
			di = (int16_t)EF_U16(0x00425bd6u);
			update_proximity_39874((uint16_t)x, (uint32_t)(int32_t)y16, (uint16_t)z);
		}
		if (si == 2)
			di = (int16_t)EF_U16(0x00425bd8u);
	}
	return di;
}

/* Original 0x39744 (303 bytes). Centre the 3D view on the screen: set the
 * clip window around the screen centre, load the camera angles (A, B-0xc8
 * shifted, 11-bit C/D) into the renderer state, sample one pixel at the
 * centre via 0xc3f50, restore the full-screen clip window and return the
 * sampled byte. */
uint8_t centre_view_sample_39744(int16_t a, uint16_t d, int16_t b, uint16_t c)
{
    int32_t half_w, half_h, cx, cy;
    uint8_t sample;
    uint32_t v;

    d = (uint16_t)(d & 0x7ffu);
    c = (uint16_t)(c & 0x7ffu);
    copy_constants_c469b();
    half_w = (int32_t)g_video_width / 2;
    half_h = (int32_t)g_video_height / 2;
    cx = (int16_t)half_w;
    cy = (int16_t)half_h;
    reset_view_c4105();
    guest_fn_ce328_w((int32_t)(cx - 2), (int32_t)(cx + 2), (int32_t)(cy - 2), (int32_t)(cy + 2));
    set_params_and_run_c4654(0u, 0u, 0xc000u);
    g_scene_input_triplet.x = (uint32_t)(((uint32_t)d - 0x400u) << 16);
    g_scene_input_triplet.y = (uint32_t)(((int32_t)b - 0xc8) << 16);
    g_scene_input_triplet.z = (uint32_t)(((uint32_t)c - 0x400u) << 16);
    v = (uint32_t)g_scene_input_triplet.x;
    g_scene_input_high.x = (uint16_t)((int32_t)v >> 16);
    v = (uint32_t)g_scene_input_triplet.y;
    g_horizon_height = (uint16_t)((int32_t)v >> 16);
    v = (uint32_t)g_scene_input_triplet.z;
    g_scene_input_high.z = (uint16_t)((int32_t)v >> 16);
    guest_fn_9e0c4((int32_t)a, 0u, 0u, 0u);
    guest_fn_c4167_x();
    sample = (uint8_t)read_buffer_byte(cx, cy);
    guest_fn_ce328_w(0, (int32_t)g_video_width - 1, 0, (int32_t)g_video_height - 1);
    load_origin_and_run_c46bc();
    return sample;
}

/* 0x39204, 78 bytes. */
void redraw_screen_39204(void)
{
    switch_display_mode_d1e50(2);
    set_black_palette_d65e8();
    select_buffer_15b758();
    if (EF_U8(0x0012ddb4u) <= 2)
        guest_fn_c34cc(0x00183504u);
    toggle_page_dc250();
    fade_palette_in_de580(0x00425c8cu);
    init_list_391d0();
}
