/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_CHECKED_SQRT_H
#define EF_CHECKED_SQRT_H

/* The checked square root of the C library as a value. */

#include <math.h>
#include "ef_abi.h"

/* Value adapter used by the C trigonometry drafts. */
static double sqrt_checked_value(double x, uint32_t code, uint32_t *flag)
{
	if (x >= 0.0) {
		if (flag) *flag = 0u;
		return sqrt(x);
	}
	if (flag) *flag = 1u;
	return math_error_edb2d(x, code & 0xffu);
}

#endif
