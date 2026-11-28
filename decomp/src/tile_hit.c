/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Testing the projectile's segment against the planes of a terrain tile's
 * shape (0xd0278). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define SHAPE_GROUP_NAME     0x0018f690u
#define HIT_X                EF_S32(0x004208f0u)   /* nearest hit, tile frame (0xcff80) */
#define HIT_Y                EF_S32(0x004208f4u)
#define HIT_Z                EF_S32(0x004208f8u)
#define RESULT_X             EF_S32(0x0042090cu)   /* hit relative to the tile origin */
#define RESULT_Y             EF_S32(0x004208fcu)
#define RESULT_Z             EF_S32(0x00420900u)

/* 0xd0278, 473 bytes. Look the tile's shape up in the shape group and
 * intersect the projectile's segment, taken relative to the tile origin
 * (X, Y, Z) and turned into the shape's frame by its quarter-turn rotation
 * (bits 5-6 of the shape record), with the shape's planes. On a hit the
 * nearest point is turned back and stored at 0x42090c/0x4208fc/0x420900
 * and 1 is returned; otherwise 0. */
uint32_t hit_tile_shape_d0278(int16_t shape, int32_t x, int32_t y, int32_t z)
{
	int32_t seg[6];
	int32_t key;
	ef_addr32 group;
	int32_t x0, x1, z0, z1;
	uint8_t turn;

	key = lookup_name_value_a1a40(SHAPE_GROUP_NAME);
	if (key == 0)
		return 0;
	group = find_page_pair_a1a90(shape, key);
	if (group == 0u)
		return 0;
	x0 = g_projectile_new_x - x;
	x1 = g_projectile_old_x - x;
	z0 = g_projectile_new_z - z;
	z1 = g_projectile_old_z - z;
	seg[1] = g_projectile_new_y - y;
	seg[4] = g_projectile_old_y - y;
	turn = record_flag_bits56(shape);
	switch (turn) {
	case 1:
		seg[0] = -z0; seg[2] = x0;
		seg[3] = -z1; seg[5] = x1;
		break;
	case 2:
		seg[0] = -x0; seg[2] = -z0;
		seg[3] = -x1; seg[5] = -z1;
		break;
	case 3:
		seg[0] = z0; seg[2] = -x0;
		seg[3] = z1; seg[5] = -x1;
		break;
	default:
		seg[0] = x0; seg[2] = z0;
		seg[3] = x1; seg[5] = z1;
		break;
	}
	if (nearest_segment_hit_cff80((ef_addr32)(uintptr_t)seg, (uint32_t)(int32_t)EF_S16(group),
	                              group + 2u) == 0u)
		return 0;
	RESULT_Y = HIT_Y;
	switch (turn) {
	case 1:
		RESULT_X = HIT_Z;
		RESULT_Z = -HIT_X;
		break;
	case 2:
		RESULT_X = -HIT_X;
		RESULT_Z = -HIT_Z;
		break;
	case 3:
		RESULT_X = -HIT_Z;
		RESULT_Z = HIT_X;
		break;
	default:
		RESULT_X = HIT_X;
		RESULT_Z = HIT_Z;
		break;
	}
	return 1;
}
