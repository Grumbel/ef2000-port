/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Sprite and block copies to the screen. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x440f4, 262 bytes. Draw a sprite from the table selected by SEL (EAX low byte; EDX, EBX, ECX, then the two stack arguments S0, S1, ret 8; the implicit ESI input is the last parameter and is used unchanged for SEL > 5): the sprite address is word x + word y * 640 + the frame base dword 0x126570, where x/y are the words at BASE and BASE + 2 with BASE = 0x134565, 0x134553, 0x134541, 0x13454a, 0x13456e, 0x13455c for SEL 0..5. Calls 0xca620 with the address, the sign-extended EDX, EBX, ECX and the low words of S0 (signed) and S1. */
void draw_table_sprite_440f4(uint32_t sel, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t esi_in, uint32_t s0, uint32_t s1)
{
    static const uint32_t base[6] = { 0x00134565u, 0x00134553u, 0x00134541u, 0x0013454au, 0x0013456eu, 0x0013455cu };
    uint32_t frame = g_map_sprite_sheet;
    uint32_t addr = esi_in;
    if ((sel & 0xffu) <= 5u) {
        uint32_t b = base[sel & 0xffu];
        int32_t x = (int16_t)EF_U16(b), y = (int16_t)EF_U16(b + 2u);
        addr = (uint32_t)(x + y * 5 * 128) + frame;
    }
    g_map_sprite_sheet = frame;
    guest_fn_ca620((int32_t)addr, (int32_t)(int16_t)edx, (int32_t)(int16_t)ebx, (uint32_t)(int32_t)(int16_t)ecx,
                   (uint32_t)(int32_t)(int16_t)s0, s1 & 0xffffu);
}

/* 0xcd82c, 105 bytes. Masked blit from a 256-byte-wide source bitmap to the screen (colour 0 is transparent). Stack-only (ret 0x1c): Y, X (destination, signed words), HEIGHT, WIDTH (words), SRC_Y, SRC_X (signed words) and the SRC bitmap base. The destination row comes from the row table 0x163200 plus frame base 0x15b754, rows advance by the stride dword 0x1631f4. ORIGINAL BUG: a zero WIDTH or HEIGHT loops 2^32 times (do-while on the counters). */
void blit_masked_cd82c(uint32_t y, uint32_t x, uint32_t height, uint32_t width,
                       uint32_t src_y, uint32_t src_x, uint32_t src)
{
    uint32_t s = src + (uint32_t)((int32_t)(int16_t)src_y << 8) + (uint32_t)(int32_t)(int16_t)src_x;
    uint32_t d = EF_U32(0x00163200u + (uint32_t)(int32_t)(int16_t)y * 4u) + g_raster_framebuffer +
                 (uint32_t)(int32_t)(int16_t)x;
    uint32_t stride = g_raster_pitch;
    uint32_t rows = height & 0xffffu;
    do {
        uint32_t i = 0u;
        uint32_t cols = width & 0xffffu;
        do {
            uint8_t c = EF_U8(s + i);
            if (c != 0u)
                EF_U8(d + i) = c;
            i++;
            cols--;
        } while (cols != 0u);
        d += stride;
        s += 0x100u;
        rows--;
    } while (rows != 0u);
}

/* 0xcd957, 79 bytes. Copy a SRC block of ROWS rows of WIDTH bytes to the frame buffer at (X, Y) (signed words), skipping zero (transparent) source bytes; SKIP is added to the source pointer after each row (ret 24). */
void blit_transparent_cd957(uint32_t skip, uint32_t rows, uint32_t width, int32_t y, int32_t x, ef_addr32 src)
{
    uint32_t pitch = g_raster_pitch;
    uint32_t dst = EF_U32(0x00163200u + (uint32_t)(int32_t)(int16_t)y * 4u) + g_raster_framebuffer +
                 (uint32_t)(int32_t)(int16_t)x;
    rows &= 0xffffu;
    width &= 0xffffu;
    do {
        uint32_t n = width;
        uint32_t d = dst;
        do {
            uint8_t c = EF_U8(src);
            if (c != 0u)
                EF_U8(d) = c;
            src++;
            d++;
            n--;
        } while (n != 0u);
        dst += pitch;
        src += skip;
        rows--;
    } while (rows != 0u);
}

