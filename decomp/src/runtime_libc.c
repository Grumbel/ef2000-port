/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Runtime-library and timer helpers in 0x10e438..0x111569. */

/* 0x10e438, 18 bytes. Report the error "Floating-point support not loaded"
 * with exit code 1. */
void report_missing_float_support(void)
{
    guest_fn_11d258(0x00195168u, 1);
}

/* 0x10e46f, 73 bytes. Convert EAX to text in radix EBX at EDX using the digit table at 0x10e44a;
 * returns the destination start. */
ef_addr32 unsigned_to_text(uint32_t value, ef_addr32 destination, uint32_t radix)
{
    uint8_t digits[0x28];
    uint32_t count = 1;
    uint8_t c;
    ef_addr32 out = destination;
    /* Original 0x10e480 seeds the reverse buffer with the terminator. */
    digits[0] = 0;
    do {
        digits[count++] = EF_U8(0x0010e44au + value % radix);
        value /= radix;
    } while (value != 0);
    do {
        c = digits[--count];
        EF_U8(out) = c;
        ++out;
    } while (c != 0);
    return destination;
}

/* 0x10e4b8, 27 bytes. Signed conversion: radix 10 negatives get a leading '-'. */
ef_addr32 signed_to_text(int32_t value, ef_addr32 destination, uint32_t radix)
{
    ef_addr32 out = destination;
    uint32_t magnitude = (uint32_t)value;
    if (radix == 10 && value < 0) {
        magnitude = 0u - magnitude;
        EF_U8(out) = 0x2d;
        ++out;
    }
    unsigned_to_text(magnitude, out, radix);
    return destination;
}

/* 0x10e837, 59 bytes. Gregorian leap year. */
uint32_t is_leap_year(int32_t year)
{
    if ((year & 3) != 0)
        return 0;
    if (year % 100 != 0)
        return 1;
    return year % 400 == 0;
}

/* 0x10e957, 40 bytes. 0x10e872(a, c) > 0x10e872(b, c). */
uint32_t compare_dates_10e957(uint32_t first, uint32_t second, uint32_t third)
{
    int32_t a = calendar_day_index_10e872(first, (int32_t)third);
    int32_t b = calendar_day_index_10e872(second, (int32_t)third);
    return a > b;
}

/* 0x10ec32, 48 bytes. Three-dword signed lexicographic less-than (most significant dword at +8). */
uint32_t triple_less_than(ef_addr32 first, ef_addr32 second)
{
    if (EF_S32(first + 8u) != EF_S32(second + 8u))
        return EF_S32(first + 8u) < EF_S32(second + 8u);
    if (EF_S32(first + 4u) != EF_S32(second + 4u))
        return EF_S32(first + 4u) < EF_S32(second + 4u);
    return EF_S32(first) < EF_S32(second);
}

/* 0x10edb4, 38 bytes. Parse decimal digits at EAX into *EDX; returns the pointer after them. */
ef_addr32 parse_decimal(ef_addr32 text, ef_addr32 result)
{
    uint32_t value = 0;
    while (EF_U8(text) >= 0x30 && EF_U8(text) <= 0x39) {
        value = value * 10u + EF_U8(text) - 0x30u;
        ++text;
    }
    EF_U32(result) = value;
    return text;
}

/* 0x10f190, 47 bytes. Read one byte from a counted buffer stream; -1 at the end. */
int32_t stream_getc(ef_addr32 stream)
{
    if (guest_fn_10f1bf(stream) == 0)
        return -1;
    EF_U32(stream + 4u) = EF_U32(stream + 4u) - 1u;
    EF_U32(stream) = EF_U32(stream) + 1u;
    return EF_U8(EF_U32(stream) - 1u);
}

/* 0x10f4df, 17 bytes. Current position in the file HANDLE. */
uint32_t file_position(uint32_t handle)
{
    return lseek_fa95f(handle, 0, 1);
}

/* 0x1100b1, 33 bytes. Elapsed value of 0x11004b relative to dword 0x4dd984, wrapping at 0x83d600. */
uint32_t elapsed_since_start(void)
{
    uint32_t now = dos_time_hundredths_11004b();
    uint32_t base = EF_U32(0x004dd984u);
    if (now < base)
        now += 0x83d600u;
    return now - base;
}

/* 0xf8248 is a tail-jump thunk to 0x1100b1. Preserve its public entry while
 * routing directly to the recovered implementation. */
