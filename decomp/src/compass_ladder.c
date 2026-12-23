/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The compass strip and the outlines of the display. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3bd50. Build the 37 rotated marker tables, eight words each, from their
 * sine and cosine. */
void init_ladder_marker_tables(void)
{
	int32_t ang = (int32_t)0xfff70000u;
	int32_t i = 0;
	uint32_t lc = 0u, l14 = 0u;

	do {
		uint16_t out[2];
		uint32_t e = (uint32_t)i * 0x48u;
		uint32_t ecx, ptr, ebx;
		int32_t scale;

		load_sincos_dc7bc((uint32_t)(ang / 0x24) & 0xffffu);
		rotate_point_dc7e4(ef_guest_address(out), 0x1000, 0);
		EF_U16(0x001a23bau + e) = out[0];
		EF_U16(0x001a23b8u + e) = out[1];
		EF_U16(0x001a1952u + e) = out[0];
		EF_U16(0x001a1950u + e) = out[1];
		EF_U32(0x001a23bcu + e) = EF_U32(0x00126384u + lc);
		EF_U32(0x001a1954u + e) = EF_U32(0x00126384u + lc);
		ecx = ((uint32_t)ascii_stricmp_9d524(EF_U32(0x001a23bcu + e), 0x001835ecu) == 0u) ? 0x0012643cu : 0x0012641cu;
		scale = (int16_t)EF_U16(0x0012645cu + l14);
		ptr = EF_U32(0x00126384u + lc);
		for (ebx = e; ebx != e + 0x10u; ebx += 2u) {
			EF_U16(0x001a2378u + ebx) = (uint16_t)(((int32_t)(int16_t)EF_U16(ecx) * scale) / 100);
			ecx += 2u;
			EF_U16(0x001a2388u + ebx) = EF_U16(ecx);
			ecx += 2u;
			if (EF_U8(ptr) != 0x2du)
				EF_U16(0x001a2388u + ebx) = (uint16_t)(0u - EF_U16(0x001a2388u + ebx));
			EF_U16(0x001a2398u + ebx) = (uint16_t)(0u - EF_U16(0x001a2378u + ebx));
			EF_U16(0x001a23a8u + ebx) = EF_U16(0x001a2388u + ebx);
			EF_U16(0x001a1910u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a2378u + ebx) / 2);
			EF_U16(0x001a1920u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a2388u + ebx) / 2);
			EF_U16(0x001a1930u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a2398u + ebx) / 2);
			EF_U16(0x001a1940u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a23a8u + ebx) / 2);
		}
		lc += 4u;
		l14 += 2u;
		i++;
		ang += 0x8000;
	} while (i <= 0x24);
}

/* Original 0x3bf44: draw the compass ladder strip (outline boxes and labels) for 7 table rows. */
void draw_compass_strip_3bf44(int16_t col, int16_t dy, int16_t ang)
{
	uint32_t tbl;
	int32_t q, first, last, i;
	uint32_t l44, l48;
	uint16_t l50[2];

	tbl = EF_U32(0x0012637cu + (uint32_t)g_tactical_display_mode * 4u);
	if (g_tactical_page_kind == 0u)
		return;
	load_sincos_dc7bc((uint32_t)(uint16_t)(0 - (int32_t)ang));
	q = (0 - (int32_t)dy) / 0x38e;
	first = q + 15;
	last = q + 0x15;
	l44 = (uint32_t)(first * 72);
	l48 = tbl + l44;
	if (last < first)
		return;
	i = first;
	for (;;) {
		if (i >= 0 && i <= 0x24) {
			pair_word_dc5a9((int16_t)EF_U16(l48 + 0x42u), (int16_t)EF_U16(l48 + 0x40u),
			                ef_guest_address(l50));
			if (!(g_tactical_page_kind == 2u && (i & 1) != 0)) {
				uint16_t o1[16], o2[16];
				uint32_t rec, name;
				int16_t di;
				int16_t c = col;

				for (di = 0; di < 8; di++) {
					rec = tbl + l44 + (uint32_t)di * 2u;
					rotate_point_dc7e4(ef_guest_address(&o1[2 * di]),
					                   (int16_t)EF_U16(rec), (int16_t)EF_U16(rec + 0x10u));
					o1[2 * di] = (uint16_t)(o1[2 * di] + l50[0]);
					o1[2 * di + 1] = (uint16_t)(o1[2 * di + 1] + l50[1]);
					rotate_point_dc7e4(ef_guest_address(&o2[2 * di]),
					                   (int16_t)EF_U16(rec + 0x20u), (int16_t)EF_U16(rec + 0x30u));
					o2[2 * di] = (uint16_t)(o2[2 * di] + l50[0]);
					o2[2 * di + 1] = (uint16_t)(o2[2 * di + 1] + l50[1]);
				}
				rec = tbl + l44;
				name = EF_U32(rec + 0x44u);
				if (EF_U8(name) == 0x2du) {
					for (di = 1; di < 8; di++) {
						if (di == 3)
							continue;
						renderer_viewport_five_c8ccc(o1[2 * di + 1], o1[2 * di], o1[2 * di - 1],
						                             o1[2 * di - 2], (uint16_t)c);
						renderer_viewport_five_c8ccc(o2[2 * di + 1], o2[2 * di], o2[2 * di - 1],
						                             o2[2 * di - 2], (uint16_t)c);
					}
				} else {
					renderer_viewport_five_c8ccc(o1[3], o1[2], o1[1], o1[0], (uint16_t)c);
					renderer_viewport_five_c8ccc(o1[15], o1[14], o1[3], o1[2], (uint16_t)c);
					renderer_viewport_five_c8ccc(o2[3], o2[2], o2[1], o2[0], (uint16_t)c);
					renderer_viewport_five_c8ccc(o2[15], o2[14], o2[3], o2[2], (uint16_t)c);
				}
				if ((uint32_t)ascii_stricmp_9d524(EF_U32(l48 + 0x44u), 0x001835ecu) != 0u) {
					uint32_t sh = g_tactical_display_mode & 31u;
					int32_t x = (int16_t)((2u << sh) + o1[0]);
					int32_t y = (int16_t)((0xfffffffeu << sh) + o1[1]);

					draw_formatted_text_mode_48bb0((uint8_t)col,
					                               (uint32_t)(1u - g_tactical_display_mode) & 0xffu,
					                               x, y, EF_U32(l48 + 0x44u));
				}
			}
		}
		l48 += 0x48u;
		l44 += 0x48u;
		i++;
		if (i > last)
			break;
	}
}

