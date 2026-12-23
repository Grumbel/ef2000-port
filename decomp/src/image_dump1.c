/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Image rows written to the log file. */

/* Take SIZE bytes from the stack (the original's "sub esp, eax; mov eax, esp"), without Watcom's stack-grow checks. */
extern uint32_t stack_take(uint32_t size);
#pragma aux stack_take = "sub esp, eax" "mov eax, esp" parm [eax] value [eax] modify exact [eax esp];

/* 0xd1afc, 237 bytes. Write the image (width dword 0x15b744, height dword 0x15b748, group count dword 0x15b7cc) to the log file row by row: header text 0x18f734 and the dword 0x10040, then for every row one pixel row is read with 0xc3f50, packed into bit planes with 0xd19ec and written with 0xd16d0. The two row buffers are taken from the stack (a buffer is refused, and the error handler 0x132a74 called with 0x18f714, when it would not fit the stack space reported by 0xdcb74); the number of bytes written is kept in dword 0x420940. */
void write_planar_image_d1afc(void)
{
    ef_addr32 row = 0u;
    ef_addr32 packed = 0u;
    uint32_t row_size = (g_video_width + 3u) & ~3u;
    uint32_t packed_size = (((uint32_t)g_picture_row_bytes + 1u) * 8u + 0x3bu) & ~3u;
    int32_t y;
    uint32_t total;

    if (row_size < stack_used_dcb74())
        row = stack_take(row_size);
    if (packed_size < stack_used_dcb74())
        packed = stack_take(packed_size);
    if (row == 0u || packed == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018f714u);
    call_d16d0_d16fc(0x0018f734u);
    write_log_dword_swapped_d170c(0x00010040u);
    total = 0u;
    g_picture_bytes_written = 0u;
    for (y = 0; y < (int32_t)g_video_height; y++) {
        int32_t x;
        uint32_t count;

        for (x = 0; x < (int32_t)g_video_width; x++)
            EF_U8(row + (uint32_t)x) = (uint8_t)read_buffer_byte(x, y);
        count = pack_bit_planes_d19ec(packed, row);
        write_log_d16d0(packed, count);
        total = g_picture_bytes_written + count;
        g_picture_bytes_written = total;
    }
}

/* 0xd1924, 197 bytes. Run-length encode [0x15b7cc] bytes from SRC into DST (PackBits style: a control byte 1-L followed by one byte for a run of L equal bytes, or L-1 followed by L literal bytes). When the encoding is longer than the input, store the input raw instead (first byte length-1). Returns the number of bytes written. */
uint32_t rle_encode_d1924(ef_addr32 dst, ef_addr32 src)
{
    int32_t n = g_picture_row_bytes;
    uint32_t in = src;
    uint32_t out = dst;
    int32_t used = 0;
    int32_t total = 0;
    while (n > 0 && total < n) {
        uint32_t ctl = out;
        if (EF_U8(in) == EF_U8(in + 1u)) {
            uint8_t v = EF_U8(in);
            EF_U8(ctl) = 0u;
            out++;
            EF_U8(out) = v;
            out++;
            do {
                EF_U8(ctl) = (uint8_t)(EF_U8(ctl) + 1u);
                in++;
                total++;
            } while (v == EF_U8(in) && total < n);
            EF_U8(ctl) = (uint8_t)(0u - (uint8_t)(EF_U8(ctl) - 1u));
            used += 2;
        } else {
            EF_U8(ctl) = 0u;
            out++;
            do {
                EF_U8(out) = EF_U8(in);
                EF_U8(ctl) = (uint8_t)(EF_U8(ctl) + 1u);
                in++;
                total++;
                out++;
            } while (EF_U8(in) != EF_U8(in + 1u) && total < n);
            used += (int32_t)EF_U8(ctl) + 1;
            EF_U8(ctl) = (uint8_t)(EF_U8(ctl) - 1u);
        }
    }
    if (used > g_picture_row_bytes) {
        EF_U8(dst) = (uint8_t)((uint32_t)g_picture_row_bytes - 1u);
        memcpy_dc832(dst + 1u, src, (uint32_t)g_picture_row_bytes);
        used = g_picture_row_bytes + 1;
    }
    return (uint32_t)used;
}

/* 0xd19ec, 272 bytes. Pack the 8 bit planes of an image row block: SRC holds 0x15b7cc groups of 8 bytes (bit 0 of each is one pixel's plane bit); for each of the 8 planes the low bits of every group form one byte (first byte in bit 7), the bytes are run-length coded behind DST with 0xd1924 and the source bytes are shifted right. Returns the total number of coded bytes. The original takes its scratch row from the stack (error 0x18f6f4 when it does not fit). */
uint32_t pack_bit_planes_d19ec(uint32_t dst, uint32_t src)
{
    uint8_t row[0x800];
    int32_t groups = g_picture_row_bytes;
    uint32_t total = 0u;
    int plane;
    int32_t i;
    int k;
    if (groups > (int32_t)sizeof(row))
        guest_callptr1_x(g_gui_error_hook, 0x0018f6f4u);
    for (plane = 0; plane < 8; plane++) {
        uint32_t p = src;
        uint32_t n;
        for (i = 0; i < groups; i++, p += 8u) {
            uint8_t b = 0u;
            for (k = 0; k < 8; k++)
                b |= (uint8_t)((EF_U8(p + (uint32_t)k) & 1u) << (7 - k));
            row[i] = b;
            for (k = 0; k < 8; k++)
                EF_U8(p + (uint32_t)k) = (uint8_t)(EF_U8(p + (uint32_t)k) >> 1);
        }
        n = rle_encode_d1924(dst, (uint32_t)(uintptr_t)row);
        total += n;
        dst += n;
    }
    return total;
}

