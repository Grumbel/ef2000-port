/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CLUMP_H
#define EF_STRUCTS_CLUMP_H

#include "ef_types.h"

/* 0xea270 builds a sorted index over a contiguous block in list order.
 * RA records retain the packed data but publish the expanded length. */
typedef struct ef_clump {
    ef_addr32 name, prefix, suffix;
    int32_t count;
    ef_addr32 index, data;
} ef_clump;
typedef struct ef_clump_entry {
    uint32_t hash, size;
    ef_addr32 data;
    uint32_t unused;
} ef_clump_entry;

EF_STATIC_ASSERT(clump_size_layout, sizeof(ef_clump) == 24);
EF_STATIC_ASSERT(clump_name_layout, offsetof(ef_clump, name) == 0);
EF_STATIC_ASSERT(clump_prefix_layout, offsetof(ef_clump, prefix) == 4);
EF_STATIC_ASSERT(clump_suffix_layout, offsetof(ef_clump, suffix) == 8);
EF_STATIC_ASSERT(clump_count_layout, offsetof(ef_clump, count) == 12);
EF_STATIC_ASSERT(clump_index_layout, offsetof(ef_clump, index) == 16);
EF_STATIC_ASSERT(clump_data_layout, offsetof(ef_clump, data) == 20);
EF_STATIC_ASSERT(clump_entry_size_layout, sizeof(ef_clump_entry) == 16);
EF_STATIC_ASSERT(clump_entry_hash_layout, offsetof(ef_clump_entry, hash) == 0);
EF_STATIC_ASSERT(clump_entry_length_layout, offsetof(ef_clump_entry, size) == 4);
EF_STATIC_ASSERT(clump_entry_data_layout, offsetof(ef_clump_entry, data) == 8);
EF_STATIC_ASSERT(clump_entry_unused_layout, offsetof(ef_clump_entry, unused) == 12);

#define EF_SHAPE_CLUMP 0x001603f4u
#define EF_SPRITE_CLUMP 0x0016040cu

#endif
