/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Tiles, crosses and lines of the two-plane tile map. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x75f00, 1065 bytes. Project the player position into the 8-bit plane,
 * probe the plane around it, fill the 17x17 row scratch table from the
 * footprint record at 0x425b20, walk the record list scaling its points into
 * a local table and hand it to the texture stream when in range, then set the
 * proximity marker bytes at 0x1f88fa/0x1f88ec. */
void compute_view_marker_75f00(void)
{
	uint8_t Lb[0x440];
	uint32_t L = (uint32_t)(uintptr_t)Lb;
	uint32_t s, rec, p;
	int32_t a, b, e, d;
	int32_t w74, w6c, w70, w64;
	int32_t n1, n2;
	int32_t di;
#define A16() ((int32_t)(int16_t)EF_U16(L + 0x54u))
#define B16() ((int32_t)(int16_t)EF_U16(L + 0x56u))
	guest_fn_ce328_w(0, (int32_t)g_video_width - 1, 0, (int32_t)g_video_height - 1);
	if (EF_U8(0x0012524cu) != 0u) {
		g_palette_flash_level = 0x28u;
		EF_U8(0x0012524cu) = 0u;
		return;
	}
	g_palette_flash_level = 0u;
	if (g_cloud_layer_enabled != 0u) {
		if (((int32_t)g_cloud_layer_height_packed >> 16) <= (int32_t)g_camera_height)
			return;
	}
	if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(uint16_t)(EF_U16(0x00214450u) - (uint16_t)g_heavenly_value3),
			      (uint32_t)(int32_t)(int16_t)(uint16_t)(EF_U16(0x00214448u) - (uint16_t)g_heavenly_value2),
			      (uint32_t)(((int32_t)EF_U32(0x0021444au)) >> 16), L + 0x54u) == 0u)
		return;
	if (g_view_mode == 0x2du)
		return;
	a = A16();
	b = B16();
	read_plane_pixel_dec4c(a, b);
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16() - (3 << s), B16());
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16() + (3 << s), B16());
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16(), B16() - (3 << s));
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16(), B16() + (3 << s));
	if (g_sun_flares != 0u && g_detail_level > 1u && g_view_external != 0u) {
		w74 = (int32_t)EF_U32(L + 0x54u);
		w6c = (int32_t)EF_U32(L + 0x56u);
		d = ((int32_t)g_video_width >> 1) - A16();
		EF_U16(L + 0x60u) = (uint16_t)(d * 2);
		d = ((int32_t)g_video_height >> 1) - B16();
		rec = g_sun_flares;
		g_renderer_texture_source = 0x001f77e0u;
		EF_U16(L + 0x68u) = (uint16_t)(d * 2);
		{
			uint32_t dst = 0x001f77e0u;
			int32_t cnt = 0x11;
			do {
				guest_fn_b3fb0(dst, (uint32_t)(int32_t)(int8_t)EF_U8(rec), 0x11u);
				cnt--;
				dst += 0x100u;
			} while ((int16_t)cnt > 0);
		}
		while (rec != 0u) {
			int32_t sc = (int32_t)EF_U8(rec + 2u);
			int32_t n8;
			p = rec + 0x10u;
			w70 = ((int32_t)(int16_t)EF_U16(L + 0x60u) * sc) / 100;
			w64 = ((int32_t)(int16_t)EF_U16(L + 0x68u) * sc) / 100;
			n8 = (int32_t)(int8_t)EF_U8(rec + 1u);
			EF_U16(L) = (uint16_t)n8;
			for (di = 0; (int16_t)di < (int16_t)n8; di++) {
				int32_t i = (int16_t)di;
				int32_t o = i * 2;
				uint32_t sh = g_tactical_display_mode & 31u;
				int32_t q;
				q = (((int32_t)(int8_t)EF_U8(p + (uint32_t)o)) << 3) / (int32_t)EF_U8(rec + 3u);
				EF_U16(L + 2u + (uint32_t)i * 4u) = (uint16_t)(q + 8);
				q = (((int32_t)(int8_t)EF_U8(p + (uint32_t)o + 1u)) << 3) / (int32_t)EF_U8(rec + 3u);
				EF_U16(L + 4u + (uint32_t)i * 4u) = (uint16_t)(q + 8);
				e = (int32_t)(int8_t)EF_U8(p + (uint32_t)o);
				EF_U16(L + 2u + ((uint32_t)(n8 + i)) * 4u) =
					(uint16_t)(w70 + w74 + (e << sh));
				e = (int32_t)(int8_t)EF_U8(p + (uint32_t)o + 1u);
				EF_U16(L + 4u + ((uint32_t)(n8 + i)) * 4u) =
					(uint16_t)(w64 + w6c + (e << sh));
			}
			{
				int32_t x60 = (int32_t)(int16_t)EF_U16(L + 0x60u);
				int32_t v;
				s = g_tactical_display_mode & 31u;
				v = x60 >> s;
				if (v < 0) v = -v;
				if (v > (int32_t)(int16_t)EF_U16(rec + 4u)) {
					s = g_tactical_display_mode & 31u;
					v = x60 >> s;
					if (v < 0) v = -v;
					if (v < (int32_t)(int16_t)EF_U16(rec + 6u))
						guest_fn_c4b95_x(L);
				}
			}
			rec = EF_U32(rec + 0xcu);
		}
	}
	a = A16();
	if (a < (int32_t)g_view_clip_left || a > (int32_t)g_view_clip_right)
		return;
	b = B16();
	if (b < (int32_t)g_view_clip_top || b > (int32_t)g_view_clip_bottom)
		return;
	d = (int32_t)g_view_origin_x - a;
	if (d < 0) d = -d;
	EF_U16(L + 0x54u) = (uint16_t)(d >> (g_tactical_display_mode & 31u));
	d = (int32_t)g_view_origin_y - b;
	if (d < 0) d = -d;
	EF_U16(L + 0x56u) = (uint16_t)(d >> (g_tactical_display_mode & 31u));
	n2 = B16();
	n2 *= n2;
	n1 = A16();
	n1 *= n1;
	e = g_heavenly_size_squared;
	n1 += n2;
	if (n1 > e)
		return;
	d = (n1 * 5) * 8;
	d = d / e;
	g_cloud_marker_ticks = 2u;
	if (d == 0)
		d = 1;
	if (d > 0x28)
		d = 0x28;
	g_palette_flash_level = (uint8_t)(d + 0xa);