/* 0xcdd18, 230 bytes. Plot a four-plane sprite (width 0x4201a0, height 0x4201a4) read from SRC into the frame buffer at DST: pass P (0..3) writes the column P + 4 * i of every row whose index lies in [YMIN, YMAX] when that column lies in [XMIN, XMAX], skipping zero source bytes; the source keeps advancing from pass to pass. Registers EAX/EDX/EBX/ECX plus two stack words (ret 8). */
void draw_planar_sprite_cdd18(uint32_t dst, uint32_t src, uint32_t xmin, uint32_t xmax, uint32_t ymin, uint32_t ymax)
{
    int32_t pass;
    for (pass = 0; pass < 4; pass++) {
        uint32_t row_ptr = dst + (uint32_t)pass;
        int32_t row;
        int32_t height = (int32_t)g_planar_sprite_height;
        if (height <= 0)
            continue;
        for (row = 0; row < height; row++) {
            if (!((int32_t)(int16_t)ymin > row || (int32_t)(int16_t)ymax < row)) {
                int32_t width = (int32_t)g_planar_sprite_width;
                int32_t i;
                int32_t x = pass;
                for (i = 0; i < width; i++, x += 4) {
                    uint8_t c = EF_U8(src + (uint32_t)i);
                    if (c != 0u && x >= (int32_t)(int16_t)xmin && x <= (int32_t)(int16_t)xmax)
                        EF_U8(row_ptr + (uint32_t)i * 4u) = c;
                }
            }
            src += g_planar_sprite_width;
            row_ptr += g_raster_pitch;
            height = (int32_t)g_planar_sprite_height;
        }
    }
}

/* 0xcde00, 327 bytes. Draw sprite number IDX from the sprite table TABLE (byte count, then word offsets from the table) centred at (X, Y): the sprite header holds half-width byte and height byte; reject it when entirely outside the clip rectangle (dwords 0x17cf9c/a0/a4/a8 = xmin/xmax/ymin/ymax), compute the destination (row table 0x163200 or negative rows by stride 0x1631f4 on frame base 0x15b754), and either blit it whole (0xcdc90, sprite width/4 and height in 0x4201a0/a4) when it is fully inside, or call the clipping blitter 0xcdd18 with the clip bounds relative to the sprite. Stack-only (ret 0x10): Y, X, IDX, TABLE. */
void draw_table_sprite_cde00(uint32_t y, uint32_t x, uint32_t idx, uint32_t table)
{
    uint32_t src, dst, w, h;
    int32_t sx = (int32_t)x, sy = (int32_t)y;
    uint16_t rx0, rx1, ry0, ry1;
    if (idx >= EF_U8(table))
        return;
    src = table + EF_U16(table + idx * 2u + 1u);
    w = EF_U8(src) * 2u;
    h = EF_U8(src + 1u);
    sx -= (int32_t)(w >> 1);
    sy -= (int32_t)(h >> 1);
    src += 2u;
    if (sx + (int32_t)w < g_draw_clip_left)
        return;
    if (sy + (int32_t)h < g_draw_clip_top)
        return;
    if (sx > g_draw_clip_right)
        return;
    if (sy > g_draw_clip_bottom)
        return;
    rx0 = (uint16_t)(EF_U16(0x0017cf9cu) - (uint32_t)sx);
    rx1 = (uint16_t)(EF_U16(0x0017cfa0u) - (uint32_t)sx);
    ry0 = (uint16_t)(EF_U16(0x0017cfa4u) - (uint32_t)sy);
    ry1 = (uint16_t)(EF_U16(0x0017cfa8u) - (uint32_t)sy);
    if (sy >= 0)
        dst = EF_U32(0x00163200u + (uint32_t)sy * 4u);
    else
        dst = (uint32_t)sy * g_raster_pitch;
    dst += g_raster_framebuffer + (uint32_t)sx;
    g_planar_sprite_width = (uint32_t)((int32_t)w >> 2);
    g_planar_sprite_height = h;
    if ((int16_t)rx0 < 0 && (int16_t)rx1 > (int32_t)w && (int16_t)ry0 < 0 && (int16_t)ry1 > (int32_t)h) {
        interleave_planes_cdc90(dst, src);
    } else {
        draw_planar_sprite_cdd18(dst, src, (uint32_t)(int32_t)(int16_t)rx0, (uint32_t)(int32_t)(int16_t)rx1,
                                 (uint32_t)(int32_t)(int16_t)ry0, (uint32_t)(int32_t)(int16_t)ry1);
    }
}

