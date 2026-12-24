/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/text_font.h"
#include "ef_globals.h"

#define TEXT_CLIP_RECT     0x0041ec08u
#define SHEET_STRIDE       0x100u
#define FONT_FORMAT_PACKED 3u

static ef_addr32 font_record(uint32_t font)
{
    return EF_TEXT_FONT_TABLE + font * sizeof(ef_text_font);
}

static ef_addr32 glyph_record(uint32_t font, uint32_t ch)
{
    return EF_TEXT_GLYPH_TABLE + (font * EF_TEXT_GLYPHS_PER_FONT + ch) * sizeof(ef_text_glyph);
}

/* Width of a glyph plus the font spacing, or the space advance for a
 * blank space; other empty glyphs do not advance. */
static uint32_t glyph_advance(uint32_t font, uint32_t ch)
{
    uint32_t width = EF_U8(glyph_record(font, ch) + offsetof(ef_text_glyph, width));

    if (width != 0u)
        return width + EF_U8(font_record(font) + offsetof(ef_text_font, glyph_spacing));
    if (ch == 0x20u)
        return EF_U8(font_record(font) + offsetof(ef_text_font, space_advance));
    return 0u;
}

/* 0xe2374, 493 bytes. EAX view, EDX text node (x, y words, length byte
 * +4, text pointer +6). Draw the node's text clipped to 0x41ec08 with the
 * view's font ((+0xcb >> 1) & 15). The position is relative to the
 * view's origin (+0x41/+0x43 plus the size +0x71/+0x73 minus the scroll
 * +0x69/+0x6b), in 16-bit arithmetic. Sheet fonts (format 1 and 2) copy
 * each glyph cell from the 256-pixel-wide sheet; packed fonts (3) copy
 * the glyph from its own offset with its width as the stride. Other
 * formats draw nothing. EDX is clobbered. Caller 0xe2564. */
void draw_window_text_line(ef_addr32 window, ef_addr32 node)
{
    uint32_t font = (EF_WINDOW(window)->text_font >> 1) & 0x0fu;
    int16_t x = (int16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x - (uint16_t)EF_WINDOW(window)->scroll_x + (uint16_t)EF_TEXT_LINE(node)->x);
    int16_t y = (int16_t)((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - (uint16_t)EF_WINDOW(window)->scroll_y + (uint16_t)EF_TEXT_LINE(node)->y);
    uint8_t count = (uint8_t)EF_TEXT_LINE(node)->length;
    ef_addr32 text = EF_TEXT_LINE(node)->text;
    ef_addr32 font_bitmap;
    uint8_t format;
    int packed;

    if (count == 0u)
        return;
    format = EF_U8(font_record(font) + offsetof(ef_text_font, format));
    if (format < 1u || format > FONT_FORMAT_PACKED)
        return;
    packed = format == FONT_FORMAT_PACKED;

    for (; count != 0u; --count, ++text) {
        uint32_t ch = EF_U8(text);
        ef_addr32 glyph = glyph_record(font, ch);
        uint32_t width = EF_U8(glyph + offsetof(ef_text_glyph, width));
        uint32_t height = EF_U8(glyph + offsetof(ef_text_glyph, height));

        if (width != 0u) {
            font_bitmap = EF_U32(font_record(font) + offsetof(ef_text_font, bitmap));
            if (packed)
                blit_bitmap_clipped_ca290(font_bitmap + EF_U32(glyph + offsetof(ef_text_glyph, offset)),
                                          TEXT_CLIP_RECT, 0u, 0u, width, height,
                                          (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, width);
            else
                blit_bitmap_clipped_ca290(font_bitmap, TEXT_CLIP_RECT,
                                          EF_U8(glyph + offsetof(ef_text_glyph, sheet_x)),
                                          EF_U8(glyph + offsetof(ef_text_glyph, sheet_y)),
                                          width, height,
                                          (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, SHEET_STRIDE);
        }
        /* The advance re-reads the glyph after the blit, as the original does. */
        x = (int16_t)(x + (int16_t)glyph_advance(font, EF_U8(text)));
    }
}

/* 0xe2564, 186 bytes. Walk the node list at obj+0xc7 (next at +0xa) and call 0xe2374 for every node whose position, widened by a per-kind margin from 0x1378d8, overlaps the window starting at 0x41ec0a/0x41ec0e; stops at the first node beyond the object's extent. */
void draw_window_text(ef_addr32 window)
{
    uint32_t node = EF_WINDOW(window)->text_lines;
    uint32_t kind = (uint8_t)((uint8_t)(EF_WINDOW(window)->text_font << 3) >> 4);
    while (node != 0u && EF_TEXT_LINE(node)->length != 0u) {
        int32_t x = EF_TEXT_LINE(node)->y;
        int32_t margin = EF_U8(0x001378d8u + kind * 10u) + x;
        int32_t base = EF_WINDOW(window)->scroll_y;
        if (margin > base) {
            int32_t ext = EF_WINDOW(window)->view_height + base;
            int32_t lo, sz, lim;
            if (x > ext)
                break;
            lo = EF_WINDOW(window)->y;
            sz = EF_WINDOW(window)->view_y;
            lim = g_element_clip_y;
            if (sz + (margin + lo) - base > lim) {
                if (x + lo + sz - base < g_element_clip_h + lim)
                    draw_window_text_line(window, node);
            }
        }
        node = EF_TEXT_LINE(node)->next;
    }
}
