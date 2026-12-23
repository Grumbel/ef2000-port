/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Horizontal spans of the polygon renderer. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd3844, 178 bytes. Count how many of the four tiles around the object's cell (x, y)..(x+1, y+1), read with 0xc3f50, equal the value [0x159144] + 0xe0, add the count to 0x420a54 and the new total to 0x4209cc. */
void count_matching_tiles_d3844(ef_addr32 obj)
{
    uint32_t rec = EF_U32(EF_U32(obj + 0x4cu) + 4u);
    int32_t x = (int16_t)EF_U16(rec + 0x1au);
    int32_t y = (int16_t)EF_U16(rec + 0x1eu);
    uint32_t want = g_span_probe_colour + 0xe0u;
    uint32_t n = 0u;
    uint32_t total;
    n += (read_buffer_byte(x, y) & 0xffu) == want;
    n += (read_buffer_byte(x + 1, y) & 0xffu) == want;
    n += (read_buffer_byte(x + 1, y + 1) & 0xffu) == want;
    n += (read_buffer_byte(x, y + 1) & 0xffu) == want;
    total = g_span_pixel_count + n;
    g_span_pixel_count = total;
    EF_U32(0x004209ccu) += total;
}

/* 0xd4430, 117 bytes. Draw one dithered shaded span: from the signed word 0x485fea to the signed word 0x485fd2 (nothing unless the end is after the start) on the row signed word 0x485fee, stepping the shade value from dword 0x485ff8 towards dword 0x485fe0 (signed step = difference / length), fetching each pixel from the shade table whose base is dword 0x159084 at (dither + shade) >> 16. The dither word comes from 0x486014[(row * 2) ^ x0] and is advanced with the add/adc pair on its two bytes. The span is length + 1 pixels long. */
void draw_dithered_span_d4430(void)
{
    int32_t x0 = g_texture_left_x;
    int32_t n = (int32_t)g_texture_right_x - x0;
    int32_t row, step;
    uint32_t dst, end, v, base;
    uint8_t cl, ch, c;
    if (n <= 0)
        return;
    row = g_texture_span_y;
    dst = EF_U32(0x00163200u + (uint32_t)row * 4u) + g_raster_framebuffer + (uint32_t)x0;
    step = (g_span_shade_right - g_span_shade_left) / n;
    v = (uint32_t)g_span_shade_left;
    end = dst + (uint32_t)n;
    {
        uint32_t d = EF_U16(0x00486014u + ((((uint32_t)row * 2u) ^ (uint32_t)x0)));
        cl = (uint8_t)d;
        ch = (uint8_t)(d >> 8);
    }
    base = g_texture_shade_page;
    do {
        uint32_t idx = (((uint32_t)ch << 8 | cl) + v) >> 16;
        v += (uint32_t)step;
        EF_U8(dst) = EF_U8(base + idx);
        c = (uint8_t)(((uint32_t)ch + cl) > 0xffu);
        ch = (uint8_t)(ch + cl);
        dst++;
        cl = (uint8_t)(cl + ch + c);
    } while (dst <= end);
}

/* 0xd44b0, 84 bytes. Draw one shaded span: from the signed word 0x485fea to the signed word 0x485fd2 (nothing unless the end is after the start) on the row signed word 0x485fee, stepping the shade value from dword 0x485ff8 towards dword 0x485fe0 (signed step = difference / length) and fetching each of the length + 1 pixels from the shade table at dword 0x159084 indexed by the shade value >> 16. */
void draw_shaded_span_d44b0(void)
{
    int32_t x0 = g_texture_left_x;
    int32_t n = (int32_t)g_texture_right_x - x0;
    int32_t step, k;
    uint32_t v, dst, base;
    if (n <= 0)
        return;
    v = (uint32_t)g_span_shade_left;
    step = (g_span_shade_right - (int32_t)v) / n;
    dst = EF_U32(0x00163200u + (uint32_t)(int32_t)g_texture_span_y * 4u) + g_raster_framebuffer + (uint32_t)x0;
    base = g_texture_shade_page;
    for (k = n; k >= 0; k--) {
        EF_U8(dst) = EF_U8(base + (v >> 16));
        v += (uint32_t)step;
        dst++;
    }
}