/* Original 0x3d7b0 (338 bytes). Draw up to nine clipped line segments of a
 * 3D shape outline (record a, table d) in colour b. The original keeps the
 * clip results in an unaligned stack buffer; `loc` mirrors that frame. */
static int32_t loc_rd32_3d7b0(const uint8_t *loc, int off)
{
    uint32_t v = (uint32_t)loc[off] | ((uint32_t)loc[off + 1] << 8) |
                 ((uint32_t)loc[off + 2] << 16) | ((uint32_t)loc[off + 3] << 24);
    return (int32_t)v;
}

static void loc_wr32_3d7b0(uint8_t *loc, int off, uint32_t v)
{
    loc[off] = (uint8_t)v;
    loc[off + 1] = (uint8_t)(v >> 8);
    loc[off + 2] = (uint8_t)(v >> 16);
    loc[off + 3] = (uint8_t)(v >> 24);
}

void draw_outline_segments_3d7b0(uint8_t a, uint8_t d, uint16_t b)
{
    uint8_t loc[0x28];
    int16_t i;
    int w, h;

    for (w = 0; w < (int)sizeof(loc); w++) loc[w] = 0;
    h = (int)g_video_height;
    w = (int)g_video_width;
    guest_fn_ce328_w(0, w - 1, 0, h - 1);
    h = (int)g_video_height;
    w = (int)g_video_width;
    store_four_dwords_17cf9c(0u, (uint32_t)(w - 1), 0u, (uint32_t)(h - 1));
    for (i = 0; i < 9; i++) {
        uint32_t rec = g_route_roster + (uint32_t)a * 0x22u;
        uint32_t p = EF_U32(rec + 0x1au) + (uint32_t)d * 0x2au + (uint32_t)((int32_t)i * 4);
        int32_t t8, t12, x0, y0, e10, c0, cl;
        uint32_t p6;

        t8 = (int32_t)(EF_U32(rec + 8u) << 11);
        x0 = ((int32_t)EF_U32(p + 2u) >> 16) + t8;
        p6 = EF_U32(p + 6u);
        t12 = (int32_t)(EF_U32(rec + 0xcu) << 11);
        c0 = (int32_t)EF_U32(p);
        y0 = ((int32_t)EF_U32(p + 4u) >> 16) + t12;
        loc_wr32_3d7b0(loc, 8, 0u);
        loc_wr32_3d7b0(loc, 0xc, 0u);
        loc_wr32_3d7b0(loc, 0x14, (uint32_t)(y0 + 0x400));
        e10 = t8 + ((int32_t)p6 >> 16) + 0x400;
        cl = (c0 >> 16) + t12 + 0x400;
        loc_wr32_3d7b0(loc, 0x10, (uint32_t)e10);
        if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)cl,
                              (uint32_t)(loc_rd32_3d7b0(loc, 6) >> 16),
                              (uint32_t)(int32_t)(int16_t)(x0 + 0x400),
                              ef_guest_address(&loc[4])) == 0u)
            continue;
        if (project_fixedpoint_pair_from_stack((uint32_t)(loc_rd32_3d7b0(loc, 0x12) >> 16),
                              (uint32_t)(loc_rd32_3d7b0(loc, 0xa) >> 16),
                              (uint32_t)(loc_rd32_3d7b0(loc, 0xe) >> 16),
                              ef_guest_address(&loc[0])) == 0u)
            continue;
        guest_fn_c8ccc_x((uint32_t)(int32_t)(int16_t)(loc[2] | (loc[3] << 8)),
                         (uint32_t)(int32_t)(int16_t)(loc[0] | (loc[1] << 8)),
                         (uint32_t)(int32_t)(int16_t)(loc[6] | (loc[7] << 8)),
                         (uint32_t)(int32_t)(int16_t)(loc[4] | (loc[5] << 8)),
                         (uint32_t)(int32_t)(int16_t)b);
    }
}
