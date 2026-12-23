/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The circular list of links between units and markers. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_dword(const uint8_t *p)
{
    return (uint32_t)read_word(p) | ((uint32_t)read_word(p + 2) << 16);
}

/* 0x87f9c, 0x47 bytes. This is a circular list with the sentinel held in
 * a separate global; the header's +0x34 field points to the first node. */
ef_addr32 find_ui_linked_tag(uint8_t tag, int16_t value)
{
    const uint8_t *head = (const uint8_t *)ef_guest_memory_ptr(g_object_list_head);
    ef_addr32 node = read_dword(head + 0x34);
    while (node != g_object_list_end) {
        const uint8_t *p = (const uint8_t *)ef_guest_memory_ptr(node);
        if (p[0x50] == tag && (int16_t)read_word(p + 0x51) == value) {
            return node;
        }
        node = read_dword(p + 0x34);
    }
    return 0;
}

/* 0x8d0e0, 0x39 bytes. Visit every linked element, including duplicates;
 * EAX returns the sentinel after the final +0x34 traversal. */
ef_addr32 mark_ui_links_by_slot(int16_t slot)
{
    const uint8_t *head = (const uint8_t *)ef_guest_memory_ptr(g_object_list_head);
    ef_addr32 node = read_dword(head + 0x34);
    while (node != g_object_list_end) {
        uint8_t *p = (uint8_t *)ef_guest_memory_ptr(node);
        ef_addr32 next = read_dword(p + 0x34);
        if ((int16_t)read_word(p + 0x56) == slot) { p[0x42] = 1; }
        node = next;
    }
    return node;
}

/* 0x8f5d8, 26 bytes. If guest check 0x8c09c(record, value) is nonzero and
 * value equals the dword at +0x1c, clear that dword. */
void clear_matching_link_a(ef_addr32 record, uint32_t value)
{
    if (indexed_object_is_canonical(record) != 0 && value == EF_U32(record + 0x1cu))
        EF_U32(record + 0x1cu) = 0;
}

/* 0x90924, 26 bytes. As 0x8f5d8, but with the 0x90050 check. */
void clear_matching_link_b(ef_addr32 record, uint32_t value)
{
    if (scene_node_is_registered(record) != 0 && value == EF_U32(record + 0x1cu))
        EF_U32(record + 0x1cu) = 0;
}
