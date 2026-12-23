/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* IFF pictures: chunks, body and planes. */

#ifdef __WATCOMC__
#include <malloc.h>
#endif
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0xc1c24, 151 bytes. Scan the chunk stream that starts 0xc bytes into the buffer at 0x41f3bc (cursor 0x41f3a0, end 0x41f3c0) for the chunk with the given id: each chunk has an 8-byte header (id, big-endian size, rounded up to even). Returns the chunk size and leaves the cursor at its data; reports an error and returns 0 when not found. */
uint32_t find_chunk_c1c24(uint32_t id)
{
    uint32_t hdr[2];
    uint32_t p = g_iff_buffer + 0xcu;
    g_iff_cursor = p;
    if (p < g_iff_end) {
        do {
            uint32_t size;
#ifdef EF_DECOMP_NATIVE
            memcpy(hdr, ef_guest_memory_ptr(p), sizeof(hdr));
#else
            copy_blocks_e9a24(8u, g_iff_cursor, (uint32_t)(uintptr_t)hdr);
#endif
            g_iff_cursor = g_iff_cursor + 8u;
            size = byte_swap32_c1bd0(hdr[1]);
            size += size & 1u;
            hdr[1] = size;
            if (id == hdr[0])
                return size;
            p = g_iff_cursor + size;
            g_iff_cursor = p;
        } while (p < g_iff_end);
    }
    guest_callptr1_x(g_gui_error_hook, 0x0018eda8u);
    return 0u;
}

/* 0xc1e3c, 136 bytes. Decode a PackBits-style run-length stream at the pointer 0x41f3a0 into dst: rows (g_iff_plane_count) of width g_iff_plane_bytes; control byte >= 0 copies n+1 literals, negative repeats the next byte -n+1 times (-128 is a no-op). */
void decode_rle_rows_c1e3c(uint32_t dst)
{
    int32_t row;
    for (row = 0; (int32_t)g_iff_plane_count > row; row++) {
        int32_t done = 0;
        do {
            uint32_t p = g_iff_cursor;
            int32_t n = (int32_t)(int8_t)EF_U8(p);
            p++;
            g_iff_cursor = p;
            if (n >= 0) {
                n++;
                copy_blocks_e9a24((uint32_t)n, p, dst);
                g_iff_cursor = g_iff_cursor + (uint32_t)n;
                done += n;
                dst += (uint32_t)n;
            } else {
                n = -n;
                if (n < 0x80) {
                    n++;
                    p++;
                    g_iff_cursor = p;
                    fill_bytes_b3fb0(dst, EF_U8(p - 1u), (uint32_t)n);
                    done += n;
                    dst += (uint32_t)n;
                }
            }
        } while (done < (int32_t)g_iff_plane_bytes);
    }
}

#define IFF_MAGIC           0x0018edf8u /* "war " */

/* 0xc3430, 154 bytes. Find the IFF file NAME (0xc3364 builds the path and
 * sets its size), read it whole into a work block of that size and select
 * the format hooks: the defaults, or the second set when it starts with
 * the four bytes "war ". AL = 1 when the file was not found, else 0. */
uint8_t load_iff_file_c3430(ef_addr32 name)
{
#ifdef EF_DECOMP_NATIVE
	ef_addr32 path_addr = native_iff_frame() + 8u;
	uint32_t size;
	find_data_size_c3364(path_addr, name);
#else
	uint8_t path[0x50];
	ef_addr32 path_addr = ef_guest_address(path);
	uint32_t size;

	guest_fn_c3364(path_addr, name);
#endif
	size = g_iff_file_size;
	if (size == 0u)
		return 1u;
	alloc_work_block_c32dc((int32_t)size);
	guest_callptr_eaxedx_x(g_resource_load_hook, path_addr, g_iff_buffer);
	g_iff_header_check = 0x000c1cbcu;
	g_iff_close = 0x000c1d94u;
	g_iff_decode_row = 0x000c3000u;
	if (compare_strings_e5c03(g_iff_buffer, IFF_MAGIC, 4u) == 0) {
		g_iff_header_check = 0x000c3150u;
		g_iff_close = 0x000c3170u;
		g_iff_decode_row = 0x000c31ccu;
	}
	return 0u;
}

