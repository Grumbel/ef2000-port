/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Sines and angles by table lookup. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x11f308, 79 bytes. Interpolated table lookup (6-bit fraction, 0x17ea2c table), result >> 14. */
int32_t trig_lookup_11f308(int32_t x)
{
    uint32_t ax = x < 0 ? (uint32_t)-x : (uint32_t)x;
    int32_t index = (int32_t)ax >> 6;
    int32_t result;

    if (index >= 0x100) {
        result = EF_S32(0x0017ee2cu);
    } else {
        int32_t lo = EF_S32(0x0017ea2cu + (uint32_t)index * 4u);
        int32_t hi = EF_S32(0x0017ea30u + (uint32_t)index * 4u);
        int64_t product = (int64_t)(hi - lo) * (int32_t)(ax & 0x3fu);

        result = (int32_t)(product >> 6) + (int32_t)((product >> 5) & 1) + lo;
    }
    result >>= 14;
    return x < 0 ? -result : result;
}

/* 0x11f460, 117 bytes. Table lookup of x * 2^14 / 0x6487 (0x17e628 table), result >> 14. */
int32_t trig_lookup_11f460(int32_t x)
{
    int32_t q = (int32_t)(((int64_t)x << 14) / 0x6487);
    int32_t ax;
    int32_t index;
    int32_t result;

    if (x < 0)
        q = -q;
    ax = q;
    index = ax >> 6;
    if (index >= 0x100) {
        result = EF_S32(0x0017ea28u);
    } else {
        int32_t lo = EF_S32(0x0017e628u + (uint32_t)index * 4u);
        int32_t hi = EF_S32(0x0017e62cu + (uint32_t)index * 4u);
        int64_t product = (int64_t)(hi - lo) * (q & 0x3f);

        result = (int32_t)(product >> 6) + (int32_t)((product >> 5) & 1) + lo;
    }
    result >>= 14;
    return x < 0 ? -result : result;
}

/* 0x11f4d8, 94 bytes. Full-circle (0x1921f units) wrapper around trig_lookup_11f460. */
int32_t trig_full_circle_11f4d8(int32_t angle)
{
    int32_t r = angle % 0x1921f;

    if (r < 0)
        r += 0x1921f;
    if (r <= 0x6487)
        return trig_lookup_11f460(r);
    if (r <= 0xc90f)
        return trig_lookup_11f460(0xc90f - r);
    if (r <= 0x12d97)
        return -trig_lookup_11f460(r - 0xc90f);
    return -trig_lookup_11f460(0x1921f - r);
}

/* 0x11f538, 28 bytes. Store two derived values for a number. */
void store_derived_pair_11f538(ef_addr32 out, uint32_t value)
{
    EF_U32(out) = guest_fn_11f4d8_w(value);
    EF_U32(out + 4u) = guest_fn_11f4d8_w(value + 0x6487u);
}
