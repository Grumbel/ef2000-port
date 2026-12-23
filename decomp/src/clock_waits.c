/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Clock ticks, scaled times and waits. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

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

/* 0x106be0. The head tracker's clock (0xf8248), in hundredths of a second. */
uint32_t tracker_clock(uint32_t a)
{
    return guest_tail_f8248(a);
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

static void write16(ef_addr32 address, uint16_t value)
{
    write8(address, (uint8_t)value);
    write8(address + 1u, (uint8_t)(value >> 8));
}

static void write32(ef_addr32 address, uint32_t value)
{
    write16(address, (uint16_t)value);
    write16(address + 2u, (uint16_t)(value >> 16));
}

/* 0x10640, 12 bytes. Indirect sample callback updates current tick. */
uint32_t sample_runtime_tick(void)
{
    uint32_t current = guest_read_runtime_tick();
    write32(0x00197c14, current);
    return current;
}

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

static uint16_t read16(ef_addr32 address)
{
    return (uint16_t)((uint16_t)read8(address) |
                      ((uint16_t)read8(address + 1u) << 8));
}

static uint32_t read32(ef_addr32 address)
{
    return (uint32_t)read16(address) | ((uint32_t)read16(address + 2u) << 16);
}

/* 0x1065c, 42 bytes. The signed wrapped tick delta cannot be less than
 * two, including when the clock rolls backwards. */
int32_t advance_runtime_tick(void)
{
    sample_runtime_tick();
    uint32_t current = read32(0x00197c14);
    uint32_t previous = read32(0x00197c10);
    int32_t elapsed = (int32_t)(current - previous);
    write32(0x00197c10, current);
    return elapsed >= 2 ? elapsed : 2;
}

/* 0x97dc0, 11 bytes. Call 0x10640, return dword 0x197c14. */
uint32_t sample_tick_counter(void)
{
    guest_tick_sample();
    return g_runtime_current_tick;
}

/* 0xa7d34, 12 bytes. No inputs; EAX scratch, six registers preserved.
 * Sole caller a853a retains ESI. Plain RET. */
void remember_clock_a7d34(void)
{
#ifdef EF_DECOMP_NATIVE
    if (g_clock_callback != 0xe28e0u)
        native_menu_boundary(0xa7d34u);
    g_remembered_clock = read_ticks_e28e0();
#else
    g_remembered_clock = guest_callptr0_ret_x(g_clock_callback);
#endif
}

/* 0xb33ac, 22 bytes. Store the time (0xa4574) in 0x41f354 and return its ctime text. */
uint32_t latch_and_forward_b33ac(void)
{
    EF_U32(0x0041f354u) = guest_fn_a4574(0);
    return ctime_f9ecd(0x0041f354u);
}

/* 0xe1110, 29 bytes. EAX ticks (low word only), six registers preserved,
 * plain RET. Callers e0bb3/e0bfa pass 30/70. */
void wait_ticks_e1110(uint32_t ticks)
{
    uint32_t deadline;
    uint32_t now;

    deadline = guest_callptr0_ret_x(g_clock_callback)
        + (ticks & 0xffffu);
    /* ORIGINAL BUG: plain unsigned deadline comparison across clock wrap.
     * Poll at least once, even for a zero delay; reload callback each time. */
    do {
        now = guest_callptr0_ret_x(g_clock_callback);
    } while (now < deadline);
}