#define IFF_LOAD_ERROR      0x0018ee70u /* "Unable to load iff file %s" */
#define IFF_HEADER_ERROR    0x0018ee4cu /* "%s has incorrect header" */

#define IFF_ROW_BYTES       0x0041f3a8u /* bytes per row of the current picture */
#define IFF_BODY_CHUNK      0x59444f42u /* 'BODY' */
#define IFF_NO_STACK_ERROR  0x0018eddcu

/* Stack allocation as in Watcom's alloca: the caller checks stackavail
 * (0xdcb74) itself and keeps an EBP frame. */
void *iff_stack_alloc(uint32_t size);
#pragma aux iff_stack_alloc = "sub esp,eax" parm nomemory [eax] value [esp] modify exact nomemory [esp]

/* 0xc3584, 234 bytes. Decode the BODY of the loaded IFF picture: two
 * row-sized stack buffers (fatal if the stack is short), the bit pattern
 * table, Y rows skipped, then H rows each decoded into planes (0xc1e3c),
 * converted to bytes through the pattern table (planes_to_pixels_c1ee8), and W bytes from
 * column X copied to DEST, which advances by W in its argument slot. X, Y, W, H are words;
 * callee pops DEST. */
void decode_iff_body_c3584(int32_t x, int32_t y, int32_t w, int32_t h, ef_addr32 dest)
{
#ifdef EF_DECOMP_NATIVE
	ef_addr32 pattern = native_iff_frame();
	ef_addr32 planes = pattern + 0x200u;
	ef_addr32 bytes = planes + 0x400u;
#else
	uint8_t pattern[0x200];
	ef_addr32 planes = 0u;
	ef_addr32 bytes = 0u;
#endif
	volatile ef_addr32 *cursor = &dest; /* kept in the stack argument */
#ifdef EF_DECOMP_NATIVE
	int16_t rows;
	if (EF_U16(IFF_ROW_BYTES) > 1024u || g_iff_plane_count > 8u ||
	    g_iff_plane_bytes > 128u)
		native_menu_boundary(0xc3584u);
#else
	uint32_t size;
	int16_t rows;

	size = ((uint32_t)EF_U16(IFF_ROW_BYTES) + 3u) & ~3u;
	if (size < stack_used_dcb74())
		planes = ef_guest_address(iff_stack_alloc(size));
	size = ((uint32_t)EF_U16(IFF_ROW_BYTES) + 3u) & ~3u;
	if (size < stack_used_dcb74())
		bytes = ef_guest_address(iff_stack_alloc(size));
	if (planes == 0u || bytes == 0u)
		guest_callptr1_x(g_gui_error_hook, IFF_NO_STACK_ERROR);
#endif
	find_chunk_c1c24(IFF_BODY_CHUNK);
	fill_bit_pattern_table_c2f80(ef_guest_address(pattern));
	for (rows = (int16_t)y; rows != 0; rows--)
		decode_rle_rows_c1e3c(planes);
	for (rows = (int16_t)h; rows != 0; rows--) {
		decode_rle_rows_c1e3c(planes);
		planes_to_pixels_c1ee8(bytes, planes, ef_guest_address(pattern));
		copy_blocks_e9a24((uint32_t)(int32_t)(int16_t)w, bytes + (uint32_t)(int32_t)(int16_t)x, *cursor);
		*cursor += (uint32_t)(int32_t)(int16_t)w;
	}
}

/* 0xc3670, 68 bytes. Stack (ret 4): allocate a pool block of (int16)cx * (int16)size bytes, look its id up and draw into it with 0xc36b4 (EAX unchanged, EDX and EBX sign-extended words, ECX the sign-extended word, stack: size then block). Returns the block pointer. */
uint32_t alloc_picture_c3670(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t size)
{
	int32_t w = (int16_t)ecx;
	int32_t s = (int16_t)size;
	uint32_t blk;

	blk = take_pool_block_b3db0((uint32_t)(w * s));
	blk = lookup_id_b3f58((int16_t)blk);
	draw_iff_to_buffer_c36b4(eax, (uint32_t)(int32_t)(int16_t)edx, (uint32_t)(int32_t)(int16_t)ebx, (uint32_t)w, (uint32_t)s, blk);
	return blk;
}