/* 0xd4510, 197 bytes. Fill one horizontal span with the colour byte 0x159138: from the signed word 0x485fea to the signed word 0x485fd2 (inclusive; nothing when the end is before the start) on the row signed word 0x485fee, whose start offset is the dword at 0x163200[row] plus the frame base dword 0x15b754. The original uses aligned dword stores and a computed jump for short spans; the stored bytes are the same. */
void fill_span_d4510(void)
{
    int32_t x0 = g_texture_left_x;
    int32_t n = (int32_t)g_texture_right_x - x0;
    uint32_t dst, i;
    uint8_t col = g_renderer_colour;
    if (n < 0)
        return;
    n++;
    dst = EF_U32(0x00163200u + (uint32_t)(int32_t)g_texture_span_y * 4u) + g_raster_framebuffer + (uint32_t)x0;
    for (i = 0; i < (uint32_t)n; i++)
        EF_U8(dst + i) = col;
}

/* 0xfc39c, 48 bytes. Stack (ret 8): fill the row-offset table at 0x163200 with COUNT dwords 0, STEP, 2*STEP, ...; store COUNT*STEP in 0x164600 and STEP in 0x1631f4, then append two more dwords equal to (COUNT-1)*STEP after the table. ORIGINAL BUG: a count of 0 makes the LOOP run 2^32 times. */
void build_row_table_fc39c(uint32_t count, uint32_t step)
{
    uint32_t v = 0u, i, p = 0x00163200u;
    i = count;
    do {
        EF_U32(p) = v;
        p += 4u;
        v += step;
    } while (--i != 0u);
    g_video_frame_bytes = v;
    g_raster_pitch = step;
    v -= step;
    EF_U32(p) = v;
    EF_U32(p + 4u) = v;
}

/* 0xfd3ce, 52 bytes. Walk the 10-byte slots from 0x17cf8e down towards the pointer at 0x17bfea; for each slot whose first word is zero, store the word 0x159142 into it and call the function pointer at 0xfc878 (the slot address is in ESI and EDI at that point; it is passed in EAX here), stopping once EDI equals the pointer. */
void fill_free_slots_fd3ce(void)
{
	uint32_t edi = 0x0017cf8eu;

	for (;;) {
		if (edi == EF_U32(0x0017bfeau))
			return;
		edi -= 0xau;
		while (EF_U16(edi) != 0) {
			if (edi == EF_U32(0x0017bfeau))
				return;
			edi -= 0xau;
		}
		EF_U16(edi) = EF_U16(0x00159142u);
		guest_callptr_eax_x(EF_U32(0x000fc878u), edi);
		if (edi == EF_U32(0x0017bfeau))
			return;
	}
}

