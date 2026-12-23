/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Tints and brightness of the picture's palette. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1a358, 54 bytes. Enter the mode once: apply the argument to the driver and refresh its table. */
void enter_mode_1a358(uint32_t stack_arg)
{
    if (g_gamma_overridden != 0)
        return;
    /* The flag is stored before the call. */
    g_gamma_overridden = 1;
    guest_fn_d6340_x(stack_arg, stack_arg, stack_arg);
    apply_palette_d663c(0x001f74e0u);
}

/* 0x1a390, 57 bytes. Leave the mode: restore the saved driver parameters and refresh its table. */
void leave_mode_1a390(void)
{
    if (g_gamma_overridden == 0)
        return;
    guest_fn_d6340_x(EF_U32(0x00122c6cu), EF_U32(0x00122c70u), EF_U32(0x00122c74u));
    g_gamma_overridden = 0;
    apply_palette_d663c(0x001f74e0u);
}

/* 0x758c0, 186 bytes. Blend a 256-entry RGB palette towards a target colour by factor/50. */
void blend_palette_758c0(uint16_t factor, ef_addr32 source, ef_addr32 dest, uint8_t red,
                         uint8_t stack_green, uint8_t stack_blue)
{
    int32_t scale = (int16_t)factor;
    int16_t i;

    for (i = 0; i < 0x100; i++) {
        ef_addr32 in = source + (uint32_t)((int32_t)i * 3);
        ef_addr32 out = dest + (uint32_t)((int32_t)i * 3);

        EF_U8(out) = (uint8_t)(((((int32_t)(int8_t)EF_U8(in) - (int32_t)red) * scale) / 0x32 + (int32_t)red) & 0x3f);
        EF_U8(out + 1u) = (uint8_t)(((((int32_t)(int8_t)EF_U8(in + 1u) - (int32_t)stack_green) * scale) / 0x32 + (int32_t)stack_green) & 0x3f);
        EF_U8(out + 2u) = (uint8_t)(((((int32_t)(int8_t)EF_U8(in + 2u) - (int32_t)stack_blue) * scale) / 0x32 + (int32_t)stack_blue) & 0x3f);
    }
}

/* 0x7597c, 58 bytes. Forget the palette state last shown, so that the next
 * frame sets it again. */
void force_palette_update(void)
{
    g_palette_selected_bank = 0xffffffffu;
    g_palette_last_position = 0xffffffffu;
    EF_U16(0x001f88eau) = 0xffff;
    g_vision_tint_changed = 1;
    g_cloud_marker_ticks = 0;
    EF_U16(0x0012855cu) = 0;
}

/* 0x7632c, 68 bytes. Copy the 3-byte payloads of the 4-byte entries at 0x421750 until 0xff. */
void expand_table_7632c(void)
{
    int16_t i = 0;

    for (;;) {
        ef_addr32 entry = 0x00421750u + (uint32_t)(int32_t)i;
        uint32_t slot = EF_U8(entry);

        if (slot == 0xffu)
            return;
        slot *= 3u;
        EF_U8(0x001f71e0u + slot) = EF_U8(entry + 1u);
        EF_U8(0x001f71e1u + slot) = EF_U8(entry + 2u);
        EF_U8(0x001f71e2u + slot) = EF_U8(entry + 3u);
        i = (int16_t)(i + 4);
    }
}

/* 0x76948, 213 bytes. Fade the 256-entry palette towards white by the fade counter. */
void fade_palette_76948(void)
{
    int16_t fade = (int16_t)((uint16_t)g_proximity_flash_level - 10u);
    int16_t i;
    int32_t factor;

    g_proximity_flash_level = (int16_t)fade;
    if (fade < 0) {
        g_proximity_flash_level = 0;
        return;
    }
    factor = g_proximity_flash_level;
    for (i = 0; i < 0x100; i++) {
        uint32_t offset = (uint32_t)((int32_t)i * 3);
        int32_t r = (int8_t)EF_U8(offset + 0x001f74e0u);
        int32_t g;
        int32_t b;

        EF_U8(offset + 0x001f74e0u) = (uint8_t)(((0x3f - r) * factor) / 0xc8 + r);
        g = (int8_t)EF_U8(offset + 0x001f74e1u);
        EF_U8(offset + 0x001f74e1u) = (uint8_t)(((0x3f - g) * factor) / 0xc8 + g);
        b = (int8_t)EF_U8(offset + 0x001f74e2u);
        EF_U8(offset + 0x001f74e2u) = (uint8_t)(((0x3f - b) * factor) / 0xd2 + b);
    }
    g_vision_tint_changed = 1;
    g_cloud_marker_ticks = 2;
}

/* 0x768fc, 10 bytes. Set the 4000 limit word. */
void set_limit_768fc(void)
{
    EF_U16(0x00128554u) = 0x0fa0;
}
