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

/* 0x109070, 19 bytes. Point the text editor at TEXT, CARET and INSERT_MODE
 * with the length LIMIT and give it the last key pressed. */
uint32_t edit_text_with_last_key(ef_addr32 text, ef_addr32 caret,
                                      ef_addr32 insert_mode, uint32_t limit)
{
    set_settings_e6120(text, caret, insert_mode, limit, 0);
    return edit_buffer_key_e6144(g_key_scancode);
}

/* 0x10922c, 85 bytes. Lowercase a name, plant it as a sentinel entry of the 8-byte table at 0x4dd898 and store the value of the first matching entry at 0x4dd890. */
void select_table_entry_10922c(ef_addr32 name)
{
    uint32_t idx = EF_U32(0x004dd894u);
    uint32_t tbl = EF_U32(0x004dd898u);
    int32_t off = -8;
    lowercase_string(name);
    EF_U32(tbl + idx * 8u - 4u) = 0x0010922cu;
    EF_U32(tbl + idx * 8u - 8u) = name;
    do {
        off += 8;
    } while ((uint32_t)guest_strcmp(EF_U32(EF_U32(0x004dd898u) + (uint32_t)off), name) != 0u);
    EF_U32(0x004dd890u) = EF_U32(EF_U32(0x004dd898u) + (uint32_t)off + 4u);
}

/* 0x109328, 36 bytes. Check that the byte at *cursor equals expected (printing a message through 0x132a74 if not) and advance the cursor. */
void expect_byte_109328(ef_addr32 cursor, uint32_t expected)
{
    uint32_t p = EF_U32(cursor);
    if ((uint8_t)expected != EF_U8(p))
        guest_callptr2_x(g_gui_error_hook, 0x00194ffcu, expected & 0xffu);
    EF_U32(cursor) = p + 1u;
}

/* 0x109440, 10 bytes. Turn the pilot's inputs into control demands
 * (0x10944c) and update the control response (0x118b60). */
void step_flight_controls(void)
{
    guest_fn_10944c_s();
    update_flight_control_response();
}

#ifdef EF_DECOMP_NATIVE
#define g_text_script_handler EF_U32(0x004dd890u)
#define g_text_script_keyword_count EF_U32(0x004dd894u)
#define g_text_script_keywords EF_U32(0x004dd898u)
#else
extern ef_addr32 g_text_script_handler;
extern uint32_t g_text_script_keyword_count;
extern ef_addr32 g_text_script_keywords;
#endif

#define TEXT_SCRIPT_SELECTOR 0x0010922cu

#ifdef __WATCOMC__
typedef void (__watcall *TextScriptHandler)(ef_addr32 line);
#else
typedef void (*TextScriptHandler)(ef_addr32 line);
#endif

/* 0x1093d8, 95 bytes. Strip CR, skip comments and blank lines, then
 * dispatch each line. A new section always goes through the selector. */
void run_text_script_1093d8(ef_addr32 text, uint32_t table, uint32_t count)
{
    uint8_t line[0x50];
    ef_addr32 line_address = ef_guest_address(line);
    ef_addr32 cursor = text;

    g_text_script_keywords = table;
    g_text_script_keyword_count = count;
    strip_cr_inplace(text);
    g_text_script_handler = TEXT_SCRIPT_SELECTOR;
    do {
        cursor = copy_line(line_address, cursor);
        if (line[0] != 0u && line[0] != ';') {
            if (line[0] == '[')
                g_text_script_handler = TEXT_SCRIPT_SELECTOR;
#ifdef EF_DECOMP_NATIVE
            guest_callptr_eax_x(g_text_script_handler, line_address);
#else
            ((TextScriptHandler)(uintptr_t)g_text_script_handler)(line_address);
#endif
        }
    } while (EF_U8(cursor) != 0u);
}