uint32_t elapsed_centiseconds(void)
{
    return elapsed_since_start();
}

/* 0x110123, 13 bytes. localtime: break TIME down into the static record. */
ef_addr32 localtime_110123(ef_addr32 time)
{
    return localtime_1100d2(time, 0x004dd988u);
}

/* 0x1102a3, 21 bytes. Store value | 0x4000 in dword table 0x17d614[index]. */
void store_flagged_value(uint32_t index, uint32_t value)
{
    EF_U32(EF_U32(0x0017d614u) + index * 4u) = value | 0x4000u;
}

/* 0x11024e, 85 bytes. Look up dword table 0x17d614[index], marking the first six slots as seen. */
uint32_t lookup_slot_11024e(int32_t index)
{
    uint32_t table;
    if ((uint32_t)index >= EF_U32(0x0017d5c0u))
        return 0;
    if (index <= 5) {
        table = EF_U32(0x0017d614u);
        if (!(EF_U8(table + (uint32_t)index * 4u + 1u) & 0x40u)) {
            EF_U8(table + (uint32_t)index * 4u + 1u) |= 0x40u;
            if (is_device_handle_1101be((uint32_t)index) != 0) {
                table = EF_U32(0x0017d614u);
                EF_U8(table + (uint32_t)index * 4u + 1u) |= 0x20u;
            }
        }
    }
    return EF_U32(EF_U32(0x0017d614u) + (uint32_t)index * 4u);
}

/* 0x110dcc, 13 bytes. */
void AIL_API_lock(void)
{
    g_ail_timer_lock_depth = g_ail_timer_lock_depth + 1u;
}

/* 0x110dd9, 13 bytes. */
void AIL_API_unlock(void)
{
    g_ail_timer_lock_depth = g_ail_timer_lock_depth - 1u;
}

/* 0x110f3c, 51 bytes. 0x110f0c(value < 0xd68d ? value * 10000 / 0x20bc : 0). */
uint32_t scale_110f3c(uint32_t value)
{
    uint32_t scaled = 0;
    if (value < 0xd68du)
        scaled = (uint32_t)(((uint64_t)value * 0x2710u) / 0x20bcu);
    return guest_fn_110f0c(scaled);
}

/* 0x111359, 12 bytes. */
uint32_t AIL_API_interrupt_divisor(void)
{
    return g_ail_irq_depth;
}

/* 0x111569, 12 bytes. */
uint32_t value_17d7ae(void)
{
    return EF_U32(0x0017d7aeu);
}

/* 0x1113ac, 40 bytes. Exchange dword 0x17d764[index] under the lock 0x101e70/0x101e78. */
uint32_t EF_CDECL AIL_API_set_timer_user(uint32_t index, uint32_t value)
{
    uint32_t result = guest_fn_101e70();
    if (index != 0xffffffffu) {
        result = EF_U32(0x0017d764u + index);
        EF_U32(0x0017d764u + index) = value;
    }
    guest_fn_101e78();
    return result;
}

/* 0x1113fb, 36 bytes. Call AIL_release_timer_handle for the slots 0x38 down to 0. */
void AIL_API_release_all_timers(void)
{
    int32_t slot;
    guest_fn_101e70();
    for (slot = 0x38; slot >= 0; slot -= 4)
        AIL_release_timer_handle((uint32_t)slot);
    guest_fn_101e78();
}

/* 0x11144f, 36 bytes. As 0x1113fb for 0x1022dc. */
void for_each_slot_11144f(void)
{
    int32_t slot;
    guest_fn_101e70();
    for (slot = 0x38; slot >= 0; slot -= 4)
        AIL_start_timer((uint32_t)slot);
    guest_fn_101e78();
}

/* 0x1114a3, 36 bytes. As 0x1113fb for 0x102330. */
void for_each_slot_1114a3(void)
{
    int32_t slot;
    guest_fn_101e70();
    for (slot = 0x38; slot >= 0; slot -= 4)
        AIL_stop_timer((uint32_t)slot);
    guest_fn_101e78();
}

/* 0x1114f7, 48 bytes. 0x1021f4(a, 1000000 / b) under the lock. */
void EF_CDECL AIL_API_set_timer_frequency(uint32_t slot, uint32_t divisor)
{
    guest_fn_101e70();
    AIL_set_timer_period(slot, 1000000u / divisor);
    guest_fn_101e78();
}

