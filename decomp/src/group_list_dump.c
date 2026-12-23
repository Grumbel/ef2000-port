/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xb29a8, 129 bytes. EAX list, EDX output; EDX/EAX scratch,
 * EBX/ECX/ESI/EDI/EBP preserved, plain RET. Callers b26d2/b26ff. */
void dump_group_list_b29a8(ef_addr32 list, uint32_t out)
{
    uint32_t group_index = 0u;
    uint32_t item_index;
    ef_addr32 group;
    int32_t count;
    ef_addr32 name;

    count = EF_S16(list + 1u);
    name = EF_U32(0x00132cd0u + (uint32_t)EF_U8(list) * 4u);
    print_to_handle_b1bb0(out, 0x0018e2a4u, name, count);
    if (EF_S16(list + 1u) > 0) {
        do {
            group = EF_U32(list + 3u)
                + (uint32_t)(int32_t)(int16_t)group_index * 6u;
            print_to_handle_b1bb0(out, 0x0018e2bcu, (int32_t)EF_S16(group));
            item_index = 0u;
            for (;;) {
                group = EF_U32(list + 3u)
                    + (uint32_t)(int32_t)(int16_t)group_index * 6u;
                if ((int16_t)item_index >= EF_S16(group))
                    break;
                print_class_record_b2960(EF_U32(group + 2u)
                    + (uint32_t)(int32_t)(int16_t)item_index * 17u, out);
                item_index++;
            }
            group_index++;
        } while ((int16_t)group_index < EF_S16(list + 1u));
    }
}

/* 0xb2758, 183 bytes. Print the records of the list whose head pointer is at HEAD_PTR (link +4) that are of kind 0 (byte +0xb) and whose coordinate word pairs (+0x19/+0x21, +0x1b/+0x23, +0x1d/+0x25, +0x1f/+0x27) match (X, Y): each match is printed with 0xb21ec to the handle OUT (stack argument, ret 4) followed by two copies of the separator format 0x18e060. Stops after MAX matches. Returns the number printed. */
uint32_t print_matching_records_b2758(uint32_t x, uint32_t y, uint32_t max, uint32_t head_ptr, uint32_t out)
{
    uint32_t node = EF_U32(head_ptr);
    uint32_t n = 0u;
    while (node != 0u) {
        if (EF_MOBILE(node)->kind == EF_MISSION_KIND_PLANE) {
            if (((uint16_t)EF_MOBILE(node)->missions[0] == (x & 0xffffu) && (uint16_t)EF_MOBILE(node)->flights[0] == (y & 0xffffu)) ||
                ((uint16_t)EF_MOBILE(node)->missions[1] == (x & 0xffffu) && (uint16_t)EF_MOBILE(node)->flights[1] == (y & 0xffffu)) ||
                ((uint16_t)EF_MOBILE(node)->missions[2] == (x & 0xffffu) && (uint16_t)EF_MOBILE(node)->flights[2] == (y & 0xffffu)) ||
                ((uint16_t)EF_MOBILE(node)->missions[3] == (x & 0xffffu) && (uint16_t)EF_MOBILE(node)->flights[3] == (y & 0xffffu))) {
                n++;
                print_record_b21ec(EF_MOBILE(node)->pilot, out);
                print_to_handle_b1bb0(out, 0x0018e060u);
                print_to_handle_b1bb0(out, 0x0018e060u);
                if ((n & 0xffffu) == (max & 0xffffu))
                    return n;
            }
        }
        node = EF_MOBILE(node)->next;
    }
    return n;
}

/* 0xb2d04, 135 bytes. Debug dump of the list LIST (EAX; first node at +0, links at +4) to the file handle FILE (EBX): print the header text FMT (ECX), the separator 0x18e384, the list's id word (0xbc5d0, signed) with 0x18e3a4 and the four signed words S0..S3 (stack, ret 0x10) with 0x18e3c8, then dump every node with 0xb2b00 (passing EDX = E and the file). */
void dump_list_b2d04(ef_addr32 list, uint32_t e, uint32_t file, ef_addr32 fmt, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3)
{
    ef_addr32 node = EF_U32(list);
    print_to_handle_b1bb0(file, fmt);
    print_to_handle_b1bb0(file, 0x0018e384u);
    print_to_handle_b1bb0(file, 0x0018e3a4u, (uint32_t)(int32_t)(int16_t)guest_fn_bc5d0_x(list));
    print_to_handle_b1bb0(file, 0x0018e3c8u, (uint32_t)(int32_t)(int16_t)s0, (uint32_t)(int32_t)(int16_t)s1,
                   (uint32_t)(int32_t)(int16_t)s2, (uint32_t)(int32_t)(int16_t)s3);
    while (node != 0u) {
        dump_mission_node_b2b00(node, e, file);
        node = EF_U32(node + 4u);
    }
}
