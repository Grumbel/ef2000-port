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
void free_campaign_side(ef_addr32 record)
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
        ef_addr32 next = EF_AREA(node)->next;

        if (EF_AREA(node)->name != 0)
            guest_fn_cc768(EF_AREA(node)->name);
        if (EF_AREA(node)->shape_name != 0)
            guest_fn_cc768(EF_AREA(node)->shape_name);
        if (EF_AREA(node)->parts != 0)
            guest_fn_cc768(EF_AREA(node)->parts);
        guest_fn_cc768(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(other) = 0;
}

/* 0xb1918, 91 bytes. Free the owned blocks of a record, then the record. */
void free_record_b1918(ef_addr32 record)
{
    if (EF_BASE(record)->units != 0)
        guest_fn_cc768(EF_BASE(record)->units);
    if (EF_BASE(record)->units_used != 0)
        guest_fn_cc768(EF_BASE(record)->units_used);
    if (EF_BASE(record)->ground_units != 0)
        guest_fn_cc768(EF_BASE(record)->ground_units);
    if (EF_BASE(record)->ground_units_used != 0)
        guest_fn_cc768(EF_BASE(record)->ground_units_used);
    if (EF_BASE(record)->slot_count != 0)
        guest_fn_cc768(EF_BASE(record)->slots);
    guest_fn_cc768(record);
}

/* 0xb19a0, 66 bytes. Free a record with an owned block, a nested block and its own storage. */
void free_nested_record_b19a0(ef_addr32 record)
{
    ef_addr32 nested;

    if (record == 0)
        return;
    if (EF_MOBILE(record)->name != 0)
        guest_fn_cc768(EF_MOBILE(record)->name);
    nested = EF_MOBILE(record)->pilot;
    if (nested != 0) {
        if (EF_PILOT(nested)->name != 0)
            guest_fn_cc768(EF_PILOT(nested)->name);
        guest_fn_cc768(EF_MOBILE(record)->pilot);
    }
    guest_fn_cc768(record);
}

/* 0xca838, 58 bytes. Unlink and free every kind-2 node of the list. */
void free_kind2_nodes_ca838(ef_addr32 head, ef_addr32 other)
{
    ef_addr32 node = EF_U32(head);

    while (node != 0) {
        ef_addr32 next = EF_MOBILE(node)->next;

        if (EF_MOBILE(node)->kind == EF_MISSION_KIND_GROUND) {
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

/* 0xb16c0, 64 bytes. Free a record with 10-byte entries (count at +5, array at +6). */
void free_entry_array_b16c0(ef_addr32 record)
{
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(record + 5u); i++) {
        ef_addr32 sub = EF_U32(EF_U32(record + 6u) + (uint32_t)(int32_t)i * 10u + 4u);

        if (sub != 0)
            guest_fn_cc768(sub);
    }
    guest_fn_cc768(EF_U32(record + 6u));
    guest_fn_cc768(record);
}

/* 0xb1700, 64 bytes. As above with count at +4 and array at +5. */
void free_entry_array_b1700(ef_addr32 record)
{
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(record + 4u); i++) {
        ef_addr32 sub = EF_U32(EF_U32(record + 5u) + (uint32_t)(int32_t)i * 10u + 4u);

        if (sub != 0)
            guest_fn_cc768(sub);
    }
    guest_fn_cc768(EF_U32(record + 5u));
    guest_fn_cc768(record);
}

/* 0xb1740, 146 bytes. Free the sub-allocations of an object. */
void free_object_b1740(ef_addr32 object)
{
    const ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(object);
    int16_t i;
    if (flight->waypoints != 0)
        guest_fn_cc768(flight->waypoints);
    if (flight->targets != 0)
        guest_fn_cc768(flight->targets);
    if (flight->pilots != 0) {
        for (i = 0; i < (int16_t)flight->count; ++i) {
            uint32_t block = EF_U32(flight->pilots + (uint32_t)(int32_t)i * 0x16u);
            if (block != 0)
                guest_fn_cc768(block);
        }
        guest_fn_cc768(flight->pilots);
    }
    if (flight->diversion != 0)
        guest_fn_cc768(flight->diversion);
    if (flight->unit_numbers != 0)
        guest_fn_cc768(flight->unit_numbers);
    if (g_frontend_connection_mode != 3 && flight->attack_route != 0)
        guest_fn_cc768(flight->attack_route);
}

/* 0xb17d4, 61 bytes. Free a record with 0x7c-byte objects (count at +0x12, array at +0x13). */
void free_object_array_b17d4(ef_addr32 record)
{
    int16_t i;
    ef_addr32 array;

    for (i = 0; i < EF_MISSION(record)->flight_count; i++)
        free_object_b1740(ef_guest_address(EF_MISSION_FLIGHT(record, i)));
    array = EF_MISSION(record)->flights;
    if (array != 0)
        guest_fn_cc768(array);
    guest_fn_cc768(record);
}

/* 0xb1814, 41 bytes. Free each node of the list at *head via 0xb17d4, then clear *head and *tail. */
void free_list_b1814(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_MISSION(node)->next;
        guest_fn_b17d4(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb188c, 41 bytes. As 0xb1814 through 0xb1840. */
void free_campaign_sides(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b1840(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb1974, 41 bytes. As 0xb1814 through 0xb1918. */
void free_list_b1974(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b1918(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb19e4, 41 bytes. As 0xb1814 through 0xb19a0. */
void free_list_b19e4(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b19a0(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb1a10, 42 bytes. Release *SLOT through 0xcc768 when it is set, then
 * clear it and the dwords 0x1379a8 and 0x1379b0. */
void release_pointer_b1a10(ef_addr32 slot)
{
    if (EF_U32(slot) != 0)
        guest_fn_cc768(EF_U32(slot));
    EF_U32(slot) = 0;
    EF_U32(0x001379a8u) = 0;
    g_combat_result_count = 0;
}

/* 0xb1a3c, 42 bytes. As 0xb1a10, clearing the dwords 0x1379ac and 0x1379b4. */
void release_pointer_b1a3c(ef_addr32 slot)
{
    if (EF_U32(slot) != 0)
        guest_fn_cc768(EF_U32(slot));
    EF_U32(slot) = 0;
    g_completion_entry_limit = 0;
    g_completion_entry_count = 0;
}

/* 0xb1ae4, 41 bytes. As 0xb1814 through 0xb1a68. */
void free_list_b1ae4(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b1a68(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xcbf00, 30 bytes. Release dword 0x1379c8 through 0xcc768 when set, then clear it. */
void release_pointer_1379c8(void)
{
    uint32_t pointer = g_side_relations;
    if (pointer != 0)
        guest_fn_cc768(pointer);
    g_side_relations = 0;
}
