/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Clipped one-bit glyph blitter (0xcf7c4) and its clip step (0xcf83c).
 *
 * A glyph is a width byte, a height byte and HEIGHT rows of WIDTH bits,
 * most significant bit first, each row padded to whole bytes. Set bits are
 * drawn in one colour, clear bits are transparent.
 *
 * The original is self-modifying: the clip step patches the clipped width
 * and height, the left-clip bit shift and the per-row source skip into the
 * immediates of the blit loop. The C keeps those values in a struct but
 * still stores them into the code bytes, so guest RAM ends up the same. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

#define RASTER_ROW_TABLE  0x00163200u

/* Immediates of the blit loop patched by the clip step. */
#define PATCH_WIDTH       0x000cf7f9u  /* byte: mov bl, imm8 */
#define PATCH_HEIGHT      0x000cf7fbu  /* byte: mov bh, imm8 */
#define PATCH_SHIFT       0x000cf808u  /* byte: shl al, imm8 */
#define PATCH_SKIP        0x000cf82du  /* dword: add esi, imm32 */

/* Bytes per source row of WIDTH bits. */
static uint32_t glyph_row_bytes(uint32_t width)
{
	return (width >> 3) + ((width & 7u) != 0u);
}

/* Clip the glyph CLIP->x/y/width/height (bits at
 * CLIP->src) against the draw rectangle. Returns 1 when nothing is
 * visible. Otherwise moves x/y to the first visible pixel, advances src
 * to its byte and sets width, height, shift and skip for the blit; all
 * four are also stored into the blit loop's immediates. Width and height
 * are bytes and wrap like the original's byte arithmetic. */
static int32_t clip_mono_glyph(ef_mono_glyph_clip *clip)
{
	int32_t x = clip->x;
	int32_t y = clip->y;
	uint32_t width = clip->width;
	uint32_t height = clip->height;
	uint8_t new_width = (uint8_t)width;
	uint8_t new_height = (uint8_t)height;
	uint8_t shift = 0;
	uint32_t skip = 0;
	int32_t excess;

	if (x >= g_draw_clip_right || y >= g_draw_clip_bottom ||
	    x + (int32_t)width <= g_draw_clip_left ||
	    y + (int32_t)height <= g_draw_clip_top)
		return 1;

	if (y < g_draw_clip_top) {
		int32_t rows = g_draw_clip_top - y;

		new_height = (uint8_t)(new_height - (uint8_t)rows);
		clip->src += (uint32_t)(rows * (int32_t)glyph_row_bytes(width));
		y = g_draw_clip_top;
	}
	excess = (int32_t)new_height + y - g_draw_clip_bottom;
	if (excess > 0)
		new_height = (uint8_t)(new_height - (uint8_t)excess);

	excess = (int32_t)new_width + x - g_draw_clip_right;
	if (excess > 0) {
		uint32_t kept = (uint32_t)((int32_t)new_width - excess);

		skip += glyph_row_bytes(new_width) - glyph_row_bytes(kept);
		new_width = (uint8_t)kept;
	}
	if (x < g_draw_clip_left) {
		uint32_t cols = (uint32_t)(g_draw_clip_left - x);

		clip->src += cols >> 3;
		skip += cols >> 3;
		new_width = (uint8_t)(new_width - (uint8_t)cols);
		shift = (uint8_t)(cols & 7u);
		x = g_draw_clip_left;
	}

	EF_U8(PATCH_HEIGHT) = new_height;
	EF_U8(PATCH_WIDTH) = new_width;
	EF_U8(PATCH_SHIFT) = shift;
	EF_U32(PATCH_SKIP) = skip;
	clip->x = x;
	clip->y = y;
	clip->width = new_width;
	clip->height = new_height;
	clip->shift = shift;
	clip->skip = skip;
	return 0;
}

/* 0xcf83c  size 0x10e  The original returns through CF, EAX, EBX and ESI
 * to its only caller 0xcf7c4. The blit calls the static body directly:
 * the hybrid linker binds calls to this name to the original entry, which
 * stays in place (hybrid-exclude.tsv). */
int32_t clip_mono_glyph_cf83c(ef_mono_glyph_clip *clip)
{
	return clip_mono_glyph(clip);
}

/* 0xcf7c4  size 0x78  Draw the glyph at GLYPH with its top left corner at
 * (X, Y) in COLOUR, clipped to the draw rectangle. A clipped width or
 * height of 0 runs 256 times, like the original's byte counters. */
void draw_mono_glyph_cf7c4(ef_addr32 glyph, uint32_t y, uint32_t x, uint32_t colour)
{
	ef_mono_glyph_clip clip;
	ef_addr32 line;
	uint8_t rows;

	clip.src = glyph + 2u;
	clip.width = EF_U8(glyph);
	clip.height = EF_U8(glyph + 1u);
	clip.x = (int16_t)x;
	clip.y = (int16_t)y;
	if (clip_mono_glyph(&clip))
		return;

	line = EF_U32(RASTER_ROW_TABLE + (uint32_t)clip.y * 4u) + g_raster_framebuffer + (uint32_t)clip.x;
	rows = (uint8_t)clip.height;
	do {
		ef_addr32 dst = line;
		uint8_t cols = (uint8_t)clip.width;
		uint32_t bits = EF_U8(clip.src++);
		int32_t bit = 7 - (int32_t)clip.shift;

		do {
			if (bit < 0) {
				bits = EF_U8(clip.src++);
				bit = 7;
			}
			if ((bits >> bit) & 1u)
				EF_U8(dst) = (uint8_t)colour;
			++dst;
			--bit;
		} while (--cols != 0u);
		line += g_small_glyph_stride;
		clip.src += clip.skip;
	} while (--rows != 0u);
}
