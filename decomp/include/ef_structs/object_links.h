/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_OBJECT_LINKS_H
#define EF_STRUCTS_OBJECT_LINKS_H

#include "ef_types.h"

typedef struct EF_PACKED ef_object_link_record {
    uint8_t profile;
    uint8_t unknown_01[0x12];
    int16_t slots[3];
} ef_object_link_record;
EF_STATIC_ASSERT(ef_object_link_record_size, sizeof(ef_object_link_record) == 25);
EF_STATIC_ASSERT(ef_object_link_record_slots_off, offsetof(ef_object_link_record, slots) == 0x13);

typedef struct EF_PACKED ef_object_link_profile {
    uint8_t slot_count;
    uint8_t parameters[0x48];
} ef_object_link_profile;
EF_STATIC_ASSERT(ef_object_link_profile_size, sizeof(ef_object_link_profile) == 0x49);

/* 0x1f6ef4: three-byte marks indexed by signed object identifiers. */
typedef struct EF_PACKED ef_object_pair_mark {
    uint8_t state;
    uint16_t option;
} ef_object_pair_mark;
EF_STATIC_ASSERT(ef_object_pair_mark_size, sizeof(ef_object_pair_mark) == 3);

/* 0x1f8d00: the source copier at 0x78aa8 writes the marker at +0x56. */
typedef struct EF_PACKED ef_navigation_record {
    uint8_t unknown_00[0x56];
    uint16_t marker;
} ef_navigation_record;
EF_STATIC_ASSERT(ef_navigation_record_marker_off, offsetof(ef_navigation_record, marker) == 0x56);

#endif
