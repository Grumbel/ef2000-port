/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#ifdef __WATCOMC__
static void refill_bitstream(ef_addr32 *source, int32_t *remaining);
#pragma aux refill_bitstream = \
    "call guest_fn_fa332_x" "mov [eax],esi" "mov [ecx],edx" \
    parm [eax] [ecx] modify exact [edx esi]
#else
#define refill_bitstream bitstream_refill_fa332
#define g_huffman_extended_links ((volatile uint8_t *)ef_guest_memory_ptr(0x162ba0u))
#define g_huffman_extended_symbols ((volatile uint8_t *)ef_guest_memory_ptr(0x162da0u))
#define g_ra_branch_bit_width EF_U8(0x1631e4u)
#define g_ra_symbol_bit_width EF_U8(0x1631e5u)
#define g_ra_table_entries_remaining EF_U32(0x1631e6u)
#endif

/* DEC on the signed guest count wraps even at INT32_MIN. A refill
 * sets carry, which supplies the sentinel when the next byte is loaded. */
static uint8_t consume_stream_byte(ef_addr32 *source, int32_t *remaining)
{
    *remaining = (int32_t)((uint32_t)*remaining - 1u);
    if (*remaining < 0) {
        refill_bitstream(source, remaining);
        return 1u;
    }
    return 0u;
}

/* The bit accumulator's low bit is a sentinel. A zero after shifting AL
 * causes a buffered-byte refill and preserves the carry flag into ADC.
 * ESI and EDX are explicit in the C model; the original uses registers. */
static uint8_t next_bit(uint8_t *buffer, ef_addr32 *source, int32_t *remaining)
{
    uint8_t value = *buffer;
    uint8_t bit = value >> 7;
    value <<= 1;
    if (value == 0u) {
        uint8_t carry = bit | consume_stream_byte(source, remaining);
        value = EF_U8((*source)++);
        bit = value >> 7;
        value = (uint8_t)((value << 1) | carry);
    }
    *buffer = value;
    return bit;
}

static uint8_t decode_ra_symbol(uint8_t *buffer, ef_addr32 *source,
                                int32_t *remaining, const volatile uint8_t *links,
                                const volatile uint8_t *symbols)
{
    uint32_t entry;
    uint8_t node = 0u;
    do {
        entry = 2u * node + next_bit(buffer, source, remaining);
        node = links[entry];
    } while (node != 0u);
    return symbols[entry];
}

/* fa16e, 102 bytes: first Huffman tree with the 0xff extended-symbol escape.
 * The escape appends two bits in CH and a literal byte in CL, then adds 255
 * to the entire ECX result (not just CL). */
uint32_t bitstream_decode_extended_fa16e(uint8_t *buffer,
                                          ef_addr32 *source, int32_t *remaining)
{
    uint8_t link = decode_ra_symbol(buffer, source, remaining,
                                    g_huffman_extended_links,
                                    g_huffman_extended_symbols);
    if (link != 0xffu)
        return link;
    {
        uint32_t high = (uint32_t)next_bit(buffer, source, remaining) << 1;
        high |= next_bit(buffer, source, remaining);
        consume_stream_byte(source, remaining);
        return ((high << 8) | EF_U8((*source)++)) + 0xffu;
    }
}

#ifdef __WATCOMC__
static uint64_t decode_huffman_register_stream(uint32_t accumulator,
                                               uint32_t remaining,
                                               ef_addr32 source);
#pragma aux decode_huffman_register_stream = \
    "push esi" "push edx" "push eax" \
    "mov eax,esp" "lea edx,[esp+8]" "lea ebx,[esp+4]" \
    "call bitstream_decode_extended_fa16e" "mov ecx,eax" \
    "pop eax" "pop edx" "pop esi" "xor ebx,ebx" \
    parm [eax] [edx] [esi] value [edx eax] modify exact [eax ebx ecx edx esi]

/* 0xfa16e. The decompressor clears DF before decoding the stream.
 * EDX:EAX and ESI carry the updated stream state. ECX holds the symbol. */
uint64_t decode_huffman_symbol_fa16e(uint32_t accumulator, uint32_t remaining,
                                     ef_addr32 source)
{
    return decode_huffman_register_stream(accumulator, remaining, source);
}
#endif

