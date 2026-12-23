/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The scanf family of the C library. */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/scan_string.h"

/* 0xdf26f, 33 bytes. sscanf(str, fmt, ...) (cdecl, variadic; all arguments on the stack). */
int32_t sscanf_df26f(ef_addr32 str, ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t arg_cursor;
    int32_t r;

    va_start(ap, fmt);
    arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    r = sscanf_core_df248(str, fmt, (uint32_t)(uintptr_t)&arg_cursor);
    va_end(ap);
    return r;
}

/* 0x1084d3, 545 bytes. scanf core: walk the format string (EDX) against the input stream object (EAX) with the va_list cursor in EBX, dispatching %d %i %o %u %x %X %p to the integer reader, %e %E %f %g %G to the float reader, %s %[ %c %n and %%; returns the number of assigned items, or -1 when nothing was assigned and the stream hit EOF. */
int32_t scanf_core_1084d3(uint32_t eax, uint32_t edx, uint32_t ebx)
{
    uint32_t obj = eax;
    uint32_t fmt = edx;
    uint32_t vap = ebx;
    uint32_t fmt_cell;
    int32_t consumed = 0;
    int32_t assigned = 0;
    int32_t r;
    uint32_t c;
    uint32_t conv;

    EF_U8(obj + 0x10u) &= 0xfdu;
    for (;;) {
        c = EF_U8(fmt);
        fmt++;
        if (c == 0u)
            goto done;
        if (EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 2u) {
            consumed += (int32_t)skip_and_dispatch_1087cd(obj);
            goto next;
        }
        if (c != 0x25u) {
            r = (int32_t)guest_callptr_eax_ret_x(EF_U32(obj), obj);
            if ((uint32_t)r == c) {
                consumed++;
                goto next;
            }
            if (!(EF_U8(obj + 0x10u) & 2u))
                guest_callptr_eaxedx_x(EF_U32(obj + 4u), (uint32_t)r, obj);
            goto done;
        }
        fmt = parse_format_modifiers_1086f4(fmt, obj);
        conv = EF_U8(fmt);
        if (conv != 0u)
            fmt++;
        switch (conv) {
        case 0x64: r = scanf_integer_108ddb(obj, vap, 10u, 1u); break;
        case 0x69: r = scanf_integer_108ddb(obj, vap, 0u, 1u); break;
        case 0x6f: r = scanf_integer_108ddb(obj, vap, 8u, 1u); break;
        case 0x75: r = scanf_integer_108ddb(obj, vap, 10u, 0u); break;
        case 0x70:
        case 0x78:
        case 0x58: r = scanf_integer_108ddb(obj, vap, 16u, 1u); break;
        case 0x65:
        case 0x66:
        case 0x67:
        case 0x45:
        case 0x47: r = scanf_float_108afd(obj, vap); break;
        case 0x73: r = (int32_t)scanf_string_108888(obj, vap); break;
        case 0x5b:
            fmt_cell = fmt;
            r = (int32_t)scanf_set_108a17(obj, vap, (uint32_t)(uintptr_t)&fmt_cell);
            fmt = fmt_cell;
            break;
        case 0x63: r = (int32_t)scanf_char_108802(obj, vap); break;
        case 0x6e:
            scanf_store_count_108976(obj, vap, (uint32_t)consumed);
            goto next;
        case 0x25:
            r = (int32_t)guest_callptr_eax_ret_x(EF_U32(obj), obj);
            if ((uint32_t)r != conv) {
                if (!(EF_U8(obj + 0x10u) & 2u))
                    guest_callptr_eaxedx_x(EF_U32(obj + 4u), (uint32_t)r, obj);
                goto done;
            }
            consumed++;
            goto next;
        default:
            goto next;
        }
        if (r <= 0)
            goto done;
        consumed += r;
        if (EF_U8(obj + 0x10u) & 1u)
            assigned++;
next:
        if (EF_U8(obj + 0x10u) & 2u)
            break;
    }
    if (EF_U8(fmt) == 0x25u) {
        fmt = parse_format_modifiers_1086f4(fmt + 1u, obj);
        if (EF_U8(fmt) == 0x6eu)
            scanf_store_count_108976(obj, vap, (uint32_t)consumed);
    }
done:
    if (assigned == 0 && (EF_U8(obj + 0x10u) & 2u))
        return -1;
    return assigned;
}

