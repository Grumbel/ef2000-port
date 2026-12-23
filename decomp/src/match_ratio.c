/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define MATCH_U16(a) (*(volatile uint16_t *)ef_guest_memory_ptr(a))
#define MATCH_U32(a) (*(volatile uint32_t *)ef_guest_memory_ptr(a))
#define MATCH_S32(a) (*(volatile int32_t *)ef_guest_memory_ptr(a))

/* The two dword counters are consumed as signed words by the original.
 * Retain x87 precision, exceptions and single final float rounding. */
static void store_match_ratio(const uint32_t *counts);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux store_match_ratio = \
    "fild word ptr [eax]" \
    "fild word ptr [eax+4]" \
    "fdivp st(1),st" \
    "fld qword ptr ds:[001809b3h]" \
    "fxch st(1)" \
    "fmul st,st(1)" \
    "fsubp st(1),st" \
    "fstp dword ptr ds:[00197670h]" \
    parm [eax] modify []
#else
static void store_match_ratio(const uint32_t *counts)
{
    long double ratio = (long double)(int16_t)counts[0]
        / (long double)(int16_t)counts[1];
    long double scale = *(double *)ef_guest_memory_ptr(0x001809b3u);
    g_match_ratio = (float)(scale - ratio * scale);
}
#endif

/* 0xc964,218 bytes. No inputs, EAX scratch, six registers preserved,
 * plain RET. Sole caller c27f discards EAX. */
void update_match_ratio_c964(void)
{
    int16_t group_count = (int16_t)MATCH_U16(0x001a53c0u);
    int32_t record_count = MATCH_S32(0x001379b0u);
    uint32_t counts[2];
    uint32_t group_index;
    uint32_t record_index;
    uint32_t offset;
    ef_addr32 rec;
    uint16_t selected;
    uint16_t record_group;

    counts[0] = 0u;
    counts[1] = 0u;
    for (group_index = 0u; (int16_t)group_index < group_count; group_index++) {
        offset = (uint32_t)(int32_t)(int16_t)group_index * 2u;
        if (MATCH_U16(0x00197320u + offset) != 0u)
            counts[1] += MATCH_U16(0x001a53b0u + offset);
    }
    for (record_index = 0u; (int32_t)(int16_t)record_index < record_count;
         record_index++) {
        rec = MATCH_U32(0x001379bcu)
            + (uint32_t)(int32_t)(int16_t)record_index * 54u;
        selected = MATCH_U16(0x00197696u);
        record_group = MATCH_U16(rec + 22u);
        if (record_group != selected)
            continue;
        for (group_index = 0u; (int16_t)group_index < group_count; group_index++) {
            offset = (uint32_t)(int32_t)(int16_t)group_index * 2u;
            record_group = MATCH_U16(rec + 24u);
            if (record_group == MATCH_U16(0x001a5280u + offset)
                && MATCH_U16(0x00197320u + offset) != 0u
                && (MATCH_S32(rec + 10u) >> 16) == 1)
                counts[0]++;
        }
    }
    store_match_ratio(counts);
    MATCH_U32(0x001379b0u) = (uint32_t)record_count;
    MATCH_U16(0x001a53c0u) = (uint16_t)group_count;
}

/* 0xb0718, 156 bytes. Ratio of listed entries of kind 1 or 2 to all matching entries. */
double match_ratio_b0718(uint8_t type, uint32_t arg, ef_addr32 listp)
{
    double n1 = 0.0;
    double n2 = 0.0;
    ef_addr32 node;

    for (node = EF_U32(listp); node != 0; node = EF_MOBILE(node)->next) {
        if (EF_MOBILE(node)->kind == EF_MISSION_KIND_PLANE && (uint16_t)group_flag_negative_cc1ac(type, EF_MOBILE(node)->side, arg) != 0) {
            if (EF_MOBILE(node)->status == EF_STATUS_DEAD || EF_MOBILE(node)->status == EF_STATUS_CRIPPLED)
                n1 = 1.0 + n1;
            n2 = 1.0 + n2;
        }
    }
    if (n2 == 0.0)
        return 0.0;
    return n1 / n2;
}

