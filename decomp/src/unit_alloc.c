/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Allocating and resetting a unit record in the first free unit slot
 * (0x8c0f0). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT_SLOTS           0x898
#define RESERVED_SLOT        0xff     /* the "no slot" value is never handed out */
#define UNIT_RECORD_SIZE     0x238u
#define UNIT_FREE            0x08u    /* flag at +0x24: record may be reused */
#define ALLOCATE(size)       guest_callptr_eax_ret_x(EF_U32(0x0012dd9cu), (size))
#define DEFAULT_SHORT_NAME   0x0018a8c8u  /* 5 bytes */
#define UNIT_SERIAL          EF_U16(0x002119f4u)
#define DOUBLE_ONE_HIGH      0x3ff00000u

static void clear_dwords(ef_addr32 at, uint32_t count)
{
	uint32_t k;

	for (k = 0; k < count; k++)
		EF_U32(at + 4u * k) = 0;
}

/* A 3x3 matrix of doubles set to the identity. */
static void set_identity(ef_addr32 matrix)
{
	uint32_t k;

	for (k = 0; k < 9u; k++) {
		EF_U32(matrix + 8u * k) = 0;
		EF_U32(matrix + 8u * k + 4u) = (k % 4u == 0u) ? DOUBLE_ONE_HIGH : 0u;
	}
}

static void reset_unit_record(ef_addr32 unit)
{
	EF_U32(unit + 0x17fu) = 0;
	EF_U32(unit + 0x183u) = 0;
	EF_U8(unit + 0x187u) = 0xff;
	EF_U16(unit + 0x18u) = 0xff;
	EF_U16(unit + 0x24u) &= 0x201eu;
	EF_U16(unit + 0x28u) = 0xff;              /* type */
	EF_U8(unit + 0x2au) = 0xff;               /* member index */
	EF_U8(unit + 0x26u) &= 0xf2u;
	EF_U32(unit + 0x2bu) = EF_U32(DEFAULT_SHORT_NAME);
	EF_U8(unit + 0x2fu) = EF_U8(DEFAULT_SHORT_NAME + 4u);
	EF_U16(unit + 0x16u) = 0xff;              /* slot */
	EF_U16(unit + 0x43u) = 0xff;              /* partner */
	clear_dwords(unit + 0x49u, 20);           /* 0x49..0x98 */
	EF_U32(unit + 0x12u) = 0;
	EF_U32(unit + 0x99u) = 0;
	EF_U32(unit + 0x9du) = 0;
	set_identity(unit + 0xa1u);
	EF_U8(unit + 0xe9u) = 0xff;               /* class */
	EF_U8(unit + 0x12au) = 1;
	EF_U16(unit + 0x13bu) = 0xff;
	EF_U8(unit + 0x13du) = 0xff;
	EF_U8(unit + 0x13eu) = 0xff;
	EF_U8(unit + 0x13fu) = 0;
	EF_U8(unit + 0x140u) = 0;
	EF_U8(unit + 0x142u) = 0;
	EF_U16(unit + 0x143u) = 0;
	EF_U8(unit + 0x145u) = 0;
	EF_U16(unit + 0x146u) = 0;
	clear_dwords(unit + 0x148u, 4);
	EF_U16(unit + 0x158u) = 0;
	EF_U32(unit + 0x15au) = 0;
	EF_U32(unit + 0x15eu) = 0;
	EF_U8(unit + 0x209u) = 0;
	EF_U8(unit + 0x20au) = 0;
	EF_U8(unit + 0x20bu) = 0;
	EF_U8(unit + 0x20cu) = 0;
	EF_U8(unit + 0x18bu) = 0;
	EF_U8(unit + 0x18cu) = 0;
	EF_U16(unit + 0x236u) = 0;
	EF_U16(unit + 0x234u) = 0;
}

/* 0x8c0f0, 940 bytes. Find the first slot (skipping 0xff) whose object is
 * missing or marked free, allocate a new 0x238-byte record for it, copy
 * TEMPLATE into it (or clear it when 0) and reset the record's state.
 * The unit serial advances by one, skipping 0xff. Returns the slot, or -1
 * when no slot is free or the allocation fails. */
int32_t allocate_unit_slot_8c0f0(ef_addr32 template_unit)
{
	int32_t slot;
	ef_addr32 old, unit;

	for (slot = 0; slot < UNIT_SLOTS; slot++) {
		old = indexed_object_direct_slot((int16_t)slot); /* also looked up for 0xff */
		if (slot == RESERVED_SLOT)
			continue;
		if (old != 0u && !(EF_U8(old + 0x24u) & UNIT_FREE))
			continue;
		unit = ALLOCATE(UNIT_RECORD_SIZE);
		if (unit == 0u)
			continue;
		set_table_value_8c0c8((int16_t)slot, unit);
		if (template_unit != 0u)
			memcpy_dc832(unit, template_unit, UNIT_RECORD_SIZE);
		else
			fill_bytes_b3fb0(unit, 0, UNIT_RECORD_SIZE);
		reset_unit_record(unit);
		UNIT_SERIAL += (g_indexed_object_count == RESERVED_SLOT) ? 2u : 1u;
		return slot;
	}
	return -1;
}
