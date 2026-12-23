/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef union {
    uint64_t pair;
    uint32_t words[2];
} ef_string_read_registers;

#ifdef __WATCOMC__
static uint64_t read_string_file(ef_addr32 target, ef_addr32 name, ef_addr32 buffer);
#pragma aux read_string_file parm [eax] [edx] [ebx] value [edx eax] \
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
#pragma aux guest_callptr1_x parm [eax] [edx] modify [eax ecx edx]
#else
extern uint64_t read_string_file(ef_addr32 target, ef_addr32 name, ef_addr32 buffer);
#endif

/* 0x9d990, 191 bytes. No inputs, six registers preserved, plain RET.
 * Sole caller 9da8d ignores EAX. Original unchecked 144-byte path frame. */
void load_string_table_9d990(void)
{
    uint8_t path_storage[144];
    ef_addr32 path = ef_guest_address(path_storage);
    ef_addr32 buffer, cursor, table;
    ef_string_read_registers returned;
    uint32_t length;
    uint32_t count;
    uint32_t index = 0u;

    copy_string_9d749(path, 0x0041719au);
    strcat_9ca57(path, 0x0018b23cu);
    length = guest_callptr_eax_ret_x(g_resource_size_hook, path);
    if (length == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018b248u);
    buffer = arena_take_e29e8(length);
    g_quoted_string_storage = buffer;
    returned.pair = read_string_file(g_resource_load_hook, path, buffer);
    cursor = returned.words[1];
    count = parse_decimal_9d964(returned.words[0]);
    table = arena_take_e29e8((uint32_t)(uint16_t)count * 4u);
    if ((uint16_t)count != 0u) {
        do {
            while (EF_U8(cursor) != 0x22u)
                cursor++;
            cursor++;
            EF_U32(table + (uint32_t)(uint16_t)index * 4u) = cursor;
            index++;
            while (EF_U8(cursor) != 0x22u)
                cursor++;
            EF_U8(cursor) = 0u;
            cursor++;
        } while ((uint16_t)index < (uint16_t)count);
    }
    g_quoted_string_table = table;
}

/* 0x8fe58, 135 bytes. Load the table resource and index its 50 records. */
void load_record_table_8fe58(void)
{
    uint8_t path[0x78];
    ef_addr32 buf = ef_guest_address(path);
    ef_addr32 block;
    ef_addr32 cursor;
    int16_t i = 0;

    clear_blocks_8fe30();
    build_path_8fd70(buf, 0x0012db7cu, 0x0018aa98u, 0x0018aa98u);
    {
        int16_t size = (int16_t)guest_callptr_eax_ret_x(
            g_resource_size_hook, buf);
        if (size == 0)
            return;
        block = arena_take_e29e8((uint32_t)(int32_t)size);
    }
    if (block == 0)
        return;
    if ((uint8_t)guest_callptr_eaxedx_ret_x(
            g_resource_load_hook, buf, block) == 0)
        return;
    EF_U16(0x00211ac8u) = EF_U16(block);
    EF_U16(0x00211acau) = EF_U16(block + 2u);
    cursor = block + 4u;
    while (i < 0x32) {
        uint16_t size = (uint16_t)record_type_size_8fdb8(cursor);

        if (size == 0)
            return;
        EF_U32(0x00211a00u + (uint32_t)((int32_t)i * 4)) = cursor;
        i++;
        cursor += (uint32_t)(int32_t)(int16_t)size;
    }
}

/* 0x8fdf0, 64 bytes. Find the entry with the given id in the 50-entry table or abort. */
ef_addr32 find_entry_by_id_8fdf0(int16_t id)
{
    int16_t i;

    for (i = 0; i < 0x32; i++) {
        ef_addr32 entry = EF_U32(0x00211a00u + (uint32_t)((int32_t)i * 4));

        if (entry != 0 && (uint32_t)EF_U16(entry + 0x20u) == (uint32_t)(int32_t)id)
            return entry;
    }
    ui_report_missing_record(0x0018aa70u);
    return 0;
}

/* 0x8fe30, 39 bytes. Fill two blocks through 0xb3fb0(dest, 0, count). */
void clear_blocks_8fe30(void)
{
    guest_fn_b3fb0(0x00211ac8u, 0, 4);
    guest_fn_b3fb0(0x00211a00u, 0, 0xc8);
}
