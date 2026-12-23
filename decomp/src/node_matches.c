/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Finding the campaign nodes that match keys and kinds. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/group_flags.h"

/* 0xb0554, 69 bytes. True when the list holds a node with the same two keys and the hash of b. */
uint32_t list_has_match_b0554(ef_addr32 a, ef_addr32 b, ef_addr32 list)
{
    uint32_t hash = guest_fn_ca9fc(EF_BASE(b)->position.x, EF_BASE(b)->position.y);
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        if (EF_U32(node + 9u) == EF_BASE(a)->position.x && EF_U32(node + 0xdu) == EF_BASE(a)->position.y
            && (uint16_t)hash == EF_U16(node + 0x1cu))
            return 1;
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xb4c20, 91 bytes. Find a kind-0x31 child (following the first link) that passes the check. */
ef_addr32 find_child_b4c20(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->previous;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && ((uint16_t)group_flag_negative_cc1ac(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->previous;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb4c7c, 93 bytes. Find a kind-0x31 sibling (following the second link) that passes the check. */
ef_addr32 find_sibling_b4c7c(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->next;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && ((uint16_t)group_flag_negative_cc1ac(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->next;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb4cdc, 91 bytes. As find_child_b4c20 with the 0xcc22c check. */
ef_addr32 find_child_b4cdc(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->previous;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && (guest_fn_cc22c(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->previous;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb4d38, 93 bytes. As find_sibling_b4c7c with the 0xcc22c check. */
ef_addr32 find_sibling_b4d38(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->next;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && (guest_fn_cc22c(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->next;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb55f8, 69 bytes. Find the list node matching two key pairs and a kind byte. */
ef_addr32 find_node_b55f8(ef_addr32 list, ef_addr32 a, ef_addr32 b, uint8_t kind)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        if (EF_U32(node + 9u) == EF_BASE(a)->position.x && EF_U32(node + 0xdu) == EF_BASE(a)->position.y
            && EF_U16(node + 0x15u) == (uint16_t)EF_BASE(b)->position.x && EF_U16(node + 0x17u) == (uint16_t)EF_BASE(b)->position.y
            && EF_U8(node + 0x1bu) == kind)
            return node;
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xbd8c8, 100 bytes. True when the list's index-th node matching the criteria exists. */
uint32_t nth_match_exists_bd8c8(uint8_t kind, int16_t index, uint8_t sub, ef_addr32 target, ef_addr32 stack_list)
{
    ef_addr32 node = EF_U32(stack_list);
    uint16_t seen = 0;

    while (node != 0) {
        if (EF_MOBILE(node)->type == kind && EF_MOBILE(node)->status == EF_STATUS_OK && EF_MOBILE(node)->assigned == 0
            && EF_MOBILE(node)->side == sub && EF_MOBILE(node)->position.x == EF_U32(target + 0x11u)
            && EF_MOBILE(node)->position.y == EF_U32(target + 0x15u))
            seen++;
        if (seen == (uint16_t)index)
            return 1;
        node = EF_MOBILE(node)->next;
    }
    return 0;
}

/* 0xbe438, 69 bytes. Find the kind-2 node of the list whose target matches the two keys and is valid. */
ef_addr32 find_target_be438(uint32_t key_a, uint32_t key_b, ef_addr32 list)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, 0);

        if (key_a == flight->start.x && key_b == flight->start.y && EF_MISSION(node)->kind == EF_MISSION_KIND_GROUND
            && (is_kind_bcbc0(flight->type) & 0xffffu) != 0)
            return node;
        node = EF_MISSION(node)->next;
    }
    return 0;
}

/* 0xcc468, 74 bytes. True when the first node of this kind has a negative flag byte. */
uint32_t node_has_negative_flag_cc468(uint8_t kind, ef_addr32 list)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        if (EF_U8(node + 0xbu) == kind) {
            int16_t i;

            for (i = 0; i < (int16_t)EF_U16(node + 9u); i++) {
                if ((int8_t)EF_U8(EF_U32(node + 0xcu) + (uint32_t)(int32_t)i) < 0)
                    return 1;
            }
            return 0;
        }
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xcc164, 36 bytes. In list EBX node number AL, set byte [dword +0xc + DL]
 * to 0x9c and byte [dword +0x10 + DL] to 0x7f. */
void mark_list_entry_9c(uint8_t node_index, uint8_t slot, ef_addr32 head)
{
    ef_addr32 node = list_nth(head, node_index);
    EF_U8(EF_U32(node + 0xcu) + slot) = 0x9c;
    EF_U8(EF_U32(node + 0x10u) + slot) = 0x7f;
}

/* 0xcc188, 36 bytes. As 0xcc164 with the value 0x64. */
void mark_list_entry_64(uint8_t node_index, uint8_t slot, ef_addr32 head)
{
    ef_addr32 node = list_nth(head, node_index);
    EF_U8(EF_U32(node + 0xcu) + slot) = 0x64;
    EF_U8(EF_U32(node + 0x10u) + slot) = 0x7f;
}

/* The three flag predicates share a record walk. Only the first matching
 * group is inspected, and indices 9 and 10 are always rejected. Match the
 * original AL input and low-byte index; the original may clobber EDX. The
 * arena linker removes the old in-place function-size restriction. */
static ef_group_flag_record *find_group_entry(ef_addr32 head_addr, uint8_t group)
{
    ef_addr32 address = EF_U32(head_addr);

    while (address != 0) {
        ef_group_flag_record *record = (ef_group_flag_record *)ef_guest_memory_ptr(address);
        if (record->group == group)
            return record;
        address = record->next;
    }
    return 0;
}

/* 0xcc1ac, 61 bytes. Is the flag byte for index negative? */
uint32_t group_flag_negative_cc1ac(uint8_t group, uint32_t index, ef_addr32 head_addr)
{
    ef_group_flag_record *record = find_group_entry(head_addr, group);

    index &= 0xffu;
    if (record == 0 || index == 10 || index == 9)
        return 0;
    return (int8_t)EF_U8(record->flags + index) < 0;
}

/* 0xcc1ec, 61 bytes. Is the flag byte for index zero? */
uint32_t group_flag_zero_cc1ec(uint8_t group, uint32_t index, ef_addr32 head_addr)
{
    ef_group_flag_record *record = find_group_entry(head_addr, group);

    index &= 0xffu;
    if (record == 0 || index == 10 || index == 9)
        return 0;
    return EF_U8(record->flags + index) == 0;
}

/* 0xcc22c, 61 bytes. Is the flag byte for index positive? */
uint32_t group_flag_positive_cc22c(uint8_t group, uint32_t index, ef_addr32 head_addr)
{
    ef_group_flag_record *record = find_group_entry(head_addr, group);

    index &= 0xffu;
    if (record == 0 || index == 10 || index == 9)
        return 0;
    return (int8_t)EF_U8(record->flags + index) > 0;
}

/* 0xcc26c, 25 bytes. Node in the list at *EDX whose byte +0xb equals AL; spliced, gameplay hit pending. */
ef_addr32 find_node_by_byte_b(uint8_t key, ef_addr32 head)
{
#if defined(__WATCOMC__)
    volatile uint8_t *node = (volatile uint8_t *)(uintptr_t)
        *(volatile uint32_t *)(uintptr_t)head;
    while (node != 0) {
        if (node[0xbu] == key)
            return ef_guest_address(node);
        node = (volatile uint8_t *)(uintptr_t)
            *(volatile uint32_t *)(uintptr_t)(node + 4u);
    }
    return 0;
#else
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        if (EF_U8(node + 0xbu) == key)
            return node;
        node = EF_U32(node + 4u);
    }
    return 0;
#endif
}
