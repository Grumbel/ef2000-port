/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xe284c, 106 bytes. EAX text, DX style, EAX width; EDX scratch.
 * EBX/ECX/ESI/EDI/EBP preserved. The sole caller a63d4 adds eight
 * pixels before storing the widget width. Style indexing is unchecked. */
uint32_t text_width_e284c(ef_addr32 text, uint16_t font)
{
    uint32_t total = 0;
    uint32_t code, width, slot, glyph_base;

    if (text == 0u)
        return 0;
    while (EF_U8(text) != 0u) {
        code = EF_U8(text);
        glyph_base = (uint32_t)font << 11;
        slot = (uint32_t)font * 10u;
        width = EF_U8(0x004198d2u + glyph_base + code * 8u);
        if (width != 0u)
            total += width + EF_U8(0x001378dau + slot);
        else if (code == 32u)
            total += EF_U8(0x001378d9u + slot);
        text++;
    }
    return total;
}

/* 0x159a0, 115 bytes. Pixel width of a string: 3 for a space, glyph width + 1 otherwise. */
uint32_t text_width_159a0(ef_addr32 text)
{
    uint32_t width = 0;
    int16_t i;

    for (i = 0; ; i++) {
        uint8_t c = EF_U8(text + (uint32_t)(int32_t)i);
        int32_t glyph;

        if (c == 0)
            break;
        if (c == 0x20) {
            width += 3;
            continue;
        }
        if (c & 0x80u)
            glyph = (int32_t)EF_U32(0x00122b05u + (uint32_t)(c & 0x1fu)) >> 24;
        else
            glyph = (int32_t)EF_U32(0x00122ac5u + (uint32_t)(c & 0x3fu)) >> 24;
        if (glyph != -1)
            width += (uint32_t)EF_U8(0x00122b28u + (uint32_t)glyph) + 1u;
    }
    return width;
}

/* 0xe1df0, 123 bytes. Pixel width of up to len characters of a string for the given font (spaces use the font's space width). */
int32_t text_width_e1df0(ef_addr32 text, int16_t len, uint8_t font)
{
    int32_t width = 0;
    int32_t i = 0;

    if (text == 0)
        return 0;
    while (i < (int32_t)len) {
        uint32_t ch = EF_U8(text);
        uint32_t w;
        if (ch == 0)
            break;
        if (ch == 0x20) {
            w = EF_U8(0x001378d9u + (uint32_t)font * 10u);
        } else {
            w = EF_U8(0x001378dau + (uint32_t)font * 10u)
                + EF_U8(0x004198d2u + ((uint32_t)font << 11) + ch * 8u);
        }
        width += (int32_t)w;
        text++;
        i++;
    }
    return width;
}