/* 0x111527, 66 bytes. 0x1021f4(a, b == 0 ? 0xd68d : 10000 * b / 0x2e9c) under the lock. */
void EF_CDECL AIL_API_set_timer_divisor(uint32_t slot, uint32_t value)
{
    uint32_t scaled;
    guest_fn_101e70();
    if (value == 0)
        scaled = 0xd68du;
    else
        scaled = (uint32_t)(((uint64_t)0x2710u * value) / 0x2e9cu);
    AIL_set_timer_period(slot, scaled);
    guest_fn_101e78();
}

/* The inline table stores the high dword first, unlike the input value. */
typedef struct ef_decimal_threshold {
    uint32_t high;
    uint32_t low;
} ef_decimal_threshold;

typedef char decimal_threshold_size[(sizeof(ef_decimal_threshold) == 8) ? 1 : -1];

#ifdef EF_DECOMP_NATIVE
#define g_decimal_thresholds \
    ((const ef_decimal_threshold *)ef_guest_memory_ptr(0x0010e364u))
#else
extern const ef_decimal_threshold g_decimal_thresholds[22];
#endif

const ef_decimal_threshold *decimal_threshold_table(void);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux decimal_threshold_table value [edi] modify exact [edi]
#endif

/* 0x10e35f, 5 bytes. The CALL to the POP/RET tail at 0x10e414
 * returns the inline data address in EDI. The recovered lookup replaces
 * both entries; the nested return address is in dead stack space. */
const ef_decimal_threshold *decimal_threshold_table(void)
{
    return g_decimal_thresholds;
}

/* 0x10e250, 58 bytes. Walk from the supplied decimal exponent until
 * the integer lies between two consecutive powers of ten. */
int32_t adjust_decimal_exponent(int32_t exponent, ef_addr32 value)
{
    const ef_decimal_threshold *threshold = decimal_threshold_table() + (exponent + 1);
    uint32_t low = EF_U32(value);
    uint32_t high = EF_U32(value + 4u);
    int32_t adjustment = 0;

    while (high > threshold->high ||
           (high == threshold->high && low >= threshold->low)) {
        ++threshold;
        ++adjustment;
    }

    --threshold;
    while (high < threshold->high ||
           (high == threshold->high && low < threshold->low)) {
        --threshold;
        --adjustment;
    }
    return adjustment;
}

/* 0x10dc7f, 133 bytes. Switch the mode of one of 12 channels, running the per-channel transition. */
uint32_t set_channel_mode_10dc7f(int32_t channel, int32_t mode)
{
    if (channel < 1 || channel > 12) {
        guest_fn_ebe6d(9);
        return 3;
    }
    EF_U32(0x0017e5e0u) = 0x0010dc41u;
    if (channel == 4) {
        if (mode == 2)
            guest_fn_11ce30_x();
        else if (mode != 3)
            guest_fn_11d01c_x();
    } else if (channel == 7) {
        if (mode == 2)
            guest_fn_11cfe4_x();
        else if (mode != 3)
            guest_fn_11d135_x();
    } else if (channel == 2) {
        if (mode != 2 && mode != 3)
            guest_fn_11d24e_x();
    }
    {
        uint32_t old = EF_U32(0x0017d3ccu + (uint32_t)channel * 4u);

        EF_U32(0x0017d3ccu + (uint32_t)channel * 4u) = (uint32_t)mode;
        return old;
    }
}

/* 0x10dfe0, 12 bytes. Dword +0x46c of the object pointed to by dword 0x120cc6. */
uint32_t field_10dfe0(void)
{
#if defined(__WATCOMC__)
    return *(uint32_t *)ef_guest_memory_ptr(g_runtime_segment_base + 0x46cu);
#else
    return EF_U32(g_runtime_segment_base + 0x46cu);
#endif
}

/* 0x101e70, tail jump. Forward to 0x110dcc. */
uint32_t AIL_lock(uint32_t a)
{
    return guest_tail_110dcc(a);
}

/* 0x101e78, tail jump. Forward to 0x110dd9. */
uint32_t AIL_unlock(uint32_t a)
{
    return guest_tail_110dd9(a);
}

/* 0x102020, tail jump. Forward to 0x111359. */
uint32_t AIL_interrupt_divisor(uint32_t a)
{
    return guest_tail_111359(a);
}
