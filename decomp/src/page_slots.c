/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Slots, words and entries of the shape pages. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Address of the 29-byte (0x1d) slot record for a page index in the table at 0x417174. */
static ef_addr32 page_slot(uint32_t index)
{
    return g_active_page_record_data + 0xbu + index * 29u;
}

/* 0x9f7d0, 55 bytes. Clear the flag byte of a page slot and mark the page dirty. */
void clear_page_slot_9f7d0(int16_t index, uint32_t value)
{
    ef_addr32 slot = page_slot((uint32_t)(int32_t)index);

    EF_U8(slot + 0x1cu) = 0;
    store_table_entry_9dde0(slot, value & 0xffffu);
    EF_U8(g_active_page_record_data + 0xau) |= 0x80u;
}

/* 0x9f808, 69 bytes. Set flags and a relative word offset in a page slot and mark the page dirty. */
void set_page_slot_9f808(int16_t index, uint32_t value, uint8_t flags, uint32_t position)
{
    ef_addr32 slot = page_slot((uint32_t)(int32_t)index);

    EF_U8(slot + 0x1cu) = flags;
    EF_U16(slot + 0x12u) = (uint16_t)(((int32_t)(position - g_active_page_point_data)) >> 1);
    store_table_entry_9dde0(slot, value & 0xffffu);
    EF_U8(g_active_page_record_data + 0xau) |= 0x80u;
}

/* 0xa0018, 69 bytes. Find the entry in the 0x4e-byte chain whose two keys match, or -1. */
int32_t find_chain_entry_a0018(uint16_t key_high, uint16_t key_low)
{
    int32_t index = g_page_record_chain_head;

    while (index != -1) {
        ef_addr32 entry = 0x00416e40u + (uint32_t)(index * 0x4e);

        if (EF_U16(entry + 2u) == key_high && EF_U16(entry) == key_low)
            return index;
        index = (int16_t)EF_U16(entry + 4u);
    }
    return index;
}

/* 0xa00a4, 67 bytes. Count a record down; true while it is still live. */
uint32_t countdown_record_a00a4(ef_addr32 record)
{
    uint8_t now[12];
    uint16_t left = (uint16_t)(EF_U16(record + 6u) - 1u);

    EF_U16(record + 6u) = left;
    if (left == 0)
        return 1;
#ifdef EF_DECOMP_NATIVE
    guest_callptr_eaxedx_x(g_page_point_transform_hook, ef_guest_address(now), 0x00417164u);
#else
    guest_callptr_eaxedx_x(g_page_point_transform_hook, (uint32_t)(ef_guest_address(now)), (uint32_t)0x00417164u);
#endif
    if (*(int32_t *)(now + 4) < EF_S32(record + 0x10u))
        return 1;
    return 0;
}

/* 0xa0d58, 80 bytes. Copy count words into the current page from source. */
void copy_page_words_a0d58(int16_t offset, uint16_t count, ef_addr32 source)
{
    ef_addr32 page = page_slot(EF_U8(g_active_page_point_data + 1u));
    ef_addr32 destination = page + (uint32_t)((int32_t)offset * 2);
    uint16_t remaining = count;

    do {
        EF_U16(destination) = EF_U16(source);
        source += 2u;
        destination += 2u;
        remaining--;
    } while (remaining != 0);
    EF_U8(g_active_page_record_data + 0xau) |= 0x80u;
}

/* 0xa1a90, 83 bytes. Look up key in the (key, offset) pair table of a page; return the address or 0. */
uint32_t find_page_pair_a1a90(int16_t page, int32_t key)
{
    ef_addr32 record = lookup_id_b3f58((int32_t)page);
    ef_addr32 table = EF_U32(0x00414f00u + (uint32_t)EF_U16(record) * 4u);
    int16_t count;

    if (table == 0)
        return 0;
    table -= 2u;
    count = (int16_t)EF_U16(table + 2u);
    for (;;) {
        if ((int32_t)(int16_t)EF_U16(table - 2u) == key)
            return (uint32_t)((int32_t)(int16_t)EF_U16(table) + (int32_t)EF_U32(0x0040d200u + (uint32_t)EF_U16(record) * 4u));
        count--;
        table -= 4u;
        if (count <= 0)
            return 0;
    }
}

