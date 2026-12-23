/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Plane interleave and file loading. */

/* 0xcdc90, 134 bytes. Interleave four planes of rows x width bytes from a packed source into every fourth byte of the destination (non-zero source bytes only), stepping destination rows by the stride at 0x1631f4. */
void interleave_planes_cdc90(ef_addr32 dst, ef_addr32 src)
{
    uint32_t width = g_planar_sprite_width;
    uint32_t plane, row, x;
    for (plane = 0; (int32_t)plane < 4; plane++) {
        uint32_t line = dst + plane;
        for (row = 0; (int32_t)row < (int32_t)g_planar_sprite_height; row++) {
            uint32_t d = line;
            for (x = 0; (int32_t)x < (int32_t)width; x++) {
                uint8_t c = EF_U8(src + x);
                if (c != 0u)
                    EF_U8(d) = c;
                d += 4u;
            }
            src += width;
            line += g_raster_pitch;
        }
    }
    g_planar_sprite_width = width;
}

/* 0xe94ec, 134 bytes. Load a text file through the size/read handlers at 0x132ab4/0x132ab8 into a new buffer at 0x1600a0, trimming a trailing ^Z; returns 0 ok, 1 empty, 2 out of memory. */
uint8_t load_text_file_e94ec(ef_addr32 name, uint32_t flag)
{
    uint32_t n, buf, end, last;
    g_cfg_file_name = name;
    g_cfg_current_language = (uint8_t)flag;
    if (g_text_parser_mode == 1u)
        guest_callptr1_x(g_gui_error_hook, 0x0019135cu);
    n = guest_callptr_eax_ret_x(g_resource_size_hook, name);
    if ((uint16_t)n == 0u)
        return 1u;
    /* The size is a word: 0xffff wraps to an empty count. */
    n = (uint16_t)(n + 1u);
    buf = arena_alloc_e2a94(n + 0x20u);
    EF_U32(0x001600a0u) = buf;
    if (buf == 0u)
        return 2u;
    guest_callptr_eaxedx_x(g_resource_load_hook, name, buf);
    end = EF_U32(0x001600a0u) + n;
    last = EF_U8(end - 2u);
    EF_U8(end - 1u) = 0u;
    if (last == 0x1au)
        EF_U8(end - 2u) = 0u;
    g_text_parser_mode = 1u;
    return 0u;
}

/* 0xdbf3c, 186 bytes. Load two companion files named from part b: the first into dest (complaining when missing), then, if the second exists, into dest2 + 4 with a presence flag stored at dest2. */
void load_companion_files_dbf3c(ef_addr32 dest, ef_addr32 part_b, ef_addr32 dest2)
{
    uint8_t name1[0x98], name2[0x64], msg[0x98];
    ef_addr32 n1 = (uint32_t)(uintptr_t)name1;
    ef_addr32 n2 = (uint32_t)(uintptr_t)name2;
    build_path_with_name_e7cec(0x00190064u, part_b, 0x001900a4u, n1);
    build_path_with_name_e7cec(0x001904a8u, part_b, 0x001904a4u, n2);
    if (guest_callptr_eax_ret_x(g_resource_size_hook, n1) == 0u) {
        guest_sprintf_a4342((uint32_t)(uintptr_t)msg, 0x001904b0u, n1);
        guest_callptr1_x(g_gui_error_hook, (uint32_t)(uintptr_t)msg);
    }
    guest_callptr_eaxedx_x(g_resource_load_hook, n1, dest);
    if (guest_callptr_eax_ret_x(g_resource_size_hook, n2) == 0u) {
        EF_U32(dest2) = 0u;
    } else {
        guest_callptr_eaxedx_x(g_resource_load_hook, n2, dest2 + 4u);
        EF_U32(dest2) = 1u;
    }
}

/* 0x11092c, 217 bytes. Decode run-length sprite data from src up to end into the byte image at dst with the given row stride. Each block holds a start row (word), a row count (word), a lines-per-row byte, then per line a skip byte and a signed run: positive copies that many literal bytes, negative repeats the next byte. */
void decode_rle_image_11092c(ef_addr32 src, ef_addr32 dst, uint32_t stride, ef_addr32 end)
{
    int32_t pitch = (int16_t)stride;
    do {
        int16_t start = (int16_t)EF_U16(src);
        int16_t rows = (int16_t)EF_U16(src + 2u);
        uint8_t lines;
        int16_t row, j;
        src += 4u;
        dst += (uint32_t)(pitch * start);
        for (row = 0; row < rows; ) {
            uint32_t base = dst;
            lines = EF_U8(src);
            src++;
            for (j = 0; (uint16_t)lines > (uint16_t)j; j++) {
                int8_t run;
                int16_t k;
                dst += EF_U8(src);
                run = (int8_t)EF_U8(src + 1u);
                src += 2u;
                if (run > 0) {
                    for (k = 0; k < run; k++)
                        EF_U8(dst++) = EF_U8(src++);
                }
                if (run < 0) {
                    uint8_t fill = EF_U8(src);
                    src++;
                    for (k = 0; (int32_t)k < -(int32_t)run; k++)
                        EF_U8(dst++) = fill;
                }
                if (src >= end)
                    return;
            }
            dst = (uint32_t)((int32_t)base + pitch);
            row++;
            /* the outer test below re-reads the row counter as a 16-bit signed value */
        }
    } while (src < end);
}

/* 0xe9574, 70 bytes. Release the buffer at 0x1600a0 once and mark it released. */
void release_buffer_e9574(void)
{
    if (g_text_parser_mode == 0)
        ui_report_missing_record(0x0019139cu);
    if (g_text_parser_mode == 2)
        ui_report_missing_record(0x001913d4u);
    arena_free_e2af4(EF_U32(0x001600a0u));
    g_text_parser_mode = 2;
}

/* 0x110894, 151 bytes. Decode run-length coded rows: each row starts with a run count, each run is a signed length (negative = literal bytes, positive = repeated byte). */
void decode_rle_rows_110894(ef_addr32 src, ef_addr32 dst, int16_t stride, int16_t rows)
{
    int16_t row = 0;

    while (row < rows) {
        uint8_t runs = EF_U8(src);
        ef_addr32 row_start = dst;
        int32_t r = 0;

        src++;
        while ((int16_t)runs > (int16_t)r) {
            int8_t len = (int8_t)EF_U8(src);
            src++;
            if (len < 0) {
                int16_t k = 0;
                while ((int32_t)k < -(int32_t)len) {
                    EF_U8(dst) = EF_U8(src);
                    dst++;
                    src++;
                    k++;
                }
            } else {
                uint8_t v = EF_U8(src);
                int16_t k = 0;
                src++;
                while (k < (int16_t)len) {
                    EF_U8(dst) = v;
                    dst++;
                    k++;
                }
            }
            r++;
        }
        dst = row_start + (uint32_t)(int32_t)stride;
        row++;
    }
}
