/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Text script helpers. */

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
    ef_addr32 line_address = (ef_addr32)(uintptr_t)line;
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

/* 0x9cbc4, 98 bytes. Try the two optional handlers (0x40d1f0 gated by bit 0 and 0x40d1f4 gated by bit 1 of 0x132ab0); return 1 if one accepts, else fall back to 0xb3c04. */
uint32_t try_handlers_9cbc4(uint32_t a, uint32_t b)
{
    uint32_t h = EF_U32(0x0040d1f0u);
    if (h != 0u && (EF_U8(0x00132ab0u) & 1u) && (uint8_t)guest_fn_eba64_x(a, b, h))
        return 1u;
    h = EF_U32(0x0040d1f4u);
    if (h != 0u && (EF_U8(0x00132ab0u) & 2u) && (uint8_t)guest_fn_eba64_x(a, b, h))
        return 1u;
    return guest_fn_b3c04_x(a, b);
}
