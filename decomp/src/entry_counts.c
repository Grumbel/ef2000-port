/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Counting the ready and filled entries of groups. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xbcc2c, 332 bytes. Check that an object has a ready sub-entry (matching its type's code) and set the flag at +0x36; returns 1 or 0. */
uint32_t object_has_ready_entry_bcc2c(ef_addr32 obj)
{
    uint32_t type = EF_U8(obj + 0xbu);
    int16_t i;

    if (type == 0x31 || type == 0x49) {
        i = 0;
        if ((int16_t)EF_S16(obj + 0x2au) > 0) {
            do {
                ef_addr32 sub = EF_U32(obj + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;
                uint32_t code = EF_U8(sub);
                int match;

                if (type == 0x31)
                    match = (code == 0x37);
                else
                    match = (code == 0x4b || code == 0x4c || code == 0x4d || code == 0x4a || code == 0x4e);
                if (match && (uint16_t)record_is_strong(sub) != 0) {
                    EF_U16(obj + 0x36u) = 1;
                    return 1;
                }
                i++;
            } while (i < EF_S16(obj + 0x2au));
        }
        EF_U16(obj + 0x36u) = 0;
        return 1;
    }
    if (type == 0xb || type == 0x56) {
        uint8_t want = map_code_bcc04((uint8_t)type);

        if (want != 0) {
            i = 0;
            if (EF_S16(obj + 0x2au) > 0) {
                do {
                    ef_addr32 sub = EF_U32(obj + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;

                    if (EF_U8(sub) == want && (uint16_t)record_is_strong(sub) != 0) {
                        EF_U16(obj + 0x36u) = 1;
                        return 1;
                    }
                    i++;
                } while (i < EF_S16(obj + 0x2au));
            }
        }
    }
    EF_U16(obj + 0x36u) = 0;
    return 0;
}

/* 0xbcda0, 246 bytes. Count the ready sub-entries of an object (see bcc2c); types 0xb/0x56 also clear the flag at +0x36. */
uint8_t count_ready_entries_bcda0(ef_addr32 obj)
{
    uint32_t type = EF_U8(obj + 0xbu);
    uint8_t n = 0;
    int16_t i;

    if (type == 0x31 || type == 0x49) {
        i = 0;
        if (EF_S16(obj + 0x2au) > 0) {
            do {
                ef_addr32 sub = EF_U32(obj + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;
                uint32_t code = EF_U8(sub);

                if (type == 0x31) {
                    if (code == 0x37 && (uint16_t)record_is_strong(sub) != 0)
                        n++;
                } else if (code == 0x4a || code == 0x4b || code == 0x4c) {
                    n++;
                } else if (code == 0x4d && (uint16_t)record_is_strong(sub) != 0) {
                    n++;
                }
                i++;
            } while (i < EF_S16(obj + 0x2au));
        }
    } else if (type == 0xb || type == 0x56) {
        uint8_t want = (uint8_t)map_code_bcc04((uint8_t)type);

        if (want != 0) {
            i = 0;
            if (EF_S16(obj + 0x2au) > 0) {
                do {
                    ef_addr32 sub = EF_U32(obj + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;

                    if (EF_U8(sub) == want && (uint16_t)record_is_strong(sub) != 0)
                        n++;
                    i++;
                } while (i < EF_S16(obj + 0x2au));
            }
            EF_U16(obj + 0x36u) = 0;
        }
    }
    return n;
}

/* 0xf8988, 85 bytes. Find the last entry that is set and fails its check, clear it; report if found. */
uint32_t clear_failed_entry_f8988(ef_addr32 object)
{
    int16_t i = (int16_t)(EF_U8(object + 4u) - 1);
    uint32_t found = 0;

    while (i >= 0 && (uint16_t)found == 0) {
        uint32_t offset = (uint32_t)((int32_t)i * 10);

        if (EF_U16(EF_U32(object + 5u) + offset) != 0 &&
            (check_entry_f88a0(object, i) & 0xffffu) == 0) {
            EF_U16(EF_U32(object + 5u) + offset) = (uint16_t)found;
            found = 1;
        }
        i--;
    }
    return found;
}

/* 0xf89e0, 79 bytes. Count matching entries of a kind-0x15 list; 1 for other kinds. */
uint32_t count_kind_entries_f89e0(ef_addr32 object)
{
    uint32_t count = 0;
    int16_t i;

    if (EF_U8(object + 1u) != 0x15)
        return 1;
    for (i = 0; i < (int16_t)EF_U8(object + 4u); i++) {
        uint32_t code = EF_U8(EF_U32(object + 5u) + (uint32_t)((int32_t)i * 10) + 9u);

        if ((guest_fn_bd4e0(code) & 0xffffu) != 0)
            count++;
    }
    return count;
}

/* 0xf8a30, 69 bytes. Count the filled entries whose code passes the 0xbd4e0 test. */
uint32_t count_filled_entries_f8a30(ef_addr32 object)
{
    uint32_t count = 0;
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(object + 4u); i++) {
        uint32_t offset = (uint32_t)((int32_t)i * 10);
        uint32_t code = EF_U8(EF_U32(object + 5u) + offset + 9u);

        if ((guest_fn_bd4e0(code) & 0xffffu) != 0 &&
            EF_U16(EF_U32(object + 5u) + offset) != 0)
            count++;
    }
    return count;
}

/* 0xf8acc, 71 bytes. Decrement the last set entry that accepts it; report if one did. */
uint32_t decrement_last_entry_f8acc(ef_addr32 object)
{
    int16_t i = (int16_t)(EF_U8(object + 4u) - 1);
    uint32_t done = 0;

    while (i >= 0 && (uint16_t)done == 0) {
        ef_addr32 entry = EF_U32(object + 5u) + (uint32_t)((int32_t)i * 10);

        if (EF_U16(entry) != 0 && (decrement_f8a78(entry) & 0xffffu) != 0)
            done = 1;
        i--;
    }
    return done;
}

/* 0xf8e14, 47 bytes. Count the entries whose first word is nonzero. */
uint32_t count_set_entries_f8e14(ef_addr32 object)
{
    uint32_t count = 0;
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(object + 4u); i++) {
        if (EF_U16(EF_U32(object + 5u) + (uint32_t)((int32_t)i * 10)) != 0)
            count++;
    }
    return count;
}

/* 0xfaafc, 130 bytes. Count the active elite 0x15-byte entries of a group whose code is not in the set; the original then always returns 1. */
uint32_t count_group_entries_faafc(ef_addr32 group)
{
    int16_t count = 0;
    int16_t i;

    for (i = 0; i < EF_S16(group + 0x2au); i++) {
        ef_addr32 entry = EF_U32(group + 0x2cu) + (uint32_t)((int32_t)i * 0x15);
        if (is_active_bec84(entry) != 0 && (uint16_t)record_is_elite(entry) != 0
            && (uint16_t)code_in_set_bcb50(EF_U8(entry)) == 0)
            count++;
    }
    /* ORIGINAL BUG: the count is clamped up to 3 and then any value above 1 yields 1, so the result is always 1. */
    (void)count;
    return 1;
}

/* 0xfab80, 112 bytes. Half the number of non-type-1 sub-entries of an object, clamped to 1..2. */
int32_t half_active_entry_count_fab80(ef_addr32 object)
{
    int16_t count = 0;
    int16_t i = 0;
    int32_t half;

    while (i < (int16_t)EF_U8(object + 0x12u)) {
        if (EF_U8(EF_U32(object + 0x13u) + (uint32_t)(int32_t)i * 0x7cu + 3u) != 1)
            count++;
        i++;
    }
    half = (int32_t)count / 2;
    if (half < 1)
        half = 1;
    if (half > 2)
        half = 2;
    return half;
}

/* 0xfabf0, 87 bytes. 1 when the object has at least one active entry whose code passes the set test. */
int32_t has_active_entry_fabf0(ef_addr32 object)
{
    int16_t found = 0;
    int16_t i = 0;

    if ((int16_t)EF_U16(object + 0x2au) > 0) {
        do {
            uint32_t offset = (uint32_t)((int32_t)i * 0x15);
            ef_addr32 base = EF_U32(object + 0x2cu);

            if ((is_active_bec84(base + offset) & 0xffffu) != 0 &&
                (code_in_set_bcb50(EF_U8(base + offset)) & 0xffffu) != 0)
                found++;
            i++;
        } while (i < (int16_t)EF_U16(object + 0x2au));
    }
    if (found > 1)
        return 1;
    return found;
}