/* 0xff3bc, 217 bytes. Textured horizontal span: from X0 (0x485fe8>>16) to X1 (0x485fd0>>16) on the row at table 0x163200[0x485fec>>16] into the screen base 0x15b754, stepping the 8.8 texture coordinates (0x485ff0/0x485ff4 to 0x485fd8/0x485fdc) through the colour map at 0x159084 (mask 0x158f20). Writes width+1 pixels. */
void draw_textured_span_ff3bc(void)
{
	int32_t x0 = (int32_t)g_polygon_left_x >> 16;
	int32_t width = ((int32_t)g_polygon_right_x >> 16) - x0;
	int32_t dst;
	int32_t end;
	int32_t u;
	int32_t v;
	int32_t du;
	int32_t dv;
	uint32_t ebx;
	if (width <= 0)
		return;
	dst = x0 + (int32_t)(g_raster_framebuffer + EF_U32(0x163200u + 4u * (uint32_t)(g_polygon_left_y >> 16)));
	g_affine_texture_u = g_texture_left_u;
	g_affine_texture_v = g_texture_left_v;
	g_affine_texture_u_step = (uint32_t)((int32_t)(g_texture_right_u - g_affine_texture_u) / width);
	g_affine_texture_v_step = (uint32_t)((int32_t)(g_texture_right_v - g_affine_texture_v) / width);
	end = dst + width;
	g_affine_texture_end = (uint32_t)end;
	u = (int32_t)(g_affine_texture_u << 8);
	v = (int32_t)(g_affine_texture_v << 8);
	du = (int32_t)(g_affine_texture_u_step << 8);
	dv = (int32_t)(g_affine_texture_v_step << 8);
	ebx = (uint32_t)width;
	do {
		uint32_t eax = g_texture_shade_page;
		ebx = (ebx << 8) | ((uint32_t)v >> 24);
		ebx = (ebx << 8) | ((uint32_t)u >> 24);
		ebx &= g_affine_texture_index_mask;
		eax = (eax & 0xffffff00u) | EF_U8(ebx);
		EF_U8((uint32_t)dst) = EF_U8(eax);
		u += du;
		dst++;
		v += dv;
	} while (dst <= (int32_t)g_affine_texture_end);
}

/* 0xffe78, 211 bytes. Draw one texture-displaced span: from x = high word of dword 0x485fe8 to x = high word of dword 0x485fd0 (clipped to dword 0x15bdc4 - 3) on the row high word of 0x485fec, with the texture coordinates stepping from the dwords 0x485ff0 (u) / 0x485ff4 (v) towards 0x485fd8 / 0x485fdc. Each of the n + 1 pixels is replaced by the screen byte (dword 0x159080 texture at (v >> 8 & 0xff00) + (u >> 16), low two bits) that many bytes further along the row. */
void draw_displaced_span_ffe78(void)
{
    int32_t y = g_polygon_left_y >> 16;
    int32_t x0 = (int32_t)g_polygon_left_x >> 16;
    int32_t x1 = (int32_t)g_polygon_right_x >> 16;
    int32_t lim = (int32_t)g_view_clip_right - 3;
    int32_t n, du, dv, k;
    uint32_t u = g_texture_left_u, v = g_texture_left_v, dst;
    if (x1 > lim)
        x1 = lim;
    n = x1 - x0;
    if (n <= 0)
        return;
    dst = g_raster_framebuffer + EF_U32(0x00163200u + (uint32_t)y * 4u) + (uint32_t)x0;
    du = ((int32_t)g_texture_right_u - (int32_t)u) / n;
    dv = ((int32_t)g_texture_right_v - (int32_t)v) / n;
    for (k = 0; k <= n; k++) {
        uint32_t off = ((uint32_t)((int32_t)v >> 8) & 0xff00u) + ((uint32_t)((int32_t)u >> 16));
        uint32_t t = EF_U8(g_renderer_texture_source + off) & 3u;
        EF_U8(dst) = EF_U8(dst + t);
        dst++;
        v += (uint32_t)dv;
        u += (uint32_t)du;
    }
}

