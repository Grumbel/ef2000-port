/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Allocating tables and small records. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Call the original allocator stored at 0x12dd9c. */
static uint32_t allocate_level_memory(uint32_t bytes, uint32_t flags)
{
    return guest_callptr_eax_ret_x(g_allocation_callback, bytes);
}

/* 0x6df0, 38 bytes. Allocate and zero five bytes per unit. */
void alloc_zero_5x_6df0(uint8_t count)
{
    uint32_t bytes = (uint32_t)count * 5u;
    uint32_t block = allocate_level_memory(bytes, 0);

    g_tracked_pairs = block;
    guest_fn_b3fb0(block, 0, bytes);
}

/* 0x7780, 40 bytes. Allocate and zero a block of the product of both sizes. */
uint32_t alloc_zero_product_7780(int32_t count, int32_t size)
{
    int32_t bytes = count * size;
    uint32_t block;

    if (bytes == 0)
        return 0;
    block = allocate_level_memory((uint32_t)bytes, 0);
    guest_fn_b3fb0(block, 0, (uint32_t)bytes);
    return block;
}

/* 0x2aef8, 38 bytes. Allocate and zero the unit table for count+1 records of 0xca bytes. */
void alloc_unit_table_2aef8(int16_t count)
{
    int32_t total = (int32_t)count + 1;
    uint32_t bytes = (uint32_t)total * 0xcau;

    g_unit_capacity = (int32_t)total;
    g_group_table = allocate_level_memory(bytes, 0);
    guest_fn_b3fb0(g_group_table, 0, bytes);
}

/* 0x3c410, 34 bytes. Allocate the 0x9202-byte work area. */
void alloc_work_area_3c410(void)
{
    g_scenery_name_table = arena_alloc_e2a94(0x9202u);
    if (g_scenery_name_table == 0)
        ui_report_missing_record(0x00183638u);
}

/* 0x76b10, 32 bytes. Allocate a table of count 25-byte records. */
void alloc_table_25_76b10(uint8_t count)
{
    g_object_link_record_base = allocate_level_memory((uint32_t)count * 25u, count);
}

/* 0x7a3e8, 64 bytes. Allocate (once) and clear the 0xc000-byte buffer. */
void prepare_scenery_buffer(void)
{
    if (g_buffer_pointer_source == 0) {
        g_buffer_pointer_source = guest_fn_c3f70(0xc000u);
        if (g_buffer_pointer_source == 0)
            ui_report_missing_record(0x00187b78u);
    }
    guest_fn_b3fb0(g_buffer_pointer_source, 0, 0xc000u);
}

/* 0x82000, 36 bytes. Build a 17-byte record from the arguments. */
ef_addr32 make_record_17_82000(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint8_t e)
{
    ef_addr32 block = allocate_level_memory(0x11u, b);

    EF_U32(block + 0xdu) = a;
    EF_U32(block) = b;
    EF_U32(block + 4u) = c;
    EF_U32(block + 8u) = d;
    EF_U8(block + 0xcu) = e;
    return block;
}

/* 0x82024, 37 bytes. Build a 16-byte record from the arguments. */
ef_addr32 make_record_16_82024(uint32_t a, uint32_t b,
                               uint32_t c, uint32_t d)
{
    ef_addr32 block;

    block = allocate_level_memory(0x10u, b);
    EF_U32(block + 4u) = a;
    EF_U32(block) = b;
    EF_U32(block + 8u) = c;
    EF_U32(block + 0xcu) = d;
    return block;
}

/* 0x8ff20, 40 bytes. Allocate and zero a table of count 68-byte records. */
ef_addr32 alloc_zero_68_8ff20(uint8_t count)
{
    uint32_t bytes = (uint32_t)count * 68u;
    ef_addr32 block = allocate_level_memory(bytes, 0);

    guest_fn_b3fb0(block, 0, bytes);
    return block;
}

/* 0x11c020, 76 bytes. Allocate and clear n records of 0xd5 bytes at 0x4ddee0. */
void alloc_records_11c020(uint32_t count)
{
    uint32_t size;

    count &= 0xffu;
    if (EF_U8(0x0017e5d8u) != 0)
        free_records_11c06c();
    size = count * 0xd5u;
    g_model_contacts = guest_fn_c3f70(size);
    guest_fn_b3fb0(g_model_contacts, 0, size);
    EF_U8(0x0017e5d8u) = 1;
}

/* 0x11c06c, 56 bytes. Free the five records at 0x4ddee0 and their 0x69 sub-buffers. */
void free_records_11c06c(void)
{
    int16_t i;

    for (i = 0; i < 5; i++) {
        ef_addr32 sub = EF_U32(g_model_contacts + (uint32_t)i * 0xd5u + 0x69u);

        if (sub != 0)
            guest_fn_c3f80(sub);
    }
    guest_fn_c3f80(g_model_contacts);
}

/* 0x8204c, 18 bytes. EAX value -> EAX allocation; six other registers
 * preserved, plain RET. Sole caller 4b0a5 stores returned pointer. */
ef_addr32 make_node_8204c(uint32_t value)
{
    ef_addr32 node = guest_callptr_eax_ret_x(g_allocation_callback, 12u);
    EF_U32(node) = value;
    return node;
}

/* 0xa2e4c, 29 bytes. Clear session entry INDEX (0x21 bytes). */
void clear_session_entry(uint16_t index)
{
    guest_fn_b3fb0(EF_U32(0x001368bcu + (uint32_t)index * 4u), 0, 0x21);
}

/* 0xa2e6c, 33 bytes. Clear the eight session entries. */
void clear_session_entries(void)
{
    uint16_t i = 0;
    while (i < 8) {
        clear_session_entry(i);
        ++i;
    }
}

/* 0xa3bfc, 27 bytes. Point the eight dwords at 0x1368bc to the 33-byte
 * strings at 0x136dfc. */
void init_player_name_table(void)
{
    uint32_t i;
    for (i = 0; i < 8; ++i)
        EF_U32(0x001368bcu + i * 4u) = 0x00136dfcu + i * 0x21u;
}
