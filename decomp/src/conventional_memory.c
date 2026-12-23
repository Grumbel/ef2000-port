/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Blocks of conventional memory from the DOS free list. */

#include <stddef.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x510, 113 bytes. Allocate a paragraph-aligned block and register it in the 12-entry pool. */
uint32_t alloc_aligned_510(uint32_t size)
{
    uint32_t far_ptr = allocate_conventional_block_9be38(size + 0xfu);
    uint32_t linear;
    uint32_t aligned;
    uint32_t index;

    if (far_ptr == 0)
        return far_ptr;
    linear = (far_ptr & 0xffffu) + (far_ptr >> 16) * 16u;
    aligned = linear + (0x10u - (linear & 0xfu)) + g_runtime_segment_base;
    index = EF_U32(0x00120d20u);
    EF_U32(0x00195fc0u + index * 8u) = far_ptr;
    EF_U32(0x00195fc4u + index * 8u) = aligned;
    EF_U32(0x00120d20u) = index + 1u;
    if ((int32_t)(index + 1u) >= 0xc)
        ui_report_missing_record(0x0017f064u);
    return aligned;
}

typedef struct {
    uint32_t next;
    uint32_t size;
} ef_conventional_free_block;

EF_STATIC_ASSERT(ef_conventional_header_size, sizeof(ef_conventional_free_block) == 8);
EF_STATIC_ASSERT(ef_conventional_size_offset, offsetof(ef_conventional_free_block, size) == 4);

static ef_conventional_free_block *conventional_block(uint32_t far_address)
{
    return ef_guest_memory_ptr(real_mode_to_linear_9c1bb(far_address));
}

/* 0x9be38. Allocate from the DOS free list, splitting a larger block
 * at its high end so the remaining free block keeps its original address. */
uint32_t EF_CDECL allocate_conventional_block_9be38(uint32_t size)
{
    const uint32_t header_size = sizeof(ef_conventional_free_block);
    uint32_t request = size + header_size;

    if (size == 0)
        return 0;

    for (;;) {
        uint32_t current = g_conventional_free_list;
        uint32_t previous = 0;
        ef_conventional_free_block *block;
        uint32_t pages;
        uint32_t segment;

        while (current != 0) {
            block = conventional_block(current);
            if (block->size == size) {
                if (previous != 0)
                    conventional_block(previous)->next = block->next;
                else
                    g_conventional_free_list = block->next;
                return add_far_offset_9bfe3(current, header_size);
            }
            if (request <= block->size) {
                uint32_t allocated;

                block->size -= request;
                allocated = add_far_offset_9bfe3(current, block->size + header_size);
                conventional_block(allocated)->size = size;
                return add_far_offset_9bfe3(allocated, header_size);
            }
            previous = current;
            current = block->next;
        }

        pages = (size + (4096u - 1u) + header_size) >> 12;
        segment = dos_alloc_eb288(pages << 8);
        if (segment == 0)
            return 0;

        current = segment << 16;
        block = conventional_block(current);
        block->next = 0;
        block->size = (pages << 12) - header_size;
        if (previous != 0)
            conventional_block(previous)->next = current;
        else
            g_conventional_free_list = current;
    }
}
