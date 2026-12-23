/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Rays and segments against planes. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xcfde4, 381 bytes. Intersect the ray ORIGIN + t*DIR (three dwords each) with the plane record PLANE (signed words: point at +0, normal at +0x2a..+0x2e, offset at +0x30, basis words from +0x32, polygon at +0x3e). The ray parameter is a fixed-point quotient (shifts from the bytes 0x15b7c8 and 0x15b7c9); when the plane is not parallel to the ray the hit point is stored at OUT and the hit is projected onto the basis and tested with 0xcf960. Returns 1 when that test succeeds, else 0. */
uint8_t ray_hits_plane_cfde4(ef_addr32 out, ef_addr32 dir, ef_addr32 origin, ef_addr32 plane)
{
    int32_t pa = EF_S16(plane + 0x2cu);
    int32_t pb = EF_S16(plane + 0x2au);
    int32_t pc = EF_S16(plane + 0x2eu);
    int32_t denom = (int32_t)((uint32_t)EF_S32(dir + 4u) * (uint32_t)pa + (uint32_t)EF_S32(dir) * (uint32_t)pb
                              + (uint32_t)EF_S32(dir + 8u) * (uint32_t)pc);
    int32_t numer;
    int32_t t;
    int32_t relx;
    int32_t rely;
    int32_t relz;
    int32_t u;
    int32_t v;

    denom >>= (EF_U8(0x0015b7c8u) & 31u);
    if (denom == 0)
        return 0;
    numer = (int32_t)((uint32_t)EF_S32(origin + 4u) * (uint32_t)pa + (uint32_t)pb * (uint32_t)EF_S32(origin)
                      + (uint32_t)pc * (uint32_t)EF_S32(origin + 8u)
                      + ((uint32_t)(int32_t)EF_S16(plane + 0x30u) << 15));
    t = numer / denom;
    {
        uint32_t sh = EF_U8(0x0015b7c9u) & 31u;

        EF_S32(out) = EF_S32(origin) - ((int32_t)((uint32_t)EF_S32(dir) * (uint32_t)t) >> sh);
        EF_S32(out + 4u) = EF_S32(origin + 4u) - ((int32_t)((uint32_t)EF_S32(dir + 4u) * (uint32_t)t) >> sh);
        EF_S32(out + 8u) = EF_S32(origin + 8u) - ((int32_t)((uint32_t)EF_S32(dir + 8u) * (uint32_t)t) >> sh);
    }
    relx = EF_S32(out) - EF_S16(plane);
    rely = EF_S32(out + 4u) - EF_S16(plane + 2u);
    relz = EF_S32(out + 8u) - EF_S16(plane + 4u);
    u = (int32_t)((uint32_t)rely * (uint32_t)(int32_t)EF_S16(plane + 0x34u)
                  + (uint32_t)EF_S16(plane + 0x32u) * (uint32_t)relx
                  + (uint32_t)relz * (uint32_t)(int32_t)EF_S16(plane + 0x36u));
    v = (int32_t)((uint32_t)EF_S16(plane + 0x3au) * (uint32_t)rely
                  + (uint32_t)EF_S16(plane + 0x38u) * (uint32_t)relx
                  + (uint32_t)EF_S16(plane + 0x3cu) * (uint32_t)relz);
    v = -v;
    return point_in_triangle_cf960(plane + 0x3eu, u >> 15, v >> 15) != 0u ? 1u : 0u;
}

/* Original 0xcff80 (728 bytes). Intersect the segment SEG (two 3-vectors at
 * +0 and +0xc) with COUNT 0x4a-byte planes at PLANES; the nearest hit to the
 * segment start (approximate distance) is stored at 0x4208f0..0x4208f8.
 * Returns whether any plane was hit. */
