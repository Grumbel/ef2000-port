/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text and glyphs of the fixed-size fonts. */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x15a14, 216 bytes. Draw STR in colour COLOR with the proportional bitmap font at (X, Y): a space advances 3, characters with bit 7 set use the glyph map 0x122b08 (index = c & 0x1f, drawn 2 pixels higher), others the map 0x122ac8 (index = c & 0x3f); an index of -1 draws nothing and does not advance. Each drawn glyph (0xcf7c4 with the bitmap pointer from 0x122b64) advances by its width byte 0x122b28[index] + 1. */
void draw_prop_text_15a14(uint32_t color, int32_t x, int32_t y, uint32_t str)
{
    int16_t px = (int16_t)x;
    int16_t i;
    for (i = 0;; i++) {
        uint32_t c = EF_U8(str + (uint32_t)(int32_t)i);
        int32_t idx;
        if (c == 0u)
            break;
        if (c == 0x20u) {
            px = (int16_t)(px + 3);
            continue;
        }
        if ((c & 0x80u) != 0u) {
            idx = (int8_t)EF_U8(0x00122b08u + (c & 0x1fu));
            if (idx == -1)
                continue;
            draw_mono_glyph_cf7c4(EF_U32(0x00122b64u + (uint32_t)idx * 4u), (uint32_t)((int32_t)(int16_t)y - 2), (uint32_t)(int32_t)px, color & 0xffu);
        } else {
            idx = (int8_t)EF_U8(0x00122ac8u + (c & 0x3fu));
            if (idx == -1)
                continue;
            draw_mono_glyph_cf7c4(EF_U32(0x00122b64u + (uint32_t)idx * 4u), (uint32_t)(int32_t)(int16_t)y, (uint32_t)(int32_t)px, color & 0xffu);
        }
        px = (int16_t)(px + EF_U8(0x00122b28u + (uint32_t)idx) + 1);
    }
}

/* 0x48c90, 201 bytes. Draw the formatted string FMT (cdecl, variadic) at (X, Y) in the colour byte COLOR with the renderer 0xe605c (doubled coordinates when [0x12b369] is 1) or 0x15a14; when the shadow flag 0x127b1a is set a colour 3 copy is drawn one pixel further first. Clears the shadow flag afterwards. */
void draw_shadowed_text_48c90(uint32_t color, int32_t x, int32_t y, ef_addr32 fmt, ...)
{
    char buf[0x78];
    va_list ap;
    uint32_t arg_cursor;
    va_start(ap, fmt);
#ifdef EF_DECOMP_NATIVE
    (void)arg_cursor;
    ef_native_vsprintf(ef_guest_address(buf), fmt, ap);
#else
    arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    format_to_buffer_e3022((uint32_t)(uintptr_t)buf, fmt,
                           (uint32_t)(uintptr_t)&arg_cursor);
#endif
    va_end(ap);
    if (g_tactical_display_mode == 1u) {
        if (g_tactical_text_shadow != 0u)
            draw_clipped_text_e605c(3u, (int16_t)(((int16_t)x) * 2 + 1), (int16_t)(((int16_t)y) * 2 + 1), (uint32_t)(uintptr_t)buf);
        draw_clipped_text_e605c(color & 0xffu, (int16_t)(((int16_t)x) * 2), (int16_t)(((int16_t)y) * 2), (uint32_t)(uintptr_t)buf);
    } else {
        if (g_tactical_text_shadow != 0u)
            draw_prop_text_15a14(3u, (int16_t)(x + 1), (int16_t)(y + 1), (uint32_t)(uintptr_t)buf);
        draw_prop_text_15a14(color & 0xffu, (int16_t)x, (int16_t)y, (uint32_t)(uintptr_t)buf);
    }
    g_tactical_text_shadow = 0u;
}

/* 0xe5cf0, 196 bytes. Draw the 7x7 bitmap glyph GLYPH (7 row bytes at 0x15fab0 + 7 * GLYPH, bit 7 first) at (X, Y) in the colour [0x433eb0], clipped to the rectangle [0x17cf9c..0x17cfa0] x [0x17cfa4..0x17cfa8]. */
void draw_glyph_7x7_e5cf0(int32_t x, int32_t y, int32_t glyph)
{
    uint32_t dst = g_raster_framebuffer + EF_U32(0x00163200u + (uint32_t)y * 4u) + (uint32_t)x;
    uint32_t bits = 0x0015fab0u + (uint32_t)glyph * 7u;
    int32_t end = y + 7;
    int32_t left = g_draw_clip_left;
    for (; y != end; y++) {
        uint32_t row = EF_U8(bits);
        bits++;
        if (y >= g_draw_clip_top && y <= g_draw_clip_bottom) {
            uint8_t mask = 0x80u;
            uint32_t d = dst;
            int32_t cx = x;
            for (; d != dst + 7u; d++, cx++) {
                if (cx >= left && cx <= g_draw_clip_right && (row & mask) != 0u)
                    EF_U8(d) = EF_U8(0x00433eb0u);
                mask >>= 1;
            }
        }
        dst += g_raster_pitch;
    }
}