#undef A16
#undef B16
}

/* Original 0x7ac74 (405 bytes). Walk a (0x12afd6)-square window of the
 * 400x400 two-plane tile map starting at the cell below MODE's plane source
 * (centre X/Y shifted down 11 bits, wrapped modulo 400) and draw every
 * non-empty cell (combined 16-bit tile != 0xffff) with 0x9e0c4, passing the
 * 12-bit-fraction cell position on each axis nudged by +/-0x1000 according to
 * the cell's side of the two position globals. S0 is the draw argument
 * (shifted into the high half of EBX). */
void draw_tile_window_7ac74(int32_t mode, int32_t x, uint32_t unused_ebx, int32_t y, uint32_t s0)
{
    int32_t a, b, half, edi, ebp;
    int16_t outer, inner, extent;
    uint32_t arg = s0 << 16;

    (void)unused_ebx;
    (void)select_plane_source(mode);
    half = (int32_t)EF_U32(0x0012afd4u) >> 0x11;
    a = (0x18f - (y >> 11)) - half;
    b = (x >> 11) - half;
    if (a < 0) a += 0x190;
    if (b < 0) b += 0x190;
    a %= 0x190;
    b %= 0x190;
    outer = 0;
    if (g_tile_window_size <= 0)
        return;
    do {
        edi = (a + (int32_t)outer) % 0x190;
        inner = 0;
        if (g_tile_window_size > 0) {
            ebp = (int32_t)((uint32_t)(((0x18f - edi) << 11) + 0x400) << 16);
            do {
                int32_t row = (b + (int32_t)inner) % 0x190;
                uint32_t off = (uint32_t)(row * 0x190);
                uint32_t hi = EF_U8(g_active_plane_high + off + (uint32_t)edi);
                uint32_t lo = EF_U8(g_active_plane_low + off + (uint32_t)edi);
                uint16_t tile = (uint16_t)((hi << 8) | lo);

                if (tile != 0xffffu) {
                    int32_t edx = (row << 11) + 0x400;
                    int32_t ecx, ex;

                    edx = (int32_t)((uint32_t)edx << 16);
                    ecx = (int32_t)(uint32_t)g_scene_input_triplet.x - edx;
                    ex = (ecx >= 0 ? 1 : -1) * 0x1000;
                    edx += ex;
                    ecx = (int32_t)(uint32_t)g_scene_input_triplet.z - ebp;
                    ex = (ecx >= 0 ? 1 : -1) * 0x1000;
                    ecx = ex + ebp;
                    guest_fn_9e0c4((int32_t)(int16_t)tile, (uint32_t)edx, arg, (uint32_t)ecx);
                }
                extent = g_tile_window_size;
                inner++;
            } while (inner < extent);
        }
        outer++;
    } while (outer < g_tile_window_size);
}

