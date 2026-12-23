/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Clip records of the terrain and horizon quads. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xd7f0c (604 bytes): copy the clip rectangle words at 0x15baee..
 * to 0x15bb02.., run 0xd8170 on it and, when the clipped extent is positive,
 * build the one or two follow-up clip records at 0x15bb16/0x15bb2a. */
void build_clip_records_d7f0c(void)
{
	int32_t a, b;
#define W(a) EF_U16(a)
#define S16W(a) ((int32_t)(int16_t)EF_U16(a))
	W(0x0015bb02u) = W(0x0015baeeu);
	W(0x0015bb06u) = W(0x0015bafeu);
	W(0x0015bb08u) = W(0x0015bb00u);
	W(0x0015bb0au) = W(0x0015bafau);
	W(0x0015bb0cu) = W(0x0015bafcu);
	W(0x0015bb0eu) = W(0x0015baf6u);
	W(0x0015bb10u) = W(0x0015baf8u);
	W(0x0015bb12u) = W(0x0015baf2u);
	W(0x0015bb14u) = W(0x0015baf4u);
	render_terrain_quad(0x0015bb02u);
	a = S16W(0x0015bb08u);
	b = S16W(0x0015bb0cu);
	if (!(a > b))
		a = b;
	if ((int16_t)a <= 0)
		return;
	if (g_horizon_project_corners == 0x00d8528u) {
		W(0x0015bb18u) = 4u;
		W(0x0015bb16u) = W(0x0015bb02u);
		W(0x0015bb1au) = W(0x0015bb0au);
		W(0x0015bb1cu) = W(0x0015bb0cu);
		W(0x0015bb1eu) = W(0x0015bb06u);
		W(0x0015bb20u) = W(0x0015bb08u);
		a = S16W(0x0015bb1eu);
		b = (int32_t)g_view_clip_right;
		if (a < b)
			a = b;
		W(0x0015bb22u) = (uint16_t)a;
		a = S16W(0x0015bb20u);
		b = (int32_t)g_view_clip_top;
		if (a > b)
			a = b;
		W(0x0015bb24u) = (uint16_t)a;
		a = S16W(0x0015bb1au);
		b = (int32_t)g_view_clip_right;
		if (a < b)
			a = b;
		W(0x0015bb26u) = (uint16_t)a;
		a = S16W(0x0015bb1cu);
		b = (int32_t)g_view_clip_bottom;
		if (a > b)
			a = b;
		W(0x0015bb28u) = (uint16_t)a;
		render_terrain_quad(0x0015bb16u);
		return;
	}
	W(0x0015bb16u) = W(0x0015bb02u);
	W(0x0015bb1au) = W(0x0015bb0au);
	W(0x0015bb1cu) = W(0x0015bb0cu);
	W(0x0015bb1eu) = W(0x0015bb06u);
	W(0x0015bb18u) = 4u;
	W(0x0015bb20u) = W(0x0015bb08u);
	if (S16W(0x0015bb1eu) > 0)
		a = 0;
	else
		a = S16W(0x0015bb1eu);
	W(0x0015bb22u) = (uint16_t)a;
	a = S16W(0x0015bb20u);
	b = (int32_t)g_view_clip_bottom;
	if (a > b)
		a = b;
	W(0x0015bb24u) = (uint16_t)a;
	a = S16W(0x0015bb1au);
	b = (int32_t)g_view_clip_left;
	if (a > b)
		a = b;
	W(0x0015bb26u) = (uint16_t)a;
	a = S16W(0x0015bb1cu);
	b = (int32_t)g_view_clip_top;
	if (a > b)
		a = b;
	W(0x0015bb28u) = (uint16_t)a;
	if ((int16_t)W(0x0015bb1cu) > 0) {
		W(0x0015bb2au) = W(0x0015bdc4u);
		W(0x0015bb18u) = 5u;
		W(0x0015bb2cu) = W(0x0015bdc8u);
	}
	render_terrain_quad(0x0015bb16u);
#undef W
#undef S16W
}