/* 0x1014a4, 214 bytes. Set up the scan-line interpolation between the vertex records P0 (EBX) and P1 (ECX): N = the integer part (>> 16) of the y fields (+0x1c) of P1 minus P0; when N <= 0 return it unchanged, otherwise copy P0's x, y, +0x24, +0x28, +0x2c and +8 into the start record OUT (EAX) and fill the step record STEP (EDX) with the per-line deltas of +0x18 (x), of +0x24/+0x28 when P0 flag 2 is set and of +0x2c when flag 4 is set (zero otherwise), plus the reciprocal depth 1/P0[+8] (float +0x10) and its per-line change (float +0x14). Returns N. */
int32_t setup_edge_step_1014a4(uint32_t out, uint32_t step, uint32_t p0, uint32_t p1)
{
    int32_t n = ((int32_t)EF_U32(p1 + 0x1cu) >> 16) - ((int32_t)EF_U32(p0 + 0x1cu) >> 16);
    float r0, r1;
    if (n <= 0)
        return n;
    EF_U32(out) = EF_U32(p0 + 0x18u);
    EF_U32(out + 4u) = EF_U32(p0 + 0x1cu);
    EF_U32(out + 8u) = EF_U32(p0 + 0x24u);
    EF_U32(out + 0xcu) = EF_U32(p0 + 0x28u);
    EF_U32(out + 0x10u) = EF_U32(p0 + 0x2cu);
    EF_U32(out + 0x14u) = EF_U32(p0 + 8u);
    EF_U32(step + 4u) = 0u;
    EF_U32(step + 8u) = 0u;
    EF_U32(step + 0xcu) = 0u;
    EF_U32(step) = (uint32_t)(((int32_t)EF_U32(p1 + 0x18u) - (int32_t)EF_U32(p0 + 0x18u)) / n);
    if (EF_U8(p0 + 0x20u) & 2u) {
        EF_U32(step + 4u) = (uint32_t)(((int32_t)EF_U32(p1 + 0x24u) - (int32_t)EF_U32(p0 + 0x24u)) / n);
        EF_U32(step + 8u) = (uint32_t)(((int32_t)EF_U32(p1 + 0x28u) - (int32_t)EF_U32(p0 + 0x28u)) / n);
    }
    if (EF_U8(p0 + 0x20u) & 4u)
        EF_U32(step + 0xcu) = (uint32_t)(((int32_t)EF_U32(p1 + 0x2cu) - (int32_t)EF_U32(p0 + 0x2cu)) / n);
    r0 = (float)(1.0 / (double)(int32_t)EF_U32(p0 + 8u));
    *(float *)ef_guest_memory_ptr(step + 0x10u) = r0;
    r1 = (float)(((1.0 / (double)(int32_t)EF_U32(p1 + 8u)) - (double)r0) / (double)n);
    *(float *)ef_guest_memory_ptr(step + 0x14u) = r1;
    return n;
}

/* 0x101688, 85 bytes. Run n pairs of scanline draw/advance callbacks at
 * 0x486da4/0x486da0, one for the low bit and two per remaining half step.
 * Draw callbacks overwrite EAX/EBX/ECX/EDX/ESI/EDI; keep the count on the
 * stack across calls, as in the original. */
void pulse_delay_101688(int32_t n)
{
    if (n & 1) {
        guest_callptr0_x(EF_U32(0x00486da4u));
        guest_callptr0_x(EF_U32(0x00486da0u));
    }
    n >>= 1;
    if (n != 0) {
        do {
            guest_callptr0_x(EF_U32(0x00486da4u));
            guest_callptr0_x(EF_U32(0x00486da0u));
            guest_callptr0_x(EF_U32(0x00486da4u));
            n--;
            guest_callptr0_x(EF_U32(0x00486da0u));
        } while (n > 0);
    }
}

/* 0xfddf0, 46 bytes. Store the lower and upper bound of a range as 16.16 values and notify. */
void store_range_fddf0(ef_addr32 center, uint32_t radius)
{
    g_polygon_left_x = (EF_U32(center) - radius) << 16;
    g_polygon_right_x = (radius + EF_U32(center)) << 16;
    guest_callptr0_x(EF_U32(0x0017cf90u));
    g_texture_span_y = (uint16_t)((uint16_t)g_texture_span_y + 1u);
}

/* 0xfd371, 11 bytes. Set the 0x17bfea pointer to its default. */
void set_pointer_fd371(void)
{
    EF_U32(0x0017bfeau) = 0x0017cf8eu;
}

/* 0xfddd2, 27 bytes. Map 0xfddb3 to 0xfddb7 and 0xfddc5 to 0xfddcc, else keep. */
uint32_t map_address_fddd2(uint32_t address)
{
    if (address == 0xfddb3u)
        return 0xfddb7u;
    if (address == 0xfddc5u)
        return 0xfddccu;
    return address;
}