/* Original 0x7b3fc: draw a cross marker on the tile map cell (x, y). */
uint32_t draw_tile_cross_7b3fc(int32_t x, int32_t y)
{
	uint32_t esi = ((uint32_t)(2 * x + 1)) << 10;
	uint32_t edi = ((uint32_t)(2 * (0x18f - y) + 1)) << 10;
	uint32_t row;
	uint32_t tile;
	int32_t tile16;
	int32_t bx, by, a;

	if (x > 0x18f || x < 0 || y > 0x18f || y < 0)
		return 0;
	row = (uint32_t)(400 * x);
	tile = ((uint32_t)EF_U8(g_active_plane_high + row + (uint32_t)y) << 8) |
	       (uint32_t)EF_U8(g_active_plane_low + row + (uint32_t)y);
	if ((uint16_t)tile == 0xffffu)
		return 0;
	tile16 = (int16_t)(uint16_t)tile;
	if (g_debug_page == 1u) {
		store_bytes_46437d(0xe, 0x88);
		rotate_page_entries_e8368((uint32_t)tile16, esi, 0u, edi);
		store_bytes_46437d(0xf, 0x88);
		draw_entry_boxes_e8484(tile16, esi, 0u, edi);
	}
	if (hit_tile_shape_d0278(tile16, (int32_t)esi, 0, (int32_t)edi) == 0u)
		return 0;
	g_cursor_target_x = (uint32_t)g_tile_result_x + esi;
	g_cursor_target_y = (uint32_t)g_tile_result_y;
	g_cursor_target_z = (uint32_t)g_tile_result_z + edi;
	if (g_debug_page == 1u) {
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = EF_S16(0x001f8ea8u);
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx + 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx - 5), 0xffu, 0xfu);
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = EF_S16(0x001f8ea8u);
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx - 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx + 5), 0xffu, 0xfu);
	}
	return 1;
}

/* Original 0x7b5d4: walk the tile cells crossed by the line (ax,ay)-(bx,by),
 * drawing each with 0x7b3fc until one draws (1) or the end cell is reached (0). */
