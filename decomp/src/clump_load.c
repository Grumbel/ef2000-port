/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_structs/clump.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_clump.h"
#endif

/* 0xea270, 378 bytes. Load the shape or sprite list and its members.
 * ORIGINAL BUG: the entry count is the number of removed CR bytes,
 * rather than the number of newline-separated names. */
void clump_load(ef_addr32 descriptor)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 buffer = native_clump_path(descriptor);
#else
    uint8_t path[0x50];
    ef_addr32 buffer = ef_guest_address(path);
#endif
    ef_clump *clump = ef_guest_memory_ptr(descriptor);
    ef_clump_entry *entries;
    ef_addr32 list, cursor, data;
    uint32_t size, total = 0u;
    int32_t i;

    if (clump->count != 0)
        release_record_ea240(descriptor);
    copy_string_9d749(buffer, clump->name);
    size = read_file_payload_size_b3b90(buffer);
    if (size == 0u) {
        build_path_9c9c0(buffer, clump->name);
        size = read_file_payload_size_b3b90(buffer);
        if (size == 0u)
            return;
    }
#ifdef EF_DECOMP_NATIVE
    list = native_clump_list(buffer, size);
#else
    list = alloc_zeroed_checked_ea100(size + 1u);
    load_file_unpacked_b3c04(buffer, list);
#endif
    EF_U8(list + size) = 0u;
    clump->count = (int32_t)strip_carriage_returns(list);
    clump->index = alloc_zeroed_checked_ea100((uint32_t)clump->count * sizeof(*entries));
    entries = ef_guest_memory_ptr(clump->index);
    cursor = list;
    for (i = 0; i < clump->count; ++i) {
        ef_addr32 name = cursor;
        cursor = split_line(cursor);
        build_path_from_record_ea17c(buffer, descriptor, name);
        size = lookup_in_archives_9cb70(buffer);
        if (size == 0u) {
#ifdef EF_DECOMP_NATIVE
            native_clump_missing(buffer);
#else
            /* Original indirect caller-clean variadic diagnostic. */
#ifdef __WATCOMC__
            typedef void (__cdecl *Diagnostic)(ef_addr32, ef_addr32);
#else
            typedef void (*Diagnostic)(ef_addr32, ef_addr32);
#endif
            ((Diagnostic)(uintptr_t)g_gui_error_hook)(0x00191518u, buffer);
#endif
        }
        entries[i].size = size;
        total += size;
    }
    data = alloc_zeroed_checked_ea100(total);
    clump->data = data;
    cursor = list;
    for (i = 0; i < clump->count; ++i) {
        ef_addr32 name = cursor;
        cursor += strlen_ds(cursor) + 1u;
        build_path_from_record_ea17c(buffer, descriptor, name);
        entries[i].data = data;
        data += entries[i].size;
        read_chunk_header_ea1a0(clump->index + (uint32_t)i * sizeof(*entries), buffer);
        entries[i].hash = name_hash_ebfd0(name);
    }
    guest_fn_dedde_x(clump->index, (uint32_t)clump->count, sizeof(*entries), 0x000ea1e8u);
    guest_release_block(list);
}

/* 0xea1a0, 70 bytes. Read a header into an object and take its chunk size when tagged 'RA'. */
void read_chunk_header_ea1a0(ef_addr32 object, uint32_t source)
{
    int16_t tag;

#ifdef EF_DECOMP_NATIVE
    native_clump_read(source, EF_U32(object + 8u), EF_U32(object + 4u));
#else
    guest_fn_9cc28(source, EF_U32(object + 8u));
#endif
    tag = (int16_t)EF_U16(EF_U32(object + 8u));
    if (tag == 0x524a)
        guest_fatal_arg(0x00191500u, source);
    if (tag == 0x4152)
        EF_U32(object + 4u) = EF_U32(EF_U32(object + 8u) + 4u);
}

/* 0xea420, 70 bytes. Decode the current chunk either with the 'RA' decoder or a plain copy. */
void decode_chunk_ea420(uint32_t destination)
{
    ef_addr32 table = EF_U32(0x004644d0u);
    ef_addr32 data = EF_U32(table + 8u);

    if ((int16_t)EF_U16(data) == 0x4152) {
        if (((uint8_t)unpack_ra_10da50(data, destination) & 0xffu) == 0)
            ui_report_missing_record(0x0019152cu);
        return;
    }
    guest_fn_dc832(destination, data, EF_U32(table + 4u));
}

/* 0xea3ec, 40 bytes. Rebuild the cached chunk when the descriptor has one; true if present. */
uint8_t refresh_cached_chunk_ea3ec(ef_addr32 descriptor, ef_addr32 text)
{
    EF_U32(0x004644d0u) = 0;
    if (EF_U32(descriptor + 0xcu) != 0)
        EF_U32(0x004644d0u) = guest_fn_ea20c_w(descriptor, text);
    return EF_U32(0x004644d0u) != 0;
}

/* 0xea414, 9 bytes. */
uint32_t read_link_ea414(void)
{
    return EF_U32(EF_U32(0x004644d0u) + 4u);
}
