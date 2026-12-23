/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Buffered text files read by character and by word. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9d114, 90 bytes. Allocate and initialise a 0x56c-byte stream record bound to an owner. */
ef_addr32 new_stream_9d114(uint32_t owner)
{
    ef_addr32 record = guest_fn_9d060(0x56cu);

    EF_U32(record + 0x55cu) = 0;
    EF_U32(record + 0x558u) = 0;
    EF_U16(record + 0x556u) = 0;
    EF_U32(record + 0x552u) = 0;
    EF_U8(record) = 0;
    EF_U8(record + 0x400u) = 0;
    EF_U32(record + 0x564u) = 0;
    EF_U32(record + 0x568u) = 0x0009d084u;
    EF_U32(record + 0x560u) = owner;
    return record;
}

/* 0x9d170, 118 bytes. Read the next byte of a buffered stream, skipping CRs; 0 at end of data. */
uint8_t read_stream_char_9d170(ef_addr32 stream)
{
    for (;;) {
        uint32_t position;
        uint8_t c;

        if ((int32_t)EF_U32(stream + 0x55cu) >= (int32_t)EF_U32(stream + 0x558u)) {
            uint32_t count;

            EF_U32(stream + 0x55cu) = 0;
            count = guest_fn_9cde8(stream + 0x451u, 0x100u, EF_U32(stream + 0x560u));
            EF_U32(stream + 0x558u) = count;
            if (count == 0)
                EF_U8(stream + 0x451u) = 0;
        }
        position = EF_U32(stream + 0x55cu);
        EF_U32(stream + 0x55cu) = position + 1u;
        c = EF_U8(stream + position + 0x451u);
        if (c == 0x0d)
            continue;
        if (c == 0x1a || c == 0xff)
            return 0;
        return c;
    }
}

/* 0x9d278, 263 bytes. Read the next token (blank/comma separated, optionally quoted, at most 0x50 bytes) from the text at ctx using the cursor at +0x556 into the buffer at +0x400; a leading ';' blanks the token. */
void read_next_token_9d278(ef_addr32 ctx)
{
    uint32_t n = 0;
    uint8_t c;

    for (;;) {
        c = EF_U8(ctx + (uint32_t)(int32_t)EF_S16(ctx + 0x556u));
        if (c != 0x20 && c != 0x2c && c != 0x09)
            break;
        EF_U16(ctx + 0x556u) = (uint16_t)(EF_U16(ctx + 0x556u) + 1u);
    }
    if (c == 0x22) {
        EF_U16(ctx + 0x556u) = (uint16_t)(EF_U16(ctx + 0x556u) + 1u);
        for (;;) {
            ef_addr32 p = ctx + (uint32_t)(int32_t)EF_S16(ctx + 0x556u);
            int16_t cur;

            if (EF_U8(p) == 0x22 || EF_U8(p) == 0 || (int32_t)n >= 0x50)
                break;
            cur = EF_S16(ctx + 0x556u);
            EF_U16(ctx + 0x556u) = (uint16_t)(cur + 1);
            EF_U8(ctx + n + 0x400u) = EF_U8(ctx + (uint32_t)(int32_t)cur);
            n++;
        }
        if (EF_U8(ctx + (uint32_t)(int32_t)EF_S16(ctx + 0x556u)) == 0x22)
            EF_U16(ctx + 0x556u) = (uint16_t)(EF_U16(ctx + 0x556u) + 1u);
    } else {
        for (;;) {
            uint8_t b = EF_U8(ctx + (uint32_t)(int32_t)EF_S16(ctx + 0x556u));
            int16_t cur;

            if (b == 0x20 || b == 0x09 || b == 0 || b == 0x2c || (int32_t)n >= 0x50)
                break;
            cur = EF_S16(ctx + 0x556u);
            EF_U16(ctx + 0x556u) = (uint16_t)(cur + 1);
            EF_U8(ctx + n + 0x400u) = EF_U8(ctx + (uint32_t)(int32_t)cur);
            n++;
        }
    }
    EF_U8(ctx + n + 0x400u) = 0;
    if (EF_U8(ctx + 0x400u) == 0x3b)
        EF_U8(ctx + 0x400u) = 0;
}

/* 0x9d1e8..0x9d274: Read one text line into the beginning of the 0x56c-byte
 * stream. Leading spaces/tabs and CRs are removed. Semicolon comments and
 * empty non-EOF lines are skipped, while the physical line count at +0x552
 * advances even for skipped lines. Preserve the original 0x400-byte length
 * check and its error callback before a too-long line is written. */
void read_text_line_9d1e8(ef_addr32 stream)
{
    for (;;) {
        uint32_t length = 0;
        uint8_t c;

        EF_U16(stream + 0x556u) = 0;
        c = read_stream_char_9d170(stream);
        while (c == ' ' || c == '\t')
            c = read_stream_char_9d170(stream);
        while (c != 0 && c != '\n') {
            if (length >= 0x400u)
                guest_callptr1_x(g_gui_error_hook, 0x0018b1f0u);
            EF_U8(stream + length) = c;
            ++length;
            c = read_stream_char_9d170(stream);
        }
        EF_U8(stream + length) = 0;
        EF_U32(stream + 0x552u)++;
        if (EF_U8(stream) == ';' || (EF_U8(stream) == 0 && c != 0))
            continue;
        return;
    }
}

/* 0x9d4cd, 87 bytes. atoi: skip class-2 characters, optional sign, class-0x20 digits. */
int32_t parse_int(ef_addr32 text)
{
    int32_t value = 0;
    uint8_t sign;
    while (EF_U8(0x00195af0u + (uint8_t)(EF_U8(text) + 1u)) & 2u)
        ++text;
    sign = EF_U8(text);
    if (sign == 0x2b || sign == 0x2d)
        ++text;
    while (EF_U8(0x00195af0u + (uint8_t)(EF_U8(text) + 1u)) & 0x20u) {
        value = value * 10 + (int32_t)EF_U8(text) - 0x30;
        ++text;
    }
    return sign == 0x2d ? -value : value;
}

/* 0x9d964, 42 bytes. Parse the decimal digits at text. */
uint32_t parse_decimal_9d964(ef_addr32 text)
{
    uint32_t previous = 0x30;
    uint32_t value = 0;
    uint32_t current;

    do {
        value = value * 10u + previous - 0x30u;
        current = EF_U8(text++);
        previous = current;
    } while ((int32_t)current >= 0x30 && (int32_t)current <= 0x39);
    return value;
}

/* 0x9da50, 47 bytes. Skip to the end of the current line and past the line break. */
ef_addr32 skip_line_9da50(ef_addr32 text)
{
    if (EF_U8(text) != 0) {
        for (;;) {
            uint32_t c = EF_U8(text);
            uint8_t next;

            if (c == 0xd || c == 0xa)
                break;
            next = EF_U8(text + 1u);
            text++;
            if (next == 0)
                break;
        }
    }
    while (EF_U8(text) == 0xd || EF_U8(text) == 0xa)
        text++;
    return text;
}

/* 0xcc76d, 87 bytes. Same as 0x9d4cd. */
int32_t parse_int_cc76d(ef_addr32 text)
{
    return parse_int(text);
}