/* 0xe5db4, 207 bytes. Draw the NUL-terminated string STR at (X, Y) in colour COLOR (stored in 0x433eb0) with 6-pixel cells (glyph = character & 0x3f), clipped against the rectangle 0x17cf9c/a0/a4/a8: glyphs fully inside use 0xe5c30 (only when the text also fits vertically), partially visible ones 0xe5cf0. */
void draw_clipped_text_e5db4(uint32_t color, int32_t x, int32_t y, uint32_t str)
{
    int32_t top = g_draw_clip_top;
    int32_t bottom = g_draw_clip_bottom;
    EF_U8(0x00433eb0u) = (uint8_t)color;
    if (y + 7 < top)
        return;
    if (y > bottom)
        return;
    if (y < top || y + 7 > bottom) {
        while (EF_U8(str) != 0u) {
            if (x + 6 > g_draw_clip_left && x < g_draw_clip_right)
                draw_glyph_7x7_e5cf0(x, y, (int32_t)(EF_U8(str) & 0x3fu));
            x += 6;
            str++;
        }
        return;
    }
    while (EF_U8(str) != 0u) {
        if (x >= g_draw_clip_left && x + 6 < g_draw_clip_right)
            draw_glyph_e5c30((uint32_t)x, (uint32_t)y, EF_U8(str) & 0x3fu);
        else if (x + 6 > g_draw_clip_left && x < g_draw_clip_right)
            draw_glyph_7x7_e5cf0(x, y, (int32_t)(EF_U8(str) & 0x3fu));
        x += 6;
        str++;
    }
}

/* Draw a glyph bitmap: rows of mask bytes starting at tbl, one pixel per set bit (starting at bit first, going down), written as colour to the row start addresses of the screen buffer. */
static void draw_glyph_rows(uint32_t colour, uint32_t x, uint32_t y, uint32_t tbl, uint32_t rows, uint32_t width, uint32_t first_bit)
{
    uint32_t stride = g_raster_pitch;
    uint32_t p = g_raster_framebuffer + EF_U32(0x00163200u + y * 4u) + x;
    uint32_t r;
    uint32_t b;
    for (r = 0u; r < rows; r++) {
        uint8_t mask = EF_U8(tbl++);
        for (b = 0u; b < width; b++) {
            if (mask & (first_bit >> b))
                EF_U8(p + b) = (uint8_t)colour;
        }
        p += stride;
    }
    g_raster_pitch = stride;
}

/* 0xe5e90, 159 bytes. Draw a 7x9 glyph in the colour byte 0x433ec0 at (x = eax, y row = edx): code bit 7 selects the table at 0x15feb0 (index code & 0x1f) otherwise 0x15fc70 (index code & 0x3f), 9 mask bytes per glyph. */
void draw_glyph_7x9_e5e90(uint32_t x, uint32_t y, uint32_t code)
{
    uint8_t colour = EF_U8(0x00433ec0u);
    uint32_t tbl;
    if (code & 0x80u)
        tbl = 0x0015feb0u + (code & 0x1fu) * 9u;
    else
        tbl = 0x0015fc70u + (code & 0x3fu) * 9u;
    draw_glyph_rows(colour, x, y, tbl, 9u, 7u, 0x80u);
    EF_U8(0x00433ec0u) = colour;
}

/* 0xe5f64, 248 bytes. Draw one 7x9 monochrome glyph (CODE bit 7 selects the table 0x15feb0 with index & 0x1f, otherwise 0x15fc70 with index & 0x3f; 9 bytes per glyph, MSB first) at (X, Y) in colour 0x433ec0 into the 8-bit frame buffer, clipped to the rectangle 0x17cf9c/a0/a4/a8 pixel by pixel. */
void draw_glyph_clipped_e5f64(int32_t x, int32_t y, uint32_t code)
{
    int32_t left = g_draw_clip_left;
    uint32_t glyph;
    uint32_t rowptr = 0u;
    int32_t yend = y + 9;
    if ((code & 0x80u) != 0u)
        glyph = 0x0015feb0u + (code & 0x1fu) * 9u;
    else
        glyph = 0x0015fc70u + (code & 0x3fu) * 9u;
    while (y != yend) {
        uint32_t bits = EF_U8(glyph++);
        if (y >= g_draw_clip_top && y <= g_draw_clip_bottom) {
            uint32_t mask = 0x80u;
            int32_t xx = x;
            uint32_t px;
            if (rowptr == 0u)
                rowptr = g_raster_framebuffer + EF_U32(0x00163200u + (uint32_t)y * 4u) + (uint32_t)x;
            for (px = rowptr; px != rowptr + 7u; px++, xx++) {
                if (xx >= left && xx <= g_draw_clip_right && (bits & mask) != 0u)
                    EF_U8(px) = EF_U8(0x00433ec0u);
                mask = (mask & 0xffu) >> 1;
            }
        }
        if (rowptr != 0u)
            rowptr += g_raster_pitch;
        y++;
    }
    g_draw_clip_left = (uint32_t)left;
}

