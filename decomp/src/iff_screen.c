/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Full-screen ILBM pictures: the CMAP palette and the BODY scaled to the
 * current video mode. 0xc3430 installs 0xc1d94 and 0xc3000 as the IFF
 * driver's palette and decode hooks; 0xc34cc calls them. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

#define IFF_CURSOR          0x0041f3a0u /* read position in the loaded file */
#define IFF_WIDTH           0x0041f3a8u /* BMHD width, word */
#define IFF_HEIGHT          0x0041f3aau /* BMHD height, word; counts down */
#define IFF_PLANE_COUNT     0x00146e34u
#define IFF_PALETTE         0x00425c8cu /* 256 RGB triples, 6 bits each */
#define IFF_CMAP_CHUNK      0x50414d43u /* 'CMAP' */
#define IFF_BODY_CHUNK      0x59444f42u /* 'BODY' */
#define IFF_PALETTE_ERROR   0x0018edc0u /* more than 256 colours */
#define IFF_NO_STACK_ERROR  0x0018eddcu
#define SCREEN_WIDTH        0x0015b744u
#define SCREEN_HEIGHT       0x0015b748u
#define SCREEN_BASE         0x0015b754u
#define SCREEN_ROW_OFFSETS  0x00163200u /* dword per screen row */

/* 0xc1d94, 167 bytes. Clear the 768-byte palette, then convert every
 * CMAP triple from 8 to 6 bits. The index is a signed word and the
 * count a word that is decremented before its test, as in the original;
 * the file cursor stays at the CMAP data. */
void read_ilbm_palette_c1d94(void)
{
	ef_addr32 source;
	uint16_t count;
	uint16_t index = 0u;

	fill_bytes_b3fb0(IFF_PALETTE, 0u, 0x300u);
	count = (uint16_t)((int32_t)find_chunk_c1c24(IFF_CMAP_CHUNK) / 3);
	if ((int16_t)count > 0x100)
		guest_callptr1_x(EF_U32(0x00132a74u), IFF_PALETTE_ERROR);
	source = EF_U32(IFF_CURSOR);
	do {
		EF_U8(IFF_PALETTE + (uint32_t)(int32_t)(int16_t)index++) = (uint8_t)(EF_U8(source) >> 2);
		EF_U8(IFF_PALETTE + (uint32_t)(int32_t)(int16_t)index++) = (uint8_t)(EF_U8(source + 1u) >> 2);
		EF_U8(IFF_PALETTE + (uint32_t)(int32_t)(int16_t)index++) = (uint8_t)(EF_U8(source + 2u) >> 2);
		source += 3u;
	} while (--count != 0u);
}

/* 0xc2f14, 39 bytes. Copy one screen width of PIXELS to screen ROW. */
void copy_screen_row_c2f14(uint32_t row, ef_addr32 pixels)
{
	copy_blocks_e9a24(EF_U32(SCREEN_WIDTH), pixels,
	                  EF_U32(SCREEN_BASE) + EF_U32(SCREEN_ROW_OFFSETS + row * 4u));
}

/* 0xc2f3c, 67 bytes. Stretch or shrink one picture row of BMHD width
 * from SOURCE to a screen width at DEST with a Bresenham step. */
void scale_row_c2f3c(ef_addr32 dest, ef_addr32 source)
{
	int32_t advance = 2 * ((int32_t)EF_U16(IFF_WIDTH) - 1);
	int32_t step = 2 * ((int32_t)EF_U32(SCREEN_WIDTH) - 1);
	int32_t error = advance - ((int32_t)EF_U32(SCREEN_WIDTH) - 1);
	int32_t column;

	for (column = 0; column < (int32_t)EF_U32(SCREEN_WIDTH); ++column) {
		EF_U8(dest++) = EF_U8(source);
		while (error >= 0) {
			error -= step;
			++source;
		}
		error += advance;
	}
}

#ifndef EF_DECOMP_NATIVE
/* Stack allocation as in Watcom's alloca: the caller checks stackavail
 * (0xdcb74) itself and keeps an EBP frame. */
void *iff_screen_alloca(uint32_t size);
#pragma aux iff_screen_alloca = "sub esp,eax" parm nomemory [eax] value [esp] modify exact nomemory [esp]
#endif

/* 0xc3000, 336 bytes. Decode the BODY to the whole screen, scaling rows
 * and columns with Bresenham steps. The first row goes unscaled into the
 * screen-row buffer. A picture row is decoded only while the decremented
 * BMHD height word is nonzero, so the last source row repeats. Three
 * stack buffers (planes and pixels of the picture width, one screen row);
 * a short stack is fatal. */
void decode_iff_screen_c3000(void)
{
#ifdef EF_DECOMP_NATIVE
	ef_addr32 pattern = native_iff_frame();
	ef_addr32 planes = pattern + 0x200u;
	ef_addr32 pixels = planes + 0x800u;
	ef_addr32 scaled = pixels + 0x800u;
#else
	uint8_t pattern_table[0x200];
	ef_addr32 pattern = (ef_addr32)(uintptr_t)pattern_table;
	ef_addr32 planes = 0u;
	ef_addr32 pixels = 0u;
	ef_addr32 scaled = 0u;
	uint32_t size;
#endif
	int32_t advance;
	int32_t step;
	int32_t error;
	int32_t row;

#ifdef EF_DECOMP_NATIVE
	if (EF_U16(IFF_WIDTH) > 0x7fcu || EF_U32(SCREEN_WIDTH) > 0x7fcu)
		native_menu_boundary(0xc3000u);
#else
	size = ((uint32_t)EF_U16(IFF_WIDTH) + 3u) & ~3u;
	if (size < stack_used_dcb74())
		planes = (ef_addr32)(uintptr_t)iff_screen_alloca(size);
	size = ((uint32_t)EF_U16(IFF_WIDTH) + 3u) & ~3u;
	if (size < stack_used_dcb74())
		pixels = (ef_addr32)(uintptr_t)iff_screen_alloca(size);
	size = (EF_U32(SCREEN_WIDTH) + 3u) & ~3u;
	if (size < stack_used_dcb74())
		scaled = (ef_addr32)(uintptr_t)iff_screen_alloca(size);
	if (planes == 0u || pixels == 0u || scaled == 0u)
		guest_callptr1_x(EF_U32(0x00132a74u), IFF_NO_STACK_ERROR);
#endif
	find_chunk_c1c24(IFF_BODY_CHUNK);
	fill_bit_pattern_table_c2f80(pattern);
	decode_rle_rows_c1e3c(planes);
	planes_to_pixels_c1ee8(scaled, planes, pattern);

	advance = 2 * ((int32_t)EF_U16(IFF_HEIGHT) - 1);
	step = 2 * ((int32_t)EF_U32(SCREEN_HEIGHT) - 1);
	error = advance - ((int32_t)EF_U32(SCREEN_HEIGHT) - 1);
	row = 0;
	do {
		copy_screen_row_c2f14((uint32_t)row, scaled);
		if (error >= 0) {
			do {
				if (--EF_U16(IFF_HEIGHT) != 0u)
					decode_rle_rows_c1e3c(planes);
				error -= step;
			} while (error >= 0);
			planes_to_pixels_c1ee8(pixels, planes, pattern);
			scale_row_c2f3c(scaled, pixels);
		}
		error += advance;
		++row;
	} while (row < (int32_t)EF_U32(SCREEN_HEIGHT));
}
