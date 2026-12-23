/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>
#ifndef __WATCOMC__
#include <math.h>
#endif

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED timed_route_point {
    uint32_t x;
    uint32_t y;
    uint8_t reserved[8];
    int16_t hour;
    int16_t minute;
    int16_t second;
    uint8_t reserved2[2];
    uint8_t action;
} timed_route_point;

typedef struct EF_PACKED timed_route {
    uint8_t reserved[0x1c];
    int16_t count;
    uint16_t reserved2;
    ef_addr32 points;
} timed_route;

EF_STATIC_ASSERT(timed_point_size, sizeof(timed_route_point) == 0x19);
EF_STATIC_ASSERT(timed_point_hour, offsetof(timed_route_point, hour) == 0x10);
EF_STATIC_ASSERT(timed_point_minute, offsetof(timed_route_point, minute) == 0x12);
EF_STATIC_ASSERT(timed_point_second, offsetof(timed_route_point, second) == 0x14);
EF_STATIC_ASSERT(timed_point_action, offsetof(timed_route_point, action) == 0x18);
EF_STATIC_ASSERT(timed_route_count, offsetof(timed_route, count) == 0x1c);
EF_STATIC_ASSERT(timed_route_points, offsetof(timed_route, points) == 0x20);

#ifdef __WATCOMC__
static int32_t store_route_integer(double value);
#pragma aux store_route_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]

typedef struct extended_route_seconds {
    uint8_t bytes[10];
} extended_route_seconds;

/* The leg is scaled before the first truncation changes x87 control state.
 * Keep that product at x87 precision across the hour and minute stores. */
static void scale_leg_seconds(extended_route_seconds *seconds, const volatile double *minutes,
                              const double *minute_scale);
#pragma aux scale_leg_seconds = \
    "fld qword ptr ss:[edx]" "fmul qword ptr [ecx]" "fstp tbyte ptr ss:[eax]" \
    parm [eax] [edx] [ecx] modify exact []

static int32_t route_seconds(const extended_route_seconds *leg, const timed_route_point *previous,
                             const double *minute_scale, const double *hour_scale);
#pragma aux route_seconds = \
    "fld tbyte ptr ss:[eax]" "fld qword ptr [ecx]" \
    "fild word ptr [edx+16]" "fmul qword ptr [ebx]" \
    "fild word ptr [edx+18]" "fmulp st(2),st" \
    "faddp st(1),st" "faddp st(1),st" "call truncate_9d72c" \
    "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax]

#else
/* Native stand-ins for the x87 sequences above, at the same extended
 * precision. fistp stores the x87 indefinite integer when out of range. */
static int32_t store_route_integer(long double value)
{
    if (!(value > -2147483649.0L && value < 2147483648.0L))
        return (-2147483647 - 1);
    return (int32_t)value;
}

typedef struct extended_route_seconds {
    long double value;
} extended_route_seconds;

static void scale_leg_seconds(extended_route_seconds *seconds, const volatile double *minutes,
                              const double *minute_scale)
{
    seconds->value = (long double)*minutes * *minute_scale;
}

static int32_t route_seconds(const extended_route_seconds *leg, const timed_route_point *previous,
                             const double *minute_scale, const double *hour_scale)
{
    long double sum = leg->value + ((long double)previous->hour * *hour_scale +
                                    (long double)*minute_scale * previous->minute);

    return store_route_integer(sum < 0.0L ? ceill(sum) : floorl(sum));
}
#endif

