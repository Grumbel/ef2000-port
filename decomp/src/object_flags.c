/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Object flag word test (0x68ccc). Objects are 145-byte records at
 * 0x12bc88; the word at +0x0d holds thirteen per-object flag bits. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define OBJECT_RECORDS     0x0012bc88u
#define OBJECT_SIZE        145u
#define OBJECT_FLAG_WORD   0x0du

/* 0x68ccc, 439 bytes. Return 0xff when flag BIT (0..12) of object INDEX
 * is set, else 0. Object 0 and bits above 12 always give 0. The original
 * is a thirteen-way switch with one shift pair per bit. */
uint8_t test_indexed_object_bit(int16_t index, uint16_t bit)
{
	uint16_t flags;

	if (index == 0 || bit > 12u)
		return 0;
	flags = EF_U16(OBJECT_RECORDS + (uint32_t)(int32_t)index * OBJECT_SIZE + OBJECT_FLAG_WORD);
	return ((flags >> bit) & 1u) != 0u ? 0xffu : 0u;
}
