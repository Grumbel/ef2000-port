/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Interleaved bitmap (ILBM) row conversion: bitplanes to chunky pixels. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifdef EF_DECOMP_NATIVE
#define g_iff_plane_count EF_U8(0x00146e34u)
#define g_iff_plane_bytes EF_U32(0x00146e38u)
#define g_iff_file_size EF_U32(0x0041f3c8u)
#define g_iff_cursor EF_U32(0x0041f3a0u)
#define g_iff_buffer EF_U32(0x0041f3bcu)
#define g_iff_end EF_U32(0x0041f3c0u)
#define BITMAP_HEADER 0x0041f3a8u
#else
#define BITMAP_HEADER ((ef_addr32)(uintptr_t)g_iff_bitmap_header)
#endif

/* 0xc1c1c swaps AL and AH while retaining the high half of EAX. */
uint32_t swap_low_word_c1c1c(uint32_t value)
{
	return (value & 0xffff0000u) | ((value & 255u) << 8) | ((value >> 8) & 255u);
}

/* 0xc1cbc, 216 bytes. The indirect IFF driver tests only AL. It
 * accepts FORM ILBM and uses the loaded file size for the chunk scan.
 * The remainder of BMHD stays in file order. */
uint8_t read_ilbm_header_c1cbc(void)
{
	ef_addr32 start = g_iff_buffer;
	g_iff_end = start + g_iff_file_size;
	g_iff_cursor = start + 12u;
	if (EF_U32(start) != 0x4d524f46u || EF_U32(start + 8u) != 0x4d424c49u)
		return 0;

	find_chunk_c1c24(0x44484d42u); /* BMHD */
	copy_blocks_e9a24(20u, g_iff_cursor, BITMAP_HEADER);
	g_iff_plane_count = EF_U8(BITMAP_HEADER + 8u);
	g_iff_cursor += 20u;
	EF_U16(BITMAP_HEADER) = (uint16_t)swap_low_word_c1c1c(EF_U16(BITMAP_HEADER));
	EF_U16(BITMAP_HEADER + 2u) = (uint16_t)swap_low_word_c1c1c(EF_U16(BITMAP_HEADER + 2u));
	g_iff_plane_bytes = (EF_U16(BITMAP_HEADER) + 7u) / 8u;
	return 1;
}

#define IFF_MAX_PLANES      8u
#define PATTERN_PLANE_BYTES 0x40u /* 16 nibble patterns of 4 bytes */

/* Four pixels from one nibble of every plane: plane P contributes the
 * pattern for its nibble from the P-th 64-byte block of PATTERN. All
 * planes are read before the four bytes are written, as in the original. */
static void expand_nibbles(ef_addr32 pixels, ef_addr32 planes, ef_addr32 pattern,
                           uint32_t count, uint32_t plane_bytes, int high)
{
	uint8_t out[4];
	uint32_t plane;
	uint32_t i;

	out[0] = out[1] = out[2] = out[3] = 0u;
	for (plane = 0u; plane < count; ++plane) {
		uint32_t bits = EF_U8(planes + plane * plane_bytes);
		ef_addr32 entry;

		bits = high ? bits >> 4 : bits & 0x0fu;
		entry = pattern + plane * PATTERN_PLANE_BYTES + bits * 4u;
		for (i = 0u; i < 4u; ++i)
			out[i] |= EF_U8(entry + i);
	}
	for (i = 0u; i < 4u; ++i)
		EF_U8(pixels + i) = out[i];
}

/* 0xc1ee8, 4139 bytes. Convert one decoded ILBM row to pixels. PLANES
 * holds g_iff_plane_count planes of g_iff_plane_bytes bytes each; every
 * byte column yields eight pixels (high nibble first) built by ORing the
 * per-plane patterns from fill_bit_pattern_table_c2f80. A plane count
 * above 8 writes nothing but still advances, like the original switch's
 * default. Both globals are re-read for every column. */
void planes_to_pixels_c1ee8(ef_addr32 pixels, ef_addr32 planes, ef_addr32 pattern)
{
	int32_t column;

	for (column = 0; column < (int32_t)g_iff_plane_bytes; ++column) {
		uint32_t count = g_iff_plane_count;

		if (count != 0u && count <= IFF_MAX_PLANES) {
			uint32_t plane_bytes = g_iff_plane_bytes;

			expand_nibbles(pixels, planes, pattern, count, plane_bytes, 1);
			expand_nibbles(pixels + 4u, planes, pattern, count, plane_bytes, 0);
		}
		pixels += 8u;
		++planes;
	}
}
