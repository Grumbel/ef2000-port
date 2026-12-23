/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct {
    ef_addr32 destination;
    int32_t padding;
    int32_t length;
    uint32_t zeroes;
    uint32_t written;
    uint8_t flags;
    uint8_t conversion;
    uint8_t fill;
    uint8_t prefix[9];
} ef_output_spec;

EF_STATIC_ASSERT(output_written_offset, offsetof(ef_output_spec, written) == 0x10);
EF_STATIC_ASSERT(output_flags_offset, offsetof(ef_output_spec, flags) == 0x14);
EF_STATIC_ASSERT(output_prefix_offset, offsetof(ef_output_spec, prefix) == 0x17);

/* 0xe300f, 19 bytes. The string formatter's sink: store the character at
 * the destination cursor and advance it. EDX returns the old cursor. */
uint64_t format_buffer_putc_e300f(ef_addr32 spec_address, uint32_t character)
{
    ef_output_spec *spec = ef_guest_memory_ptr(spec_address);
    ef_addr32 cursor = spec->destination;

    spec->destination = cursor + 1u;
    EF_U8(cursor) = (uint8_t)character;
    ++spec->written;
    return ((uint64_t)cursor << 32) | spec_address;
}

/* 0xfa804, 17 bytes. Count attempted writes even if the stream fails.
 * The callback returns the write result in EAX and the stream in EDX. */
uint64_t format_stream_putc_fa804(ef_addr32 spec_address, uint32_t character)
{
    ef_output_spec *spec = ef_guest_memory_ptr(spec_address);
    ef_addr32 stream = spec->destination;
    int32_t result = stream_fputc_10f43b(character, stream);

    ++spec->written;
    return ((uint64_t)stream << 32) | (uint32_t)result;
}

enum {
    OUTPUT_ALTERNATE = 0x01,
    OUTPUT_SPACE = 0x02,
    OUTPUT_PLUS = 0x04,
    OUTPUT_LEFT = 0x08,
    OUTPUT_SHORT = 0x10,
    OUTPUT_WIDE = 0x20,
    OUTPUT_FAR = 0x80
};

typedef union {
    uint64_t value;
    struct {
        ef_addr32 offset;
        uint16_t selector;
        uint16_t reserved;
    } address;
#ifdef __WATCOMC__
    const uint8_t __far *bytes;
    const uint16_t __far *words;
    uint16_t __far *count16;
    uint32_t __far *count32;
#endif
} ef_output_payload;

static uint8_t read_segment_byte(ef_output_payload payload)
{
#ifdef __WATCOMC__
    return *payload.bytes;
#else
    return EF_U8(payload.address.offset);
#endif
}

static uint16_t read_segment_word(ef_output_payload payload)
{
#ifdef __WATCOMC__
    return *payload.words;
#else
    return EF_U16(payload.address.offset);
#endif
}

static uint32_t segment_text_length(ef_output_payload payload, uint32_t max,
                                    int wide)
{
    uint32_t length = 0;

    while ((wide ? read_segment_word(payload) : read_segment_byte(payload)) &&
           length != max) {
        ++length;
        payload.address.offset += wide ? 2 : 1;
    }
    return length;
}

static uint32_t next_output_argument(ef_addr32 cursor)
{
    ef_addr32 next = EF_U32(cursor);

    EF_U32(cursor) = next + 4;
    return EF_U32(next);
}

typedef uint64_t (*ef_float_conversion)(ef_addr32, ef_addr32, ef_addr32, ef_addr32);

/* 0xed6c5, 7 bytes. Convert a floating-point argument through the hook at
 * 0x17d498; returns the far address of the text in EDX:EAX. */
uint64_t convert_float_output_ed6c5(ef_addr32 text, ef_addr32 args, ef_addr32 spec, ef_addr32 state)
{
    ef_float_conversion convert = (ef_float_conversion)(uintptr_t)g_float_output_conversion;

    return convert(text, args, spec, state);
}