/* 0xb07b4, 156 bytes. Same ratio using the second matching predicate. */
double match_ratio_b07b4(uint8_t type, uint32_t arg, ef_addr32 listp)
{
    double n1 = 0.0;
    double n2 = 0.0;
    ef_addr32 node;

    for (node = EF_U32(listp); node != 0; node = EF_MOBILE(node)->next) {
        if (EF_MOBILE(node)->kind == EF_MISSION_KIND_PLANE && (uint16_t)guest_fn_cc22c(type, EF_MOBILE(node)->side, arg) != 0) {
            if (EF_MOBILE(node)->status == EF_STATUS_DEAD || EF_MOBILE(node)->status == EF_STATUS_CRIPPLED)
                n1 = 1.0 + n1;
            n2 = 1.0 + n2;
        }
    }
    if (n2 == 0.0)
        return 0.0;
    return n1 / n2;
}

/* 0xb0208, 47 bytes. Walks the singly linked list whose head pointer is
 * stored at head_addr (next link at +4). Returns 1 when a node has
 * byte[+0xb] == a, byte[+0xa] == b and byte[+0xc] != 1. */
uint32_t list_has_matching_node(ef_addr32 head_addr, uint8_t a, uint8_t b)
{
    ef_addr32 node = EF_U32(head_addr);

    while (node != 0) {
        if (EF_U8(node + 0xb) == a && EF_U8(node + 0xa) == b &&
            EF_U8(node + 0xc) != 1)
            return 1;
        node = EF_U32(node + 4);
    }
    return 0;
}

/* 0xb0850, 260 bytes. Counts list nodes (head at [list_addr], next at +4)
 * whose flag test passes and whose type (signed 16.16 high half at +7) is in
 * the set selected by kind (0: 1-6,8,9,11-14; 1: 0x11-0x16,0x18-0x1a). */
uint32_t count_filtered_node_matches(uint8_t kind, ef_addr32 list_addr, ef_addr32 aux)
{
    uint32_t count = 0;
    ef_addr32 node = EF_U32(list_addr);

    if (node == 0) {
        return 0;
    }
    if (kind > 1) {
        return 0;
    }
    while (node != 0) {
        if ((uint16_t)group_flag_negative_cc1ac(kind, EF_U8(node + 0xb), aux) != 0) {
            int32_t type = (int32_t)EF_U32(node + 7) >> 16;

            if (kind == 0) {
                if ((type >= 1 && type <= 6) || type == 8 || type == 9 ||
                    (type >= 11 && type <= 14)) {
                    count++;
                }
            } else {
                if ((type >= 0x11 && type <= 0x16) || (type >= 0x18 && type <= 0x1a)) {
                    count++;
                }
            }
        }
        node = EF_U32(node + 4);
    }
    return count;
}

/* 0xb0954, 427 bytes. Like count_filtered_node_matches but uses the
 * positive-flag test (guest_fn_cc22c) and a wider type set: nodes whose
 * word at +9 is zero always count; otherwise kind 0 counts types 1-16, 23
 * and 24, kind 1 counts types 7, 10, 15, 16 and 0x11-0x1a. */
uint32_t count_positive_filtered_node_matches(uint8_t kind, ef_addr32 list_addr, ef_addr32 aux)
{
    uint32_t count = 0;
    ef_addr32 node = EF_U32(list_addr);

    if (node == 0) {
        return 0;
    }
    if (kind > 1) {
        return 0;
    }
    while (node != 0) {
        if ((uint16_t)guest_fn_cc22c(kind, EF_U8(node + 0xb), aux) != 0) {
            int32_t type = (int32_t)EF_U32(node + 7) >> 16;
            int match = EF_U16(node + 9) == 0;

            if (kind == 0) {
                if ((type >= 1 && type <= 16) || type == 0x17 || type == 0x18) {
                    match = 1;
                }
            } else {
                if (type == 7 || type == 10 || type == 15 || type == 16 ||
                    (type >= 0x11 && type <= 0x1a)) {
                    match = 1;
                }
            }
            if (match) {
                count++;
            }
        }
        node = EF_U32(node + 4);
    }
    return count;
}
