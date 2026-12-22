/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_KEY_WAIT_H
#define EF_KEY_WAIT_H

#include "ef_mem.h"

#ifdef EF_DECOMP_NATIVE
void native_busy_wait(void);
#endif

/* Read the scancode byte 0x41f833 in a loop that waits for a key. The
 * keyboard interrupt stores it while the original spins; the standalone
 * build has to let time pass, or no key ever arrives. */
static uint8_t poll_key_scancode(void)
{
#ifdef EF_DECOMP_NATIVE
	native_busy_wait();
#endif
	return *(volatile uint8_t *)ef_guest_memory_ptr(0x0041f833u);
}

#endif