/* 0xb52bc. Set arrival times from the preceding point and leg distance. */
void update_route_point_times_b52bc(ef_addr32 route_address, int16_t speed)
{
    const timed_route *route = ef_guest_memory_ptr(route_address);
    int index;

    for (index = 1; index < route->count; ++index) {
        timed_route_point *points = ef_guest_memory_ptr(route->points);
        timed_route_point *previous = &points[index - 1];
        timed_route_point *current = &points[index];
        volatile double distance = int_distance_2d_f83d0(
            (int32_t)(3u * previous->x), (int32_t)(3u * current->x),
            (int32_t)(3u * previous->y), (int32_t)(3u * current->y));
        volatile double minutes = divide_by_scaled_word_f8314(speed, distance);
        extended_route_seconds leg_seconds;
        int16_t whole;

        points = ef_guest_memory_ptr(route->points);
        previous = &points[index - 1];
        current = &points[index];
        if (current->action == 5) {
            minutes = minutes + g_route_action5_delay_minutes;
        } else if (current->action == 8) {
            /* All six entries in the original mode table apply this delay. */
            minutes = g_route_action8_delay_numerator /
                (speed * g_route_minutes_to_hours) + minutes;
        }

        scale_leg_seconds(&leg_seconds, &minutes, &g_route_seconds_per_minute);
        current->hour = (int16_t)store_route_integer(truncate_9d72c(
            (previous->minute + minutes) * g_route_minutes_to_hours + previous->hour));
        whole = (int16_t)store_route_integer(truncate_9d72c(
            (minutes + previous->minute) + (previous->hour * 60)));
        current->minute = (int16_t)(whole % 60);
        whole = (int16_t)route_seconds(&leg_seconds, previous, &g_route_seconds_per_minute,
                                       &g_route_seconds_per_hour);
        current->second = (int16_t)(whole % 60);
    }
}

/* 0x9e38, 103 bytes. Find the 25-byte entry of kind 8 (the last one) and copy its fields out. */
uint8_t find_kind8_entry_9e38(ef_addr32 object, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c)
{
    uint8_t found = 0;
    int16_t i;

    for (i = 0; i < (int16_t)EF_U16(EF_U32(object + 0x13u) + 0x1cu); i++) {
        ef_addr32 base = EF_U32(EF_U32(object + 0x13u) + 0x20u);
        ef_addr32 entry = base + (uint32_t)((int32_t)i * 0x19);

        if (EF_U8(entry + 0x18u) == 8) {
            EF_U16(out_a) = EF_U16(entry + 0x10u);
            EF_U16(out_b) = EF_U16(EF_U32(EF_U32(object + 0x13u) + 0x20u) + (uint32_t)((int32_t)i * 0x19) + 0x12u);
            EF_U16(out_c) = 0;
            found = 1;
        }
    }
    return found;
}

/* 0xb570c, 242 bytes. Fill the current (last added) 0x19-byte table entry of an object from a source record and a flag byte. */
void fill_current_table_entry_b570c(ef_addr32 object, ef_addr32 source, uint8_t flag)
{
    int32_t idx = (EF_S32(object + 0x1au) >> 16) - 1;
    ef_addr32 e = EF_U32(object + 0x20u) + (uint32_t)idx * 0x19u;

    EF_U8(e + 0x18u) = flag;
    EF_U16(e + 0x16u) = 0;
    EF_U16(e + 0xcu) = 0;
    EF_U32(e) = EF_U32(source + 0x11u);
    EF_U32(e + 4u) = EF_U32(source + 0x15u);
    EF_U16(e + 8u) = EF_U16(source + 0x1du);
    EF_U16(e + 0xau) = EF_U16(source + 0x1fu);
}

/* 0xb5800, 165 bytes. Recompute the frame index of the current 25-byte slot (object+0x20 table, 1-based index at +0x1c) and then find a free slot run for it. */
void update_frame_slot_b5800(ef_addr32 owner, ef_addr32 obj, int16_t need)
{
    ef_addr32 slot;
    int32_t index;

    index = EF_S16(owner + 0x1cu) - 1;
    slot = EF_U32(owner + 0x20u) + (uint32_t)(index * 25);
    {
        int32_t frame = frame_index_b56d0(EF_S16(slot + 0x10u), EF_S16(slot + 0x12u), obj);
        index = EF_S16(owner + 0x1cu) - 1;
        EF_U16(EF_U32(owner + 0x20u) + (uint32_t)(index * 25) + 0xeu) = (uint16_t)frame;
    }
    {
        int32_t start = EF_S16(EF_U32(owner + 0x20u) + (uint32_t)((EF_S16(owner + 0x1cu) - 1) * 25) + 0xeu);
        int32_t result = find_free_slot_run_b58a8(obj, (int16_t)start, need);
        index = EF_S16(owner + 0x1cu) - 1;
        EF_U16(EF_U32(owner + 0x20u) + (uint32_t)(index * 25) + 0xeu) = (uint16_t)result;
    }
}