static ef_output_payload string_payload(ef_addr32 args, ef_addr32 null_text,
                                        uint16_t near_selector, uint8_t flags)
{
    ef_output_payload payload;

    payload.value = 0;
    payload.address.offset = next_output_argument(args);
    if (flags & OUTPUT_FAR) {
        payload.address.selector = (uint16_t)next_output_argument(args);
        if (payload.address.offset || payload.address.selector)
            return payload;
    }
    if (!payload.address.offset)
        payload.address.offset = null_text;
    payload.address.selector = near_selector;
    return payload;
}

static void format_integer(ef_addr32 scratch, ef_addr32 args,
                           ef_output_spec *spec)
{
    ef_addr32 start = scratch;
    uint32_t bits = next_output_argument(args);
    uint8_t conversion = spec->conversion;
    int short_arg = (spec->flags & (OUTPUT_WIDE | OUTPUT_SHORT)) == OUTPUT_SHORT;

    if (spec->length != -1)
        spec->fill = ' ';

    if (conversion == 'd' || conversion == 'i') {
        int32_t number = short_arg ? (int16_t)bits : (int32_t)bits;

        if (spec->flags & (OUTPUT_WIDE | OUTPUT_SHORT))
            signed_to_text(number, scratch, 10);
        else
            signed_to_digits_cbd0f(number, scratch, 10);
    } else {
        spec->flags &= (uint8_t)~(OUTPUT_SPACE | OUTPUT_PLUS);
        if (short_arg)
            bits = (uint16_t)bits;

        if (conversion == 'o') {
            if (spec->flags & OUTPUT_ALTERNATE)
                EF_U8(scratch++) = '0';
            signed_to_text((int32_t)bits, scratch, 8);
        } else if (conversion == 'u') {
            unsigned_to_text(bits, scratch, 10);
        } else {
            if ((spec->flags & OUTPUT_ALTERNATE) && bits) {
                spec->prefix[0] = '0';
                spec->prefix[1] = conversion;
                spec->prefix[2] = 0;
            }
            unsigned_to_text(bits, scratch, 16);
            if (conversion == 'X')
                uppercase_string_edb15(scratch);
        }
    }

    if (spec->length == 0 && EF_U8(scratch) == '0')
        EF_U8(start) = 0;
}

static void format_pointer(ef_addr32 scratch, ef_addr32 args,
                           ef_output_spec *spec)
{
    uint32_t offset = next_output_argument(args);
    int is_far = (spec->flags & OUTPUT_FAR) != 0;

    if (!spec->padding)
        spec->padding = is_far ? 13 : 8;
    spec->flags &= (uint8_t)~(OUTPUT_SPACE | OUTPUT_PLUS);
    if (is_far) {
        uint16_t selector = (uint16_t)next_output_argument(args);

        format_hex_padded_ed589(selector, scratch, 4);
        EF_U8(scratch + 4) = ':';
    }
    format_hex_padded_ed589((int32_t)offset, scratch + (is_far ? 5 : 0), 8);
    if (spec->conversion == 'P')
        uppercase_string_edb15(scratch);
}

/* 0xed6cc, 1097 bytes. Convert one field. Return its text as an
 * offset and selector, with sign, precision and width in the spec. */
