/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

extern const uint8_t g_x87_overflow_operand[10];

void discard_x87_top(void);
#ifdef __WATCOMC__
#pragma aux discard_x87_top = "fstp st(0)" modify exact []
#endif

/* 0x1209b5, 82 bytes. The runtime limit helper uses the interrupt frame
 * in EBP. Keep the guest frame live across these register-only calls. */
void handle_x87_overflow_1209b5(uint32_t opcode, ef_addr32 destination)
{
    if ((uint16_t)opcode == 0xd9fdu)
        return;

    if ((opcode & 0x110u) == 0x110u) {
        substitute_signed_x87_limit(opcode);
        if ((opcode & 0xc0u) != 0xc0u)
            store_x87_st0_via_es(opcode, destination);
        if (opcode & 8u)
            discard_x87_top();
    } else if ((opcode & 0xc0u) == 0xc0u) {
        substitute_extended_x87_operand(opcode, ef_guest_address(g_x87_overflow_operand));
    } else {
        substitute_signed_x87_limit(opcode);
    }
}