uint32_t trace_line_cells_7b5d4(int32_t ax, int32_t ay, int32_t bx, int32_t by)
{
	int32_t dx = bx - ax, dy = by - ay;
	int32_t cx = ax >> 11, cy = ay >> 11;
	int32_t endx = bx >> 11, endy = by >> 11;
	int32_t ccy = 0x18f - cy;
	int32_t px = cx << 11, py = cy << 11;
	int32_t quad;
	int32_t flag;

	if (dx >= 0)
		quad = (dy > 0) ? 1 : 4;
	else
		quad = (dy > 0) ? 2 : 3;
	flag = abs_a28f2(dx) > abs_a28f2(dy);
	quad -= 1;
	for (;;) {
		int32_t pa, pb, qa, qb;

		if (draw_tile_cross_7b3fc(cx, ccy) != 0u)
			return 1;
		if (flag) {
			if (cx == endx)
				return 0;
		} else if (cy == endy) {
			return 0;
		}
		if ((uint32_t)quad > 3u)
			continue;
		pa = (px - ax) * dy;
		qa = (py - ay) * dx;
		pb = (px + 0x800 - ax) * dy;
		qb = (py + 0x800 - ay) * dx;
		switch (quad) {
		case 0:
			if (qb - pb > 0) { cx++; px += 0x800; }
			else { cy++; ccy--; py += 0x800; }
			break;
		case 1:
			if (qb - pa > 0) { cy++; ccy--; py += 0x800; }
			else { cx--; px -= 0x800; }
			break;
		case 2:
			if (qa - pa > 0) { cx--; px -= 0x800; }
			else { cy--; ccy++; py -= 0x800; }
			break;
		default:
			if (qa - pb > 0) { cy--; ccy++; py -= 0x800; }
			else { cx++; px += 0x800; }
			break;
		}
	}
}

/* Original 0x7b7d8: draw the marker line (endpoints at 0x420900..0x42091c) on the tile map. */
uint32_t draw_marker_line_7b7d8(void)
{
	int32_t l4, ebx, esi, edi;
	int32_t bx, by, a;
	int32_t neg4, neg8;

	if (g_projectile_new_y < -0x465 && g_projectile_old_y < -0x465)
		return 0;
	l4 = g_projectile_new_x >> 11;
	ebx = 0x18f - (g_projectile_new_z >> 11);
	esi = 0x18f - (g_projectile_old_z >> 11);
	edi = g_projectile_old_x >> 11;
	if (g_debug_page == 1u) {
		setup_rotation_args_16000c((uint32_t)EF_S16(0x0042091cu),
			(uint32_t)EF_S16(0x00420908u),
			(uint32_t)EF_S16(0x00420914u),
			(uint32_t)EF_S16(0x00420918u),
			(uint32_t)EF_S16(0x00420904u),
			(uint32_t)EF_S16(0x00420910u),
			0xffu, 0xeu);
		setup_rotation_args_16000c((uint32_t)(int32_t)(int16_t)((((0x18f - esi) * 2 + 1) << 10)),
			0u,
			(uint32_t)(int32_t)(int16_t)((edi * 2 + 1) << 10),
			(uint32_t)(int32_t)(int16_t)((((0x18f - ebx) * 2 + 1) << 10)),
			0u,
			(uint32_t)(int32_t)(int16_t)((l4 * 2 + 1) << 10),
			0xffu, 0xcu);
	}
	if (trace_line_cells_7b5d4((uint32_t)g_projectile_new_x, (uint32_t)g_projectile_new_z,
	                           (uint32_t)g_projectile_old_x, (uint32_t)g_projectile_old_z) != 0u)
		return 1;
	neg4 = g_projectile_new_y < 0;
	neg8 = g_projectile_old_y < 0;
	if (neg4 == neg8)
		return 0;
	g_cursor_target_y = 0u;
	interpolate_line_e85f0(0x001f8eb0u, 0x001f8ea8u);
	if (g_debug_page == 1u) {
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = EF_S16(0x001f8ea8u);
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx + 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx - 5), 0xffu, 0xfu);
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = EF_S16(0x001f8ea8u);
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx - 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx + 5), 0xffu, 0xfu);
	}
	return 1;
}
