/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#if defined(EF_DECOMP_HOST_TEST) || defined(EF_DECOMP_NATIVE)
#include "ef_guest_memory.h"
#endif
#include "ef_mem.h"

#if defined(EF_DECOMP_HOST_TEST) || defined(EF_DECOMP_NATIVE)
#define LINK_GUEST_MEMORY_PTR(address) ef_guest_memory_ptr(address)
#else
#define LINK_GUEST_MEMORY_PTR(address) ((void *)(uintptr_t)(address))
#endif

/* 0x38658, 0x1a bytes, two independent caller functions. EDX optionally
 * carries a candidate record with a 32-bit alternate at +0x15. The table
 * fallback sign-extends AX, without checking bounds or table nullness. */
ef_addr32 resolve_link_pointer(int16_t index, ef_addr32 candidate)
{
    if (candidate != 0) {
        const ef_link_candidate *entry =
            (const ef_link_candidate *)LINK_GUEST_MEMORY_PTR(candidate);
        if (entry->alternate != 0) { return entry->alternate; }
    }
    return g_link_pointer_table[index];
}

/* 0x3856c, 0x17 bytes, three independent callers. Original code saves
 * EDX/EBX, resolves the record's current link, then writes the result back
 * to the same +0x18 field. EAX retains the new pointer on return. */
ef_addr32 refresh_link_pointer(ef_addr32 reference)
{
    ef_link_reference *record =
        (ef_link_reference *)LINK_GUEST_MEMORY_PTR(reference);
    ef_addr32 found = resolve_link_pointer(record->index, record->current);
    record->current = found;
    return found;
}

#undef LINK_GUEST_MEMORY_PTR

/* 0x8ccec, 90 bytes. Reset a unit's link slots to 0xff. */
void reset_unit_links_8ccec(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    uint32_t i;

    if (unit == 0)
        return;
    EF_U16(unit + 0x143u) = 0xff;
    EF_U8(unit + 0x12au) = 1;
    for (i = 0; i < 8; i++)
        EF_U16(unit + 0x12bu + i * 2u) = 0xff;
    EF_U16(unit + 0x13bu) = 0xff;
    EF_U8(unit + 0x13du) = 3;
    EF_U8(unit + 0x13eu) = 8;
    EF_U16(unit + 0x13bu) = 0;
}

/* 0x38584, 71 bytes. Take the next free slot index of the 2000-slot table. */
uint32_t take_free_slot_38584(void)
{
    uint32_t index = 0;

    if (EF_S16(0x001a1504u) < 0x7d0) {
        index = EF_U16(0x001a1504u);
        EF_U32(0x0019f5b0u + (uint32_t)((int32_t)(int16_t)index * 4)) = 0;
        EF_U16(0x001a1504u) = (uint16_t)(index + 1u);
        return index;
    }
    ui_report_missing_record(0x00183434u);
    return index;
}

/* 0x8cd48, 46 bytes. Word 0x12db60 = 1; 0x8c0f0(0) returns a signed word in
 * AX; unless it is -1, store it at word 0x1f71d0 and at +0x16 of the object
 * returned by 0x8c0bc(sign-extended AX). */
void select_object_8cd48(void)
{
    int16_t value;
    EF_U16(0x0012db60u) = 1;
    value = (int16_t)allocate_unit_slot_8c0f0(0);
    if ((int32_t)value != -1) {
        ef_addr32 object = indexed_object_direct_slot((int32_t)value);
        g_excluded_object_index = (uint16_t)value;
        EF_U16(object + 0x16u) = (uint16_t)value;
    }
}
