/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_structs/record_pool.h"

/* 0xb00d0, 103 bytes. EAX list pointer, EDX count pointer -> EAX array.
 * Sum the group counts of kind-0 and kind-1 nodes into *COUNTP, add 50
 * spare entries, store the result, and allocate 27 bytes per entry.
 * EDX scratch (the allocator is cdecl), other registers preserved.
 * Callers 0xba5c@0xbb7c and 0xbfcc@0xc4c8 store EAX. */
ef_addr32 alloc_completion_array_b00d0(ef_addr32 listp, ef_addr32 countp)
{
    uint32_t *count = (uint32_t *)ef_guest_memory_ptr(countp);
    ef_addr32 node = EF_U32(listp);
    ef_addr32 array;
    uint32_t entries;

    *count = 0u;
    while (node != 0u) {
        const ef_pool_source_node *source =
            (const ef_pool_source_node *)ef_guest_memory_ptr(node);
        if (source->kind == 0u || source->kind == 1u)
            *count += source->group_count;
        node = source->next;
    }
    entries = *count + 50u;
    *count = entries;
    array = guest_alloc_fmt_cc6c0(entries * 27u, 0x0018dd48u,
                                  entries * 27u, entries);
    g_completion_entry_count = 0u;
    return array;
}

/* 0xb0138,208 bytes. EAX list pointer, EDX count pointer -> EAX pool;
 * EDX scratch, five other registers preserved, RET. Sole caller 49461. */
ef_addr32 alloc_record_pool_b0138(ef_addr32 listp, ef_addr32 countp)
{
    ef_addr32 node = EF_U32(listp);
    ef_addr32 entry, pool, cursor;
    uint32_t index, count, bytes;

    EF_U32(countp) = 0u;
    while (node != 0u) {
        index = 0u;
        while ((int32_t)(int16_t)index < (int32_t)EF_U8(node + 0x12u)) {
            entry = EF_U32(node + 0x13u)
                + (uint32_t)(int32_t)(int16_t)index * 124u;
            count = (uint32_t)EF_U8(entry + 1u) * 20u;
            count += EF_U32(countp);
            index++;
            EF_U32(countp) = count;
        }
        node = EF_U32(node + 4u);
    }
    if (EF_U32(countp) == 0u)
        EF_U32(countp) = 2000u;
    count = EF_U32(countp);
    bytes = count * 54u;
    pool = guest_alloc_fmt_cc6c0(bytes, 0x0018dd7cu, bytes, count);
    bytes = EF_U32(countp) * 54u;
    fill_bytes_b3fb0(pool, 0u, bytes);
    index = 0u;
    if (EF_S32(countp) > 0) {
        cursor = pool;
        do {
            EF_U16(cursor + 0x30u) = 0xffffu;
            EF_U16(cursor + 0x32u) = 0xffffu;
            EF_U16(cursor + 0x34u) = 0xffffu;
            index++;
            count = EF_U32(countp);
            cursor += 54u;
        } while ((int32_t)index < (int32_t)count);
    }
    g_combat_result_count = 0u;
    g_record_pool_state_word = 0u;
    return pool;
}

/* 0xb0018, 184 bytes. Sums, over the node list at [list_addr] (next at +4),
 * the signed high half of the dword at +0x4f halved toward zero, stores the
 * total (0x7d0 when zero) in [count_addr], allocates that many 0x36-byte
 * zeroed records, marks words +0x30/+0x32/+0x34 of each as 0xffff and clears
 * the globals 0x1379b0 (dword) and 0x1379b8 (word). Returns the table. */
ef_addr32 allocate_weighted_node_records(ef_addr32 list_addr, ef_addr32 count_addr)
{
    ef_addr32 node = EF_U32(list_addr);
    ef_addr32 table = 0;
    int32_t i;

    EF_U32(count_addr) = 0;
    while (node != 0) {
        int32_t v = (int32_t)EF_U32(node + 0x4f) >> 16;

        EF_S32(count_addr) += (v - (v >> 31)) >> 1;
        node = EF_U32(node + 4);
    }
    if (EF_S32(count_addr) == 0) {
        EF_U32(count_addr) = 0x7d0;
    }
    if (EF_S32(count_addr) > 0) {
        uint32_t size = (uint32_t)EF_S32(count_addr) * 0x36u;

        table = guest_fn_cc6c0_q(size, 0x18dd14u, size, (uint32_t)EF_S32(count_addr));
        guest_fn_b3fb0(table, 0, (uint32_t)EF_S32(count_addr) * 0x36u);
    }
    for (i = 0; i < EF_S32(count_addr); i++) {
        ef_addr32 rec = table + (uint32_t)i * 0x36u;

        EF_U16(rec + 0x30) = 0xffff;
        EF_U16(rec + 0x32) = 0xffff;
        EF_U16(rec + 0x34) = 0xffff;
    }
    g_combat_result_count = 0;
    g_record_pool_state_word = 0;
    return table;
}
