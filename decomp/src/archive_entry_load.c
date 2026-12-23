/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/archive_context.h"
#include "ef_globals.h"

/* 0xeba64, 169 bytes. Load the entry NAME of the open archive CONTEXT
 * into DEST. An RJ entry is read so that it ends 16 bytes past the
 * unpacked end of DEST and is unpacked in place; an RA entry goes to its
 * own decoder, whose result is returned; anything else is read as is.
 * Returns 0 for a null context or an unknown name. */
uint8_t load_archive_entry_eba64(ef_addr32 name, ef_addr32 dest, ef_addr32 context)
{
    ef_archive_context *archive = (ef_archive_context *)ef_guest_memory_ptr(context);
    const ef_archive_entry *entry;
    uint32_t size;

    if (context == 0u)
        return 0u;
    entry = (const ef_archive_entry *)ef_guest_memory_ptr(lookup_name_entry_eb520(name, context));
    if (entry == 0)
        return 0u;
    size = entry->size;
    seek_record_eb698(entry->position, context);
    if (archive->header_tag == EF_ARCHIVE_TAG_RJ) {
        ef_addr32 packed = archive->header_unpacked_size + 0x10u + dest - size;

        read_handle_a79d4(archive->handle, size, packed);
        guest_fn_f9ee0_x(dest, packed);
    } else if (archive->header_tag == EF_ARCHIVE_TAG_RA) {
        return (uint8_t)guest_fn_fa02c_x(archive->handle, dest);
    } else {
        seek_start_a7ab4(archive->handle, entry->position);
        read_handle_a79d4(archive->handle, size, dest);
    }
    return 1u;
}

/* 0xeb698, 71 bytes. Seek the context's handle to the given position; on a position change first reread the 8-byte header into context+0x148 and remember the position at +0x150. */
void seek_record_eb698(ef_addr32 pos, ef_addr32 ctx)
{
    if (pos != EF_U32(ctx + 0x150u)) {
        seek_start_a7ab4(EF_U32(ctx), pos);
        EF_U16(ctx + 0x148u) = 0;
        read_handle_a79d4(EF_U32(ctx), 8, ctx + 0x148u);
        EF_U32(ctx + 0x150u) = pos;
    }
    seek_start_a7ab4(EF_U32(ctx), pos);
}

/* 0xebb10, 69 bytes. Read an entry's block: find the directory entry for the key in the context, seek the context's handle to the entry position and read its length into the buffer; returns 1 on success, 0 when the context or entry is missing. */
uint8_t read_entry_block_ebb10(uint32_t key, ef_addr32 buffer, ef_addr32 ctx)
{
    ef_addr32 entry;

    if (ctx == 0)
        return 0;
    entry = guest_fn_eb520_x(key, ctx);
    if (entry == 0)
        return 0;
    seek_start_a7ab4(EF_U32(ctx), EF_U32(entry + 4u));
    read_handle_a79d4(EF_U32(ctx), EF_U32(entry + 8u), buffer);
    return 1;
}
