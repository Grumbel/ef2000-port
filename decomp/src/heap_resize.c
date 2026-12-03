/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint8_t g_dos_extender_mode;
extern uint8_t g_x32_dpmi_submode;

uint32_t heap_resize_data_selector(void);
#ifdef __WATCOMC__
#pragma aux heap_resize_data_selector = "xor eax,eax" "mov ax,ds" value [eax] modify exact [eax]
#endif

/* 0x10d1fd. The resize primitive reports whether the block can be
 * resized, whether it is blocked, or how much the heap needs to grow. */
ef_addr32 resize_heap_block_10d1fd(ef_addr32 block, uint32_t size)
{
    uint8_t grew = 0;

    for (;;) {
        uint32_t extra;
        uint32_t result = resize_heap_extent_10d235(heap_resize_data_selector(),
                                                    block, size, &extra);
        uint8_t mode;

        if (result == 0u)
            return block;
        if (result == 1u)
            return 0u;

        mode = g_dos_extender_mode;
        if ((mode == 1u && g_x32_dpmi_submode == 0u) || mode == 9u)
            return 0u;
        if (result == 2u) {
            if (grew || heap_grow_10d80b(extra) == 0u)
                return 0u;
            grew = 1;
        }
    }
}