/* 0xb58a8, 253 bytes. Search the object's slot table (9-byte entries, count at +0x48, flag byte at +3 meaning used) from start for a slot whose following window holds at least need free slots; falls back to the first free slot, or the last slot. */
int32_t find_free_slot_run_b58a8(ef_addr32 obj, int16_t start, int16_t need)
{
    int16_t result = -1;
    int16_t first_free = 1;
    int16_t j = start;

    if (start >= 0 && start < EF_S16(obj + 0x48u)) {
        for (;;) {
            ef_addr32 tbl = EF_U32(obj + 0x4au);

            if (EF_U8(tbl + (uint32_t)(int32_t)j * 9u + 3u) == 0) {
                int32_t half = (int32_t)need / 2;
                int16_t end;
                int16_t k;
                int16_t cnt = 0;

                if (first_free != 0) {
                    result = j;
                    first_free = 0;
                }
                if (half > 2)
                    half = 2;
                end = (int16_t)(half + (int32_t)need);
                k = j;
                while (k < end && k < EF_S16(obj + 0x48u)) {
                    if (EF_U8(EF_U32(obj + 0x4au) + (uint32_t)(int32_t)k * 9u + 3u) == 0)
                        cnt++;
                    k++;
                }
                if (cnt >= need)
                    return j;
            }
            j++;
            if (j >= EF_S16(obj + 0x48u))
                break;
        }
    }
    if (result == -1 || result >= EF_S16(obj + 0x48u))
        return (int32_t)EF_S16(obj + 0x48u) - 1;
    return result;
}

/* 0xb4e74, 79 bytes. Fill the 9-byte entry idx of the table at +0x4a of an object. */
void set_table_entry_b4e74(int16_t index, uint8_t byte_b, uint8_t byte_a, uint16_t word_b, uint32_t stack_word_a, ef_addr32 stack_object)
{
    uint32_t entry = (uint32_t)((int32_t)index * 9);

    EF_U8(EF_U32(stack_object + 0x4au) + entry + 3u) = byte_a;
    EF_U8(EF_U32(stack_object + 0x4au) + entry + 4u) = byte_b;
    EF_U16(EF_U32(stack_object + 0x4au) + entry + 5u) = (uint16_t)stack_word_a;
    EF_U16(EF_U32(stack_object + 0x4au) + entry + 7u) = word_b;
}

/* 0xb55a4, 34 bytes. Random number modulo the signed high word at +0x2 of the record. */
int32_t random_modulo_b55a4(ef_addr32 record)
{
    int32_t divisor = (int32_t)EF_U32(record + 2u) >> 16;
    uint32_t value = step_generator_a45b3() & 0xffffu;

    /* A zero divisor faults in the original (divide error). */
    return (int32_t)value % divisor;
}

/* 0xb56d0, 57 bytes. Frame index scaled by the per-row count: (column * 60 + row) / divisor. */
int32_t frame_index_b56d0(int16_t column, int16_t row, ef_addr32 object)
{
    int16_t divisor = (int16_t)guest_fn_b549c((int16_t)EF_U16(object + 0x48u));
    int16_t offset = (int16_t)(column - g_campaign_hour);

    return ((int32_t)offset * 60 + (int32_t)row) / (int32_t)divisor;
}

/* 0xb4e48, 43 bytes. First index >= AX with a zero byte +3 in the 9-byte
 * entry table of EDX, or -1. */
int32_t find_free_entry(int16_t start, ef_addr32 record)
{
    int16_t i = start;
    if (i < EF_S16(record + 0x48u)) {
        ef_addr32 entries = EF_U32(record + 0x4au);
        do {
            if (EF_U8(entries + (uint32_t)((int32_t)i * 9) + 3u) == 0)
                return (int32_t)i;
            ++i;
        } while (i < EF_S16(record + 0x48u));
    }
    return -1;
}

/* 0xb549c, 49 bytes. q = AX / 8 truncated; 60 when q <= 0 else 60 / q. */
int32_t divisor_for_rate(int16_t rate)
{
    int16_t q = (int16_t)((int32_t)rate / 8);
    if (q <= 0)
        return 0x3c;
    return 0x3c / (int32_t)q;
}

/* 0xb5580, 34 bytes. Random 16-bit value modulo the signed high word of dword +0x1c. */
int32_t random_modulo_high_word(ef_addr32 record)
{
    int32_t modulus = EF_S32(record + 0x1cu) >> 16;
    return (int32_t)guest_read_selector_word() % modulus;
}
