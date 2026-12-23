/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/record_tree.h"
#include "ef_globals.h"

/* 0xb1a68, 121 bytes. EAX record; all other registers preserved, RET.
 * Sole caller b1af5 keeps its next-list pointer in EDX across this call. */
void free_record_tree_b1a68(ef_addr32 rec)
{
    uint32_t group_index = 0u;
    uint32_t entry_index;
    ef_addr32 group;
    ef_addr32 allocation;

    if (rec == 0u)
        return;
    if (EF_S16(rec + 0x1eu) > 0) {
        do {
            entry_index = 0u;
            for (;;) {
                group = EF_U32(rec + 0x20u)
                    + (uint32_t)(int32_t)(int16_t)group_index * 10u;
                if ((int16_t)entry_index >= EF_S16(group + 4u))
                    break;
                allocation = EF_U32(EF_U32(group + 6u)
                    + (uint32_t)(int32_t)(int16_t)entry_index * 6u + 2u);
                if (allocation != 0u)
                    guest_fn_cc768(allocation);
                entry_index++;
            }
            allocation = EF_U32(group + 6u);
            if (allocation != 0u)
                guest_fn_cc768(allocation);
            group_index++;
        } while ((int16_t)group_index < EF_S16(rec + 0x1eu));
    }
    allocation = EF_U32(rec + 0x20u);
    if (allocation != 0u)
        guest_fn_cc768(allocation);
    guest_fn_cc768(rec);
}

/* 0xb1840, 76 bytes. Free the four blocks of a record, then the record. */
void free_record_b1840(ef_addr32 record)
{
    if (EF_U32(record + 0xcu) != 0)
        guest_fn_cc768(EF_U32(record + 0xcu));
    if (EF_U32(record + 0x10u) != 0)
        guest_fn_cc768(EF_U32(record + 0x10u));
    if (EF_U32(record + 0x14u) != 0)
        guest_fn_cc768(EF_U32(record + 0x14u));
    if (EF_U32(record + 0x18u) != 0)
        guest_fn_cc768(EF_U32(record + 0x18u));
    guest_fn_cc768(record);
}

/* 0xb18b8, 93 bytes. Free every node of the list (and their three owned blocks), then clear both heads. */
void free_node_list_b18b8(ef_addr32 head, ef_addr32 other)
{
    ef_addr32 node = EF_U32(head);

    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);

        if (EF_U32(node + 0xcu) != 0)
            guest_fn_cc768(EF_U32(node + 0xcu));
        if (EF_U32(node + 0x10u) != 0)
            guest_fn_cc768(EF_U32(node + 0x10u));
        if (EF_U32(node + 0x2cu) != 0)
            guest_fn_cc768(EF_U32(node + 0x2cu));
        guest_fn_cc768(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(other) = 0;
}

/* 0xb1918, 91 bytes. Free the owned blocks of a record, then the record. */
void free_record_b1918(ef_addr32 record)
{
    if (EF_U32(record + 0x33u) != 0)
        guest_fn_cc768(EF_U32(record + 0x33u));
    if (EF_U32(record + 0x37u) != 0)
        guest_fn_cc768(EF_U32(record + 0x37u));
    if (EF_U32(record + 0x3eu) != 0)
        guest_fn_cc768(EF_U32(record + 0x3eu));
    if (EF_U32(record + 0x42u) != 0)
        guest_fn_cc768(EF_U32(record + 0x42u));
    if (EF_U16(record + 0x48u) != 0)
        guest_fn_cc768(EF_U32(record + 0x4au));
    guest_fn_cc768(record);
}

/* 0xb19a0, 66 bytes. Free a record with an owned block, a nested block and its own storage. */
void free_nested_record_b19a0(ef_addr32 record)
{
    ef_addr32 nested;

    if (record == 0)
        return;
    if (EF_U32(record + 0xfu) != 0)
        guest_fn_cc768(EF_U32(record + 0xfu));
    nested = EF_U32(record + 0x4du);
    if (nested != 0) {
        if (EF_U32(nested) != 0)
            guest_fn_cc768(EF_U32(nested));
        guest_fn_cc768(EF_U32(record + 0x4du));
    }
    guest_fn_cc768(record);
}

/* 0xca838, 58 bytes. Unlink and free every kind-2 node of the list. */
void free_kind2_nodes_ca838(ef_addr32 head, ef_addr32 other)
{
    ef_addr32 node = EF_U32(head);

    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);

        if (EF_U8(node + 0xbu) == 2) {
            unlink_node_bc594(node, head, other);
            free_nested_record_b19a0(node);
        }
        node = next;
    }
}

/* 0x7ccd0, 10 bytes. Tail-call 0xb1a10 with EAX = 0x1379bc. */
uint32_t call_b1a10_1379bc(void)
{
    return guest_fn_b1a10(0x001379bcu);
}