/* 0xd1bec, 104 bytes. Finish the log file at handle 0x420944: write the sizes into the header (offsets 4 and 0x334, size 0x330 rounded up to even) and seek to the end. */
void finish_log_d1bec(void)
{
    uint32_t v;
    if (EF_U8(0x00420940u) & 1u)
        log_value_d175c(0u);
    seek_start_a7ab4(g_picture_file_handle, 4u);
    v = g_picture_bytes_written;
    write_log_dword_swapped_d170c(v + 0x330u + (v & 1u));
    seek_start_a7ab4(g_picture_file_handle, 0x334u);
    write_log_dword_swapped_d170c(g_picture_bytes_written);
    seek_end_a7ae0(g_picture_file_handle, 0u);
}

/* 0xd1c54, 70 bytes. Start a log: remember [0x15b744] / 8 at 0x15b7cc, open the log file NAME, emit the display list, log the palette SRC (mode MODE), run 0xd1afc, finish the log and close the file. */
void write_log_d1c54(ef_addr32 name, ef_addr32 src, int32_t mode)
{
    g_picture_row_bytes = (uint32_t)((int32_t)g_video_width / 8);
    open_log_d1774(name);
    emit_display_list_d17d0();
    log_palette_d1894(src, (int16_t)mode);
    write_planar_image_d1afc();
    finish_log_d1bec();
    call_a7990_420944();
}

/* 0xd1860, 52 bytes. Write a 16-bit word to the log in big-endian byte order. */
void write_log_word_swapped_d1860(uint16_t value)
{
    uint8_t buf[2];

    buf[0] = (uint8_t)(value >> 8);
    buf[1] = (uint8_t)value;
    write_log_d16d0((uint32_t)(uintptr_t)buf, 2);
}

/* 0xd1894, 142 bytes. Log a 256-entry palette: header text, dword 0x300, then three values per entry (a fixed 10/20/30 when mode == 2, otherwise bytes from the source, shifted left 2 when scale is non-zero). */
void log_palette_d1894(ef_addr32 source, int16_t mode)
{
    int16_t i;
    int32_t scale = (int32_t)mode;
    int32_t r, g, b;

    call_d16d0_d16fc(0x0018f6ecu);
    write_log_dword_swapped_d170c(0x300u);
    for (i = 0; i < 0x100; i++) {
        if (mode == 2) {
            r = 10;
            g = 20;
            b = 30;
        } else {
            r = EF_U8(source);
            g = EF_U8(source + 1u);
            b = EF_U8(source + 2u);
            source += 3u;
        }
        if ((int16_t)scale != 0) {
            r <<= 2;
            g <<= 2;
            b <<= 2;
        }
        log_value_d175c((uint32_t)(int32_t)(int16_t)r);
        log_value_d175c((uint32_t)(int32_t)(int16_t)g);
        log_value_d175c((uint32_t)(int32_t)(int16_t)b);
    }
}

/* 0xd16d0, 41 bytes. Write to the log file and abort if the count is short. */
void write_log_d16d0(uint32_t buffer, uint32_t count)
{
    if (guest_fn_a7a1c_ret(g_picture_file_handle, count, buffer) != count)
        ui_report_missing_record(0x0018f6a4u);
}

/* 0xd170c, 80 bytes. Reverse the byte order of a dword and pass it to d16fc. */
void write_log_dword_swapped_d170c(uint32_t value)
{
    uint32_t swapped = (value >> 24) | ((value >> 8) & 0xff00u) | ((value << 8) & 0xff0000u) | (value << 24);

    call_d16d0_d16fc((uint32_t)(uintptr_t)&swapped);
}

/* 0xd1774, 72 bytes. Open the log file and write its header. */
void open_log_d1774(ef_addr32 name)
{
    g_picture_file_handle = (uint32_t)open_slot_a7948(name);
    if (g_picture_file_handle == 0xffffffffu)
        guest_fatal_arg(0x0018f6c0u, name);
    call_d16d0_d16fc(0x0018f6d4u);
    write_log_dword_swapped_d170c(0x10370u);
    call_d16d0_d16fc(0x0018f6dcu);
}

/* 0xd17d0, 144 bytes. Emit the fixed command sequence of the 0x18f6e4 display list. */
void emit_display_list_d17d0(void)
{
    call_d16d0_d16fc(0x0018f6e4u);
    write_log_dword_swapped_d170c(0x14);
    write_log_word_swapped_d1860(EF_S16(0x0015b744u));
    write_log_word_swapped_d1860(EF_S16(0x0015b748u));
    write_log_word_swapped_d1860(0);
    write_log_word_swapped_d1860(0);
    log_value_d175c(8);
    log_value_d175c(0);
    log_value_d175c(1);
    log_value_d175c(0);
    write_log_word_swapped_d1860(0);
    log_value_d175c(5);
    log_value_d175c(6);
    write_log_word_swapped_d1860(EF_S16(0x0015b744u));
    write_log_word_swapped_d1860(EF_S16(0x0015b748u));
}

/* 0xd16fc, 13 bytes. */
void call_d16d0_d16fc(uint32_t value)
{
    write_log_d16d0(value, 4);
}

/* 0xd175c, 24 bytes. Log a single value through the 0xd16d0 helper. */
void log_value_d175c(uint32_t value)
{
    write_log_d16d0((uint32_t)(uintptr_t)&value, 1);
}

/* 0xd17bc, 19 bytes. 0xa7990(dword 0x420944), callee pops 4. */
void call_a7990_420944(void)
{
    close_handle_a7990(g_picture_file_handle);
}
