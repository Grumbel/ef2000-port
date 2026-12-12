/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_TITLE_H
#define EF_STRUCTS_TITLE_H

#include "ef_types.h"

/* Only the shared pointer and the record stride are known at 0xabf24. */
#pragma pack(push, 1)
typedef struct ef_title_slot {
    ef_addr32 shared;
    uint8_t unknown[14];
} ef_title_slot;
#pragma pack(pop)
EF_STATIC_ASSERT(title_slot_size, sizeof(ef_title_slot) == 18);
EF_STATIC_ASSERT(title_slot_shared, offsetof(ef_title_slot, shared) == 0);

#endif
