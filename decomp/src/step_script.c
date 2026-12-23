/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The cursor of the step script and its table of values. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xcd2a8, 64 bytes. Store a half-word offset in the current table entry. */
void store_offset_cd2a8(uint32_t pointer)
{
    int32_t offset;

    if (EF_U16(g_step_script_cursor) == 0)
        ui_report_missing_record(0x0018f570u);
    offset = ((int32_t)(pointer - EF_U32(0x0041f704u))) >> 1;
    EF_U16(g_step_script_values + (uint32_t)(((int32_t)EF_U32(g_step_script_cursor + 2u) >> 16) * 2) + 2u) =
        (uint16_t)offset;
}

/* 0xcd29c, 9 bytes. */
ef_addr32 script_cursor_data_cd29c(void)
{
    return g_step_script_cursor + 0xeu;
}

/* 0xcd150, 113 bytes. Open a numbered entry in the progress resource. */
uint8_t open_entry_cd150(int16_t number)
{
    uint32_t table;
    uint32_t entry;
    g_step_script_cursor = 0x0015b624u;
    table = guest_fn_a1a40_key(0x0018f560u);
    if (table == 0)
        return 0;
    entry = find_page_pair_a1a90((int32_t)number, table);
    if (entry == 0)
        return 0;
    g_step_script_cursor = entry;
    g_step_script_values = select_page_slot_a0de0((int32_t)number, 0);
    EF_U32(0x0041f704u) = record_entry_address((int32_t)number);
    EF_U16(0x0041f708u) = (uint16_t)number;
    return EF_U16(g_step_script_cursor) != 0;
}

/* 0xcd20c, 63 bytes. Store value into the output table and step the script cursor. */
uint32_t script_store_step_cd20c(uint32_t value)
{
    ef_addr32 cursor = g_step_script_cursor;
    int32_t slot = EF_S16(cursor + 4u);
    uint16_t next;

    EF_U16(g_step_script_values + (uint32_t)(slot * 2)) = (uint16_t)value;
    cursor += (uint32_t)((int32_t)EF_S16(cursor) * 2);
    next = EF_U16(cursor);
    g_step_script_cursor = cursor;
    return next != 0;
}

/* 0xcd24c, 10 bytes. Word at +2 of the structure at dword 0x15b628. */
uint16_t cursor_word_at_2(void)
{
    return EF_U16(g_step_script_cursor + 2u);
}

/* 0xcd258, 24 bytes. Word table 0x41f700 indexed by the signed high word of
 * the cursor's dword +2. */
uint16_t cursor_table_word(void)
{
    int32_t index = EF_S32(g_step_script_cursor + 2u) >> 16;
    return EF_U16(g_step_script_values + (uint32_t)(index * 2));
}

/* 0xcd270, 42 bytes. Dword table 0x41f700 selects a signed high word; the
 * result is twice that plus dword 0x41f704. */
int32_t cursor_table_address(void)
{
    int32_t index = EF_S32(g_step_script_cursor + 2u) >> 16;
    int32_t entry = EF_S32(g_step_script_values + (uint32_t)(index * 2));
    return (entry >> 16) * 2 + EF_S32(0x0041f704u);
}

/* 0xcd390, 34 bytes. Advance dword 0x15b628 by twice its signed word at +0;
 * return whether the word at the new position is nonzero. */
uint32_t advance_cursor(void)
{
    uint32_t cursor = g_step_script_cursor;
    cursor += (uint32_t)((int32_t)EF_S16(cursor) * 2);
    g_step_script_cursor = cursor;
    return EF_U16(cursor) != 0;
}

/* 0xcd5f4, 69 bytes. Pop the first byte of the 20-byte queue at 0x41f810, -1 if empty. */
int32_t queue_pop_cd5f4(void)
{
    int32_t first;
    int16_t i;

    if (g_key_queue_count == 0)
        return -1;
    first = EF_U8(0x0041f810u);
    for (i = 1; i < 0x14; i++)
        EF_U8(0x0041f80fu + (uint32_t)i) = EF_U8(0x0041f810u + (uint32_t)i);
    g_key_queue_count = (uint16_t)(g_key_queue_count - 1u);
    return first;
}
