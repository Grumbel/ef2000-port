/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

/* 0xb00d0, 103 bytes. EAX list pointer, EDX count pointer -> EAX array.
 * Sum the group counts of kind-0 and kind-1 nodes into *COUNTP, add 50
 * spare entries, store the result, and allocate 27 bytes per entry.
 * EDX scratch (the allocator is cdecl), other registers preserved.
 * Callers 0xba5c@0xbb7c and 0xbfcc@0xc4c8 store EAX. */
ef_addr32 alloc_flight_reports(ef_addr32 listp, ef_addr32 countp)
{
    uint32_t *count = (uint32_t *)ef_guest_memory_ptr(countp);
    ef_addr32 node = EF_U32(listp);
    ef_addr32 array;
    uint32_t entries;

    *count = 0u;
    while (node != 0u) {
        const ef_mission *mission = EF_MISSION(node);
        if (mission->kind == EF_MISSION_KIND_PLANE || mission->kind == EF_MISSION_KIND_SHIP)
            *count += mission->flight_count;
        node = mission->next;
    }
    entries = *count + 50u;
    *count = entries;
    array = guest_alloc_fmt_cc6c0(entries * sizeof(ef_flight_report), 0x0018dd48u,
                                  entries * sizeof(ef_flight_report), entries);
    g_flight_report_count = 0u;
    return array;
}

/* 0xb0138,208 bytes. EAX list pointer, EDX count pointer -> EAX pool;
 * EDX scratch, five other registers preserved, RET. Sole caller 49461. */
ef_addr32 alloc_mission_combat_results(ef_addr32 listp, ef_addr32 countp)
{
    ef_addr32 node = EF_U32(listp);
    ef_addr32 pool;
    ef_combat_result *cursor;
    uint32_t index, count, bytes;

    EF_U32(countp) = 0u;
    while (node != 0u) {
        index = 0u;
        while ((int32_t)(int16_t)index < EF_MISSION(node)->flight_count) {
            count = (uint32_t)EF_MISSION_FLIGHT(node, (int16_t)index)->count * 20u;
            count += EF_U32(countp);
            index++;
            EF_U32(countp) = count;
        }
        node = EF_MISSION(node)->next;
    }
    if (EF_U32(countp) == 0u)
        EF_U32(countp) = 2000u;
    count = EF_U32(countp);
    bytes = count * sizeof(ef_combat_result);
    pool = guest_alloc_fmt_cc6c0(bytes, 0x0018dd7cu, bytes, count);
    bytes = EF_U32(countp) * sizeof(ef_combat_result);
    fill_bytes_b3fb0(pool, 0u, bytes);
    index = 0u;
    if (EF_S32(countp) > 0) {
        cursor = EF_RESULT_AT(pool, 0);
        do {
            cursor->shooter_mission = -1;
            cursor->shooter_flight = -1;
            cursor->shooter_unit = -1;
            index++;
            count = EF_U32(countp);
            cursor++;
        } while ((int32_t)index < (int32_t)count);
    }
    g_combat_result_count = 0u;
    g_record_pool_state_word = 0u;
    return pool;
}

/* 0xb0018, 184 bytes. Allocate the combat results of a campaign event: one
 * for every two weapons that the units of the list at LIST_ADDR carry, 2000
 * when they carry none. Stores the number at COUNT_ADDR, clears the results
 * without a shooter and returns the array. */
ef_addr32 alloc_campaign_combat_results(ef_addr32 list_addr, ef_addr32 count_addr)
{
    ef_addr32 node = EF_U32(list_addr);
    ef_addr32 table = 0;
    int32_t i;

    EF_U32(count_addr) = 0;
    while (node != 0) {
        int32_t v = EF_MOBILE(node)->weapon_load;

        EF_S32(count_addr) += (v - (v >> 31)) >> 1;
        node = EF_MOBILE(node)->next;
    }
    if (EF_S32(count_addr) == 0) {
        EF_U32(count_addr) = 0x7d0;
    }
    if (EF_S32(count_addr) > 0) {
        uint32_t size = (uint32_t)EF_S32(count_addr) * sizeof(ef_combat_result);

        table = guest_fn_cc6c0_q(size, 0x18dd14u, size, (uint32_t)EF_S32(count_addr));
        guest_fn_b3fb0(table, 0, (uint32_t)EF_S32(count_addr) * sizeof(ef_combat_result));
    }
    for (i = 0; i < EF_S32(count_addr); i++) {
        ef_combat_result *result = EF_RESULT_AT(table, i);

        result->shooter_mission = -1;
        result->shooter_flight = -1;
        result->shooter_unit = -1;
    }
    g_combat_result_count = 0;
    g_record_pool_state_word = 0;
    return table;
}