/* 0xe605c, 188 bytes. Draw the NUL-terminated string STR at (X, Y) in colour COLOR (stored in 0x433ec0) with 8-pixel cells, clipped against the rectangle 0x17cf9c/a0/a4/a8. Glyphs fully inside the clip use 0xe5e90 (only when the text also fits vertically), partially visible ones 0xe5f64. */
void draw_clipped_text_e605c(uint32_t color, int32_t x, int32_t y, uint32_t str)
{
    int32_t gy = y - 2;
    int32_t top = g_draw_clip_top;
    int32_t bottom = g_draw_clip_bottom;
    int32_t right_edge;
    EF_U8(0x00433ec0u) = (uint8_t)color;
    if (y + 7 < top)
        return;
    if (gy > bottom)
        return;
    if (gy < top || gy + 9 > bottom) {
        right_edge = x + 6;
        while (EF_U8(str) != 0u) {
            if (right_edge > g_draw_clip_left && x < g_draw_clip_right)
                draw_glyph_clipped_e5f64((uint32_t)x, (uint32_t)gy, EF_U8(str));
            right_edge += 8;
            x += 8;
            str++;
        }
        return;
    }
    right_edge = x + 6;
    while (EF_U8(str) != 0u) {
        if (x >= g_draw_clip_left && right_edge < g_draw_clip_right)
            draw_glyph_7x9_e5e90((uint32_t)x, (uint32_t)gy, EF_U8(str));
        else if (right_edge > g_draw_clip_left && x < g_draw_clip_right)
            draw_glyph_clipped_e5f64((uint32_t)x, (uint32_t)gy, EF_U8(str));
        right_edge += 8;
        x += 8;
        str++;
    }
}

/* 0xeaf80, 136 bytes. Draw a 6x5 glyph (index ecx, 5 mask bytes at 0x160648) in colour al at (x = edx, y row = ebx). */
void draw_glyph_6x5_eaf80(uint32_t colour, uint32_t x, uint32_t y, uint32_t glyph)
{
    draw_glyph_rows(colour, x, y, 0x00160648u + glyph * 5u, 5u, 6u, 0x20u);
}

/* 0xf2960, 138 bytes. Draw a 6x6 glyph (index ecx, 6 mask bytes at 0x16116c) in colour al at (x = edx, y row = ebx). */
void draw_glyph_6x6_f2960(uint32_t colour, uint32_t x, uint32_t y, uint32_t glyph)
{
    draw_glyph_rows(colour, x, y, 0x0016116cu + glyph * 6u, 6u, 6u, 0x80u);
}

/* 0xe3040, 160 bytes. Draw a 8x6 glyph, each set bit writes the colour byte. */
void draw_glyph_e3040(uint32_t color, uint32_t x, uint32_t y, uint32_t glyph)
{
    uint32_t stride = g_raster_pitch;
    ef_addr32 dest = g_raster_framebuffer + EF_U32(0x00163200u + y * 4u) + x;
    ef_addr32 bits = 0x0015f770u + glyph * 6u;
    int32_t row;

    for (row = 0; row < 6; row++) {
        uint32_t mask = EF_U8(bits);
        int32_t bit;

        bits++;
        for (bit = 0; bit < 8; bit++) {
            if (mask & (0x80u >> bit))
                EF_U8(dest + (uint32_t)bit) = (uint8_t)color;
        }
        dest += stride;
    }
    g_raster_pitch = stride;
}

/* 0xe30e0, 61 bytes. Draw a string with 9-pixel glyph spacing. */
void draw_text_e30e0(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text)
{
    if (EF_U8(text) == 0)
        return;
    do {
        uint32_t glyph = EF_U8(text) & 0x3fu;

        text++;
        draw_glyph_e3040(color, x, y, glyph);
        x += 9u;
    } while (EF_U8(text) != 0);
}

/* 0xeb008, 61 bytes. Draw a NUL-terminated string glyph by glyph (6 pixels apart, 6-bit codes). */
void draw_glyph_string_eb008(uint32_t ctx, uint32_t x, uint32_t y, ef_addr32 text)
{
    while (EF_U8(text) != 0) {
        guest_fn_eaf80_x(ctx, x, y, (uint32_t)(EF_U8(text) & 0x3fu));
        text++;
        x += 6;
    }
}

/* 0xf261c, 61 bytes. Draw a string with 4-pixel glyph spacing. */
void draw_text_f261c(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text)
{
    if (EF_U8(text) == 0)
        return;
    do {
        uint32_t glyph = EF_U8(text) & 0x3fu;

        text++;
        draw_glyph_f25b0((uint8_t)color, x, y, glyph);
        x += 4u;
    } while (EF_U8(text) != 0);
}

/* 0xf29ec, 57 bytes. Draw a string with 6-pixel spacing, glyphs offset from the blank. */
void draw_text_f29ec(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text)
{
    if (EF_U8(text) == 0)
        return;
    do {
        uint32_t glyph = (uint32_t)EF_U8(text) - 0x20u;

        text++;
        draw_glyph_6x6_f2960(color, x, y, glyph);
        x += 6u;
    } while (EF_U8(text) != 0);
}