/* 0x1087cd, 53 bytes. Pull characters through the reader at [obj] until one is not in the class-2 skip set (table 0x195af0, indexed by char+1), counting skipped ones; unless bit 1 of obj+0x10 is set, then hand the character to [obj+4]. Returns the skip count. */
uint32_t skip_and_dispatch_1087cd(uint32_t obj)
{
    uint32_t skipped = 0u;
    uint32_t ch;
    for (;;) {
        ch = guest_callptr_eax_ret_x(EF_U32(obj), obj);
        if ((EF_U8(0x00195af0u + ((ch + 1u) & 0xffu)) & 2u) == 0u)
            break;
        skipped++;
    }
    if ((EF_U8(obj + 0x10u) & 2u) == 0u)
        guest_callptr_eaxedx_x(EF_U32(obj + 4u), ch, obj);
    return skipped;
}

/* Fetch the next destination pointer (offset only; segment dropped) from the va_list cell at vap, advancing it by 8 for far (flag 4) or 4 otherwise. */
static uint32_t scanf_fetch_dest(uint32_t flags, uint32_t vap)
{
    uint32_t va = EF_U32(vap);
    uint32_t step = (flags & 4u) ? 8u : 4u;
    EF_U32(vap) = va + step;
    return EF_U32(va);
}

/* 0x108802, 134 bytes. scanf %c: read up to width (default 1) characters through [obj], storing bytes (words with flag 0x20) at the destination; returns the number read. */
uint32_t scanf_char_108802(uint32_t eax, uint32_t edx)
{
    uint32_t obj = eax;
    uint32_t dest = 0u;
    uint32_t width;
    uint32_t count = 0u;
    uint32_t c;
    if (EF_U8(obj + 0x10u) & 1u)
        dest = scanf_fetch_dest(EF_U8(obj + 0x10u), edx);
    width = EF_U32(obj + 0xcu);
    if (width == 0xffffffffu)
        width = 1u;
    while ((int32_t)width > 0) {
        c = guest_callptr_eax_ret_x(EF_U32(obj), obj);
        if (EF_U8(obj + 0x10u) & 2u)
            break;
        count++;
        width--;
        if (EF_U8(obj + 0x10u) & 1u) {
            if (EF_U8(obj + 0x10u) & 0x20u) {
                EF_U16(dest) = (uint16_t)c;
                dest += 2u;
            } else {
                EF_U8(dest) = (uint8_t)c;
                dest += 1u;
            }
        }
    }
    return count;
}

/* 0x108888, 238 bytes. scanf %s: skip leading whitespace, then copy non-whitespace characters (bytes, or words with flag 0x20) and NUL-terminate; returns the count. */
uint32_t scanf_string_108888(uint32_t eax, uint32_t edx)
{
    uint32_t obj = eax;
    uint32_t size = (EF_U8(obj + 0x10u) & 0x20u) ? 2u : 1u;
    uint32_t dest = 0u;
    uint32_t count = 0u;
    uint32_t c;
    uint32_t w;
    if (EF_U8(obj + 0x10u) & 1u)
        dest = scanf_fetch_dest(EF_U8(obj + 0x10u), edx);
    for (;;) {
        c = guest_callptr_eax_ret_x(EF_U32(obj), obj);
        if ((EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 2u) == 0u)
            break;
        /* ORIGINAL BUG: skipped whitespace is counted in the result. */
        count++;
    }
    if (EF_U8(obj + 0x10u) & 2u) {
        count = 0u;
    } else {
        w = EF_U32(obj + 0xcu);
        EF_U32(obj + 0xcu) = w - 1u;
        for (;;) {
            if (w == 0u) {
                guest_callptr_eaxedx_x(EF_U32(obj + 4u), c, obj);
                break;
            }
            count++;
            if (EF_U8(obj + 0x10u) & 1u) {
                if (size == 1u)
                    EF_U8(dest) = (uint8_t)c;
                else
                    EF_U16(dest) = (uint16_t)c;
                dest += size;
            }
            c = release_ref_108ffa(obj);
            if (c == 0xffffffffu)
                break;
            if (EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 2u) {
                guest_callptr_eaxedx_x(EF_U32(obj + 4u), c, obj);
                break;
            }
            w = 1u;
        }
    }
    if ((EF_U8(obj + 0x10u) & 1u) && (int32_t)count > 0) {
        if (size == 1u)
            EF_U8(dest) = 0u;
        else
            EF_U16(dest) = 0u;
    }
    return count;
}

/* 0x108976, 94 bytes. Store the running character count in EBX through the next destination pointer (16-bit when flag 0x10, else 32-bit) when the store flag (obj+0x10 bit 0) is set. */
void scanf_store_count_108976(uint32_t eax, uint32_t edx, uint32_t ebx)
{
    uint32_t flags = EF_U8(eax + 0x10u);
    uint32_t dest;
    if ((flags & 1u) == 0u)
        return;
    dest = scanf_fetch_dest(flags, edx);
    if (EF_U8(eax + 0x10u) & 0x10u)
        EF_U16(dest) = (uint16_t)ebx;
    else
        EF_U32(dest) = ebx;
}

