/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_UNIT_LINK_SCAN_H
#define EF_STRUCTS_UNIT_LINK_SCAN_H

#include "ef_types.h"

#define EF_UNIT_LINK_SLOTS 8

typedef struct EF_PACKED ef_unit_link_scan {
    uint8_t reserved_000[0x12a];
    uint8_t link_mode;
    int16_t links[EF_UNIT_LINK_SLOTS];
    int16_t candidate;
    uint8_t phase;
    uint8_t slot;
    uint8_t reserved_13f[0x2d];
    uint8_t kind;
} ef_unit_link_scan;

EF_STATIC_ASSERT(unit_link_mode_off, offsetof(ef_unit_link_scan, link_mode) == 0x12a);
EF_STATIC_ASSERT(unit_link_array_off, offsetof(ef_unit_link_scan, links) == 0x12b);
EF_STATIC_ASSERT(unit_link_candidate_off, offsetof(ef_unit_link_scan, candidate) == 0x13b);
EF_STATIC_ASSERT(unit_link_phase_off, offsetof(ef_unit_link_scan, phase) == 0x13d);
EF_STATIC_ASSERT(unit_link_slot_off, offsetof(ef_unit_link_scan, slot) == 0x13e);
EF_STATIC_ASSERT(unit_link_kind_off, offsetof(ef_unit_link_scan, kind) == 0x16c);

/* This view starts at the range field of each aircraft profile. */
typedef struct EF_PACKED ef_unit_link_range {
    uint32_t range;
    uint8_t reserved_04[0xe1];
} ef_unit_link_range;

EF_STATIC_ASSERT(unit_link_range_stride, sizeof(ef_unit_link_range) == 0xe5);

#endif
