/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Finding a file name in an archive's table. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/archive_context.h"

/* 0xeb520, 373 bytes. Normalise NAME into a lowercase key (strip the context prefix at +0x94/+0x124, replace a leading known directory prefix by its index digit and a known extension by its letter), hash it and binary-search the context's entry table; returns the entry or 0. */
ef_addr32 lookup_name_entry_eb520(ef_addr32 name, ef_addr32 context)
{
#ifdef EF_DECOMP_NATIVE
    /* Native host stack pointers do not fit in the 32-bit guest ABI. */
    extern ef_addr32 ef_decomp_archive_frame(void);
    ef_addr32 keyAddr = ef_decomp_archive_frame();
    ef_addr32 workAddr = keyAddr + 0x90u;
    ef_addr32 hashAddr = workAddr + 0x9cu;
#else
    char key[0x90];
    char work[0x9c];
    uint32_t hash;
    ef_addr32 keyAddr = ef_guest_address(key);
    ef_addr32 workAddr = ef_guest_address(work);
    ef_addr32 hashAddr = ef_guest_address(&hash);
#endif
    const ef_archive_context *archive;
    int32_t index;
    ef_addr32 dot;

    if (context == 0u)
        return 0u;
    archive = ef_guest_memory_ptr(context);
    copy_string_9d749(workAddr, name);
    lowercase_string(workAddr);
    if (archive->prefix_length != 0u &&
        compare_strings_e5c03(workAddr, context + offsetof(ef_archive_context, prefix),
                              archive->prefix_length) == 0)
        copy_string_9d749(workAddr, workAddr + archive->prefix_length + 1u);
    copy_string_9d749(keyAddr, workAddr);
    for (index = 0; index < archive->directory_count; ++index) {
        ef_addr32 directory = EF_U32(archive->directories + index * 4u);
        uint32_t length = strlen_ds(directory);
        if (compare_strings_e5c03(keyAddr, directory, length) == 0) {
            copy_string_9d749(keyAddr + 1u, keyAddr + length);
            EF_U8(keyAddr) = (uint8_t)(index + '0');
            break;
        }
    }
    dot = find_last_char(keyAddr, '.');
    if (dot != 0u) {
        for (index = 0; index < archive->extension_count; ++index) {
            ef_addr32 extension = EF_U32(archive->extensions + index * 4u);
            if (guest_strcmp(dot, extension) == 0)
                break;
        }
        if (index < archive->extension_count) {
            EF_U8(dot) = (uint8_t)(index + 'A');
            EF_U8(dot + 1u) = 0u;
        } else {
            copy_string_9d749(dot, dot + 1u);
        }
    }
    EF_U32(hashAddr) = name_hash_ebfd0(keyAddr);
    return bsearch_entries_eb4dc(hashAddr, archive->entries, archive->entry_count);
}

/* 0xebfd0, 182 bytes. Hash up to the first 15 characters of a name into 32 bits (length, sum, running sum, mix and ordering bits; '_' is skipped). */
uint32_t name_hash_ebfd0(ef_addr32 text)
{
    int32_t len = (int32_t)strlen_ds(text);
    uint8_t bits = 0;
    uint8_t mix = 0;
    uint8_t sum2 = 0;
    uint8_t sum1 = 0;
    uint8_t c = EF_U8(text);
    int16_t i = 0;

    if ((int16_t)len > 15)
        len = 15;
    if ((int16_t)len > 0) {
        do {
            if (i != 0 && c != 0x5f) {
                bits = (uint8_t)(bits + bits);
                bits = (uint8_t)(bits | (c < EF_U8(text + (uint32_t)(int32_t)i) ? 1u : 0u));
            }
            c = EF_U8(text + (uint32_t)(int32_t)i);
            if (c != 0x5f) {
                sum1 = (uint8_t)(sum1 + c);
                mix = (uint8_t)(mix + mix);
                sum2 = (uint8_t)(sum2 + sum1);
                mix = (uint8_t)(mix ^ c);
            } else {
                mix = (uint8_t)(mix - (uint8_t)i);
            }
            i++;
        } while (i < (int16_t)len);
    }
    return (((uint32_t)len & 0xfu) << 28) | (((uint32_t)sum1 & 0xfu) << 24) | ((uint32_t)sum2 << 16)
         | ((uint32_t)mix << 8) | (uint32_t)bits;
}

/* 0xeb4dc, 65 bytes. Binary search 12-byte entries sorted by their first signed dword. */
ef_addr32 bsearch_entries_eb4dc(ef_addr32 key_ptr, ef_addr32 table, int32_t count)
{
    int32_t key = EF_S32(key_ptr);
    int32_t low = 0;
    int32_t high = count - 1;

    while (low <= high) {
        int32_t mid = (low + high) >> 1;
        ef_addr32 entry = table + (uint32_t)(mid * 12);
        int32_t value = EF_S32(entry);

        if (value == key)
            return entry;
        if (value > key) {
            if (mid == 0)
                return 0;
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }
    return 0;
}

/* 0xeb9f8, 84 bytes. */
uint32_t resolve_entry_eb9f8(uint32_t key, ef_addr32 object)
{
    ef_addr32 entry;
    uint32_t result;
    int32_t kind;
    if (object == 0)
        return 0;
    entry = lookup_name_entry_eb520(key, object);
    if (entry == 0)
        return 0;
    result = EF_U32(entry + 8u);
    guest_fn_eb698(EF_U32(entry + 4u), object);
    kind = EF_S32(object + 0x146u) >> 16;
    if (kind == 0x524a)
        return EF_U32(object + 0x14cu) + 0x10u;
    if (kind == 0x4152)
        return EF_U32(object + 0x14cu);
    return result;
}

/* 0xeba4c, 21 bytes. Zero when EDX is zero, else dword +8 of 0xeb520's result (or 0). */
uint32_t lookup_field_eba4c(uint32_t key, uint32_t index)
{
    ef_addr32 entry;
    if (index == 0)
        return 0;
    entry = lookup_name_entry_eb520(key, index);
    if (entry == 0)
        return 0;
    return EF_U32(entry + 8u);
}