/* 0xa2634, 100 bytes. Fill one entry of the current page and refresh the page slot. */
void set_page_entry_a2634(int16_t index, int16_t entry, uint32_t value)
{
    ef_addr32 slot = page_slot((uint32_t)(int32_t)index);
    ef_addr32 page;
    ef_addr32 target;

    EF_U8(slot + 0x1cu) &= 0x3fu;
    page = page_slot(EF_U8(g_active_page_point_data + 1u));
    target = page + (uint32_t)((int32_t)entry * 2);
    EF_U16(target + 4u) = 0x4000;
    EF_U32(target) = value;
    step_animation_script_a207c(target, slot);
}

/* 0xe3c6c, 61 bytes. Resolve a page slot from the 0x190a44 chain and store it in 0x159134. */
void select_page_e3c6c(uint32_t stack_page)
{
    int16_t page = (int16_t)stack_page;
    ef_addr32 key;
    ef_addr32 pair;

    if (page == -1)
        return;
    key = guest_fn_a1a40_key(0x00190a44u);
    if (key == 0)
        return;
    pair = find_page_pair_a1a90(page, (int32_t)key);
    if (pair == 0)
        return;
    g_renderer_global_shape_ids = select_page_slot_a0de0(page, (int16_t)EF_U16(pair));
}

/* 0xe7c50, 63 bytes. Store a word into the 0x190c3c page table entry. */
void set_page_word_e7c50(int16_t page, uint16_t value, int16_t index)
{
    ef_addr32 key = guest_fn_a1a40_key(0x00190c3cu);
    ef_addr32 pair;

    if (key == 0)
        return;
    pair = find_page_pair_a1a90(page, (int32_t)key);
    if (pair == 0)
        return;
    EF_U16(select_page_slot_a0de0(page, (int16_t)EF_U16(pair)) + (uint32_t)((int32_t)index * 2)) = value;
}

/* 0xe7c90, 64 bytes. Read a word from the 0x190c3c page table entry, or 0. */
uint16_t get_page_word_e7c90(int16_t page, int16_t index)
{
    ef_addr32 key = guest_fn_a1a40_key(0x00190c3cu);
    ef_addr32 pair;

    if (key == 0)
        return 0;
    pair = find_page_pair_a1a90(page, (int32_t)key);
    if (pair == 0)
        return 0;
    return EF_U16(select_page_slot_a0de0(page, (int16_t)EF_U16(pair)) + (uint32_t)((int32_t)index * 2));
}

/* 0x9ffc8, 80 bytes. Convert a table entry's vector and scale a word into a float. */
void convert_entry_vector_9ffc8(int16_t index, int16_t value)
{
    ef_addr32 entry = g_active_page_point_data + (uint32_t)(int32_t)index * 6u;

    set_vector3_from_words(0x00132b28u, EF_S16(entry + 0xau), EF_S32(entry + 0xau) >> 16, EF_S32(entry + 0xcu) >> 16);
    *(float *)ef_guest_memory_ptr(0x00132b34u) = (float)((double)value * -0.01);
}

/* 0xa0060, 65 bytes. Reset the time scale at 0x132b20 and, if 0x137a00 is set, run 0xa0174 on every entry of the 0x4e-byte chain starting at 0x132b26, then 0xa00e8. */
void run_entry_chain_a0060(void)
{
    int32_t idx;
    EF_U32(0x00132b20u) = 0x3e000000u;
    if (g_animation_step_due == 0u)
        return;
    idx = (int32_t)g_page_record_chain_head;
    while (idx != -1) {
        guest_fn_a0174_x(0x00416e40u + (uint32_t)(idx * 0x4e));
        idx = (int32_t)EF_S16(0x00416e44u + (uint32_t)(idx * 0x4e));
    }
    guest_fn_a00e8_x();
}

