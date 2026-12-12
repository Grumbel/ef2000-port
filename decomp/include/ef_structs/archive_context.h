/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_ARCHIVE_CONTEXT_H
#define EF_STRUCTS_ARCHIVE_CONTEXT_H

#include "ef_types.h"

/* An open archive (lookup 0xeb520, seek 0xeb698, load 0xeba64). The
 * eight-byte header of the entry last sought is cached at +0x148. */
typedef struct EF_PACKED ef_archive_context {
    uint32_t handle;
    uint8_t unknown_04[0x90];
    char prefix[0x90];
    uint32_t prefix_length;
    int32_t entry_count;
    int32_t directory_count;
    int32_t extension_count;
    ef_addr32 directories; /* array of guest string pointers */
    ef_addr32 extensions;
    uint8_t unknown_13c[8];
    ef_addr32 entries;     /* sorted by signed hash */
    uint16_t header_tag;           /* +0x148, 'RJ' 0x524a or 'RA' 0x4152 */
    uint16_t unknown_14a;
    uint32_t header_unpacked_size; /* +0x14c */
    uint32_t header_position;      /* +0x150, position the header was read at */
} ef_archive_context;
EF_STATIC_ASSERT(archive_prefix_off, offsetof(ef_archive_context, prefix) == 0x94);
EF_STATIC_ASSERT(archive_prefix_length_off, offsetof(ef_archive_context, prefix_length) == 0x124);
EF_STATIC_ASSERT(archive_entry_count_off, offsetof(ef_archive_context, entry_count) == 0x128);
EF_STATIC_ASSERT(archive_directory_count_off, offsetof(ef_archive_context, directory_count) == 0x12c);
EF_STATIC_ASSERT(archive_extension_count_off, offsetof(ef_archive_context, extension_count) == 0x130);
EF_STATIC_ASSERT(archive_directories_off, offsetof(ef_archive_context, directories) == 0x134);
EF_STATIC_ASSERT(archive_extensions_off, offsetof(ef_archive_context, extensions) == 0x138);
EF_STATIC_ASSERT(archive_entries_off, offsetof(ef_archive_context, entries) == 0x144);
EF_STATIC_ASSERT(ef_archive_context_tag_off, offsetof(ef_archive_context, header_tag) == 0x148);
EF_STATIC_ASSERT(ef_archive_context_position_off, offsetof(ef_archive_context, header_position) == 0x150);

/* A directory entry returned by 0xeb520. */
typedef struct EF_PACKED ef_archive_entry {
    int32_t hash;
    uint32_t position;
    uint32_t size;                 /* stored size */
} ef_archive_entry;
EF_STATIC_ASSERT(archive_hash_off, offsetof(ef_archive_entry, hash) == 0);
EF_STATIC_ASSERT(archive_position_off, offsetof(ef_archive_entry, position) == 4);
EF_STATIC_ASSERT(archive_size_off, offsetof(ef_archive_entry, size) == 8);
EF_STATIC_ASSERT(archive_entry_size, sizeof(ef_archive_entry) == 12);

#define EF_ARCHIVE_TAG_RJ 0x524au
#define EF_ARCHIVE_TAG_RA 0x4152u

#endif
