/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Angles between positions. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xdc890, 69 bytes. Halve three dwords until all fit in a signed 16-bit range. */
void halve_triple_to_fit16_dc890(ef_addr32 a, ef_addr32 b, ef_addr32 c)
{
    for (;;) {
        int32_t va;
        int32_t vb;
        int32_t vc;

        EF_S32(a) = EF_S32(a) >> 1;
        EF_S32(b) = EF_S32(b) >> 1;
        EF_S32(c) = EF_S32(c) >> 1;
        va = EF_S32(a);
        vb = EF_S32(b);
        vc = EF_S32(c);
        if (va < -0x8000 || va > 0x7fff)
            continue;
        if (vb < -0x8000 || vb > 0x7fff)
            continue;
        if (vc < -0x8000 || vc > 0x7fff)
            continue;
        return;
    }
}

/* 0xdc8d8, 67 bytes. Angle of the vector (x, y) after halving it until both components fit in 16 bits. */
int32_t angle_of_fitted_pair_dc8d8(int32_t x, int32_t y)
{
    /* 0xdc860 operates on its caller's stack dwords. Shift the local values
     * directly: native stack addresses are not guest offsets on GCC/64. */
    while (x < -0x8000 || x > 0x7fff || y < -0x8000 || y > 0x7fff) {
        x >>= 1;
        y >>= 1;
    }
    return angle_of_b3b1c(x, y);
}

/* 0xdc91c, 180 bytes. Store the elevation and heading angles of the vector from point b to point a (three dwords each) into two words at out: halve the deltas to fit 16 bits, elevation from the 2D length, heading from the unscaled deltas. */
void direction_angles_dc91c(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    int32_t d[3];
    int32_t len;

    d[0] = (int32_t)(EF_U32(a) - EF_U32(b));
    d[1] = (int32_t)(EF_U32(a + 4u) - EF_U32(b + 4u));
    d[2] = (int32_t)(EF_U32(a + 8u) - EF_U32(b + 8u));
    /* 0xdc890 halves all three local stack values together until every
     * component fits; use locals to avoid native-pointer/guest aliasing. */
    while (d[0] < -0x8000 || d[0] > 0x7fff ||
           d[1] < -0x8000 || d[1] > 0x7fff ||
           d[2] < -0x8000 || d[2] > 0x7fff) {
        d[0] >>= 1;
        d[1] >>= 1;
        d[2] >>= 1;
    }
    len = (int32_t)length_2d_decb0(d[2], d[0]);
    EF_U16(out) = (uint16_t)angle_of_fitted_pair_dc8d8(d[1], len);
    EF_U16(out + 2u) = (uint16_t)angle_of_fitted_pair_dc8d8(
        (int32_t)(EF_U32(a) - EF_U32(b)),
        (int32_t)(EF_U32(a + 8u) - EF_U32(b + 8u)));
}

/* 0xdcaa4, 207 bytes. Pitch and yaw angles of the vector from position b to position a, stored as two words at out. */
void bearing_between_positions_dcaa4(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    int32_t d[3];
    int32_t r;

    d[0] = (int32_t)EF_S16(a) - (int32_t)EF_S16(b);
    d[1] = (int32_t)EF_S16(a + 2u) - (int32_t)EF_S16(b + 2u);
    d[2] = (int32_t)EF_S16(a + 4u) - (int32_t)EF_S16(b + 4u);
    if (d[0] < -0x8000 || d[0] > 0x7fff || d[1] < -0x8000 || d[1] > 0x7fff || d[2] < -0x8000 || d[2] > 0x7fff)
        halve_triple_to_fit16_dc890((uint32_t)(uintptr_t)&d[0], (uint32_t)(uintptr_t)&d[1], (uint32_t)(uintptr_t)&d[2]);
    r = (int32_t)length_2d_decb0(d[0], d[2]);
    EF_U16(out) = (uint16_t)angle_of_b3b1c(d[1], r);
    EF_U16(out + 2u) = (uint16_t)angle_of_b3b1c((int32_t)EF_S16(a) - (int32_t)EF_S16(b),
                                                 (int32_t)EF_S16(a + 4u) - (int32_t)EF_S16(b + 4u));
}