/* 0x108a17, 230 bytes. scanf %[...]: EBX points at the format cursor just past '['; build the (optionally '^'-negated) set, then copy matching characters to the destination and NUL-terminate; returns the count. */
uint32_t scanf_set_108a17(uint32_t eax, uint32_t edx, uint32_t ebx)
{
    uint32_t obj = eax;
    uint8_t set[0x20];
    uint32_t neg = (EF_U8(EF_U32(ebx)) == 0x5eu) ? 1u : 0u;
    uint32_t dest = 0u;
    uint32_t count = 0u;
    uint32_t width;
    uint32_t c;
    if (neg)
        EF_U32(ebx) = EF_U32(ebx) + 1u;
    EF_U32(ebx) = build_char_set(EF_U32(ebx), (uint32_t)(uintptr_t)set);
    if (EF_U8(obj + 0x10u) & 1u)
        dest = scanf_fetch_dest(EF_U8(obj + 0x10u), edx);
    width = EF_U32(obj + 0xcu);
    while (width != 0u) {
        uint32_t absent;
        c = guest_callptr_eax_ret_x(EF_U32(obj), obj);
        if (EF_U8(obj + 0x10u) & 2u)
            break;
        absent = ((set[(c >> 3) & 0x1fu] & EF_U8(0x00195c58u + (c & 7u))) == 0u) ? 1u : 0u;
        if (absent != neg) {
            guest_callptr_eaxedx_x(EF_U32(obj + 4u), c, obj);
            break;
        }
        count++;
        width--;
        if (EF_U8(obj + 0x10u) & 1u) {
            EF_U8(dest) = (uint8_t)c;
            dest++;
        }
    }
    if ((EF_U8(obj + 0x10u) & 1u) && (int32_t)count > 0)
        EF_U8(dest) = 0u;
    return count;
}

/* 0x108afd, 734 bytes. scanf floating-point conversion: skip whitespace, collect sign, integer digits, '.' fraction and e/E exponent into a local text buffer, convert it with the atof routine at [0x17d49c] and store a float (default), double (flags 0x20/0x40) or, with flag 0x10, a 16.16 fixed-point value; returns the number of characters consumed, or 0. */
int32_t scanf_float_108afd(uint32_t eax, uint32_t edx)
{
    uint32_t obj = eax;
    uint32_t vap = edx;
    uint8_t buf[0x50];
    uint32_t dbl[2];
    uint32_t fix = 0u;
    uint32_t skipped = 0u;
    int32_t count = 0;
    uint32_t pos = 0u;
    uint32_t c;
    uint32_t w;
    int had_int = 0;

    for (;;) {
        c = guest_callptr_eax_ret_x(EF_U32(obj), obj);
        if ((EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 2u) == 0u)
            break;
        skipped++;
    }
    if (EF_U8(obj + 0x10u) & 2u)
        goto finish;
    w = EF_U32(obj + 0xcu);
    EF_U32(obj + 0xcu) = w - 1u;
    if (w == 0u)
        goto do_unget;
    if (c == 0x2bu || c == 0x2du) {
        buf[pos++] = (uint8_t)c;
        skipped++;
        c = release_ref_108ffa(obj);
        if (c == 0xffffffffu)
            goto finish;
    }
    if ((EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 0x20u) == 0u && c != 0x2eu)
        goto do_unget;
    while (EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 0x20u) {
        had_int = 1;
        buf[pos++] = (uint8_t)c;
        if (EF_U8(obj + 0x10u) & 0x10u)
            fix = (fix & 0xffffu) | ((((fix >> 16) * 10u + c - 0x30u) & 0xffffu) << 16);
        count++;
        c = release_ref_108ffa(obj);
        if (c == 0xffffffffu)
            goto finish;
    }
    if (c == 0x2eu) {
        buf[pos++] = (uint8_t)c;
        c = release_ref_108ffa(obj);
        if (c == 0xffffffffu)
            goto finish;
        if (!had_int && (EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 0x20u) == 0u)
            goto do_unget;
        count++;
        while (EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 0x20u) {
            count++;
            buf[pos++] = (uint8_t)c;
            c = release_ref_108ffa(obj);
            if (c == 0xffffffffu)
                break;
        }
        if (EF_U8(obj + 0x10u) & 0x10u) {
            uint32_t frac = 0u;
            uint32_t p = pos;
            for (;;) {
                p--;
                if (buf[p] == 0x2eu)
                    break;
                /* ORIGINAL BUG: the digit is written to byte 2 of the accumulator
                   instead of being added, so only the last digit scaled by
                   65536 / 10 survives. */
                frac = (frac & 0xff00ffffu) | ((uint32_t)(uint8_t)(buf[p] - 0x30u) << 16);
                frac /= 10u;
            }
            fix = (fix & 0xffff0000u) | (frac & 0xffffu);
        }
        if (c == 0xffffffffu)
            goto finish;
    }
    if (EF_U8(obj + 0x10u) & 0x10u)
        goto do_unget;
    if (c == 0x65u || c == 0x45u) {
        count++;
        buf[pos++] = (uint8_t)c;
        c = release_ref_108ffa(obj);
        if (c == 0xffffffffu)
            goto finish;
        if (c == 0x2bu || c == 0x2du) {
            count++;
            buf[pos++] = (uint8_t)c;
            c = release_ref_108ffa(obj);
            if (c == 0xffffffffu)
                goto finish;
        }
        if ((EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 0x20u) == 0u) {
            count = 0;
            goto do_unget;
        }
        for (;;) {
            count++;
            buf[pos++] = (uint8_t)c;
            c = release_ref_108ffa(obj);
            if (c == 0xffffffffu)
                goto finish;
            if ((EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 0x20u) == 0u)
                break;
        }
    }
do_unget:
    guest_callptr_eaxedx_x(EF_U32(obj + 4u), c, obj);
finish:
    if (count > 0) {
        count += (int32_t)skipped;
        if (EF_U8(obj + 0x10u) & 1u) {
            uint32_t flags;
            uint32_t dest;
            buf[pos] = 0;
            if (EF_U8(obj + 0x10u) & 0x10u) {
                if (buf[0] == 0x2du)
                    fix = 0u - fix;
            } else {
                guest_callptr_eaxedx_x(g_float_input_conversion, ef_guest_address(buf), ef_guest_address(dbl));
            }
            flags = EF_U8(obj + 0x10u);
            dest = scanf_fetch_dest(flags, vap);
            if (flags & 0x10u) {
                EF_U32(dest) = fix;
            } else if (flags & 0x60u) {
                EF_U32(dest) = dbl[0];
                EF_U32(dest + 4u) = dbl[1];
            } else {
                EF_U32(dest) = double_bits_to_float_118b10(dbl[0], dbl[1]);
            }
        }
    }
    return count;
}