/* 0xeb174, 123 bytes. Copy COUNT rows through 0xe9a24: the destination starts at base 0x15b754 + row-offset table 0x163200[Y] + X and advances by the pitch 0x1631f4; the source starts at X0 + row*pitch + base and advances by the row step (cdecl, eight stack arguments). */
void copy_rows_eb174(uint32_t x, uint32_t y, uint32_t len, uint32_t count,
                     uint32_t step, uint32_t x0, uint32_t rows, uint32_t base)
{
    uint32_t dst;
    uint32_t src;
    dst = g_raster_framebuffer + EF_U32(0x00163200u + (y & 0xffffu) * 4u) + (x & 0xffffu);
    src = (x0 & 0xffffu) + (step & 0xffffu) * (rows & 0xffffu) + base;
    if ((uint16_t)count == 0u)
        return;
    do {
        copy_blocks_e9a24(len & 0xffffu, src, dst);
        dst += g_raster_pitch;
        src += step & 0xffffu;
        count--;
    } while ((uint16_t)count != 0u);
}

/* 0x110a08, 296 bytes. Decode a column-compressed sprite from SRC (EAX, word stream) into DST (EDX) with row stride STRIDE (BX, signed): the first word is the column count; each column starts with words whose top two bits are set (skip |w| rows), then a span count n (a negative word w means n is the next word and a trailing byte w is stored after the spans); each span is a byte skip, a signed word count c, then c literal words (c > 0) or one word repeated -c times (c < 0). Columns advance by STRIDE from where their data started. */
void decode_column_sprite_110a08(ef_addr32 src, ef_addr32 dst, uint32_t stride)
{
    int32_t st = (int16_t)stride;
    int16_t ncols = (int16_t)EF_U16(src);
    int16_t col;
    src += 2u;
    for (col = 0; col < ncols; col++) {
        uint16_t w = EF_U16(src);
        int16_t n;
        int16_t j;
        ef_addr32 start;
        src += 2u;
        while ((w & 0xc000u) == 0xc000u) {
            dst -= (uint32_t)((int32_t)(int16_t)w * st);
            w = EF_U16(src);
            src += 2u;
        }
        start = dst;
        n = (int16_t)w;
        if (n < 0) {
            n = (int16_t)EF_U16(src);
            src += 2u;
        }
        for (j = 0; n > 0 && j < n; j++) {
            int8_t c;
            int16_t b;
            dst += EF_U8(src);
            src++;
            c = (int8_t)EF_U8(src);
            src++;
            if (c > 0) {
                for (b = 0; b < (int16_t)c; b++) {
                    EF_U16(dst) = EF_U16(src);
                    dst += 2u;
                    src += 2u;
                }
            }
            if (c < 0) {
                uint16_t v = EF_U16(src);
                src += 2u;
                for (b = 0; b < (int16_t)-c; b++) {
                    EF_U16(dst) = v;
                    dst += 2u;
                }
            }
        }
        if ((int16_t)w < 0)
            EF_U8(dst) = (uint8_t)w;
        dst = (uint32_t)st + start;
    }
}
