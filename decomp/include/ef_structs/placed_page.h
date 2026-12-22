/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_PLACED_PAGE_H
#define EF_STRUCTS_PLACED_PAGE_H

#include "ef_types.h"

/* A shape page placed in the world, in the ring at g_placed_pages. */
typedef struct EF_PACKED ef_placed_page {
    int32_t x, y, z;
    int16_t page;                    /* +0x0c */
} ef_placed_page;
EF_STATIC_ASSERT(ef_placed_page_page_off, offsetof(ef_placed_page, page) == 0x0c);
EF_STATIC_ASSERT(ef_placed_page_size, sizeof(ef_placed_page) == 14);

#endif
