/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Packed vector record set-up (0x11c0b4). The source is eight doubles:
 * a base point (x, y, z) followed by five further values that are stored
 * relative to it. The 0xd5-byte record keeps those differences, a copy of
 * the base z and x, the base y and zeroed state. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x11c0b4, 342 bytes. Fill the record at DST from the eight doubles at
 * SRC. The first three slots are SRC[i] - SRC[i]: zero for finite values,
 * NaN for infinities and NaNs. Base z, x and y are copied. The original
 * moves y through the FPU after the zero fill; OpenWatcom copies it with
 * integer moves, which would differ only for a signalling NaN (the
 * differential emulator treats both alike). The bytes 0x95..0xa4 are left
 * alone. */
void initialize_packed_vector_record(ef_addr32 dst, ef_addr32 src)
{
	double y;
	uint32_t off;

	EF_F64(dst + 0x00u) = EF_F64(src + 0x00u) - EF_F64(src + 0x00u);
	EF_F64(dst + 0x08u) = EF_F64(src + 0x08u) - EF_F64(src + 0x08u);
	EF_F64(dst + 0x10u) = EF_F64(src + 0x10u) - EF_F64(src + 0x10u);
	EF_F64(dst + 0x18u) = EF_F64(src + 0x18u) - EF_F64(src + 0x10u);
	EF_F64(dst + 0x20u) = EF_F64(src + 0x20u) - EF_F64(src + 0x00u);
	EF_F64(dst + 0x28u) = EF_F64(src + 0x28u) - EF_F64(src + 0x08u);
	EF_F64(dst + 0x30u) = EF_F64(src + 0x30u) - EF_F64(src + 0x10u);
	EF_F64(dst + 0x38u) = EF_F64(src + 0x38u) - EF_F64(src + 0x10u);
	EF_U32(dst + 0x40u) = EF_U32(src + 0x10u);
	EF_U32(dst + 0x44u) = EF_U32(src + 0x14u);
	EF_U32(dst + 0x48u) = EF_U32(src + 0x00u);
	EF_U32(dst + 0x4cu) = EF_U32(src + 0x04u);
	y = EF_F64(src + 0x08u);
	for (off = 0x58u; off < 0x68u; off += 4u)
		EF_U32(dst + off) = 0u;
	EF_U8(dst + 0x68u) = 0u;
	for (off = 0x69u; off < 0x95u; off += 4u)
		EF_U32(dst + off) = 0u;
	for (off = 0xa5u; off < 0xd5u; off += 4u)
		EF_U32(dst + off) = 0u;
	EF_F64(dst + 0x50u) = y;
}
