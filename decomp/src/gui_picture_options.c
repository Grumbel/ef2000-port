/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* Picture and palette keys of the GUI definition files. The value text of
 * the current line is at 0x4643b7. */
#define CFG_TEXT 0x004643b7u

/* 0xc8e44, 18 bytes. "Pal": palette file stem for load_dataset_files. */
void set_gui_palette_name_c8e44(void)
{
    copy_string_9d749(0x0041f5f0u, CFG_TEXT);
}

/* 0xc909c, 8 bytes. "FadeInFlic": fade the next flic in. */
void set_gui_flic_fade_in_c909c(void)
{
    EF_U8(0x0015b5f8u) = 1u;
}

/* 0xc90a4, 8 bytes. "FadeOutFlic": fade the next flic out. */
void set_gui_flic_fade_out_c90a4(void)
{
    EF_U8(0x0015b5f9u) = 1u;
}

/* 0xc90ac, 10 bytes. "FadeOut": fade the screen palette (0x4195d0)
 * out now. */
void fade_gui_screen_out_c90ac(void)
{
    fade_palette_out_de648(0x004195d0u);
}

/* 0xc90b8, 8 bytes. "FadeIn": fade the next picture in. */
void set_gui_picture_fade_in_c90b8(void)
{
    g_fade_in_pending = 1u;
}

/* 0xc90cc, 18 bytes. "Picture": splash picture stem for show_splash. */
void set_gui_picture_name_c90cc(void)
{
    copy_string_9d749(0x0041ef06u, CFG_TEXT);
}

/* 0xc8e38, 9 bytes. Forget the palette name set by the GUI definition
 * (0xc8e44). */
void clear_gui_palette_name(void)
{
    EF_U8(0x0041f5f0u) = 0;
}

/* 0xc8fdc, 9 bytes. */
void clear_byte_c8fdc(void)
{
    EF_U8(0x0041f6f2u) = 0;
}

/* 0xc90c0, 9 bytes. Forget the picture name set by the GUI definition
 * (0xc90cc). */
void clear_gui_picture_name(void)
{
    EF_U8(0x0041ef06u) = 0;
}