static uint8_t read_bits(uint32_t count, uint8_t *buffer,
                         ef_addr32 *source, int32_t *remaining)
{
    uint8_t value = 0u;
    do {
        value = (uint8_t)((value << 1) | next_bit(buffer, source, remaining));
    } while (--count != 0u);
    return value;
}

static uint8_t decode_ra_table(uint8_t *buffer, ef_addr32 *source,
                               int32_t *remaining, ef_addr32 *branches,
                               ef_addr32 *symbols);
#ifdef __WATCOMC__
#pragma aux decode_ra_table parm [eax] [edx] [ebx] [ecx] [edi] value [al]
#endif

/* 0xfa251. Each encoded pair contributes two table entries. A symbol
 * entry clears its branch; a branch entry leaves the old symbol intact. */
static uint8_t decode_ra_table(uint8_t *buffer, ef_addr32 *source,
                               int32_t *remaining, ef_addr32 *branches,
                               ef_addr32 *symbols)
{
    uint8_t branch;
    consume_stream_byte(source, remaining);
    g_ra_table_entries_remaining = (uint32_t)EF_U8((*source)++) * 2u;
    g_ra_branch_bit_width = (uint8_t)(read_bits(3, buffer, source, remaining) + 1u);
    g_ra_symbol_bit_width = (uint8_t)(read_bits(3, buffer, source, remaining) + 1u);
    /* The original executes at least one entry, then decrements the
     * guest counter. Keep the order when an output overlaps that state. */
    do {
        if (next_bit(buffer, source, remaining)) {
            EF_U8(*symbols) = read_bits(g_ra_symbol_bit_width, buffer, source, remaining);
            branch = 0u;
        } else {
            branch = read_bits(g_ra_branch_bit_width, buffer, source, remaining);
        }
        EF_U8(*branches) = branch;
        ++*branches;
        ++*symbols;
    } while (--g_ra_table_entries_remaining != 0u);
    return branch;
}

#ifndef __WATCOMC__
void bitstream_decode_pair_streams_fa251(uint8_t *buffer,
                                        ef_addr32 *source, int32_t *remaining,
                                        ef_addr32 out_a, ef_addr32 out_b)
{
    decode_ra_table(buffer, source, remaining, &out_a, &out_b);
}
#else
static uint64_t decode_ra_table_register_stream(uint32_t accumulator,
                                                uint32_t remaining,
                                                ef_addr32 source,
                                                ef_addr32 branches,
                                                ef_addr32 symbols);
#pragma aux decode_ra_table_register_stream = \
    "push ebx" "push edi" "push esi" "push edx" "push eax" \
    "mov eax,esp" "lea edx,[esp+8]" "lea ebx,[esp+4]" \
    "lea ecx,[esp+12]" "lea edi,[esp+16]" \
    "call decode_ra_table" "mov ecx,eax" \
    "pop eax" "mov ah,cl" "pop edx" "pop esi" "pop edi" "pop ebx" "xor ecx,ecx" \
    parm [eax] [edx] [esi] [edi] [ebx] value [edx eax] \
    modify exact [eax ebx ecx edx esi edi]

uint64_t decode_ra_table_fa251(uint32_t accumulator, uint32_t remaining,
                               ef_addr32 source, ef_addr32 branches,
                               ef_addr32 symbols)
{
    return decode_ra_table_register_stream(accumulator, remaining, source,
                                           branches, symbols);
}

static void clear_ra_direction(void);
#pragma aux clear_ra_direction = "cld" modify exact []

/* The guest writes through ES and copies overlapping matches forwards. */
static void copy_ra_bytes(ef_addr32 source, ef_addr32 destination,
                          uint32_t count);
#pragma aux copy_ra_bytes = "rep movsb" parm [esi] [edi] [ecx] \
    modify exact [esi edi ecx]

static uint16_t read_ra_word(ef_addr32 *source, int32_t *remaining)
{
    uint16_t low;
    consume_stream_byte(source, remaining);
    low = EF_U8((*source)++);
    consume_stream_byte(source, remaining);
    return low | ((uint16_t)EF_U8((*source)++) << 8);
}

static uint32_t ra_output_size(void)
{
    return (uint32_t)g_ra_output_size_low | ((uint32_t)g_ra_output_size_high << 16);
}

