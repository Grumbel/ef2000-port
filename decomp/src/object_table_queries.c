/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

/* 0x8c09c, size 0x20, five caller functions. Test whether the object
 * at EAX is the entry returned for its +0x14 signed high-word index. */
uint8_t indexed_object_is_canonical(ef_addr32 object)
{
    if (object == 0) { return 0; }
    const ef_scene_node *node = (const ef_scene_node *)ef_guest_memory_ptr(object);
    int16_t index = (int16_t)((uint32_t)node->index_packed >> 16);
    return (uint8_t)(lookup_indexed_object(index) == object);
}

/* 0x8c0bc, size 0x09, three caller functions. The original sign-extends
 * AX, then indexes the raw fixed-address table without a bounds check. */
ef_addr32 indexed_object_direct_slot(int16_t slot)
{
    return g_indexed_object_table[slot];
}

/* 0x8c064, 55 bytes. Is value present in the 0x898-entry table at 0x20f550? */
uint8_t table_contains_8c064(uint32_t value)
{
    int16_t i;

    for (i = 0; i < 0x898; i++) {
        if (EF_U32(0x0020f550u + (uint32_t)((int32_t)i * 4)) == value)
            return 1;
    }
    return 0;
}

/* 0x8c0c8, 37 bytes. Set the unit table entry INDEX; 0x898 or more is fatal
 * ("out of array space for plane structures"). */
void set_unit_pointer(int16_t index, uint32_t value)
{
    if (index >= 0x898)
        ui_report_missing_record(0x0018a8a0u);
    EF_U32(0x0020f550u + (uint32_t)((int32_t)index * 4)) = value;
}
