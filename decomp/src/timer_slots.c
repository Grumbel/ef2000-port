/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The table of fifteen timers. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x111365, 71 bytes. Claim a free slot of the 15-entry table at 0x17d664, store the argument in 0x17d624 and return the slot offset (-1 when full). */
uint32_t EF_CDECL claim_table_slot_111365(uint32_t value)
{
    uint32_t slot = 0;

    guest_fn_101e70();
    for (;;) {
        if (EF_U32(0x0017d664u + slot) == 0) {
            EF_U32(0x0017d664u + slot) = 1;
            EF_U32(0x0017d624u + slot) = value;
            break;
        }
        slot += 4;
        if (slot >= 0x3c) {
            slot = 0xffffffffu;
            break;
        }
    }
    guest_fn_101e78();
    return slot;
}

/* 0x1113d4, 39 bytes. Between the 101e70/101e78 bracket clear one table dword (index from the stack) unless it is -1. */
void EF_CDECL clear_table_entry_1113d4(uint32_t index)
{
    guest_fn_101e70();
    if (index != 0xffffffffu)
        EF_U32(0x0017d664u + index) = 0;
    guest_fn_101e78();
}

/* 0x11141f, 48 bytes. Promote a table slot from state 1 to state 2. */
void EF_CDECL table_slot_1_to_2_11141f(uint32_t slot)
{
    guest_fn_101e70();
    if (slot != 0xffffffffu && EF_U32(0x0017d664u + slot) == 1)
        EF_U32(0x0017d664u + slot) = 2;
    guest_fn_101e78();
}

/* 0x111473, 48 bytes. Demote a table slot from state 2 to state 1. */
void EF_CDECL table_slot_2_to_1_111473(uint32_t slot)
{
    guest_fn_101e70();
    if (slot != 0xffffffffu && EF_U32(0x0017d664u + slot) == 2)
        EF_U32(0x0017d664u + slot) = 1;
    guest_fn_101e78();
}

/* 0x1114c7, 48 bytes. Set a slot's field at 0x17d6e4, clear its field at 0x17d6a4 and run 110f6f. */
void EF_CDECL set_table_slot_value_1114c7(uint32_t slot, uint32_t value)
{
    guest_fn_101e70();
    EF_U32(0x0017d6e4u + slot) = value;
    EF_U32(0x0017d6a4u + slot) = 0;
    guest_fn_110f6f_x();
    guest_fn_101e78();
}
