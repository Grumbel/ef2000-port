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

/* 0xbd508, 75 bytes. Count the 10-byte entries of the record that are special and non-empty. */
uint32_t count_special_entries_bd508(ef_addr32 record)
{
    uint32_t count = 0;
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(record + 5u); i++) {
        ef_addr32 entry = EF_U32(record + 6u) + (uint32_t)((int32_t)i * 10);

        if ((slot_type_is_special_bd490(EF_U8(entry + 9u), EF_U8(record)) & 0xffffu) != 0 && EF_U16(entry) != 0)
            count++;
    }
    return count;
}

/* 0xbd554, 82 bytes. Count the special entries of a kind-0x15 record, 1 for other kinds. */
uint32_t count_entries_bd554(ef_addr32 record)
{
    uint32_t count = 0;
    int16_t i;

    if (EF_U8(record + 1u) != 0x15)
        return 1;
    for (i = 0; i < (int16_t)EF_U8(record + 5u); i++) {
        ef_addr32 entry = EF_U32(record + 6u) + (uint32_t)((int32_t)i * 10);

        if ((slot_type_is_special_bd490(EF_U8(entry + 9u), EF_U8(record)) & 0xffffu) != 0)
            count++;
    }
    return count;
}

/* 0xbd73c, 94 bytes. True when some window of (width) consecutive 9-byte entries are all unused. */
uint32_t has_free_run_bd73c(ef_addr32 object, int16_t width)
{
    int16_t start;

    for (start = 0; (int32_t)start < (int32_t)((int32_t)EF_U32(object + 0x46u) >> 16) - (int32_t)width * 2; start++) {
        int16_t index = start;
        int16_t free_count = 0;

        while ((int32_t)index < (int32_t)start + (int32_t)width * 2) {
            ef_addr32 entry = EF_U32(object + 0x4au) + (uint32_t)((int32_t)index * 9);

            if (EF_U8(entry + 3u) == 0)
                free_count++;
            index++;
        }
        if (free_count >= width)
            return 1;
    }
    return 0;
}

/* 0xbd86c, 92 bytes. True when a non-kind-2 record has a filled entry (scanned from the end) that passes the check. */
uint32_t record_has_valid_entry_bd86c(ef_addr32 record)
{
    int16_t found = 0;
    int16_t i;

    if (EF_U8(record + 1u) == 2)
        return 0;
    for (i = (int16_t)(EF_U8(record + 5u) - 1); i >= 0 && found == 0; i--) {
        ef_addr32 entry = EF_U32(record + 6u) + (uint32_t)((int32_t)i * 10);

        if (EF_U16(entry) != 0 && (guest_fn_bd7cc(entry, EF_U8(record)) & 0xffffu) != 0)
            found = 1;
    }
    return (uint32_t)(uint16_t)found;
}

/* 0xbecc0, 55 bytes. Count the 21-byte entries of the object that pass the check. */
uint32_t count_valid_entries_becc0(ef_addr32 object)
{
    uint32_t count = 0;
    int16_t i;

    for (i = 0; i < (int16_t)EF_U16(object + 0x2au); i++) {
        if ((is_active_bec84(EF_U32(object + 0x2cu) + (uint32_t)((int32_t)i * 0x15)) & 0xffffu) != 0)
            count++;
    }
    return count;
}

/* 0xcc840, 83 bytes. Count the 21-byte entries that are free (0xff) or reserved (0xfe) for other kinds. */
uint32_t count_open_entries_cc840(ef_addr32 object)
{
    uint32_t count = 0;
    int16_t i;

    for (i = 0; i < (int16_t)EF_U16(object + 0x2au); i++) {
        uint32_t code = EF_U8(EF_U32(object + 0x2cu) + (uint32_t)((int32_t)i * 0x15));

        if (code == 0xff) {
            count++;
        } else if (code == 0xfe) {
            uint32_t kind = EF_U8(object + 0xbu);

            if (kind != 0x49 && kind != 0x4f)
                count++;
        }
    }
    return count;
}

/* 0xf88a0, 69 bytes. */
uint32_t check_entry_f88a0(ef_addr32 object, int16_t index)
{
    uint32_t r = guest_fn_bd4e0(EF_U8(EF_U32(object + 5u) + (uint32_t)((int32_t)index * 10) + 9u));
    int16_t a;
    int16_t b;

    if ((uint16_t)r == 0)
        return r;
    a = (int16_t)guest_fn_f8a30(object);
    b = (int16_t)guest_fn_f89e0(object);
    return a <= b;
}