/* 0xc36b4, 95 bytes. Load the IFF picture NAME (0xc3430) and check its
 * header through the format's hook; either failure is fatal. Then decode
 * it at X, Y (words) into the W by H (words) picture DEST (0xc3584) and
 * release the file buffer. Callee pops the two stack arguments. */
void draw_iff_to_buffer_c36b4(ef_addr32 name, uint32_t x, uint32_t y, uint32_t w, uint32_t h, ef_addr32 dest)
{
	if (load_iff_file_c3430(name) != 0u)
		guest_fatal_arg(IFF_LOAD_ERROR, name);
	if ((uint8_t)guest_callptr0_ret_x(g_iff_header_check) == 0u)
		guest_fatal_arg(IFF_HEADER_ERROR, name);
	decode_iff_body_c3584((int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, dest);
	release_mode_buffer_c3328();
}

/* 0xc38cc, 137 bytes. Copy a planar (4 interleaved planes) image into the screen buffer at 0x146e40: for each plane, every row, every fourth pixel starting at the plane number. */
void unpack_planes_c38cc(uint32_t src)
{
    int32_t w = (int32_t)g_video_width;
    int32_t plane;
    for (plane = 0; plane < 4; plane++) {
        int32_t row;
        if ((int32_t)g_video_height <= 0)
            continue;
        row = 0;
        do {
            int32_t x = plane;
            if (w > x) {
                do {
                    EF_U8(g_work_frame_a + EF_U32(0x00163200u + (uint32_t)row * 4u) + (uint32_t)x) = EF_U8(src++);
                    x += 4;
                } while (x < w);
            }
            row++;
        } while (row < (int32_t)g_video_height);
    }
    g_video_width = w;
}

/* 0xc32dc, 76 bytes. Allocate the work block from either pool depending on its size. */
void alloc_work_block_c32dc(int32_t size)
{
    if ((int32_t)arena_free_bytes() > size) {
        EF_U8(0x00146e3cu) = 1;
        g_iff_buffer = arena_alloc_e2a94((uint32_t)size);
        return;
    }
    EF_U8(0x00146e3cu) = 2;
    g_iff_buffer = guest_fn_c3f70((uint32_t)size);
    if (g_iff_buffer == 0)
        ui_report_missing_record(0x0018ee18u);
}

/* 0xc34cc, 65 bytes. Start the driver unless it is already busy; abort when it fails. */
uint32_t start_driver_c34cc(uint32_t request)
{
    if ((load_iff_file_c3430(request) & 0xffu) != 0)
        return 0;
    if ((guest_callptr0_ret_x(g_iff_header_check) & 0xffu) == 0)
        guest_fatal_arg(0x0018ee4cu, request);
    guest_callptr0_x(g_iff_close);
    guest_callptr0_x(g_iff_decode_row);
    release_mode_buffer_c3328();
    return 1;
}

/* 0xc3714, 81 bytes. Query the driver and return its two 16-bit status words. */
uint8_t query_driver_words_c3714(uint32_t request, ef_addr32 first, ef_addr32 second)
{
#ifdef EF_DECOMP_NATIVE
    if (load_iff_file_c3430(request) != 0)
        native_menu_boundary(0xc3430u);
    if (!guest_callptr0_ret_x(g_iff_header_check))
        native_menu_boundary(0xc3714u);
#else
    if ((load_iff_file_c3430(request) & 0xffu) != 0)
        guest_report_parser_enum_error(0x0018ee70u, request, 0);
    if ((((uint32_t (*)(void))g_iff_header_check)() & 0xffu) == 0)
        guest_fatal_arg(0x0018ee4cu, request);
#endif
    EF_U16(first) = EF_U16(0x0041f3a8u);
    EF_U16(second) = EF_U16(0x0041f3aau);
    release_mode_buffer_c3328();
    return 1;
}

/* 0xc3328, 58 bytes. Release the buffer at 0x41f3bc according to its mode byte. */
void release_mode_buffer_c3328(void)
{
    uint8_t mode = EF_U8(0x00146e3cu);

    if (mode == 1)
        guest_fn_e2af4(g_iff_buffer);
    else if (mode == 2)
        guest_fn_c3f80(g_iff_buffer);
    EF_U8(0x00146e3cu) = 0;
    g_iff_buffer = 0;
}