uint64_t convert_output_field_ed6cc(ef_addr32 scratch, ef_addr32 args,
                                   ef_addr32 spec_address, ef_addr32 float_state)
{
    ef_output_spec *spec = ef_guest_memory_ptr(spec_address);
    ef_output_payload payload;
    uint16_t near_selector = (uint16_t)guest_seg_x(3);
    int32_t length;
    int numeric = 1;

    payload.value = 0;
    payload.address.offset = scratch;
    payload.address.selector = near_selector;
    spec->zeroes = 0;

    switch (spec->conversion) {
    case 'd':
    case 'i':
    case 'o':
    case 'u':
    case 'x':
    case 'X':
        format_integer(scratch, args, spec);
        length = (int32_t)segment_text_length(payload, UINT32_MAX, 0);
        break;
    case 'p':
    case 'P':
        format_pointer(scratch, args, spec);
        length = (int32_t)segment_text_length(payload, UINT32_MAX, 0);
        break;
    case 's':
    case 'S': {
        int wide = (spec->flags & OUTPUT_WIDE) != 0;

        numeric = 0;
        payload = string_payload(args, float_state, near_selector, spec->flags);
        spec->flags &= (uint8_t)~(OUTPUT_SPACE | OUTPUT_PLUS);
        if (spec->conversion == 'S') {
            length = wide ? read_segment_word(payload) : read_segment_byte(payload);
            payload.address.offset += wide ? 2 : 1;
        } else {
            length = (int32_t)segment_text_length(payload, (uint32_t)spec->length, wide);
        }
        break;
    }
    case 'e':
    case 'E':
    case 'f':
    case 'F':
    case 'g':
    case 'G':
        if ((spec->conversion == 'f' || spec->conversion == 'F') &&
            (spec->flags & OUTPUT_SHORT)) {
            format_fixed_ed5ea(scratch, (int32_t)next_output_argument(args), spec_address);
        } else {
            payload.value = convert_float_output_ed6c5(scratch, args, spec_address, float_state);
        }
        length = (int32_t)segment_text_length(payload, UINT32_MAX, 0);
        break;
    case 'c':
    default:
        numeric = 0;
        if (spec->conversion == 'c') {
            EF_U8(scratch) = (uint8_t)next_output_argument(args);
        } else {
            spec->padding = 0;
            EF_U8(scratch) = spec->conversion;
        }
        EF_U8(scratch + 1) = 0;
        spec->length = 1;
        spec->flags &= (uint8_t)~(OUTPUT_SPACE | OUTPUT_PLUS);
        length = 1;
        break;
    }

    if (numeric) {
        uint8_t sign = 0;

        if (read_segment_byte(payload) == '-') {
            sign = '-';
            ++payload.address.offset;
            --length;
        } else if (spec->flags & OUTPUT_SPACE) {
            sign = ' ';
        } else if (spec->flags & OUTPUT_PLUS) {
            sign = '+';
        }
        if (sign) {
            spec->prefix[0] = sign;
            spec->prefix[1] = 0;
        }

        if (spec->length < length)
            spec->length = length;
        else
            spec->zeroes = (uint32_t)spec->length - (uint32_t)length;
    }

    if (spec->fill == '*') {
        spec->prefix[0] = 0;
        spec->flags &= (uint8_t)~(OUTPUT_SPACE | OUTPUT_PLUS);
    }
    if (spec->conversion != 'c' && (spec->length == -1 || length < spec->length))
        spec->length = length;

    {
        const uint8_t *prefix = spec->prefix;

        while (*prefix)
            ++prefix;
        spec->padding = (int32_t)((uint32_t)spec->padding - spec->zeroes -
                                  (uint32_t)spec->length - (uint32_t)(prefix - spec->prefix));
    }
    return payload.value;
}

/* The callback receives the live output segment in ES. Restore the
 * compiler's selector once the callback returns. */
#ifdef __WATCOMC__
static void emit_output(ef_addr32 emit, ef_addr32 spec, uint32_t byte,
                        uint16_t selector);
#pragma aux emit_output = "push es" "mov es,si" "call ebx" "pop es" \
    parm [ebx] [eax] [edx] [si] modify exact [eax ebx ecx edx]
#else
static void emit_output(ef_addr32 emit, ef_addr32 spec, uint32_t byte,
                        uint16_t selector)
{
    (void)selector;
    guest_callptr_eaxedx_x(emit, spec, byte);
}
#endif