uint32_t nearest_segment_hit_cff80(ef_addr32 seg, uint32_t count, ef_addr32 planes)
{
    int32_t org[3], dir[3], out[3];
    int32_t best = 0x7fffffff;
    int32_t lo, hi, a, b;
    ef_addr32 plane = planes;
    int32_t s0, s1, s2, e0, e1, e2;

    if (count == 0u)
        return 0u;
    s0 = (int32_t)EF_U32(seg);
    s1 = (int32_t)EF_U32(seg + 4u);
    s2 = (int32_t)EF_U32(seg + 8u);
    e0 = (int32_t)EF_U32(seg + 0xcu);
    e1 = (int32_t)EF_U32(seg + 0x10u);
    e2 = (int32_t)EF_U32(seg + 0x14u);
    lo = (s1 >= e1) ? e1 : s1;
    hi = (s1 > e1) ? s1 : e1;
    a = vector_length16(seg);
    b = vector_length16(seg + 0xcu);
    if (a > b) {
        org[0] = s0; org[1] = s1; org[2] = s2;
        dir[0] = e0 - s0; dir[1] = e1 - s1; dir[2] = e2 - s2;
    } else {
        org[0] = e0; org[1] = e1; org[2] = e2;
        dir[0] = s0 - e0; dir[1] = s1 - e1; dir[2] = s2 - e2;
    }
    EF_U8(0x0015b7c9u) = 0xfu;
    EF_U8(0x0015b7c8u) = 0xfu;
    if (vector_length16(ef_guest_address(dir)) < 0x64) {
        EF_U8(0x0015b7c9u) = 8u;
        EF_U8(0x0015b7c8u) = 7u;
    }
    do {
        int32_t p18 = (int32_t)EF_U32(plane + 0x18u) >> 16;
        int32_t p1a = (int32_t)EF_U32(plane + 0x1au) >> 16;

        if (p1a > lo && p18 < hi) {
            int32_t p10 = (int32_t)EF_U32(plane + 0x10u) >> 16;
            int32_t p12 = (int32_t)EF_U32(plane + 0x12u) >> 16;
            int32_t p16 = (int32_t)EF_U32(plane + 0x16u) >> 16;
            int32_t p14 = (int32_t)EF_U32(plane + 0x14u) >> 16;
            uint32_t m1 = (uint32_t)(p10 > s0) | ((uint32_t)(p12 < s0) << 1) |
                          ((uint32_t)(p16 < s2) << 2) | ((uint32_t)(p14 > s2) << 3);
            uint32_t m2 = (uint32_t)(p10 > e0) | ((uint32_t)(p12 < e0) << 1) |
                          ((uint32_t)(p16 < e2) << 2) | ((uint32_t)(p14 > e2) << 3);

            if ((m1 & m2) == 0u) {
                uint32_t h28 = (uint32_t)((int32_t)EF_U32(plane + 0x28u) >> 16);
                uint32_t h2a = (uint32_t)((int32_t)EF_U32(plane + 0x2au) >> 16);
                uint32_t h2c = (uint32_t)((int32_t)EF_U32(plane + 0x2cu) >> 16);
                uint32_t h2e = (uint32_t)((int32_t)EF_U32(plane + 0x2eu) >> 16);
                uint32_t k = h2e << 15;
                uint32_t d1 = (uint32_t)s0 * h28 + (uint32_t)s1 * h2a + (uint32_t)s2 * h2c + k;
                uint32_t d2 = (uint32_t)e0 * h28 + (uint32_t)e1 * h2a + (uint32_t)e2 * h2c + k;

                if ((int32_t)(d1 ^ d2) < 0 &&
                    ray_hits_plane_cfde4(ef_guest_address(out), ef_guest_address(dir),
                                         ef_guest_address(org), plane) != 0u) {
                    int32_t dist = (int16_t)approx_distance3_16_b3830(
                        (int16_t)(out[0] - (int16_t)s0), (int16_t)(out[1] - (int16_t)s1),
                        (int16_t)((uint16_t)out[2] - (uint16_t)s2));

                    if (dist < best) {
                        best = dist;
                        g_tile_hit_x = (int32_t)out[0];
                        g_tile_hit_y = (int32_t)out[1];
                        g_tile_hit_z = (int32_t)out[2];
                    }
                }
            }
        }
        plane += 0x4au;
    } while (--count != 0u);
    return best != 0x7fffffff;
}

/* 0xcff64, 26 bytes. Approximate length (0xb3830) of the vector of three
 * words at RECORD, as signed 16 bits. */
int32_t vector_length16(ef_addr32 record)
{
    return (int32_t)(int16_t)approx_distance3_16_b3830((int32_t)EF_S16(record), EF_S32(record + 2u) >> 16,
                                            EF_S32(record + 6u) >> 16);
}