/* 0xdf21b, 41 bytes. Read the next byte or set the end-of-input flag. */
int32_t read_stream_byte_df21b(ef_addr32 stream)
{
    ef_scan_string *input = ef_guest_memory_ptr(stream);
    uint32_t value = EF_U8(input->cursor);

    if (value != 0) {
        ++input->cursor;
        return (int32_t)value;
    }
    input->flags |= 2u;
    return -1;
}

/* 0xdf244, 4 bytes. Push back one byte by rewinding the string cursor. */
void scan_stream_unget_df244(uint32_t character, ef_addr32 stream)
{
    ef_scan_string *input = ef_guest_memory_ptr(stream);

    (void)character;
    --input->cursor;
}

/* 0xdf248, 39 bytes. Set up the callbacks for scanning a string. */
int32_t sscanf_core_df248(uint32_t string, uint32_t format, uint32_t arguments)
{
    ef_scan_string input;

    input.read = EF_CODE_ADDRESS(read_stream_byte_df21b, 0x000df21bu);
    input.unget = EF_CODE_ADDRESS(scan_stream_unget_df244, 0x000df244u);
    input.cursor = string;
    input.width = 0u;
    input.flags = 0u;
    input.reserved[0] = 0u;
    input.reserved[1] = 0u;
    input.reserved[2] = 0u;
    return scanf_core_1084d3(ef_guest_address(&input), format, arguments);
}

/* 0x1089d4, 67 bytes. Build a 256-bit set at EDX from the bytes of the string at EAX up to ']'. */
ef_addr32 build_char_set(ef_addr32 text, ef_addr32 set)
{
    uint32_t c;
    guest_fn_b3fb0(set, 0, 0x20);
    c = EF_U8(text);
    ++text;
    if (c == 0)
        return text;
    do { /* a leading ']' belongs to the set */
        EF_U8(set + (c >> 3)) |= EF_U8(0x00195c58u + (c & 7u));
        c = EF_U8(text);
        if (c == 0)
            return text;
        ++text;
    } while (c != 0x5du);
    return text;
}

/* 0x108fd3, 39 bytes. Hex digit value of a character, or 0x10. */
int32_t hex_digit_value(int32_t c)
{
    if (c >= 0x30 && c <= 0x39)
        return c - 0x30;
    c = to_lower_ascii(c);
    if (c >= 0x61 && c <= 0x66)
        return c - 0x57;
    return 0x10;
}
