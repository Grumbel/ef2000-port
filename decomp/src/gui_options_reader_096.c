/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_gui_options_096.h"
#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_gui_report.h"

#include <stdint.h>

enum { INPUT_LINE = 0x485956, COMMAND = 0x48592c };

/* B1 direct-call recipe: replace guest_fn adapters with recovered typed
 * calls, then preserve every caller-live register in the public ABI.
 * 0x000f2d74, 86 bytes including its fallthrough at f2da4. The original
 * lexer has already advanced the underlying file pointer by one line when
 * the comment, short-line, or label checks request another iteration.
 * Unlike f46cc, this is the OPTIONS file's separate tokenizer. */
void gui_options_read_command_f2d74(void)
{
    for (;;) {
        uint32_t length;
        uint32_t i;
        read_script_line_f2c78();
        if (EF_U8(INPUT_LINE) == ';')
            continue;
        length = strlen_ds(INPUT_LINE);
        if (length < 3u)
            continue;
        read_script_token_f2cd0();
        if (path_ends_with_colon() != 0u)
            continue;
        /* The accepted command falls into the f2da4 code. That code uses
         * guest helper e7835 (ASCII A-Z to a-z), not the uppercase fold
         * used by the label matcher in f44b6. */
        for (i = 0u; EF_U8(COMMAND + i) != 0u; ++i) {
            uint8_t ch = EF_U8(COMMAND + i);
            EF_U8(COMMAND + i) = (uint8_t)to_lower_ascii(ch);
        }
        return;
    }
}

/* 0x000f6124, 38 bytes. Call the current cdecl formatter with the four
 * outgoing arguments in their original stack order. Its return value is
 * unused by all callers; the wrapper preserves EDX around the callback. */
void format_global_option_line(void)
{
#ifdef EF_DECOMP_HOST_TEST
    (void)gui_options_format_096(0x192c4cu, g_cfg_file_name,
                                 g_cfg_line_number, 0x464396u);
#elif defined(EF_DECOMP_NATIVE)
    GUI_REPORT3(0x192c4cu, g_cfg_file_name, g_cfg_line_number, 0x464396u);
#else
    typedef void (EF_CDECL *GuiOptionFormatter)(ef_addr32, uint32_t,
                                                uint32_t, ef_addr32);
    GuiOptionFormatter formatter = (GuiOptionFormatter)(uintptr_t)g_gui_error_hook;
    formatter(0x192c4cu, g_cfg_file_name, g_cfg_line_number, 0x464396u);
#endif
}

/* Read four parser integers into the current 0x16-byte record. */
static ef_addr32 read_record_words(void)
{
    ef_addr32 rec;
    uint32_t i;

    for (i = 0; i < 4; i++) {
        int32_t v;

        read_script_token_f2cd0();
        v = guest_convert_parser_integer(0x0048592cu);
        rec = 0x00485400u + (uint32_t)EF_S16(0x001616e6u) * 0x16u;
        EF_U16(rec + i * 2u) = (uint16_t)v;
    }
    read_script_token_f2cd0();
    rec = 0x00485400u + (uint32_t)EF_S16(0x001616e6u) * 0x16u;
    guest_string_copy(rec + 8u, 0x0048592cu);
    guest_string_append(rec + 8u, 0x00191918u);
    return rec;
}

/* 0xf2e74, 327 bytes. Read a plain entry record and bump the record count. */
void read_plain_entry_f2e74(void)
{
    ef_addr32 rec = read_record_words();

    EF_U8(rec + 0x13u) = 0;
    EF_U16(0x001616e6u) = (uint16_t)(EF_U16(0x001616e6u) + 1);
}

/* 0xf2fbc, 399 bytes. Read an entry record, with a trailing value unless the plain flag is set. */
void read_entry_f2fbc(void)
{
    ef_addr32 rec;
    int32_t v;

    if (EF_U8(0x004859deu) != 0) {
        read_plain_entry_f2e74();
        return;
    }
    rec = read_record_words();
    EF_U8(rec + 0x13u) = 1;
    read_script_token_f2cd0();
    v = guest_convert_parser_integer(0x0048592cu);
    rec = 0x00485400u + (uint32_t)EF_S16(0x001616e6u) * 0x16u;
    EF_U16(rec + 0x14u) = (uint16_t)v;
    EF_U16(0x001616e6u) = (uint16_t)(EF_U16(0x001616e6u) + 1);
}