/* 0xa1770, 106 bytes. Return the address of slot idx (16-bit entries after the 29-byte sub-records) in a page object, checking that its type bits (0x7c00) are 0x2c00 (reporting otherwise) and bumping its use count (+5). */
ef_addr32 claim_page_slot_a1770(uint32_t page, uint32_t idx)
{
    ef_addr32 obj = (uint32_t)lookup_id_b3f58((int32_t)(int16_t)page);
    uint32_t type = EF_U32(0x0040d200u + (uint32_t)EF_U16(obj) * 4u);
    uint32_t count = EF_U8(type + 1u);
    int32_t i = (int16_t)idx;
    ef_addr32 slot = obj + 0xbu + count * 29u + (uint32_t)(i * 2);
    if ((int16_t)(EF_U16(slot) & 0x7c00u) != 0x2c00)
        guest_callptr2_x(g_gui_error_hook, 0x0018b334u, (uint32_t)i);
    EF_U8(slot + 5u) = (uint8_t)(EF_U8(slot + 5u) + 1u);
    return slot;
}

/* 0xa0a2c, 114 bytes. Step a page slot: when its counter (+0) is zero invoke the handler at 0x132adc with the slot's words and the current 0x417194 triple, otherwise decrement the counter; then copy the triple into the slot. */
void step_page_slot_a0a2c(uint32_t index)
{
    ef_addr32 slot = page_slot_a0da8((int16_t)index);
    uint16_t counter = EF_U16(slot);
    if (counter == 0u) {
        guest_callptr4s2_x(EF_U32(0x00132adcu),
                           (int16_t)g_page_point_word_offsets[0], g_page_record_visibility_gate, (int16_t)g_page_point_word_offsets[2],
                           EF_S16(slot + 2u), EF_S16(slot + 4u), EF_S16(slot + 6u));
    } else {
        EF_U16(slot) = (uint16_t)(counter - 1u);
    }
    EF_U16(slot + 2u) = g_page_point_word_offsets[0];
    EF_U16(slot + 4u) = g_page_point_word_offsets[1];
    EF_U16(slot + 6u) = g_page_point_word_offsets[2];
}

/* 0xa0da8, 54 bytes. Address of 16-bit slot index in the current page record. */
ef_addr32 page_slot_a0da8(int16_t index)
{
    uint32_t page = EF_U8(g_active_page_point_data + 1u);

    return g_active_page_record_data + 0xbu + page * 29u + (uint32_t)(int32_t)index * 2u;
}

/* 0xa0de0, 68 bytes. Select page record and return the address of slot index. */
ef_addr32 select_page_slot_a0de0(int16_t page_id, int16_t index)
{
    ef_addr32 record = lookup_id_b3f58(page_id);
    ef_addr32 type = EF_U32(0x0040d200u + (uint32_t)EF_U16(record) * 4u);
    uint32_t page = EF_U8(type + 1u);

    g_active_page_record_data = record;
    g_active_page_point_data = type;
    return record + 0xbu + page * 29u + (uint32_t)(int32_t)index * 2u;
}

/* 0xa0f4c, 56 bytes. Clear slot index of the current page. */
void clear_page_slot_a0f4c(int16_t index)
{
    uint32_t page = EF_U8(g_active_page_point_data + 1u);

    EF_U16(g_active_page_record_data + 0xbu + page * 29u + (uint32_t)(int32_t)index * 2u) = 0;
}

/* 0xa14c8, 55 bytes. Set the high flag of slot index of the current page. */
void flag_page_slot_a14c8(int16_t index)
{
    uint32_t page = EF_U8(g_active_page_point_data + 1u);

    EF_U8(g_active_page_record_data + 0xbu + page * 29u + (uint32_t)(int32_t)index * 2u + 1u) |= 0x80u;
}
