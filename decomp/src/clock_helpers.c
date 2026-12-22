/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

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