static void read_ra_tables(uint8_t *buffer, ef_addr32 *source, int32_t *remaining)
{
    ef_addr32 branches = (ef_addr32)g_huffman_extended_links;
    ef_addr32 symbols = (ef_addr32)g_huffman_extended_symbols;
    decode_ra_table(buffer, source, remaining, &branches, &symbols);
    branches = (ef_addr32)g_ra_literal_links;
    symbols = (ef_addr32)g_ra_literal_symbols;
    decode_ra_table(buffer, source, remaining, &branches, &symbols);
    branches = (ef_addr32)g_ra_distance_links;
    symbols = (ef_addr32)g_ra_distance_symbols;
    decode_ra_table(buffer, source, remaining, &branches, &symbols);
}

static uint32_t read_ra_distance(uint8_t *buffer, ef_addr32 *source,
                                 int32_t *remaining)
{
    uint8_t code = decode_ra_symbol(buffer, source, remaining,
                                    g_ra_distance_links, g_ra_distance_symbols);
    uint32_t distance = code;
    uint32_t bits;
    if ((int8_t)code >= 2) {
        distance = 1u;
        for (bits = (uint32_t)code - 1u; bits != 0u; --bits)
            distance = (distance << 1) | next_bit(buffer, source, remaining);
    }
    return distance + 1u;
}

static uint32_t decompress_ra_body(uint32_t handle, ef_addr32 destination);
#pragma aux decompress_ra_body parm [eax] [edx] value [eax]

static uint32_t decompress_ra_body(uint32_t handle, ef_addr32 destination)
{
    ef_addr32 source = 0u;
    int32_t remaining = 0;
    uint8_t buffer = 0x80u;
    uint32_t size;

    g_ra_file_handle = handle;
    clear_ra_direction();
    g_ra_refill_size = 12u;
    read_ra_word(&source, &remaining);
    read_ra_word(&source, &remaining);
    g_ra_output_size_low = read_ra_word(&source, &remaining);
    g_ra_output_size_high = read_ra_word(&source, &remaining);
    g_ra_header_word = read_ra_word(&source, &remaining);
    g_ra_expected_checksum = read_ra_word(&source, &remaining);
    size = ra_output_size();
    g_ra_refill_size = size < 512u ? size : 512u;
    g_ra_output_start = destination;
    if (next_bit(&buffer, &source, &remaining) == 0u)
        return 0u;

    do {
        g_ra_matches_remaining = read_ra_word(&source, &remaining);
        read_ra_tables(&buffer, &source, &remaining);
        do {
            uint32_t literals = decode_ra_symbol(&buffer, &source, &remaining,
                                                 g_ra_literal_links,
                                                 g_ra_literal_symbols);
            uint32_t match_length;
            while (literals-- != 0u) {
                consume_stream_byte(&source, &remaining);
                copy_ra_bytes(source++, destination++, 1u);
            }
            match_length = bitstream_decode_extended_fa16e(&buffer, &source,
                                                           &remaining);
            if (match_length != 0u) {
                uint32_t distance = read_ra_distance(&buffer, &source, &remaining);
                copy_ra_bytes(destination - distance, destination, match_length);
                destination += match_length;
            }
        } while (--g_ra_matches_remaining != 0u);
    } while (next_bit(&buffer, &source, &remaining) != 0u);

    return (uint16_t)guest_fn_fa2e4_x(g_ra_output_start, ra_output_size())
           == g_ra_expected_checksum;
}

static uint32_t enter_ra_decompressor(void);
/* The original restores the caller's GPRs before its error breakpoint. */
#pragma aux enter_ra_decompressor = \
    "pushad" "mov eax,[esp+36]" "mov edx,[esp+40]" \
    "call decompress_ra_body" "test eax,eax" "popad" "jz short invalid_ra" \
    "mov eax,1" "jmp short done_ra" \
    "invalid_ra:" "int 3" "xor eax,eax" "done_ra:" \
    parm [] value [eax] modify exact [eax]

/* 0xfa02c. Load the next member from the handle's current file position. */
uint32_t decompress_ra_stream(uint32_t handle, ef_addr32 destination)
{
    (void)handle;
    (void)destination;
    return enter_ra_decompressor();
}
#endif
