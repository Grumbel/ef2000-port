/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The groups of menus and their current node. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa992c, 97 bytes. Rotate the saved list state into place; returns the global at 0x146e18. */
uint32_t restore_list_state_a992c(void)
{
    EF_U16(0x004194bcu) = g_parser_group_count;
    EF_U32(0x004191d8u) = g_parser_group_head;
    EF_U32(0x004191e4u) = g_current_menu_strip;
    EF_U32(0x004191f0u) = g_script_current_instruction;
    g_parser_group_count = EF_U16(0x004194beu);
    g_parser_group_head = EF_U32(0x004191f4u);
    g_current_menu_strip = EF_U32(0x004191e0u);
    g_script_current_instruction = EF_U32(0x004191e8u);
    g_script_current_instruction = EF_U32(EF_U32(0x004191e8u) + 5u);
    return get_menu_pool_base();
}

/* 0xa9d0c, 60 bytes. Select the list node at position count (1-based) and return its payload. */
uint32_t select_list_node_a9d0c(void)
{
    uint16_t count = g_parser_group_count;
    ef_addr32 node = g_parser_group_head;
    int16_t i = 1;

    while ((int32_t)i < (int32_t)count) {
        i++;
        node = EF_U32(node);
    }
    g_current_menu_strip = node;
    g_parser_group_count = count;
    return EF_U32(node + 8u);
}

/* 0xaafe8, 120 bytes. Find a node in the nested group lists; report its index and group index. */
uint32_t find_node_position_aafe8(ef_addr32 out_index, ef_addr32 out_group, ef_addr32 target)
{
    ef_addr32 group = g_parser_group_head;
    int16_t group_index = 0;

    while ((int32_t)group_index < (int32_t)g_parser_group_count) {
        ef_addr32 node = EF_U32(group + 8u);
        int16_t i = 0;

        while ((int32_t)i < (int32_t)EF_U16(group + 0xcu)) {
            if (target == node) {
                EF_U16(out_index) = (uint16_t)i;
                EF_U16(out_group) = (uint16_t)group_index;
                return 1;
            }
            i++;
            node = EF_U32(node + 1u);
        }
        group_index++;
        group = EF_U32(group);
    }
    return 0;
}

/* 0xa9490, 82 bytes. Step a list cursor n rows forward and latch the result. */
void step_list_cursor_a9490(ef_addr32 list, int16_t n)
{
    ef_addr32 node = EF_U32(list);
    int16_t count;
    int16_t i;

    if (g_parser_state_1371ff != 0)
        EF_U16(list + 0x12u) = (uint16_t)(n + 1);
    count = (int16_t)(n * (int16_t)EF_U16(list + 6u));
    if (count > 0) {
        i = 0;
        do {
            i++;
            node = EF_U32(node + 1u);
        } while (i < count);
    }
    g_script_pending_branch = node;
    if (EF_U8(list + 0xcu) != 0) {
        g_script_branch_target = EF_U32(g_script_current_instruction + 1u);
        g_script_branch_countdown = 2;
    }
}

/* 0xaa2f8, 85 bytes. Return 1 when the row (+0xb) or column (+0xc) bytes of a record fall outside the list limits, else 0. */
uint32_t position_out_of_range_aa2f8(ef_addr32 rec)
{
    uint32_t row = EF_U8(rec + 0xbu);
    uint32_t col = EF_U8(rec + 0xcu);
    uint32_t node = g_parser_group_head;
    uint32_t i;
    if (row >= g_parser_group_count)
        return 1u;
    for (i = 0; i < row; i++)
        node = EF_U32(node);
    if (col >= EF_U16(node + 0xcu))
        return 1u;
    return 0u;
}

/* Append node to the doubly linked list whose head word is at head_addr (links at +0/+4). */
static void append_list_node(ef_addr32 head_addr, ef_addr32 node)
{
    ef_addr32 head = EF_U32(head_addr);

    if (head == 0) {
        EF_U32(node) = head;
        EF_U32(head_addr) = node;
        EF_U32(node + 4u) = head;
    } else {
        ef_addr32 tail = head;

        if (EF_U32(head) != 0) {
            do
                tail = EF_U32(tail);
            while (EF_U32(tail) != 0);
        }
        EF_U32(tail) = node;
        EF_U32(node) = 0;
        EF_U32(node + 4u) = tail;
    }
}

/* 0xaa1e4, 66 bytes. */
void append_node_aa1e4(ef_addr32 node)
{
    g_parser_variable_count = (uint16_t)((uint16_t)g_parser_variable_count + 1u);
    append_list_node(0x004191fcu, node);
}

/* 0xaa228, 69 bytes. Append a child (links at +1/+5) to the list of the current owner. */
void append_child_aa228(ef_addr32 node)
{
    ef_addr32 owner = g_current_menu_strip;
    ef_addr32 first;

    EF_U16(owner + 0xcu) = (uint16_t)(EF_U16(owner + 0xcu) + 1u);
    first = EF_U32(owner + 8u);
    if (first == 0) {
        EF_U32(owner + 8u) = node;
        EF_U32(node + 1u) = first;
        EF_U32(node + 5u) = first;
    } else {
        ef_addr32 tail = first;

        if (EF_U32(first + 1u) != 0) {
            do
                tail = EF_U32(tail + 1u);
            while (EF_U32(tail + 1u) != 0);
        }
        EF_U32(tail + 1u) = node;
        EF_U32(node + 1u) = 0;
        EF_U32(node + 5u) = tail;
    }
}

/* 0xaa270, 66 bytes. */
void append_node_aa270(ef_addr32 node)
{
    g_parser_group_count = (uint16_t)(g_parser_group_count + 1u);
    append_list_node(0x00419200u, node);
}

/* 0xaa2b4, 68 bytes. Resolve the (parent index, child index) pair of node to the child pointer. */
void resolve_child_aa2b4(ef_addr32 node)
{
    ef_addr32 p = g_parser_group_head;
    uint32_t i;

    for (i = 0; i < EF_U8(node + 0xbu); i++)
        p = EF_U32(p);
    p = EF_U32(p + 8u);
    for (i = 0; i < EF_U8(node + 0xcu); i++)
        p = EF_U32(p + 1u);
    EF_U32(node + 0xdu) = p;
}
