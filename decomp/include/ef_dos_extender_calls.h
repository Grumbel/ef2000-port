/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_DOS_EXTENDER_CALLS_H
#define EF_DOS_EXTENDER_CALLS_H

/* DOS extender calls with an optional ES selector. */

#include "ef_abi.h"

/* Shared helper for the DOS-extender int 21h wrappers below: run int 21h with AX, EBX, ECX, EDX and an optional ES selector; the carry flag comes back in out[6]. */
static uint32_t md_int21_regs(uint32_t ax, uint32_t ebx, uint32_t ecx, uint32_t edx, uint32_t es, uint32_t *ecx_out)
{
	uint32_t in[7];
	uint32_t out[7];
	uint8_t sregs[12];

	segread_9be0d((uint32_t)(uintptr_t)sregs);
	*(uint16_t *)sregs = (uint16_t)es;
	in[0] = ax; in[1] = ebx; in[2] = ecx; in[3] = edx; in[4] = 0u; in[5] = 0u; in[6] = 0u;
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
	if (ecx_out != 0)
		*ecx_out = out[2];
	return out[6] != 0u ? 0xffffffffu : 0u;
}

#endif
