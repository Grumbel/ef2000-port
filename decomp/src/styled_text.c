/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xe26bc, 400 bytes. EAX unused, EDX X, BX Y, ECX text,
 * stack style byte; RET4. ESI/EDI/EBP preserved. Caller a6cdb passes
 * EAX zero and retains its widget pointer across the draw. */
void draw_styled_text_e26bc(uint32_t unused, uint32_t x, uint32_t y,
                           ef_addr32 text, uint32_t style)
{
    uint32_t style_index, mode, slot, glyph_base, code, width, height, source_x, source_y;
    uint32_t advance_width, spacing, span;
    ef_addr32 glyph, bitmap;
    (void)unused;
    style_index = (uint8_t)style;
    mode = EF_U8(0x001378e1u + style_index * 10u);
    x += 4u;
    if (mode < 1u || mode > 3u)
        return;
    while (EF_U8(text) != 0u) {
        /* Recompute per character, as in both original loops. */
        slot = style_index * 10u;
        glyph_base = style_index << 11;
        code = EF_U8(text);
        glyph = 0x004198d0u + glyph_base + code * 8u;
        width = EF_U8(glyph + 2u);
        if (width != 0u) {
            if (mode < 3u) {
                /* The first width load only gates the draw; reload it
                 * after height, matching the original argument loads. */
                span = 256;
                height = EF_U8(glyph + 3u);
                width = EF_U8(glyph + 2u);
                source_y = EF_U8(glyph + 1u);
                source_x = EF_U8(glyph);
            } else {
                span = width;
                height = EF_U8(glyph + 3u);
                source_x = 0;
                source_y = 0;
            }
            bitmap = EF_U32(0x001378ddu + slot);
            guest_blit_clip_ca290(bitmap, 0x0041ec08u, source_x, source_y,
                                  width, height, (uint32_t)(int32_t)(int16_t)x,
                                  (uint32_t)(int32_t)(int16_t)y, span);
            /* Drawing may change the text byte and glyph metrics. */
            code = EF_U8(text);
            advance_width = EF_U8(0x004198d2u + glyph_base + code * 8u);
            spacing = EF_U8(0x001378dau + slot);
            x += advance_width + spacing;
        } else if (code == 32u) {
            x += EF_U8(0x001378d9u + slot);
        }
        text++;
    }
}

/* 0xe17f8, 307 bytes. Rebuild the 0x800-byte entry table at 0x4198c8 for the page in byte 0x15f714: initialise every 8-byte entry from index 2 on with the default bytes 0x84, 0, 0xa, 9 at +0, +1, +2, +3, then walk the descriptor array at 0x15f714 (8 bytes each: page byte, start column, two parameters at +2/+3, string pointer at +4, ended by an empty string) and for each character of every string find the next run of rows that are clear (0xe17b8, first skipping set ones), recording for the character the run start (+0), the run length (+2) and the two parameters (+1, +3) in the entry at 0x4198d0 + page * 0x800 + char * 8. */
void build_glyph_runs_e17f8(void)
{
    uint32_t page = (uint32_t)EF_U8(0x0015f714u) << 11;
    uint32_t e;
    uint32_t k;
    for (e = page + 0x110u; e <= page + 0x800u; e += 8u) {
        EF_U8(e + 0x4198c8u) = 0x84u;
        EF_U8(e + 0x4198cau) = 0xau;
        EF_U8(e + 0x4198cbu) = 9u;
        EF_U8(e + 0x4198c9u) = 0u;
    }
    for (k = 0u;; k++) {
        uint32_t d = k * 8u;
        ef_addr32 str = EF_U32(0x0015f718u + d);
        uint32_t vc;
        uint32_t vd;
        uint32_t col;
        uint32_t start;
        uint32_t base;
        uint32_t ch;
        if (EF_U8(str) == 0u)
            return;
        vc = EF_U8(0x0015f716u + d);
        vd = EF_U8(0x0015f717u + d);
        col = EF_U8(0x0015f715u + d);
        if (EF_U8(str) == 0u)
            continue;
        for (;;) {
            while (rows_clear_e17b8(col, (int32_t)vc, (int32_t)vd) != 0u)
                col++;
            start = col;
            while (rows_clear_e17b8(col, (int32_t)vc, (int32_t)vd) == 0u)
                col++;
            base = (uint32_t)EF_U8(0x0015f714u + d) << 11;
            ch = EF_U8(str);
            EF_U8(base + ch * 8u + 0x4198d0u) = (uint8_t)start;
            EF_U8(base + ch * 8u + 0x4198d2u) = (uint8_t)((uint8_t)col - (uint8_t)start);
            EF_U8(base + ch * 8u + 0x4198d1u) = (uint8_t)vc;
            EF_U8(base + ch * 8u + 0x4198d3u) = (uint8_t)vd;
            ch = EF_U8(str + 1u);
            str++;
            if (ch == 0u)
                break;
        }
    }
}

/* 0xe17b8, 64 bytes. True when a column of 256-byte rows is clear for the given count. */
uint8_t rows_clear_e17b8(uint32_t column, int32_t first_row, int32_t count)
{
    ef_addr32 plane = g_ui_style_bitmap_source;
    int32_t row;
    ef_addr32 cell = (ef_addr32)(first_row << 8) + column;

    for (row = first_row; row < first_row + count; row++) {
        if (EF_U8(cell + plane) != 0)
            return 0;
        cell += 0x100u;
    }
    return 1;
}
