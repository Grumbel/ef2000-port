/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The system timer and its callbacks. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe28e8, 160 bytes. One-time timer service start-up (guard byte 0x15f751): init the module (0xd6dc4), lock the handler code range (0xe28c4, 0xe28d8 - 0xe28c0 bytes) and its data (0x15f73c, 0x14 bytes) with 0x104908, hook the handler 0xe28c4 (0x102144, handle in 0x15f74c, -1 reported through 0x132a74 with 0x190860), configure it (0x102228 with 0x32), start it (0x1022dc) and install the callback 0xe28e0 in dword 0x15b620. */
void start_timer_service_e28e8(void)
{
    if (EF_U8(0x0015f751u) != 0u)
        return;
    EF_U8(0x0015f751u) = 1u;
    start_sound_library();
    lock_memory(0x000e28c4u, 0x000e28d8u - 0x000e28c0u);
    lock_memory(0x0015f73cu, 0x0015f750u - 0x0015f73cu);
    EF_U32(0x0015f74cu) = AIL_register_timer(0x000e28c4u);
    if (EF_U32(0x0015f74cu) == 0xffffffffu)
        guest_callptr1_x(g_gui_error_hook, 0x00190860u);
    AIL_set_timer_frequency(EF_U32(0x0015f74cu), 0x32u);
    g_clock_callback = 0x000e28e0u;
    AIL_start_timer(EF_U32(0x0015f74cu));
}

/* 0xfe560, 174 bytes. High-resolution timer read. The first call (dword 0x17cf98 clear) points 0x485fc4 at the BIOS tick counter (0x120cc6 + 0x46c), programs PIT channel 0 for a full 16-bit count unless byte 0x15bac5 is set, records the tick in 0x485fc8, sets the flag and returns 0. Later calls latch the PIT count (ports 0x43/0x40, re-read until the tick is stable) and store ((ticks since 0x485fc8) : -(count)) << 16 divided by 0x5d380000 in 0x485fc0, also returning it. */
uint32_t read_hires_timer_fe560(void)
{
    uint32_t tick1, tick2, lo, hi, count;
    if (EF_U32(0x0017cf98u) == 0u) {
        EF_U32(0x00485fc4u) = g_runtime_segment_base + 0x46cu;
        if (EF_U8(0x0015bac5u) == 0u) {
            outp_117b0c(0x43u, 0x34u);
            outp_117b0c(0x40u, 0u);
            outp_117b0c(0x40u, 0u);
        }
        EF_U32(0x0017cf98u) = 1u;
        EF_U32(0x00485fc8u) = EF_U32(EF_U32(0x00485fc4u));
        return 0u;
    }
    do {
        tick1 = EF_U32(EF_U32(0x00485fc4u));
        outp_117b0c(0x43u, 0u);
        lo = inp_9c430(0x40u) & 0xffu;
        hi = inp_9c430(0x40u) & 0xffu;
        tick2 = EF_U32(EF_U32(0x00485fc4u));
    } while (tick2 != tick1);
    count = (0u - ((hi << 8) | lo)) & 0xffffu;
    {
        int64_t num = (int64_t)(((uint64_t)(tick2 - EF_U32(0x00485fc8u)) << 32) | (uint64_t)(count << 16));
        EF_U32(0x00485fc0u) = (uint32_t)(int32_t)(num / (int64_t)(int32_t)0x5d380000);
    }
    return EF_U32(0x00485fc0u);
}

/* 0x110f0c, 48 bytes. cdecl: program the system timer with the reload value DIVISOR (channel 0, mode 3: command 0x36 to port 0x43, low then high byte to port 0x40) with interrupts disabled, and remember it in dword 0x17d7ae. */
void set_timer_divisor_110f0c(uint32_t divisor)
{
    uint32_t flags = AIL_API_disable_interrupts();

    outp_117b0c(0x43u, 0x36u);
    EF_U32(0x0017d7aeu) = divisor;
    outp_117b0c(0x40u, divisor & 0xffu);
    outp_117b0c(0x40u, (divisor >> 8) & 0xffu);
    AIL_API_restore_interrupts(flags);
}

/* 0x110f6f, 101 bytes. Under the 0x101e70/0x101e78 lock find the smallest reload value among the active timer slots (0x17d664[i] != 0, value 0x17d6e4[i], 16 slots); when it differs from the cached 0x17d7b2, store it, reprogram the timer with 0x110f3c and clear the 16 dwords at 0x17d6a4. */
void timer_reprogram_110f6f(void)
{
    uint32_t best = 0xffffffffu;
    uint32_t i;

    (void)guest_fn_101e70();
    for (i = 0; i < 0x40u; i += 4u) {
        if (EF_U32(0x0017d664u + i) != 0u) {
            uint32_t v = EF_U32(0x0017d6e4u + i);

            if (v < best)
                best = v;
        }
    }
    if (best != g_ail_timer_minimum) {
        g_ail_timer_minimum = best;
        (void)scale_110f3c(best);
        for (i = 0; i < 16u; i++)
            EF_U32(0x0017d6a4u + i * 4u) = 0u;
    }
    guest_fn_101e78();
}

/* 0xe28c4, 19 bytes. The 50 Hz handler updates all three counters
 * without testing for overflow or clamping the countdown at zero. */
void timer_tick_e28c4(void)
{
    EF_U32(0x0015f740u)++;
    EF_U32(0x0015f744u)++;
    EF_U32(0x0015f748u)--;
}

/* 0xe28e0, 6 bytes. Clock callback installed by start_timer_service_e28e8. */
uint32_t read_ticks_e28e0(void)
{
    return EF_U32(0x0015f740u);
}
