/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_UNIT_LINK_SCAN_H
#define EF_STRUCTS_UNIT_LINK_SCAN_H

#include "ef_types.h"

#define EF_UNIT_LINK_SLOTS 8

/* Contact range fields within each aircraft profile. */
typedef struct EF_PACKED ef_unit_link_range {
    double range_factor;
    uint32_t range;
    int32_t candidate_range;
    uint8_t reserved_10[0xd5];
} ef_unit_link_range;

EF_STATIC_ASSERT(unit_link_scan_range_off, offsetof(ef_unit_link_range, range) == 8);
EF_STATIC_ASSERT(unit_link_check_range_off, offsetof(ef_unit_link_range, candidate_range) == 12);
EF_STATIC_ASSERT(unit_link_range_stride, sizeof(ef_unit_link_range) == 0xe5);

#endif
