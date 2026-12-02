/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

void store_es_float(ef_addr32 destination);
void store_es_double(ef_addr32 destination);
#ifdef __WATCOMC__
#pragma aux store_es_float = "fst dword ptr es:[edi]" parm [edi] modify exact []
#pragma aux store_es_double = "fst qword ptr es:[edi]" parm [edi] modify exact []
#endif

/* 0x120a52, 14 bytes. Store the live x87 value without removing it. */
void store_x87_st0_via_es(uint32_t format, ef_addr32 destination)
{
    if (format & 4u)
        store_es_double(destination);
    else
        store_es_float(destination);
}
