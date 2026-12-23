/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Words and commands of a text script. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x50c70, 51 bytes. Set the script scanner back to the start of the loaded
 * text file. */
void rewind_script_text(void)
{
    uint8_t value;

    g_text_scan_cursor = g_mission_file_block;
    g_text_line_count = 0;
    g_script_line_peeked = 0;
    value = EF_U8(0x00185120u);
    g_text_line_column = 0;
    g_text_line_buffer[0] = value;
    EF_U8(0x001a5968u) = value;
}

static int is_separator_a(uint8_t c)
{
    return c == 0x20 || c == 0x28 || c == 0x09 || c == 0x2c || c == 0x29 || c == 0x23;
}

static int is_separator_b(uint8_t c)
{
    return c == 0x20 || c == 0x09 || c == 0x0d || c == 0x2c || c == 0x28 || c == 0x29 || c == 0x23;
}

/* 0x50d04, 152 bytes. Copy the next token of the command line (0x1a5986) to 0x1a5968. */
void next_token_50d04(void)
{
    int16_t position = (int16_t)g_text_line_column;
    int16_t length = 0;
    int32_t at;

    while (is_separator_a(EF_U8(0x001a5986u + (uint32_t)(int32_t)position)))
        position++;
    for (;;) {
        EF_U8(0x001a5968u + (uint32_t)(int32_t)length) = EF_U8(0x001a5986u + (uint32_t)(int32_t)position);
        length++;
        at = length;
        position++;
        if (is_separator_b(EF_U8(0x001a5967u + (uint32_t)at)) || !(at < 0x1d))
            break;
    }
    EF_U8(0x001a5967u + (uint32_t)(int32_t)length) = 0;
    g_text_line_column = (uint16_t)position;
}

/* 0x50dc8, 31 bytes. Does the text at 0x1a5968 end in ':'? */
uint32_t text_ends_with_colon_50dc8(void)
{
    int16_t length = (int16_t)strlen_ds(0x001a5968u);

    return EF_U8(0x001a5967u + (uint32_t)(int32_t)length) == 0x3au;
}

/* 0x50e84, 69 bytes. Wait for a key other than 0x3b with a long enough name, then handle it. */
uint32_t wait_command_50e84(void)
{
    for (;;) {
        copy_next_text_line();
        if (g_text_line_buffer[0] == 0x3bu)
            continue;
        if (strlen_ds(0x001a5986u) < 3u)
            continue;
        break;
    }
    next_token_50d04();
    g_script_line_peeked = 0;
    if ((text_ends_with_colon_50dc8() & 0xffffu) != 0)
        return 0;
    transform_string_1a5968();
    return 1;
}

/* 0x50f54, 117 bytes. Dispatch the current word through the 10-byte command table. */
uint8_t dispatch_command_50f54(uint8_t mask)
{
    int16_t i = 0;

    if ((uint32_t)guest_strcmp(0x00185124u, 0x001a5968u) == 0)
        return 4;
    for (;;) {
        ef_addr32 entry = 0x00127b34u + (uint32_t)((int32_t)i * 10);
        ef_addr32 name = EF_U32(entry);

        if (name == 0)
            return 2;
        if ((uint32_t)guest_strcmp(name, 0x001a5968u) == 0) {
            if ((EF_U8(entry + 8u) & mask) == 0)
                return 1;
            guest_callptr0_x(EF_U32(entry + 4u));
            return 3;
        }
        i++;
    }
}

/* 0x50fcc, 193 bytes. Skip script lines until the current word equals the given name or the end marker. */
void skip_to_word_50fcc(ef_addr32 name)
{
    g_text_scan_cursor = g_mission_file_block;
    g_text_line_count = 0;
    do {
        copy_next_text_line();
    } while (g_text_line_buffer[0] == 0x3b || guest_string_length(0x001a5986u) < 3);
    next_token_50d04();
    while ((uint32_t)guest_strcmp(name, 0x001a5968u) != 0 && (uint32_t)guest_strcmp(0x001a5968u, 0x00185128u) != 0) {
        do {
            copy_next_text_line();
        } while (g_text_line_buffer[0] == 0x3b || guest_string_length(0x001a5986u) < 3);
        next_token_50d04();
    }
    if ((uint32_t)guest_strcmp(0x001a5968u, 0x00185128u) == 0 && (uint32_t)guest_strcmp(name, 0x00185128u) != 0)
        guest_report_parser_enum_error(0x00185130u, name, 0);
}

/* 0x52128, 57 bytes. */
void note_extension_52128(void)
{
    EF_U8(0x001a5a99u) = 1;
    next_token_50d04();
    if (EF_U8(0x001a5968u) == 0x2e && strlen_ds(0x001a5968u) < 5u)
        copy_string_9d749(0x001a5a1cu, 0x001a5968u);
}

/* 0x50d9c, 41 bytes. Pass each nonzero byte of the string at 0x1a5968
 * through 0xe7835 in place until the terminating zero. */
void transform_string_1a5968(void)
{
    uint16_t i = 0;
    for (;;) {
        int16_t index = (int16_t)i;
        ef_addr32 address = 0x001a5968u + (uint32_t)(int32_t)index;
        if (EF_U8(address) == 0)
            break;
        ++i;
        EF_U8(address) = (uint8_t)to_lower_ascii(EF_U8(address));
    }
}
