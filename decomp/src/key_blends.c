/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Blends between two keys of an animation. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa2188, 186 bytes. Blend two 3-word keys by a 14-bit weight (linear). */
void blend_linear_a2188(ef_addr32 key)
{
    int16_t weight = (int16_t)EF_U16(key + 4u);
    int32_t inverse = (int16_t)(0x4000 - weight);
    int32_t w = weight;

    EF_U16(key + 8u) = (uint16_t)(((int32_t)EF_U32(key + 0xcu) >> 16) * inverse / 0x4000
                                  + ((int32_t)EF_U32(key + 0x12u) >> 16) * w / 0x4000);
    EF_U16(key + 0xau) = (uint16_t)(((int32_t)EF_U32(key + 0xeu) >> 16) * inverse / 0x4000
                                    + ((int32_t)EF_U32(key + 0x14u) >> 16) * w / 0x4000);
    EF_U16(key + 0xcu) = (uint16_t)(((int32_t)EF_U32(key + 0x10u) >> 16) * inverse / 0x4000
                                    + ((int32_t)EF_U32(key + 0x16u) >> 16) * w / 0x4000);
}

/* 0xa2244, 240 bytes. Blend two sets of three words into rec+8..0xc, weighted by the cosine of the record's angle (1.14 weights). */
void blend_by_angle_weight_a2244(ef_addr32 rec)
{
    int32_t angle = EF_S32(rec + 2u) >> 16;
    uint32_t idx = ((uint32_t)angle & 0xffffu) >> 3;
    int32_t w = ((int32_t)EF_S16(0x00141e08u + idx * 2u) * 0x4000) / 0x8000;
    int32_t a = (int16_t)(0x4000 - w);
    int32_t b = (int16_t)w;
    uint32_t k;

    for (k = 0; k < 3; k++) {
        int32_t first = ((int32_t)EF_S16(rec + 0xeu + k * 2u) * a) / 0x4000;
        int32_t second = ((int32_t)EF_S16(rec + 0x14u + k * 2u) * b) / 0x4000;

        EF_U16(rec + 8u + k * 2u) = (uint16_t)(first + second);
    }
}

/* 0xa2334, 254 bytes. Like a2244 but the cosine weight is taken at the complementary angle and the weights are swapped. */
void blend_by_complement_weight_a2334(ef_addr32 rec)
{
    int32_t angle = EF_S32(rec + 2u) >> 16;
    uint32_t idx = ((uint32_t)(0x4000 - angle) & 0xffffu) >> 3;
    int32_t w = ((int32_t)EF_S16(0x00141e08u + idx * 2u) * 0x4000) / 0x8000;
    int32_t a = (int16_t)(0x4000 - (0x4000 - w));
    int32_t b = (int16_t)(0x4000 - w);
    uint32_t k;

    for (k = 0; k < 3; k++) {
        int32_t first = ((int32_t)EF_S16(rec + 0xeu + k * 2u) * a) / 0x4000;
        int32_t second = ((int32_t)EF_S16(rec + 0x14u + k * 2u) * b) / 0x4000;

        EF_U16(rec + 8u + k * 2u) = (uint16_t)(first + second);
    }
}

/* 0xa2434, 203 bytes. Blend two 3-word keys by a 9-bit weight (quadratic). */
void blend_quadratic_a2434(ef_addr32 key)
{
    int32_t t = (int32_t)EF_U16(key + 4u) / 32;
    int32_t square = t * t;
    int32_t inverse_square = (0x200 - t) * (0x200 - t);

    EF_U16(key + 8u) = (uint16_t)(((int32_t)EF_U32(key + 0xcu) >> 16) * inverse_square / 0x40000
                                  + ((int32_t)EF_U32(key + 0x12u) >> 16) * square / 0x40000);
    EF_U16(key + 0xau) = (uint16_t)(((int32_t)EF_U32(key + 0xeu) >> 16) * inverse_square / 0x40000
                                    + ((int32_t)EF_U32(key + 0x14u) >> 16) * square / 0x40000);
    EF_U16(key + 0xcu) = (uint16_t)(((int32_t)EF_U32(key + 0x10u) >> 16) * inverse_square / 0x40000
                                    + ((int32_t)EF_U32(key + 0x16u) >> 16) * square / 0x40000);
}
