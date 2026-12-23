/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Clock ticks, scaled times and waits. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa7d40, 65 bytes. Clock ticks since the last call, clamped to 1..50. */
int32_t clock_delta_a7d40(void)
{
#ifdef EF_DECOMP_NATIVE
    uint32_t last = g_remembered_clock;
    remember_clock_a7d34();
    uint32_t now = g_remembered_clock;
#else
    uint32_t now = guest_callptr0_ret_x(g_clock_callback);
    uint32_t last = g_remembered_clock;
#endif
    int16_t delta = (int16_t)(now - last);
    int32_t value;

    g_remembered_clock = now;
    value = delta < 0x32 ? delta : 0x32;
    if (value <= 1)
        return 1;
    return delta < 0x32 ? delta : 0x32;
}

/* 0xe1130, 43 bytes. Wait for the given ticks or until the abort bit 0x80 is set. */
void wait_ticks_or_key_e1130(uint32_t ticks)
{
    uint32_t end = (ticks & 0xffffu) + guest_callptr0_ret_x(g_clock_callback);

    do {
        if ((EF_U8(0x0015eed4u) & 0x80u) != 0)
            break;
    } while (guest_callptr0_ret_x(g_clock_callback) < end);
}

/* 0xe115c, 53 bytes. Wait for the given ticks or until the input poll reports a press. */
void wait_ticks_or_press_e115c(uint32_t ticks)
{
    uint32_t end = (ticks & 0xffffu) + guest_callptr0_ret_x(g_clock_callback);

    do {
        if ((guest_fn_e0b10(0x001905f8u) & 0xffu) != 0)
            break;
    } while (guest_callptr0_ret_x(g_clock_callback) < end);
    guest_fn_e1110(3);
}

/* 0x106be8, 18 bytes. value * 100. */
int32_t times_100(int32_t value)
{
    return (int32_t)((uint32_t)value * 100u);
}

/* 0x106bfc, 32 bytes. modulo-2^32 product, signed divide by 10. */
int32_t times_100_div_10(int32_t value)
{
    int32_t product = (int32_t)((uint32_t)value * 100u);
    return product / 10;
}

/* 0x106c3c, 22 bytes. 0xf8248() - EAX >= EDX (signed). */
uint8_t elapsed_at_least(int32_t start, int32_t duration)
{
    return (int32_t)(elapsed_centiseconds() - (uint32_t)start) >= duration;
}

/* 0x1064c, 16 bytes. Sample the clock, then latch it as the previous tick. */
void latch_tick_counter(void)
{
    guest_tick_sample();
    g_runtime_previous_tick = g_runtime_current_tick;
}

/* 0x10688, 32 bytes. Sample the clock, return elapsed ticks, latch previous. */
uint32_t elapsed_ticks(void)
{
    uint32_t now;
    uint32_t previous;
    guest_tick_sample();
    now = g_runtime_current_tick;
    previous = g_runtime_previous_tick;
    g_runtime_previous_tick = now;
    return now - previous;
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0xe3120, 57 bytes. Sample the tick counter and store the scaled change since the previous sample. */
void update_tick_rate_e3120(void)
{
    float now = (float)(double)guest_fn_f8248_x();
    float delta = (float)((double)now - (double)EF_F32(0x0015f8f0u));

    EF_F32(0x0015f8f0u) = now;
    EF_F32(0x0015f8f4u) = (float)((double)delta * (double)0.01f);
}

/* 0x106be0, tail jump. Forward to 0xf8248. */
uint32_t tail_jump_106be0(uint32_t a)
{
    return guest_tail_f8248(a);
}
