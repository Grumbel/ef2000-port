/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xb21ec, 140 bytes. EAX record, EDX output; six other registers
 * preserved, plain RET. Callers b21c7/b27d0 forward record and handle. */
void print_record_b21ec(ef_addr32 rec, uint32_t out)
{
    const ef_campaign_pilot *pilot = EF_PILOT(rec);
    int32_t h0, h1, h2, h3, h4, h5;
    uint32_t b0, b1, b2, b3, b4;
    ef_addr32 name;

    if (rec != 0u) {
        h5 = pilot->results_band;
        h4 = pilot->combined_score;
        h3 = pilot->plane_score;
        h2 = pilot->area_results;
        h1 = pilot->plane_results;
        h0 = pilot->results;
        b4 = pilot->missions;
        b3 = pilot->reserved_5[3];
        b2 = pilot->reserved_5[2];
        b1 = pilot->reserved_5[1];
        b0 = pilot->reserved_5[0];
        name = pilot->name;
        print_to_handle_b1bb0(out, 0x0018e008u, name,
            b0, b1, b2, b3, b4, h0, h1, h2, h3, h4, h5);
    } else {
        print_to_handle_b1bb0(out, 0x0018e040u);
        print_to_handle_b1bb0(out, 0x0018e060u);
        print_to_handle_b1bb0(out, 0x0018e060u);
    }
}

/* 0xab0b0, 42 bytes. Two 0xa7a1c(EAX, ...) stack calls with record fields. */
void emit_record_pair_ab0b0(ef_addr32 target, ef_addr32 record)
{
    guest_fn_a7a1c(target, 2, record + 0xau);
    guest_fn_a7a1c(target, (uint32_t)(EF_S32(record + 6u) >> 16), EF_U32(record + 0xeu));
}

/* 0xab260, 42 bytes. As 0xab0b0 through 0xa79d4. */
void emit_record_pair_ab260(ef_addr32 target, ef_addr32 record)
{
    guest_fn_a79d4(target, 2, record + 0xau);
    guest_fn_a79d4(target, (uint32_t)(EF_S32(record + 6u) >> 16), EF_U32(record + 0xeu));
}
