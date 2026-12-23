/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Shade, brightness and colour tables. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static float d6340_bits_f32(uint32_t bits)
{
	float f;
	memcpy(&f, &bits, sizeof f);
	return f;
}

/* 0xd6340, 196 bytes. Fill three 64-entry byte tables (0x15b96c, 0x15b9ac, 0x15b9ec) with a rational response curve x / (1 + (1/k + c) * (1 - x)) scaled by the double at 0x18f900, where x = i * float 0x18f8fc and k is each of the three single precision arguments. */
void build_curve_tables_d6340(uint32_t k0_bits, uint32_t k1_bits, uint32_t k2_bits)
{
	double c = -2.0;
	double scale = 63.0;
	float step = d6340_bits_f32(EF_U32(0x0018f8fcu));
	double k[3];
	int32_t i, j;
	k[0] = d6340_bits_f32(k0_bits);
	k[1] = d6340_bits_f32(k1_bits);
	k[2] = d6340_bits_f32(k2_bits);
	for (i = 0; i < 0x40; i++) {
		double x = (double)i * (double)step;
		for (j = 0; j < 3; j++) {
			double d = (1.0 / k[j] + c) * (1.0 - x) + 1.0;
			int32_t v = (int32_t)truncate_9d72c(x / d * scale);
			EF_U8(0x0015b96cu + 0x40u * (uint32_t)j + (uint32_t)i) = (uint8_t)v;
		}
	}
}

/* 0xd6478, 303 bytes. Builds the 256-entry remap tables (one per shade group, 0x100 bytes each, starting at [0x15b958]+0x100) from the 3-byte palette entries at 0x420a90 and the group sizes at 0x431ed0. */
void build_shade_tables_d6478(void)
{
	uint32_t sums[256];
	uint32_t base = EF_U32(0x0015b958u);
	uint32_t first = 0;
	uint32_t group = 0;
	uint32_t dst;
	uint32_t n;
	uint32_t i;
	uint32_t j;

	if (base == 0u)
		return;
	dst = base + 0x100u;
	while (EF_U8(0x00431ed0u + group) != 0) {
		n = EF_U8(0x00431ed0u + group);
		memset(sums, 2, sizeof sums);
		for (j = 0; (int32_t)j < (int32_t)n; j++)
			sums[j] = sum_three_bytes(0x00420a90u + (first + j) * 3u);
		for (i = 0; i < 0x100u; i++) {
			if (i < first || i >= first + n) {
				int32_t v = (int32_t)sum_three_bytes(0x00420a90u + i * 3u);
				uint32_t best = 0;
				int32_t bestd = 0x100;
				for (j = 0; (int32_t)j < (int32_t)n; j++) {
					int32_t d = (int32_t)sums[j] - v;
					if (d < 0)
						d = -d;
					if (d < bestd) {
						best = j;
						bestd = d;
					}
				}
				EF_U8(dst + i) = (uint8_t)(best + first);
			} else {
				EF_U8(dst + i) = (uint8_t)i;
			}
		}
		first += EF_U8(0x00431ed0u + group);
		group++;
		dst += 0x100u;
	}
}

/* 0xe7ea4, 177 bytes. Build the 256-entry brightness ramp at 0x463f60 for the range LO..HI (EAX, EDX; LO >= 0 and HI < 256, else return 0): entries 1..LO are 0, entries HI+1..0x100 are 0x3f, and entry LO+1+k (k = 0 .. HI-LO-1) is the truncation of k divided by the float (HI - LO) * double 0x190c54. Returns 1. */
uint32_t build_ramp_table_e7ea4(int32_t lo, int32_t hi)
{
    float step;
    int32_t i, k;
    if (lo < 0 || hi >= 0x100)
        return 0u;
    step = (float)((double)(hi - lo) * 0.015625);
    for (i = 1; lo > 0 && i <= lo; i++)
        EF_U8(0x00463f5fu + (uint32_t)i) = 0u;
    for (i = hi + 1; i <= 0x100; i++)
        EF_U8(0x00463f5fu + (uint32_t)i) = 0x3fu;
    for (k = 0, i = lo + 1; lo < hi && i <= hi; i++, k++)
        EF_U8(0x00463f5fu + (uint32_t)i) = (uint8_t)(int32_t)truncate_9d72c((double)k / (double)step);
    return 1u;
}

/* 0x107310, 246 bytes. Load the 0x4000-byte colour table from the file named at 0x17d368: on first use allocate 0x10100 bytes (dword 0x4dd860, failure reported with 0x194c18), register the cleanup 0x1072f0 (0x9c3cf) and set the 256-aligned table base words 0x164604/0x164608; then fill the first 0x4000 bytes with 64 identity ramps, build the path (0x9c9c0), size it with the hook at 0x132ab4 (above 0x4000 reported with 0x194c30), load it over the ramps with the hook at 0x132ab8, and duplicate the table to base + 0x4000 and then the first 0x8000 bytes to base + 0x8000. */
void load_colour_table_107310(void)
{
    char path[0x50];
    uint32_t p = ef_guest_address(path);
    uint32_t base;
    uint32_t blk;
    uint32_t i;
    if (EF_U32(0x004dd860u) == 0u) {
        EF_U32(0x004dd860u) = tail_jump_c3f70(0x10100u);
        if (EF_U32(0x004dd860u) == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x00194c18u);
        push_handler_9c3cf(0x001072f0u);
        g_texture_remap_base = (EF_U32(0x004dd860u) + 0xffu) & 0xffffff00u;
        g_colour_table_base = g_texture_remap_base;
    }
    base = g_texture_remap_base;
    for (blk = base; blk != base + 0x4000u; blk += 0x100u)
        for (i = 0u; i < 0x100u; i++)
            EF_U8(blk + i) = (uint8_t)i;
    build_path_9c9c0(p, 0x0017d368u);
    if (guest_callptr_eax_ret_x(g_resource_size_hook, p) > 0x4000u)
        guest_callptr1_x(g_gui_error_hook, 0x00194c30u);
    guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, base);
    for (i = 0u; i < 0x4000u; i++)
        EF_U8(base + 0x4000u + i) = EF_U8(base + i);
    (void)memcpy_dc832(g_texture_remap_base + 0x8000u, g_texture_remap_base, 0x8000u);
}

/* 0xd642c, 73 bytes. Index of the table entry closest to the given value (first minimum wins, limit 0x100). */
uint8_t nearest_entry_index_d642c(int32_t value, ef_addr32 table, int32_t count)
{
    uint32_t best = 0x100;
    int32_t best_index = 0;
    int32_t i;

    for (i = 0; i < count; i++) {
        uint32_t d = abs_a28f2(EF_S32(table + (uint32_t)i * 4u) - value);
        if ((int32_t)d < (int32_t)best) {
            best_index = i;
            best = abs_a28f2(EF_S32(table + (uint32_t)i * 4u) - value);
        }
    }
    return (uint8_t)best_index;
}
