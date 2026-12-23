/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x9d524, 57 bytes. ASCII-only case-insensitive comparison. The original
 * compares folded bytes, then returns their signed difference in EAX. */
int32_t ascii_stricmp_9d524(ef_addr32 left, ef_addr32 right)
{
    for (;;) {
        uint32_t a = EF_U8(left);
        uint32_t b = EF_U8(right);

        if (a >= 'A' && a <= 'Z')
            a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z')
            b += 'a' - 'A';
        if (a != b || b == 0)
            return (int32_t)a - (int32_t)b;
        left++;
        right++;
    }
}

/* 0x10901d, 83 bytes. Case-insensitive compare of up to n bytes (does not stop at NUL); returns the first difference of the lower-cased bytes. */
int32_t compare_nocase_10901d(ef_addr32 a, ef_addr32 b, uint32_t n)
{
    while (n != 0) {
        uint8_t ca = EF_U8(a);
        uint8_t cb = EF_U8(b);

        if (ca >= 0x41 && ca <= 0x5a)
            ca = (uint8_t)(ca + 0x20);
        if (cb >= 0x41 && cb <= 0x5a)
            cb = (uint8_t)(cb + 0x20);
        if (ca != cb)
            return (int32_t)ca - (int32_t)cb;
        a++;
        b++;
        n--;
    }
    return 0;
}
