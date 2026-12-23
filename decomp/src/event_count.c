/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x9aa78, 182 bytes. DX kind only; six registers preserved, EAX scratch.
 * Sole caller 9a683 also sets EAX, but the original never reads it. */
void count_event_9aa78(int16_t kind)
{
    uint16_t slot = (uint16_t)g_event_counter_slot;
    ef_addr32 counter = 0u;
    uint32_t offset = (uint32_t)(int32_t)(int16_t)slot * 2u;

    switch (kind) {
    case 0:    counter = 0x0040cfdeu; break;
    case 0x13: counter = 0x0040cfe4u; break;
    case 0x1d: counter = 0x0040cfeau; break;
    case 0x26: counter = 0x0040cff0u; break;
    case 0x31: counter = 0x0040cff6u; break;
    case 0x49: counter = 0x0040cffcu; break;
    case 0x4f: counter = 0x0040d002u; break;
    }
    if (counter != 0u) {
        counter += offset;
        EF_U16(counter) = (uint16_t)(EF_U16(counter) + 1u);
    }
    /* Preserve original writeback, including when counter aliases slot. */
    g_event_counter_slot = slot;
}

/* 0x9a8b4, 228 bytes. Count a destroyed ground object in the statistics table by its class. */
void count_ground_kill_9a8b4(ef_addr32 record, uint32_t kind)
{
    int32_t v = EF_S32(record + 0x18u) >> 16;
    uint32_t base;

    if (v != -1)
        kind = EF_U8(guest_fn_c1b8c_w(v, ef_guest_address(&g_campaign_mobiles)) + 0xcu);
    kind &= 0xff;
    if (kind == 0xff)
        return;
    base = (uint32_t)g_event_counter_slot * 2u;
    if ((uint16_t)guest_fn_cc584_w(kind) != 0)
        EF_U16(base + 0x0040cfb4u)++;
    else if ((uint16_t)guest_fn_cc5fc_w(kind) != 0)
        EF_U16(base + 0x0040cfbau)++;
    else if ((uint16_t)guest_fn_cc628_w(kind) != 0)
        EF_U16(base + 0x0040cfc0u)++;
    else if ((uint16_t)guest_fn_cc654_w(kind) != 0)
        EF_U16(base + 0x0040cfc6u)++;
    else if ((uint16_t)guest_fn_cc67c_w(kind) != 0)
        EF_U16(base + 0x0040cfccu)++;
    else if ((uint16_t)guest_fn_cc694_w(kind) != 0 || (uint16_t)guest_fn_cc6ac_w(kind) != 0)
        EF_U16(base + 0x0040cfd2u)++;
}

/* 0x9a998, 224 bytes. Count a destroyed air object in the statistics table by its class. */
void count_air_kill_9a998(ef_addr32 record)
{
    uint32_t kind = EF_U8(guest_fn_c1b8c_w(EF_S32(record + 0x18u) >> 16,
        ef_guest_address(&g_campaign_mobiles)) + 0xcu);
    uint32_t base = (uint32_t)g_event_counter_slot * 2u;

    if ((EF_S32(record + 0xeu) >> 16) == 2) {
        if (guest_fn_41e24_w(kind) != 0)
            EF_U16(base + 0x0040cf90u)++;
        else if (guest_fn_41f00_w(kind) != 0)
            EF_U16(base + 0x0040cf9cu)++;
        else if (guest_fn_41ea0_w(kind) != 0)
            EF_U16(base + 0x0040cf96u)++;
    } else {
        if (guest_fn_41df4_w(kind) != 0)
            EF_U16(base + 0x0040cfa2u)++;
        else if (guest_fn_41ec8_w(kind) != 0)
            EF_U16(base + 0x0040cfaeu)++;
        else if (guest_fn_41e84_w(kind) != 0)
            EF_U16(base + 0x0040cfa8u)++;
    }
}
