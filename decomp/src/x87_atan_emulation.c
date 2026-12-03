/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"

typedef struct {
    uint8_t control[4];
    uint16_t status;
    uint8_t environment_tail[22];
    uint8_t top[10];
    uint8_t remaining[70];
} X87SavedState;

EF_STATIC_ASSERT(x87_saved_status_offset, offsetof(X87SavedState, status) == 4);
EF_STATIC_ASSERT(x87_saved_top_offset, offsetof(X87SavedState, top) == 28);
EF_STATIC_ASSERT(x87_saved_state_size, sizeof(X87SavedState) == 108);

void x87_store_pop_extended(uint8_t *value);
void x87_push_extended(const uint8_t *value);
void x87_save_state(X87SavedState *state);
void x87_restore_state(const X87SavedState *state);
uint16_t x87_status_word(void);
#ifdef __WATCOMC__
#pragma aux x87_store_pop_extended = "fstp tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux x87_push_extended = "fld tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux x87_save_state = "fnsave ss:[eax]" parm [eax] modify exact []
#pragma aux x87_restore_state = "frstor ss:[eax]" parm [eax] modify exact []
#pragma aux x87_status_word = "fnstsw ax" value [ax] modify exact [eax]
#endif

/* 0x10848c. Run the software arctangent with only its two operands on the
 * x87 stack, then merge its result and exception bits into the saved state. */
void emulate_x87_atan_10848c(void)
{
    X87SavedState state;
    uint8_t first[10];
    uint16_t status;

    x87_store_pop_extended(first);
    x87_save_state(&state);
    x87_push_extended(state.top);
    x87_push_extended(first);
    calculate_x87_atan();
    status = x87_status_word();
    x87_store_pop_extended(state.top);
    state.status |= status & 0x00ffu;
    x87_restore_state(&state);
}
