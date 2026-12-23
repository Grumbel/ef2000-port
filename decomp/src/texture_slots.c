/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The 600 texture slots: 0 to 99 by number, from 100 on in loading order. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xcd640, 58 bytes. Allocate the 0xc000-byte block of a texture slot when
 * it has none. */
void allocate_texture_slot(int16_t slot)
{
    if (g_texture_slots[slot] == 0) {
        uint32_t block = guest_fn_c3f70(0xc000u);

        if (block == 0)
            ui_report_missing_record(0x0018f590u);
        g_texture_slots[slot] = block;
    }
}

/* 0xcd67c, 79 bytes. Load the texture file TEXT into the block of SLOT; a
 * missing file or one above 0xc000 bytes is fatal. */
void load_texture_into_slot(int16_t slot, ef_addr32 text)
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
                           g_texture_slots[slot]);
#else
    guest_callptr_eaxedx_x(g_resource_load_hook, (uint32_t)text, (uint32_t)(g_texture_slots[slot]));
#endif
}

/* 0xcd724, 47 bytes. Load the texture file TEXT into a fixed slot (0..99). */
void set_texture_slot(int16_t slot, ef_addr32 text)
{
    if (slot < 0 || slot >= 0x64)
        ui_report_missing_record(0x0018f5dcu);
    allocate_texture_slot(slot);
    load_texture_into_slot(slot, text);
}

/* 0xcd754, 73 bytes. Load the texture file TEXT into the next free slot from
 * 100 on and return the slot number. */
uint32_t add_texture_slot(ef_addr32 text)
{
    uint32_t next = g_loaded_texture_count + 1u;
    uint32_t id = (uint32_t)(uint16_t)g_loaded_texture_count + 0x64u;

    g_loaded_texture_count = next;
    if ((int32_t)next >= 0x1f4)
        ui_report_missing_record(0x0018f5f0u);
    allocate_texture_slot((int16_t)id);
    load_texture_into_slot((int16_t)id, text);
    return id;
}

/* 0xcd7a0, 77 bytes. Free the textures in the slots from 100 on and start
 * again with none. */
void free_texture_slots(void)
{
    int32_t index = (int32_t)g_loaded_texture_count + 0x64;

    if (index > 0x64) {
        for (;;) {
            uint32_t slot = (uint32_t)(index * 4);
            ef_addr32 block = EF_U32(ef_guest_address(g_texture_slots) - 4u + slot);

            slot -= 4u;
            index--;
            if (block != 0) {
                guest_fn_cc768(block);
                EF_U32(ef_guest_address(g_texture_slots) + slot) = 0;
            }
            if (!((int32_t)slot > 0x190))
                break;
        }
    }
    g_loaded_texture_count = 0;
}

/* 0xcd7f0, 42 bytes. Address of the texture in SLOT (0..599). */
uint32_t get_texture_slot(int16_t slot)
{
    if (slot < 0 || slot >= 0x258)
        ui_report_missing_record(0x0018f604u);
    return g_texture_slots[slot];
}

/* 0xcd81c, 15 bytes. The same as 0xcd7f0 with the slot number in the low
 * word of the stack argument. */
uint32_t get_texture_slot_word(int16_t stack_value)
{
    return get_texture_slot((int32_t)stack_value);
}

/* 0xcd6fc, 38 bytes. Register the release of the texture slots once and set
 * the number of used slots to 0. */
void init_texture_slots(void)
{
    if (g_texture_release_unregistered != 0) {
        g_texture_release_unregistered = 0;
        guest_fn_9c3cf(0x000cd6ccu);
    }
    g_loaded_texture_count = 0;
}