static void store_count(ef_addr32 args, const ef_output_spec *spec,
                        uint16_t *selector)
{
    ef_addr32 next = EF_U32(args);
    ef_addr32 offset = EF_U32(next);
    int short_count = (spec->flags & (OUTPUT_WIDE | OUTPUT_SHORT)) == OUTPUT_SHORT;

    EF_U32(args) = next + ((spec->flags & OUTPUT_FAR) ? 8u : 4u);
    if (spec->flags & OUTPUT_FAR)
        *selector = EF_U16(next + 4);
#ifdef __WATCOMC__
    if (spec->flags & OUTPUT_FAR) {
        ef_output_payload address;

        address.value = 0;
        address.address.offset = offset;
        address.address.selector = *selector;
        if (short_count)
            *address.count16 = (uint16_t)spec->written;
        else
            *address.count32 = spec->written;
        return;
    }
#endif
    if (short_count)
        EF_U16(offset) = (uint16_t)spec->written;
    else
        EF_U32(offset) = spec->written;
}

static void pad_field(ef_addr32 spec_address, ef_output_spec *spec,
                      ef_addr32 emit, uint16_t selector)
{
    for (;;) {
        int32_t remaining = spec->padding;

        spec->padding = (int32_t)((uint32_t)remaining - 1);
        if (remaining <= 0)
            return;
        emit_output(emit, spec_address, spec->fill, selector);
    }
}

/* 0xed133, 641 bytes. Format into the callback's output stream. The
 * conversion helper can return a near buffer or a caller-owned far string.
 * Preserve the output record and its pre/post-decrement rules across calls. */
uint32_t format_output_ed133(ef_addr32 destination, ef_addr32 format,
                             ef_addr32 args, ef_addr32 emit)
{
    ef_output_spec spec;
    uint8_t scratch[40];
    uint8_t float_state = 0;
    ef_addr32 spec_address = ef_guest_address(&spec);
    uint16_t selector = (uint16_t)guest_seg_x(0);
    uint8_t c;

    spec.destination = destination;
    spec.written = 0;
    spec.flags = 0;

    while ((c = EF_U8(format++)) != 0) {
        ef_output_payload payload;
        unsigned stride;
        const uint8_t *prefix;

        if (c != '%') {
            emit_output(emit, spec_address, c, selector);
            continue;
        }

        format = parse_output_spec_ed3b4(format, args, spec_address);
        spec.conversion = EF_U8(format++);
        if (!spec.conversion)
            break;
        if (spec.conversion == 'n') {
            store_count(args, &spec, &selector);
            continue;
        }

        payload.value = convert_output_field_ed6cc(ef_guest_address(scratch), args,
                                                   spec_address,
                                                   ef_guest_address(&float_state));
        selector = payload.address.selector;
        if (!(spec.flags & OUTPUT_LEFT) && spec.fill == ' ')
            pad_field(spec_address, &spec, emit, selector);

        for (prefix = spec.prefix; *prefix; ++prefix)
            emit_output(emit, spec_address, *prefix, selector);

        while (spec.zeroes--)
            emit_output(emit, spec_address, '0', selector);

        if (!(spec.flags & OUTPUT_LEFT) && spec.fill != ' ')
            pad_field(spec_address, &spec, emit, selector);

        stride = (spec.conversion == 's' || spec.conversion == 'S') &&
                 (spec.flags & OUTPUT_WIDE) ? 2 : 1;
        while (spec.length--) {
            emit_output(emit, spec_address, read_segment_byte(payload), selector);
            payload.address.offset += stride;
        }

        if ((spec.flags & OUTPUT_LEFT) && spec.padding > 0) {
            while (spec.padding--)
                emit_output(emit, spec_address, ' ', selector);
        }
    }
    return spec.written;
}

/* 0xece90, 30 bytes. Forget the received network segments: clear the 16
 * bytes at 0x13577c and the segment count. */
void clear_network_segments(void)
{
    guest_fn_b3fb0(0x0013577cu, 0, 0x10);
    g_network_segment_count = 0;
}
