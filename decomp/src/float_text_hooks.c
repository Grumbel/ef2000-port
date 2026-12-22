/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Watcom links floating-point printf and scanf only into programs that use
 * them. Until the initializer has run, both hooks report "floating point
 * not loaded" (0x10e438) and end the program. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define FLOAT_TO_TEXT 0x0010e5b8u
#define TEXT_TO_FLOAT 0x0010e6ddu

/* 0x10e6dd, 14 bytes. Store the number at TEXT as a double. */
void store_parsed_double(ef_addr32 text, ef_addr32 result)
{
    double value = parse_decimal_9d55d(text, 0u);

    *(double *)ef_guest_memory_ptr(result) = value;
}

/* 0xedba8, 27 bytes. Runtime initializer (table entry 0x195a98). */
void install_float_text_hooks(void)
{
    g_float_output_conversion = FLOAT_TO_TEXT;
    g_float_input_conversion = TEXT_TO_FLOAT;
}
