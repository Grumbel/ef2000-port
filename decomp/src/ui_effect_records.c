/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x8ba98, 60 bytes. Walk a list of length-prefixed records (word length at +0, zero ends); type byte at +2 of 0x11 links an effect via 0x8ba30 and 0x12 latches the mode word via 0x8b5f0. */
void walk_effect_records_8ba98(uint32_t rec)
{
    for (;;) {
        int16_t len = (int16_t)EF_U16(rec);
        uint8_t type;
        if (len == 0)
            return;
        type = (uint8_t)(EF_U8(rec + 2u) - 0xeu);
        rec += 2u;
        if (type == 3u)
            link_effect_8ba30(rec);
        else if (type == 4u)
            latch_mode_word_8b5f0(rec);
        rec += (uint32_t)(int32_t)len;
    }
}

/* 0x8bad4, 68 bytes. Build the default path with suffix 0x18a86c, append the two names, look up the UI record for it and process its effect list. */
void load_effect_list_8bad4(uint32_t first, uint32_t second)
{
    uint8_t buf[0x78];
    ef_addr32 b = (uint32_t)(uintptr_t)buf;
    ef_addr32 rec;
    build_default_path_9c980(b);
    strcat_9ca57(b, 0x0018a86cu);
    strcat_9ca57(b, first);
    strcat_9ca57(b, second);
    rec = select_validated_ui_record(b);
    if (rec != 0u)
        walk_effect_records_8ba98(rec);
}

/* 0x8b5f0, 38 bytes. Latch a word pointer (+1) and clamp its mode to 1 or 2. */
void latch_mode_word_8b5f0(ef_addr32 pointer)
{
    pointer++;
    EF_U32(0x0012db54u) = pointer;
    EF_U16(0x0012db58u) = 1;
    if ((int16_t)EF_U16(pointer) >= 2)
        EF_U16(0x0012db58u) = 2;
}

/* 0x8b988, 95 bytes. Draw every effect of the ring at 0x12db5c that is close to (x, y). */
void draw_nearby_effects_8b988(int32_t x, int32_t y)
{
    ef_addr32 effect = g_effect_list;

    while (effect != 0) {
        if ((int32_t)abs_cf94a(EF_U32(effect + 0xfu) - (uint32_t)x) < 0x400000
            && (int32_t)abs_cf94a(EF_U32(effect + 0x17u) - (uint32_t)y) < 0x400000) {
            guest_fn_9e0c4((int16_t)EF_U16(effect + 0x1bu), EF_U32(effect + 0xfu) << 8,
                           EF_U32(effect + 0x13u) << 8, EF_U32(effect + 0x17u) << 8);
        }
        effect = EF_U32(effect + 0x1du);
    }
}

/* 0x8ba30, 70 bytes. Allocate the sprite for an effect and link it at the head of the ring. */
void link_effect_8ba30(ef_addr32 effect)
{
    uint32_t base = find_entry_by_id_8fdf0((int16_t)EF_U16(effect + 0x1bu));

    EF_U16(effect + 0x1bu) = (uint16_t)call_9de08_9ddfc(base + 0x15u);
    if (EF_U16(effect + 0x21u) != 0)
        run_page_text_9e508((int16_t)EF_U16(effect + 0x1bu), (uint32_t)(int32_t)(int16_t)EF_U16(effect + 0x21u));
    EF_U32(effect + 0x1du) = g_effect_list;
    g_effect_list = effect;
}

/* 0x8bb18, 54 bytes. Draw the effects around the camera position. */
void draw_effects_at_camera_8bb18(void)
{
    uint32_t x = g_camera_ground_position[0] << 8;
    uint32_t y = (uint32_t)g_camera_height << 8;
    uint32_t z = g_camera_ground_position[1] << 8;

    scan_trigger_zones_8e664(x, y, z);
    draw_nearby_effects_8b988((int32_t)x, (int32_t)z);
}
