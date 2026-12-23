/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

uint32_t EF_CDECL AIL_API_sample_status(ef_addr32 object)
{
    if (object == 0)
        return 0;
    return *(uint32_t *)(uintptr_t)(object + 4u);
}
