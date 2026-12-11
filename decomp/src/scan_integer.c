/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/scan_string.h"

enum {
    SCAN_ASSIGN = 0x01,
    SCAN_END_OF_INPUT = 0x02,
    SCAN_FAR_ARGUMENT = 0x04,
    SCAN_STORE_WORD = 0x10,
    SCAN_COLON_GROUP = 0x80,
    SCAN_SPACE_CLASS = 0x02
};

#ifdef __WATCOMC__
typedef union {
    struct {
        ef_addr32 offset;
        uint16_t selector;
    } address;
    uint16_t __far *word;
    uint32_t __far *dword;
} ef_scan_far_destination;

EF_STATIC_ASSERT(scan_far_selector, offsetof(ef_scan_far_destination, address.selector) == 4);
#endif

static void store_scanned_integer(ef_addr32 arguments, uint8_t flags, uint32_t value)
{
    ef_addr32 slot = EF_U32(arguments);
    ef_addr32 destination;

    EF_U32(arguments) = slot + ((flags & SCAN_FAR_ARGUMENT) ? 8u : 4u);
    destination = EF_U32(slot);
#ifdef __WATCOMC__
    if (flags & SCAN_FAR_ARGUMENT) {
        ef_scan_far_destination far_destination;

        far_destination.address.offset = destination;
        far_destination.address.selector = EF_U16(slot + 4u);
        if (flags & SCAN_STORE_WORD)
            *far_destination.word = (uint16_t)value;
        else
            *far_destination.dword = value;
        return;
    }
#endif
    if (flags & SCAN_STORE_WORD)
        EF_U16(destination) = (uint16_t)value;
    else
        EF_U32(destination) = value;
}

/* 0x108ddb. Convert an integer through the scanner's read and unread
 * callbacks, maintaining the caller's width and destination cursors. */
int32_t scanf_integer_108ddb(ef_addr32 stream, ef_addr32 arguments,
                            int32_t base, uint32_t allow_sign)
{
    ef_scan_string *input = ef_guest_memory_ptr(stream);
    uint32_t character;
    uint32_t sign = '+';
    uint32_t value = 0;
    uint32_t leading = 0;
    uint32_t digits = 0;
    int32_t digit;

    do {
        character = guest_callptr_eax_ret_x(input->read, stream);
        if (!(g_character_class_table[(uint8_t)(character + 1u)] & SCAN_SPACE_CLASS))
            break;
        ++leading;
    } while (1);
    if (input->flags & SCAN_END_OF_INPUT)
        goto finish;
    if (input->width-- == 0)
        goto unread;

    if (allow_sign && (character == '+' || character == '-')) {
        sign = character;
        ++leading;
        character = release_ref_108ffa(stream);
        if (character == UINT32_MAX)
            goto finish;
    }

    if ((base == 0 || base == 16) && character == '0') {
        digits = 1;
        character = release_ref_108ffa(stream);
        if (character == UINT32_MAX)
            goto finish;
        if (character == 'x' || character == 'X') {
            leading += 2;
            character = release_ref_108ffa(stream);
            digits = 0;
            if (character == UINT32_MAX)
                goto finish;
            base = 16;
        } else if (base == 0) {
            base = 8;
        }
    } else if (base == 0) {
        base = 10;
    }

    while ((digit = hex_digit_value((int32_t)character)) < base) {
        value = value * (uint32_t)base + (uint32_t)digit;
        ++digits;
        character = release_ref_108ffa(stream);
        if (character == UINT32_MAX)
            goto finish;
    }
    if (character == ':' && (input->flags & SCAN_COLON_GROUP)) {
        do {
            ++digits;
            character = release_ref_108ffa(stream);
            if (character == UINT32_MAX)
                goto finish;
            digit = hex_digit_value((int32_t)character);
            if (digit >= base)
                break;
            value = value * (uint32_t)base + (uint32_t)digit;
        } while (1);
    }

unread:
    guest_callptr_eaxedx_x(input->unget, character, stream);

finish:
    if ((int32_t)digits > 0) {
        digits += leading;
        if (input->flags & SCAN_ASSIGN)
            store_scanned_integer(arguments, input->flags, sign == '-' ? 0u - value : value);
    }
    return (int32_t)digits;
}
