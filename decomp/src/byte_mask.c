/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#include <stddef.h>

typedef struct {
    int16_t width;
    uint16_t height;
    ef_addr32 bits;
} ef_byte_mask;

typedef struct {
    uint8_t reserved[12];
    int16_t baseline;
} ef_mask_font;

typedef char ef_byte_mask_height_offset[(offsetof(ef_byte_mask, height) == 2) ? 1 : -1];
typedef char ef_byte_mask_bits_offset[(offsetof(ef_byte_mask, bits) == 4) ? 1 : -1];
typedef char ef_mask_font_baseline_offset[(offsetof(ef_mask_font, baseline) == 12) ? 1 : -1];

/* 0x11dab0, 2159 bytes. The original dispatches on the entire source
 * byte. Each target writes the same colour at the set bits, from bit
 * zero at the right edge to bit seven at the left edge. */
ef_addr32 draw_byte_mask_11dab0(ef_addr32 bitmap)
{
    const ef_byte_mask *mask = ef_guest_memory_ptr(bitmap);
    const ef_mask_font *font = ef_guest_memory_ptr(g_byte_mask_font);
    int32_t row = g_byte_mask_y - font->baseline;
    ef_addr32 pixel = g_raster_framebuffer + g_raster_row_offsets[row] +
                      g_byte_mask_x;
    int32_t row_bytes = (mask->width + 7) >> 3;
    int16_t row_skip = (int16_t)(g_small_glyph_stride - row_bytes * 8);
    uint8_t colour = g_byte_mask_colour;
    ef_addr32 source = mask->bits;
    uint16_t rows = mask->height;

    if (!source)
        return pixel;

    while (rows--) {
        uint16_t bytes = (uint16_t)row_bytes;

        while (bytes--) {
            uint8_t bits = EF_U8(source++);
            int bit;

            for (bit = 7; bits; --bit, bits >>= 1) {
                if (bits & 1)
                    EF_U8(pixel + bit) = colour;
            }
            pixel += 8;
        }
        pixel += row_skip;
    }
    return pixel;
}
