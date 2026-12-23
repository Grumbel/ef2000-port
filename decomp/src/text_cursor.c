/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lines, words and numbers read from text in memory. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1091e0, 28 bytes. verified: diff+capture+replays. Remove CRs in place. */
ef_addr32 strip_cr_inplace(ef_addr32 text)
{
    ef_addr32 dst = text;
    uint8_t c;
    for (;;) {
        c = EF_U8(text);
        if (c == 0x0d) {
            ++text;
            continue;
        }
        ++dst;
        ++text;
        EF_U8(dst - 1u) = c;
        if (c == 0)
            return text;
    }
}

/* 0x1091fc, 46 bytes. Copy one line from EDX to EAX, consuming the newline; returns the source after it. */
ef_addr32 copy_line(ef_addr32 destination, ef_addr32 source)
{
    while (EF_U8(source) != 0 && EF_U8(source) != 0x0a) {
        EF_U8(destination) = EF_U8(source);
        ++source;
        ++destination;
    }
    if (EF_U8(source) == 0x0a)
        ++source;
    EF_U8(destination) = 0;
    return source;
}

/* 0x109284, 41 bytes. Advance *pointer over characters whose class-table entry (0x195af0[c+1]) has bit 2. */
void skip_class_chars(ef_addr32 pointer)
{
    ef_addr32 p = EF_U32(pointer);
    while (EF_U8(0x00195af0u + (uint8_t)(EF_U8(p) + 1u)) & 2u)
        ++p;
    EF_U32(pointer) = p;
}

/* 0x1092b0, 119 bytes. Skip blanks, parse a decimal number at *cursor, skip blanks again and store the new cursor. */
uint32_t parse_decimal_1092b0(ef_addr32 cursor)
{
    ef_addr32 cur = EF_U32(cursor);
    uint32_t value = 0;

    skip_class_chars((uint32_t)(uintptr_t)&cur);
    while (EF_U8(0x00195af0u + (uint8_t)(EF_U8(cur) + 1u)) & 0x20u) {
        value = value * 10u + EF_U8(cur) - 0x30u;
        cur++;
    }
    skip_class_chars((uint32_t)(uintptr_t)&cur);
    EF_U32(cursor) = cur;
    return value;
}

/* 0x10934c, 138 bytes. Skip blanks and copy an identifier (class bits 0xe0 or '_') at *cursor into dest, NUL-terminated. */
void copy_identifier_10934c(ef_addr32 dest, ef_addr32 cursor)
{
    ef_addr32 cur = EF_U32(cursor);

    skip_class_chars((uint32_t)(uintptr_t)&cur);
    if ((EF_U8(0x00195af0u + (uint8_t)(EF_U8(cur) + 1u)) & 0xe0u) != 0 || EF_U8(cur) == 0x5f) {
        do {
            EF_U8(dest) = EF_U8(cur);
            cur++;
            dest++;
        } while ((EF_U8(0x00195af0u + (uint8_t)(EF_U8(cur) + 1u)) & 0xe0u) != 0 || EF_U8(cur) == 0x5f);
        skip_class_chars((uint32_t)(uintptr_t)&cur);
    }
    EF_U8(dest) = 0;
    EF_U32(cursor) = cur;
}
