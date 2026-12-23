/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text in the proportional fonts. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xdcc98, 61 bytes. Look up a 6-bit code in the table at 0x15e1be and dispatch it to cf7c4; returns the entry's count + 1. */
uint8_t dispatch_code_table_a_dcc98(uint8_t code, int16_t dx_val, int16_t bx_val, int16_t cx_val)
{
    int8_t idx = (int8_t)EF_U8(0x0015e1beu + (uint32_t)(code & 0x3fu));

    if (idx == -1)
        return 0;
    draw_mono_glyph_cf7c4(EF_U32(0x0015e350u + (uint32_t)(int32_t)idx * 4u), (uint32_t)(int32_t)bx_val, (uint32_t)(int32_t)dx_val, (uint32_t)(int32_t)cx_val);
    return (uint8_t)(EF_U8(0x0015e1feu + (uint32_t)(int32_t)idx) + 1u);
}

/* 0xdccd8, 98 bytes. Draw a string in the 4-pixel-blank font, advancing by each glyph width. */
void draw_text_4_dccd8(uint8_t color, int32_t x, uint16_t y, ef_addr32 text)
{
    int16_t i;

    for (i = 0;; i++) {
        uint32_t c = EF_U8(text + (uint32_t)(int32_t)i);
        uint32_t glyph;
        uint32_t advance;

        if (c == 0)
            return;
        if (c == 0x20u || c == 0x09u) {
            x += 4;
            continue;
        }
        glyph = (uint32_t)to_upper_ascii((int32_t)c) & 0xffu;
        advance = dispatch_code_table_a_dcc98(glyph, (int16_t)x, (int16_t)y, color);
        x += (int32_t)advance;
    }
}

/* 0xdced0, 88 bytes. Pixel width of a string in the font with 4-pixel blanks. */
uint32_t text_width_4_dced0(ef_addr32 text)
{
    uint32_t width = 0;
    int16_t i = 0;

    for (;;) {
        uint32_t c = EF_U8(text + (uint32_t)(int32_t)i);
        uint32_t glyph;

        if (c == 0)
            return width;
        i++;
        c &= 0x3fu;
        if (c == 0x20u || c == 0x09u) {
            width += 4u;
            continue;
        }
        glyph = EF_U8(0x0015e1beu + c);
        if (glyph == 0xffu)
            continue;
        width += (uint32_t)EF_U8(0x0015e1feu + glyph) + 1u;
    }
}

/* 0xdcf28, 135 bytes. Draw the glyph for a character code (0xa5 maps to 0x4e, codes above 0x7f use the extended tables) through cf7c4; returns its advance (width + 2) or 0 when the code has no glyph. */
uint8_t draw_glyph_dcf28(uint8_t code, int16_t dx_val, int16_t bx_val, int16_t cx_val)
{
    if (code == 0xa5)
        code = 0x4e;
    if (code > 0x7f) {
        uint32_t idx = (uint8_t)(code - 0x80);
        uint8_t width = 0;

        if (EF_U8(0x0015ec0cu + idx) != 0) {
            draw_mono_glyph_cf7c4(EF_U32(0x0015ea84u + idx * 4u), (uint32_t)(int32_t)bx_val, (uint32_t)(int32_t)dx_val, (uint32_t)(int32_t)cx_val);
            width = EF_U8(0x0015ec0cu + idx);
        }
        return (uint8_t)(width + 2u);
    } else {
        int8_t idx = (int8_t)EF_U8(0x0015e1beu + (uint32_t)(code & 0x3fu));

        if (idx == -1)
            return 0;
        draw_mono_glyph_cf7c4(EF_U32(0x0015e41cu + (uint32_t)(int32_t)idx * 4u), (uint32_t)(int32_t)bx_val, (uint32_t)(int32_t)dx_val, (uint32_t)(int32_t)cx_val);
        return (uint8_t)(EF_U8(0x0015e231u + (uint32_t)(int32_t)idx) + 2u);
    }
}

/* 0xdd10c, 87 bytes. Pixel width of a string in the font with 5-pixel blanks. */
uint32_t text_width_5_dd10c(ef_addr32 text)
{
    uint32_t width = 0;
    int16_t i = 0;

    for (;;) {
        uint32_t c = EF_U8(text + (uint32_t)(int32_t)i);
        uint32_t glyph;

        if (c == 0)
            return width;
        i++;
        c &= 0x3fu;
        if (c == 0x20u || c == 0x09u) {
            width += 5u;
            continue;
        }
        glyph = EF_U8(0x0015e1beu + c);
        if (glyph == 0xffu)
            continue;
        width += (uint32_t)EF_U8(0x0015e264u + glyph) + 1u;
    }
}