/* 0xf88e8, 78 bytes. As 0xbd6d8 for the layout with count byte +4 and array +5. */
void count_slots_f88e8(ef_addr32 object)
{
    int16_t i;
    EF_U8(object + 2u) = 0;
    EF_U8(object + 3u) = 0;
    for (i = 0; i < (int16_t)EF_U8(object + 4u); ++i) {
        ef_addr32 slot = EF_U32(object + 5u) + (uint32_t)(int32_t)i * 10u;
        if (EF_U16(slot) != 0) {
            EF_U8(object + 3u) = (uint8_t)(EF_U8(object + 3u) + 1u);
            EF_U8(object + 2u) = (uint8_t)(EF_U8(object + 2u) + EF_U8(slot + 3u));
        }
    }
}

/* 0xf8938, 80 bytes. As 0xbd688 for the layout with count byte +4 and array +5. */
void reset_slots_f8938(ef_addr32 object)
{
    int16_t i;
    EF_U8(object + 2u) = 0;
    EF_U8(object + 3u) = EF_U8(object + 4u);
    for (i = 0; i < (int16_t)EF_U8(object + 4u); ++i) {
        ef_addr32 slot = EF_U32(object + 5u) + (uint32_t)(int32_t)i * 10u;
        EF_U16(slot) = 1;
        EF_U8(object + 2u) = (uint8_t)(EF_U8(object + 2u) + EF_U8(slot + 3u));
        EF_U8(slot + 3u) = EF_U8(slot + 2u);
    }
}

/* 0xf8a78, 81 bytes. Decrement byte +3 while it exceeds 2 (modes 0 and 2) or 3 (other modes). */
uint32_t decrement_f8a78(ef_addr32 object)
{
    uint8_t mode = EF_U8(object + 9u);
    uint32_t threshold = (mode == 0 || mode == 2) ? 2u : 3u;
    if (EF_U8(object + 3u) > threshold) {
        EF_U8(object + 3u) = (uint8_t)(EF_U8(object + 3u) - 1u);
        return 1;
    }
    return 0;
}

/* 0xbd5a8, 78 bytes. */
uint32_t slot_usable_bd5a8(ef_addr32 object, int16_t slot)
{
    uint32_t type = EF_U8(EF_U32(object + 6u) + (uint32_t)(int32_t)slot * 10u + 9u);
    if ((uint16_t)slot_type_is_special_bd490((uint8_t)type, EF_U8(object)) == 0)
        return 0;
    if ((int16_t)guest_fn_bd508(object) > (int16_t)guest_fn_bd554(object))
        return 0;
    return 1;
}

/* 0xbd688, 80 bytes. Mark all slots (10 bytes each) present and total their counts. */
void reset_slots_bd688(ef_addr32 object)
{
    int16_t i;
    EF_U8(object + 2u) = 0;
    EF_U8(object + 3u) = EF_U8(object + 5u);
    for (i = 0; i < (int16_t)EF_U8(object + 5u); ++i) {
        ef_addr32 slot = EF_U32(object + 6u) + (uint32_t)(int32_t)i * 10u;
        EF_U16(slot) = 1;
        EF_U8(object + 2u) = (uint8_t)(EF_U8(object + 2u) + EF_U8(slot + 3u));
        EF_U8(slot + 3u) = EF_U8(slot + 2u);
    }
}

/* 0xbd6d8, 78 bytes. Count the present slots and total their counts. */
void count_slots_bd6d8(ef_addr32 object)
{
    int16_t i;
    EF_U8(object + 2u) = 0;
    EF_U8(object + 3u) = 0;
    for (i = 0; i < (int16_t)EF_U8(object + 5u); ++i) {
        ef_addr32 slot = EF_U32(object + 6u) + (uint32_t)(int32_t)i * 10u;
        if (EF_U16(slot) != 0) {
            EF_U8(object + 3u) = (uint8_t)(EF_U8(object + 3u) + 1u);
            EF_U8(object + 2u) = (uint8_t)(EF_U8(object + 2u) + EF_U8(slot + 3u));
        }
    }
}

/* 0xbec84, 59 bytes. */
uint32_t is_active_bec84(ef_addr32 object)
{
    uint32_t id;

    if (EF_U8(object + 0x14u) >= 4u)
        return 0;
    if ((int32_t)EF_U8(object + 5u) <= 0x32)
        return 0;
    if (EF_U8(object + 6u) == 0)
        return 0;
    id = EF_U8(object);
    return id != 0xffu && id != 0xfeu;
}
