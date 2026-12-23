/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_GUEST_DOUBLE_H
#define EF_GUEST_DOUBLE_H

/* A double read from guest memory. */

#include <string.h>
#include "ef_mem.h"

static double md_rd_f64(uint32_t addr)
{
	double v;
	memcpy(&v, ef_guest_memory_ptr((ef_addr32)addr), 8);
	return v;
}

#endif
