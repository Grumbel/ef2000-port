/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef struct {
    uint8_t text[144];
    int32_t identifier;
} ef_page_name_frame;
EF_STATIC_ASSERT(page_name_identifier, offsetof(ef_page_name_frame, identifier) == 144);
EF_STATIC_ASSERT(page_name_frame_size, sizeof(ef_page_name_frame) == 148);

typedef union {
    uint64_t pair;
    uint32_t words[2];
} ef_page_read_registers;

/* EAX=name, EDX=EBX=ECX=buffer at the guest callback; capture its
 * returned ECX/EBX rather than assuming either is the allocation base. */
#ifdef __WATCOMC__
static uint64_t read_page_names(ef_addr32 target, ef_addr32 name, ef_addr32 buffer);
#pragma aux read_page_names parm [eax] [edx] [ebx] value [edx eax] \
    modify [eax ebx ecx edx] = \
    "push esi" \
    "mov esi,eax" \
    "mov eax,edx" \
    "mov edx,ebx" \
    "mov ecx,ebx" \
    "call esi" \
    "pop esi" \
    "mov eax,ecx" \
    "mov edx,ebx"
#else
extern uint64_t read_page_names(ef_addr32 target, ef_addr32 name, ef_addr32 buffer);
#endif

/* 0x9da80,365 bytes. No inputs, preserves all six non-EAX GPRs.
 * Sole caller9d924 ignores EAX. Existing string-table gate skips all work. */
void load_page_name_table_9da80(void)
{
    ef_page_name_frame storage;
    ef_addr32 frame = ef_guest_address(&storage);
    ef_addr32 buffer, cursor, output, name;
    ef_page_read_registers returned;
    uint32_t length, pointer_offset, identifier_offset;
    uint8_t byte;

    if (g_quoted_string_table != 0u)
        return;
    load_string_table_9d990();
    g_page_name_count = 0u;
    copy_string_9d749(frame, 0x0041719au);
    strcat_9ca57(frame, 0x0018b258u);
    length = guest_callptr_eax_ret_x(g_resource_size_hook, frame);
    if (length == 0u)
        return;
    buffer = arena_alloc_e2a94(length + 1u);
    returned.pair = read_page_names(g_resource_load_hook, frame, buffer);
    cursor = returned.words[1];
    EF_U8(returned.words[0] + length) = 0u;
    byte = EF_U8(returned.words[0]);
    g_page_name_count = 0u;
    while (byte != 0u) {
        g_page_name_count = g_page_name_count + 1u;
        cursor = skip_line_9da50(cursor);
        byte = EF_U8(cursor);
    }
    g_page_name_pointers = arena_take_e29e8((g_page_name_count + 1u) * 4u);
    g_page_name_identifiers = arena_take_e29e8((g_page_name_count + 1u) * 2u);
    cursor = buffer;
    if (EF_U8(buffer) != 0u) {
        pointer_offset = 0u;
        identifier_offset = 0u;
        do {
            output = frame;
            byte = EF_U8(cursor);
            while (byte != 0u && EF_U8(cursor) != 0x20u) {
                byte = EF_U8(cursor);
                ++cursor;
                EF_U8(output) = byte;
                byte = EF_U8(cursor);
                ++output;
            }
            EF_U8(output) = 0u;
            while (EF_U8(cursor) != 0u && EF_U8(cursor) == 0x20u) {
                byte = EF_U8(cursor + 1u);
                ++cursor;
                if (byte == 0u)
                    break;
            }
            EF_U32(frame + 144u) = (uint32_t)(int32_t)(int16_t)parse_decimal_9d964(cursor);
            name = arena_take_e29e8(strlen_ds(frame) + 1u);
            copy_string_9d749(name, frame);
            identifier_offset += 2u;
            EF_U32(g_page_name_pointers + pointer_offset) = name;
            EF_U16(g_page_name_identifiers + identifier_offset - 2u) = (uint16_t)EF_U32(frame + 144u);
            pointer_offset += 4u;
            cursor = skip_line_9da50(cursor);
        } while (EF_U8(cursor) != 0u);
    }
    arena_free_e2af4(buffer);
}

/* 0x80a18, 162 bytes. Clear the 256 trail entries, give each a page
 * "FX_TRAIL" registered under "SMOKETAG" and clear 16 slots. */
void init_smoke_trail_entries(void)
{
    int16_t i;

    EF_U16(0x001fc96eu) = (uint16_t)guest_fn_a1a40_key(0x0018885cu);
    for (i = 0; i < 0x100; i++) {
        uint32_t offset = (uint32_t)((int32_t)i * 0x38);
        uint32_t pair;

        EF_U8(offset + 0x001f90a0u) = 0;
        EF_U16(offset + 0x001f90a2u) = (uint16_t)guest_lookup_value(0x00188868u);
        pair = find_page_pair_a1a90((int16_t)EF_U16(offset + 0x001f90a2u),
                                    (int32_t)(int16_t)EF_U16(0x001fc96eu));
        EF_U16(pair) = (uint16_t)i;
    }
    for (i = 0; i < 0x10; i++) {
        EF_U16((uint32_t)((int32_t)i * 12) + 0x001fc8a4u) = (uint16_t)(i * 0x10);
        EF_U16((uint32_t)((int32_t)i * 12) + 0x001fc8a2u) = 0xffffu;
    }
    g_panel_sequence_cursor = 0xffffu;
    g_renderer_object_handlers[9] = 0x0008078cu;
}

/* 0x77950, 41 bytes. 0xa1a40 looks the value NAME (EAX) up; for a found
 * value and a nonzero, non-0xffff WORD (DX) return 0xa1a90(sign-extended
 * WORD, value), else 0. */
uint32_t lookup_by_word_checked(ef_addr32 name, uint16_t word)
{
    uint32_t base = guest_fn_a1a40_key(name);
    if (base != 0 && word != 0 && word != 0xffffu)
        return find_page_pair_a1a90((int32_t)(int16_t)word, base);
    return 0;
}

/* 0x80d20, 30 bytes. As 0x77950 without the zero and 0xffff exclusions. */
uint32_t lookup_by_word(ef_addr32 name, int16_t word)
{
    uint32_t base = guest_fn_a1a40_key(name);
    if (base == 0)
        return 0;
    return find_page_pair_a1a90((int32_t)word, base);
}

/* 0xa1a40, 77 bytes. Look a name up in the pointer table at 0x417180 (sentinel stored at the count slot) and return the matching 16-bit value from 0x417170, or 0 if absent. */
int32_t lookup_name_value_a1a40(ef_addr32 name)
{
    uint32_t count = g_page_name_count;
    uint32_t table = g_page_name_pointers;
    int32_t idx = -1;
    uint32_t entry;
    EF_U32(table + count * 4u) = name;
    do {
        entry = EF_U32(g_page_name_pointers + (uint32_t)(idx + 1) * 4u);
        idx++;
    } while ((uint32_t)guest_strcmp(name, entry) != 0u);
    if ((uint32_t)idx == g_page_name_count)
        return 0;
    return EF_S16(g_page_name_identifiers + (uint32_t)idx * 2u);
}
