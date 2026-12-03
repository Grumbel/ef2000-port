/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint8_t g_dos_extender_mode;

/* 0xe8651, 166 bytes. Try to resize in place before allocating a
 * replacement. The original restores the old extent on allocation failure. */
ef_addr32 reallocate_heap_e8651(ef_addr32 block, uint32_t size)
{
    uint32_t old_size;
    ef_addr32 replacement;

    if (block == 0u)
        return allocate_heap_fc795(size);
    if (size == 0u) {
        heap_free_find_fa9d2(block);
        return 0u;
    }

    old_size = block_start_10d1f4(block);
    replacement = resize_heap_block_10d1fd(block, size);
    if (replacement != 0u)
        return replacement;

    if (g_dos_extender_mode == 1u) {
        replacement = resize_heap_backing_10d4c4(block - 4u, size + 4u);
        if (replacement != 0u)
            return replacement + 4u;
    }

    replacement = allocate_heap_fc795(size);
    if (replacement == 0u) {
        resize_heap_block_10d1fd(block, old_size);
        return 0u;
    }

    memcpy_dc832(replacement, block, old_size);
    heap_free_find_fa9d2(block);
    return replacement;
}
