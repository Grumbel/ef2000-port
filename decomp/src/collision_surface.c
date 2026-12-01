/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Ground surface vector under a point of a placed shape. The shape's
 * COLLISION_TRIANGLES table lists boxes in the shape's own frame; the
 * point is turned into that frame by the shape's quarter-turn rotation,
 * and the vector of the box hit is turned back into the world frame. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define TEXT_COLLISION_TRIANGLES 0x0018f690u /* "COLLISION_TRIANGLES" */

/* Result vector, three words; flat ground (0, 0x7fff, 0) when no box
 * matches. */
#define SURFACE_VECTOR   0x00420920u
#define SURFACE_X        EF_U16(SURFACE_VECTOR + 0u)
#define SURFACE_Y        EF_U16(SURFACE_VECTOR + 2u)
#define SURFACE_Z        EF_U16(SURFACE_VECTOR + 4u)
#define SURFACE_UP       0x7fff

/* Collision table: entry count word, then the entries. */
#define TABLE_ENTRIES    2u
/* Entry fields of the box hit. */
#define ENTRY_X          0x2au
#define ENTRY_Y          0x2cu
#define ENTRY_Z          0x2eu

/* 0xcfc68  size 0x17a  Return the surface vector of SHAPE, placed at
 * (ORIGIN_X, ORIGIN_Z), under the point (X, Z). */
ef_addr32 collision_surface_cfc68(int16_t shape, int32_t origin_x, int32_t origin_z,
		int32_t x, int32_t z)
{
	int32_t table_name;
	ef_addr32 table;
	int32_t dx, dz;
	int32_t u, v;
	uint8_t rotation;
	ef_addr32 entry;
	uint16_t ex, ez;

	SURFACE_X = 0;
	SURFACE_Y = SURFACE_UP;
	SURFACE_Z = 0;
	table_name = lookup_name_value_a1a40(TEXT_COLLISION_TRIANGLES);
	if (table_name == 0)
		return SURFACE_VECTOR;
	table = find_page_pair_a1a90(shape, table_name);
	if (table == 0)
		return SURFACE_VECTOR;

	/* Into the shape's frame. */
	dx = x - origin_x;
	dz = z - origin_z;
	rotation = record_flag_bits56(shape);
	switch (rotation) {
	case 1:
		u = -dz;
		v = dx;
		break;
	case 2:
		u = -dx;
		v = -dz;
		break;
	case 3:
		u = dz;
		v = -dx;
		break;
	default:
		u = dx;
		v = dz;
		break;
	}
	entry = find_entry_at_point_cfa24((uint32_t)(int32_t)(int16_t)EF_U16(table),
			table + TABLE_ENTRIES, u, v);
	if (entry == 0)
		return SURFACE_VECTOR;

	/* Back into the world frame. */
	ex = EF_U16(entry + ENTRY_X);
	ez = EF_U16(entry + ENTRY_Z);
	SURFACE_Y = EF_U16(entry + ENTRY_Y);
	switch (rotation) {
	case 1:
		SURFACE_X = ez;
		SURFACE_Z = (uint16_t)-ex;
		break;
	case 2:
		SURFACE_X = (uint16_t)-ex;
		SURFACE_Z = (uint16_t)-ez;
		break;
	case 3:
		SURFACE_X = (uint16_t)-ez;
		SURFACE_Z = ex;
		break;
	default:
		SURFACE_X = ex;
		SURFACE_Z = ez;
		break;
	}
	return SURFACE_VECTOR;
}
