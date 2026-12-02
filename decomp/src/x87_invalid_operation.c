/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

uint16_t read_x87_frame_tag_word(void);
void replace_x87_top_with_zero(void);
void pop_x87_invalid_result(void);
#ifdef __WATCOMC__
#pragma aux read_x87_frame_tag_word = "mov ax,[ebp+8]" value [ax] modify exact [eax]
#pragma aux replace_x87_top_with_zero = "fstp st(0)" "fldz" modify exact []
#pragma aux pop_x87_invalid_result = "fstp st(0)" modify exact []
#endif

/* 0x120928. Classify the invalid opcode and apply its x87 fallback result.
 * The exception prologue keeps the saved environment in EBP. */
uint8_t handle_invalid_x87_120928(uint32_t status, uint32_t opcode,
                                  ef_addr32 destination)
{
    uint32_t tags;
    unsigned shift;

    switch ((uint16_t)opcode) {
    case 0xd9fa:
        return 0x88;
    case 0xd9f1:
        return 0x8e;
    case 0xd9f5:
    case 0xd9f8:
        return 0x8f;
    }

    if ((opcode & 0x310u) == 0x310u)
        return 0x8d;
    if ((opcode & 0x110u) == 0x110u) {
        replace_x87_top_with_zero();
        if ((opcode & 0xc0u) != 0xc0u)
            store_x87_st0_via_es(opcode, destination);
        if (opcode & 8u)
            pop_x87_invalid_result();
        return 0x85;
    }
    if ((opcode & 0x130u) != 0x30u)
        return 0x81;

    tags = read_x87_frame_tag_word();
    shift = (status >> 10) & 14u;
    tags = (tags >> shift) | (tags << (16u - shift));
    if ((tags & 5u) == 5u)
        return 0x83;
    /* The original leaves the rotate count in CL on a tag mismatch. */
    return (uint8_t)shift;
}
