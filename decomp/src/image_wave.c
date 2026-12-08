/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Rolling and shearing an image region inside a text-slot block. */

#include <malloc.h>
#include "ef_abi.h"
#include "ef_mem.h"

#define REGION(i) (0x00127a98u + (uint32_t)(int32_t)(i) * 10u) /* x, y, w, h words, slot byte */
#define WAVE_ROLL 0x00123806u   /* int16, rows rolled up so far */
#define WAVE_SHEAR 0x00123808u  /* int16, horizontal shift of the first row */
#define WAVE_PHASE 0x0012380au  /* int16, index into the 0x141e08 table */
#define FRAME_TICKS 0x00127d92u /* uint16 */
#define ROW_PITCH 256

/* 0x233c4, 920 bytes. Animate the image region INDEX of a text-slot block
 * (rows of 256 bytes) according to FLAGS:
 * bit 0 rolls the region up by the frame ticks, wrapping at 3/4 of its width;
 * bit 1 advances the shear of the first row by 3, wrapping at the width;
 * bits 1-2 let the shear grow from row to row by a step from the table at
 * 0x141e08 (modulo 15) and advance the table phase by a random amount.
 * The rolled rows wrap through a stack copy, which is skipped when the stack
 * is too small. A region whose slot byte is -1 reads an uninitialised
 * block pointer in the original; callers never pass one. */
void wave_image_region_233c4(int16_t index, int16_t flags)
{
    int16_t x = (int16_t)EF_U16(REGION(index));
    int16_t y = (int16_t)EF_U16(REGION(index) + 2u);
    int16_t w = (int16_t)EF_U16(REGION(index) + 4u);
    int16_t h = (int16_t)EF_U16(REGION(index) + 6u);
    uint32_t size = ((uint32_t)((int32_t)h * w) + 3u) & ~3u;
    ef_addr32 copy;
    ef_addr32 image = 0;
    int16_t shear;
    int16_t step;
    int16_t roll;
    int16_t row;
    int16_t src_row;
    int16_t dst_row;
    int16_t copy_row;

    copy = 0u;
    if (size < stack_used_dcb74()) /* Watcom's alloca() */
#ifdef __WATCOMC__
        copy = (ef_addr32)(uintptr_t)__alloca(size);
#else
        copy = (ef_addr32)(uintptr_t)__builtin_alloca(size);
#endif
    if (flags == 0 || copy == 0u)
        return;
    if ((int8_t)EF_U8(REGION(index) + 8u) != -1) {
        image = get_text_slot_cd7f0((int16_t)(int8_t)EF_U8(REGION(index) + 8u));
        if (image == 0u)
            return;
    }
    if ((flags & 2) != 0) {
        shear = (int16_t)EF_U16(WAVE_SHEAR);
        EF_U16(WAVE_SHEAR) = (uint16_t)(shear + 3);
        if (w < (int16_t)(shear + 3))
            EF_U16(WAVE_SHEAR) = (uint16_t)(shear + 3 - w);
    } else {
        shear = 0;
    }
    if ((flags & 6) != 0) {
        step = (int16_t)((int16_t)EF_U16(0x00141e08u + (uint32_t)(EF_U16(WAVE_PHASE) >> 3) * 2u) >> 11) % 15;
        if (step < 0)
            step = 0;
        EF_U16(WAVE_PHASE) = (uint16_t)((int16_t)EF_U16(WAVE_PHASE) +
                                        (int32_t)EF_U16(FRAME_TICKS) * (int32_t)((uint16_t)step_generator_a45b3() % 10u) * 0xb6);
        if ((int16_t)EF_U16(WAVE_PHASE) > 0x4000)
            EF_U16(WAVE_PHASE) -= 0x4000u;
    } else {
        step = 0;
    }
    if ((flags & 1) != 0) {
        EF_U16(WAVE_ROLL) += EF_U16(FRAME_TICKS);
        if ((int16_t)EF_U16(WAVE_ROLL) > w * 3 / 4)
            EF_U16(WAVE_ROLL) = 0;
    }
    image += (int32_t)(x - (w >> 1)) + ((int32_t)(y - (h >> 1)) << 8);
    roll = (int16_t)EF_U16(WAVE_ROLL);
    if (roll == 0)
        return;

    /* Save the rows that roll off the top. */
    src_row = 0;
    copy_row = 0;
    for (row = 0; row < (int16_t)EF_U16(WAVE_ROLL); ++row) {
        memcpy_dc832(copy + copy_row, image + src_row, (uint32_t)(int32_t)w);
        src_row += ROW_PITCH;
        copy_row += w;
    }
    /* Move the remaining rows up, rotated right by the shear. */
    dst_row = 0;
    for (row = (int16_t)EF_U16(WAVE_ROLL); row < h; ++row) {
        if (w - shear > 0)
            memcpy_dc832(image + dst_row + shear, image + src_row, (uint32_t)(w - shear));
        if (shear != 0)
            memcpy_dc832(image + dst_row, image + src_row + w - shear, (uint32_t)(int32_t)shear);
        src_row += ROW_PITCH;
        dst_row += ROW_PITCH;
        shear += step;
        if (shear > w)
            shear -= w;
    }
    /* Put the saved rows in at the bottom. */
    copy_row = 0;
    for (row = 0; row < (int16_t)EF_U16(WAVE_ROLL); ++row) {
        if (w - shear > 0)
            memcpy_dc832(image + dst_row + shear, copy + copy_row, (uint32_t)(w - shear));
        if (shear > 0)
            memcpy_dc832(image + dst_row, copy + copy_row + w - shear, (uint32_t)(int32_t)shear);
        dst_row += ROW_PITCH;
        copy_row += w;
        shear += step;
        if (shear > w)
            shear -= w;
    }
}
