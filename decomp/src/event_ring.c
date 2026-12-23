/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The ring of ten effect sprites. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x8fa84, 60 bytes. Clear the ten 24-byte entries at 0x20f474 and give each
 * a page "ex_plane". */
void init_explosion_plane_entries(void)
{
    int16_t i;

    for (i = 0; i < 10; i++) {
        uint32_t entry = (uint32_t)((int32_t)i * 0x18);

        EF_U16(0x0020f474u + entry) = 0;
        EF_U16(0x0020f476u + entry) = (uint16_t)load_page(0x0018aa1cu);
    }
    g_event_ring_index = 0;
}

/* 0x8fc24, 180 bytes. Fade the ten 24-byte effect slots and relink their records. */
void fade_effect_slots_8fc24(void)
{
    int16_t i;

    for (i = 0; i < 10; i++) {
        ef_addr32 slot = 0x0020f460u + (uint32_t)((int32_t)i * 24);
        int16_t life = (int16_t)EF_U16(slot + 0x14u);

        if (life > 0) {
            EF_U16(slot + 0x14u) = (uint16_t)(life - (int16_t)g_simulation_tick_step);
            set_record_words((int32_t)EF_U32(slot + 0x14u) >> 16, (uint32_t)(int32_t)(int16_t)(-(int16_t)EF_U16(slot + 0xcu)),
                           (int32_t)EF_U32(slot + 0xcu) >> 16, 0);
            guest_fn_9e0c4((int32_t)EF_U32(slot + 0x14u) >> 16, EF_U32(slot) << 8, EF_U32(slot + 4u) << 8,
                           EF_U32(slot + 8u) << 8);
            EF_S32(slot + 0x10u) = (EF_S32(slot + 0x10u) * 0x1f3) / 0x1f4;
        }
    }
}
