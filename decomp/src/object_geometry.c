/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

#include <math.h>
#include "ef_mem.h"

static int16_t high_word(int32_t packed)
{
    return (int16_t)((uint32_t)packed >> 16);
}

/* 0x0006b3d0, size 0x4f. Original callers: 0x239ac, 0x294ec,
 * 0x6c710, 0x6d948, 0x7d2f8. AL is masked to a byte before indexing
 * a table with 0xe5-byte records. */
uint8_t object_kind_is_eligible(uint8_t kind)
{
    uint8_t mode = g_object_kind_modes[(uint32_t)kind * 0xe5u];
    if (mode == 2) {
        return (uint8_t)(kind == 0x12 || kind == 0x16);
    }
    if (mode == 3) {
        return 0;
    }
    if (mode == 4) {
        return (uint8_t)(kind != 0x1d && kind != 0x1e);
    }
    return 1;
}

/* 0x0006b4ac, size 0x9f. Callers 0x1851c/0x770d4 plus recovered
 * 0x6b54c/0x6b58c. The two feature queries deliberately use 0x1e and
 * 0x1d in this order, each skipping its contributions only at 0x14. */
double object_type_limit(ef_addr32 object)
{
    const ef_motion_object *obj = (const ef_motion_object *)ef_guest_memory_ptr(object);
    const ef_grid_type_record *type = &g_grid_type_records[obj->class_code];
    int16_t index = high_word(obj->index_packed);
    long double limit = type->limit_a;
    if (query_indexed_object_feature(index, 0x1e) != 0x14) {
        limit += type->limit_b;
    }
    if (query_indexed_object_feature(index, 0x1d) != 0x14) {
        limit += type->limit_multiplier;
        limit += type->limit_extra;
    }
    return (double)limit;
}

/* 0x0006b54c, size 0x3d. Independently called from 0x2a168,
 * 0x2a1c4 and 0x6d38c. Strict comparison: equal/NaN never updates. */
uint8_t lower_object_limit(ef_addr32 object)
{
    ef_motion_object *obj = (ef_motion_object *)ef_guest_memory_ptr(object);
    double limit = object_type_limit(object);
    if (obj->fuel > limit) {
        obj->fuel = limit;
        return 1;
    }
    return 0;
}

/* 0x0006b58c, size 0x1a. Original caller functions 0x2ce18,
 * 0x6d38c, 0x8c49c and 0x8cb60. A rejected lookup does nothing. */
void reset_object_limit(int16_t object)
{
    ef_addr32 address = lookup_filtered_indexed_object(object);
    if (address != 0) {
        ef_motion_object *obj = (ef_motion_object *)ef_guest_memory_ptr(address);
        obj->fuel = object_type_limit(address);
    }
}

/* 0x0006b5a8, size 0x5d. Divide the 2D distance by the remaining
 * waypoint time, with a minimum interval of one second. */
double object_speed_from_clock(ef_addr32 a, ef_addr32 b, ef_addr32 clock)
{
    int32_t now = clock_words_to_seconds(ef_guest_address(g_reference_clock));
    int32_t remaining = clock_words_to_seconds(clock) - now;

    if (remaining < 1)
        remaining = 1;
    return distance_2d_b415c(a, b) / remaining;
}

/* 0x0006a5f0, size 0x79. Nine distinct caller functions. Both indexed
 * objects' +0x49/+0x51/+0x59 doubles are subtracted and stored, but the
 * original distance callee 0xb415c reads only the first two differences.
 * The third coordinate cannot affect the returned ST0 value. */
double indexed_object_distance(int16_t a, int16_t b)
{
    ef_addr32 aa = lookup_indexed_object(a);
    ef_addr32 bb = lookup_indexed_object(b);
    const uint8_t *first;
    const uint8_t *second;
    double diff[3];
    unsigned i;
    if (aa == 0 || bb == 0) {
        return 0;
    }
    first = (const uint8_t *)ef_guest_memory_ptr(aa);
    second = (const uint8_t *)ef_guest_memory_ptr(bb);
    for (i = 0; i < 3; ++i) {
        const double *x = (const double *)(first + 0x49 + i * 8);
        const double *y = (const double *)(second + 0x49 + i * 8);
        diff[i] = (double)((long double)*x - *y);
    }
    return sqrt((double)((long double)diff[0] * diff[0] +
                         (long double)diff[1] * diff[1]));
}

/* 0x1e1c0, 68 bytes. Is the point inside the 16-bit box at box? */
uint32_t point_in_box_1e1c0(ef_addr32 box, int32_t x, int32_t y, int32_t z)
{
    if (x < EF_S16(box) || x > EF_S16(box + 6u))
        return 0;
    if (y < EF_S16(box + 2u) || y > EF_S16(box + 8u))
        return 0;
    if (z < EF_S16(box + 4u) || z > EF_S16(box + 0xau))
        return 0;
    return 1;
}

/* 0x6a4c4, 115 bytes. out = (object matrix at +0xa1) * vec for the object of the given unit index; no store when the lookup fails. */
void mul_object_matrix_vector(ef_addr32 out, ef_addr32 vec, int16_t unit)
{
    ef_addr32 m = lookup_indexed_object((int32_t)unit);
    double *r;
    double *v;
    double *k;

    if (m == 0u) {
        return;
    }
    r = (double *)ef_guest_memory_ptr(out);
    v = (double *)ef_guest_memory_ptr(vec);
    k = (double *)ef_guest_memory_ptr(m + 0xa1u);
    r[0] = k[1] * v[1] + k[0] * v[0] + k[2] * v[2];
    r[1] = k[4] * v[1] + k[3] * v[0] + k[5] * v[2];
    r[2] = k[7] * v[1] + k[6] * v[0] + k[8] * v[2];
}

/* 0x6a538, 115 bytes. out = transpose(object matrix at +0xa1) * vec. */
void mul_object_matrix_transpose_vector(ef_addr32 vec, ef_addr32 out, int16_t unit)
{
    ef_addr32 m = lookup_indexed_object((int32_t)unit);
    double *r;
    double *v;
    double *k;

    if (m == 0u) {
        return;
    }
    r = (double *)ef_guest_memory_ptr(out);
    v = (double *)ef_guest_memory_ptr(vec);
    k = (double *)ef_guest_memory_ptr(m + 0xa1u);
    r[0] = k[3] * v[1] + k[0] * v[0] + k[6] * v[2];
    r[1] = k[4] * v[1] + k[1] * v[0] + k[7] * v[2];
    r[2] = k[5] * v[1] + k[2] * v[0] + k[8] * v[2];
}

/* 0x1e214, 117 bytes. For an open entry, rotate the query point (x, y, z) by the entry's orientation (0..3) and walk the script cursor until one of its boxes contains the point (1) or the entries run out (0). */
uint32_t point_in_entry_boxes_1e214(uint32_t entry, int32_t x, int32_t y, int32_t z)
{
    int32_t px, pz;
    int16_t page = (int16_t)entry;
    if (open_entry_cd150(page) == 0u)
        return 0u;
    switch (record_flag_bits56(page)) {
    case 0: px = x; pz = z; break;
    case 1: px = -z; pz = x; break;
    case 2: px = -x; pz = -z; break;
    case 3: px = z; pz = -x; break;
    default: px = x; pz = z; break;
    }
    do {
        if (point_in_box_1e1c0(script_cursor_data_cd29c(), px, y, pz) != 0u)
            return 1u;
    } while (advance_cursor() != 0u);
    return 0u;
}
