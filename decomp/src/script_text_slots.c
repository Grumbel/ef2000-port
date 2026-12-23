/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Numbered blocks of text. */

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

/* 0xcd640, 58 bytes. Allocate the 0xc000-byte text block of a slot when it has none. */
void ensure_text_block_cd640(int16_t slot)
{
    if (EF_U32(0x0041f840u + (uint32_t)((int32_t)slot * 4)) == 0) {
        uint32_t block = guest_fn_c3f70(0xc000u);

        if (block == 0)
            ui_report_missing_record(0x0018f590u);
        EF_U32(0x0041f840u + (uint32_t)((int32_t)slot * 4)) = block;
    }
}

/* 0xcd67c, 79 bytes. Copy a text into the block of a slot; abort when empty or too long. */
void copy_text_to_slot_cd67c(int16_t slot, ef_addr32 text)
{
#ifdef EF_DECOMP_NATIVE
    int32_t length = (int32_t)guest_callptr_eax_ret_x(g_resource_size_hook, text);
#else
    int32_t length = (int32_t)guest_callptr_eax_ret_x(g_resource_size_hook, text);
#endif

    if (length == 0)
        guest_fatal_arg(0x0018f5a8u, text);
    if (length > 0xc000)
        guest_fatal_arg(0x0018f5c4u, text);
#ifdef EF_DECOMP_NATIVE
    guest_callptr_eaxedx_x(g_resource_load_hook, text,
                           EF_U32(0x0041f840u + (uint32_t)((int32_t)slot * 4)));
#else
    guest_callptr_eaxedx_x(g_resource_load_hook, (uint32_t)text, (uint32_t)(EF_U32(0x0041f840u + (uint32_t)((int32_t)slot * 4))));
#endif
}

/* 0xcd724, 47 bytes. Store a text in a fixed slot (0..99). */
void set_text_slot_cd724(int16_t slot, ef_addr32 text)
{
    if (slot < 0 || slot >= 0x64)
        ui_report_missing_record(0x0018f5dcu);
    ensure_text_block_cd640(slot);
    copy_text_to_slot_cd67c(slot, text);
}

/* 0xcd754, 73 bytes. Store a text in the next dynamic slot and return its id. */
uint32_t add_text_slot_cd754(ef_addr32 text)
{
    uint32_t next = EF_U32(0x0015b730u) + 1u;
    uint32_t id = (uint32_t)EF_U16(0x0015b730u) + 0x64u;

    EF_U32(0x0015b730u) = next;
    if ((int32_t)next >= 0x1f4)
        ui_report_missing_record(0x0018f5f0u);
    ensure_text_block_cd640((int16_t)id);
    copy_text_to_slot_cd67c((int16_t)id, text);
    return id;
}

/* 0xcd7a0, 77 bytes. Free the blocks in table slots 101..n and reset the count. */
void free_table_blocks_cd7a0(void)
{
    int32_t index = (int32_t)EF_U32(0x0015b730u) + 0x64;

    if (index > 0x64) {
        for (;;) {
            uint32_t slot = (uint32_t)(index * 4);
            ef_addr32 block = EF_U32(slot + 0x0041f83cu);

            slot -= 4u;
            index--;
            if (block != 0) {
                guest_fn_cc768(block);
                EF_U32(slot + 0x0041f840u) = 0;
            }
            if (!((int32_t)slot > 0x190))
                break;
        }
    }
    EF_U32(0x0015b730u) = 0;
}

/* 0xcd7f0, 42 bytes. Return the text block of a slot (0..599). */
uint32_t get_text_slot_cd7f0(int16_t slot)
{
    if (slot < 0 || slot >= 0x258)
        ui_report_missing_record(0x0018f604u);
    return EF_U32(0x0041f840u + (uint32_t)((int32_t)slot * 4));
}

/* 0xcd81c, 15 bytes. Forward the stack word to 0xcd7f0. */
uint32_t forward_word_cd81c(int16_t stack_value)
{
    return get_text_slot_cd7f0((int32_t)stack_value);
}

/* 0xcd29c, 9 bytes. */
ef_addr32 script_cursor_data_cd29c(void)
{
    return g_step_script_cursor + 0xeu;
}
