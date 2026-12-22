/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Renderer start-up: the priority-200 C runtime initializer 0xe3e38 and the
 * tables it builds before main (sine tables, reciprocals, span dither seeds,
 * texture window selector). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_platform.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SINE_TABLE_LONG        0x00137e08u /* 0x2800 dwords, sin * 16777215 */
#define SINE_TABLE_WORD        0x00141e08u /* 0x2800 words, sin * 32767 */
#define SINE_TABLE_ENTRIES     0x2800u     /* 8192 per turn plus a quarter for cosine */
#define RECIPROCAL_TABLE       0x00159b7cu /* entry n = 0x1000000 / n, n = 1..0x500 */
#define RECIPROCAL_ENTRIES     0x500u
#define DITHER_SEEDS           0x00486014u /* 0x686 words */
#define DITHER_SEED_BYTES      0xd0cu
#define TEXTURE_WINDOW_FLAG    0x00164668u
#define TEXTURE_WINDOW_SEL     0x00485fa8u
#define TEXTURE_WINDOW_BASE    0x00485fa0u
#define RENDERER_DS            0x00159070u
#define DIVIDE_HANDLER_REMOVE  0x0015906cu
#define RENDERER_HANDLERS      0x00158f4cu /* g_renderer_object_handlers, 0x40 slots */
#define RENDERER_HANDLER_RET   0x000c428cu /* a bare RET */
#define RENDERER_SHADE_SEL     0x0015918cu

/* 0xfcca0, 127 bytes. One sine value per 1/8192 turn: the dword table holds
 * sin * 16777215 and the word table sin * 32767, both truncated. The
 * constants live at 0x193698..0x1936b0 (2 pi, 1/8192, 16777215, 32767). */
void build_sine_tables_fcca0(void)
{
	uint32_t i;

	for (i = 0; i < SINE_TABLE_ENTRIES; ++i) {
		double s = sin_b45ac((double)(int32_t)i * EF_F64(0x00193698u) * EF_F64(0x001936a0u));
		int32_t wide = (int32_t)truncate_9d72c(s * EF_F64(0x001936a8u));
		int32_t narrow = (int32_t)truncate_9d72c(s * EF_F64(0x001936b0u));

		EF_U32(SINE_TABLE_LONG + 4u * i) = (uint32_t)wide;
		EF_U16(SINE_TABLE_WORD + 2u * i) = (uint16_t)narrow;
	}
}

/* 0xfef50, 30 bytes. Run the dither byte pair through 0x280 add/adc steps
 * (high += low, then low += high + carry) and report whether it collapses
 * to zero. */
uint8_t dither_seed_dies_fef50(uint32_t seed)
{
	uint32_t lo = seed & 0xffu;
	uint32_t hi = (seed >> 8) & 0xffu;
	uint32_t i;

	for (i = 0; i < 0x280u; ++i) {
		uint32_t carry;

		hi += lo;
		carry = hi >> 8;
		hi &= 0xffu;
		lo = (lo + hi + carry) & 0xffu;
	}
	return lo == 0 && hi == 0;
}

/* 0xfef70, 44 bytes. Fill the span dither seed table with generator words
 * whose add/adc sequence does not die out. */
void build_dither_seeds_fef70(void)
{
	uint32_t offset;

	for (offset = 0; offset < DITHER_SEED_BYTES; offset += 2u) {
		uint32_t seed;

		do
			seed = step_generator_a45b3() & 0xffffu;
		while (dither_seed_dies_fef50(seed));
		EF_U16(DITHER_SEEDS + offset) = (uint16_t)seed;
	}
}

/* 0xfc8c2, 6 bytes. */
void init_dither_seeds_fc8c2(void)
{
	build_dither_seeds_fef70();
}

/* 0xfc9b0, 71 bytes. Once: allocate a selector over 0x164668 (limit -1) for
 * the texture window, record the data segment base, and register 0xfc9a0
 * to release it at exit. */
void init_texture_window_fc9b0(void)
{
	if (EF_U8(TEXTURE_WINDOW_FLAG) != 0)
		return;
	EF_U8(TEXTURE_WINDOW_FLAG) = 1;
	EF_U16(TEXTURE_WINDOW_SEL) = (uint16_t)guest_fn_b98(TEXTURE_WINDOW_FLAG, 0xffffffffu);
	EF_U32(TEXTURE_WINDOW_BASE) = guest_fn_c4c((int16_t)platform_data_selector());
	push_handler_9c3cf(0x000fc9a0u);
}

/* 0xc428d, 123 bytes. */
void init_renderer_c428d(void)
{
	uint32_t n;

	EF_U16(RENDERER_DS) = platform_data_selector();
	/* Install the divide fault handler through DPMI (0xfcbb0) or, with a
	 * runtime segment base, through INT 21h (0xfcc20); keep its remover. */
	EF_U32(DIVIDE_HANDLER_REMOVE) =
		g_runtime_segment_base != 0 ? guest_fn_fcc20() : guest_fn_fcbb0();
	build_sine_tables_fcca0();
	for (n = 0; n < 0x40u; ++n)
		EF_U32(RENDERER_HANDLERS + 4u * n) = RENDERER_HANDLER_RET;
	for (n = RECIPROCAL_ENTRIES; n != 0; --n)
		EF_U32(RECIPROCAL_TABLE + 4u * n) = 0x1000000u / n;
	EF_U32(RECIPROCAL_TABLE) = 0;
	init_dither_seeds_fc8c2();
	init_texture_window_fc9b0();
	EF_U32(RENDERER_SHADE_SEL) = 0xffffffffu;
}

/* 0xe3e38, 24 bytes. C runtime initializer (priority 200). */
void renderer_crt_init_e3e38(void)
{
	EF_U8(0x0017d3c8u) = 1;
	init_renderer_c428d();
	load_colour_table_107310();
}