/* 0xdd164, 74 bytes. Same lookup as dcc98 with code 0xa5 remapped to 0x4e and the second table set. */
uint8_t dispatch_code_table_b_dd164(uint8_t code, int16_t dx_val, int16_t bx_val, int16_t cx_val)
{
    int8_t idx;

    if (code == 0xa5)
        code = 0x4e;
    idx = (int8_t)EF_U8(0x0015e1beu + (uint32_t)(code & 0x3fu));
    if (idx == -1)
        return 0;
    draw_mono_glyph_cf7c4(EF_U32(0x0015e5b4u + (uint32_t)(int32_t)idx * 4u), (uint32_t)(int32_t)bx_val, (uint32_t)(int32_t)dx_val, (uint32_t)(int32_t)cx_val);
    return (uint8_t)(EF_U8(0x0015e264u + (uint32_t)(int32_t)idx) + 1u);
}

/* 0xdd1b0, 95 bytes. Draw a string in the 5-pixel-blank font, advancing by each glyph width. */
void draw_text_5_dd1b0(uint8_t color, int32_t x, uint16_t y, ef_addr32 text)
{
    int16_t i;

    for (i = 0;; i++) {
        uint32_t c = EF_U8(text + (uint32_t)(int32_t)i);
        uint32_t glyph;
        uint32_t advance;

        if (c == 0)
            return;
        if (c == 0x20u || c == 0x09u) {
            x += 5;
            continue;
        }
        glyph = (uint32_t)to_upper_ascii((int32_t)c) & 0xffu;
        advance = dispatch_code_table_b_dd164(glyph, (int16_t)x, (int16_t)y, color);
        x += (int32_t)advance;
    }
}

/* 0xdd210, 89 bytes. Pixel width of a string in the font with 6-pixel blanks and 2-pixel gaps. */
uint32_t text_width_6_dd210(ef_addr32 text)
{
    uint32_t width = 0;
    int16_t i = 0;

    for (;;) {
        uint32_t c = EF_U8(text + (uint32_t)(int32_t)i);
        uint32_t glyph;

        if (c == 0)
            return width;
        i++;
        c &= 0x3fu;
        if (c == 0x20u || c == 0x09u) {
            width += 6u;
            continue;
        }
        glyph = EF_U8(0x0015e1beu + c);
        if (glyph == 0xffu)
            continue;
        width += (uint32_t)EF_U8(0x0015e231u + glyph) + 2u;
    }
}

/* Shared body of the three table-driven width functions: blank width, table, gap, final trim. */
static uint32_t measure_text_table(ef_addr32 text, uint32_t blank, ef_addr32 table, uint32_t gap, uint32_t trim)
{
    uint32_t width = 0;
    int16_t i;

    for (i = 0;; i++) {
        uint8_t c = EF_U8(text + (uint32_t)(int32_t)i);
        int32_t glyph;
        uint32_t w;

        if (c == 0)
            return width - trim;
        if (c == 0xa5u)
            c = 0x4e;
        if (c == 0x20u || c == 0x09u) {
            width += blank;
            continue;
        }
        glyph = (int8_t)EF_U8(0x0015e1beu + (c & 0x3fu));
        /* ORIGINAL BUG: a missing glyph (-1) leaves the high word set in the width. */
        w = ((uint32_t)glyph & 0xffff0000u) | EF_U8(table + (uint32_t)glyph);
        width += w + gap;
    }
}

/* 0xdd460, 100 bytes. Width of a string in the 17-pixel-blank font minus the trailing gap. */
uint32_t text_width_17_dd460(ef_addr32 text)
{
    return measure_text_table(text, 0x11u, 0x0015e27eu, 2u, 2u);
}

/* 0xdd55c, 94 bytes. Width of a string in the 5-pixel-blank font minus the trailing gap. */
uint32_t text_width_5_dd55c(ef_addr32 text)
{
    return measure_text_table(text, 5u, 0x0015e2a2u, 1u, 1u);
}

/* 0xdd650, 78 bytes. Pixel width of a string; blanks are tested before masking. */
uint32_t text_width_raw_dd650(ef_addr32 text)
{
    uint32_t width = 0;
    int16_t i = 0;

    for (;;) {
        uint32_t c = EF_U8(text + (uint32_t)(int32_t)i);

        /* The terminator exits through dd5b4's epilogue, which drops the last glyph's gap. */
        if (c == 0)
            return width - 1u;
        if (c == 0x20u || c == 0x09u) {
            width += 5u;
        } else {
            int32_t glyph = (int8_t)EF_U8(0x0015e1beu + (c & 0x3fu));
            uint32_t w = (uint32_t)glyph & 0xffff0000u;

            /* ORIGINAL BUG: a missing glyph (-1) leaves the high word set in the width. */
            w |= EF_U8(0x0015e2c6u + (uint32_t)glyph);
            width += w + 1u;
        }
        i++;
    }
}

/* 0xdd728, 94 bytes. Width of a string in the 6-pixel-blank font minus the trailing gap. */
uint32_t text_width_6_dd728(ef_addr32 text)
{
    return measure_text_table(text, 6u, 0x0015e2eau, 2u, 2u);
}
