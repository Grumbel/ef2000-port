/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* "Font" and "SpriteDef" lines of the GUI definition files. The parser has
 * stored the text in g_cfg_text and a list value in g_cfg_value. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_config.h"
#endif

enum {
    SECTION_ICON = 1,
    SECTION_SCREEN = 2,
    ICON_FONT_MASK = 0x1e,         /* bits 1..4 */
    FONT_MASK = 0x0f,
    TEXT_STYLE_SIZE = 0x800,
    TEXT_STYLE_LOADED = 0x20a,     /* a byte of glyph metrics, 0: no such font */
    MAXIMUM_SPRITES = 64,
    SPRITE_NAME_SIZE = 16,
    SOURCE_PICTURE_SIZE = 256
};


#define SPRITE_FORMAT           0x0018f160u /* "%s %d %d %d %d" */
#define TOO_MANY_SPRITES        0x0018f108u
#define BAD_SPRITE_LINE         0x0018f170u
#define SPRITE_NAME_TOO_LONG    0x0018f210u
#define SPRITE_OUTSIDE_PICTURE  0x0018f26cu

/* 0xf80cc, 207 bytes. "Font": the font of the current icon, or the one new
 * icons of the current screen get. A font that is not loaded counts as 0. */
void set_gui_font(void)
{
    uint8_t font = (uint8_t)(g_cfg_value & FONT_MASK);
    int loaded;

    if (g_gui_section != SECTION_ICON && g_gui_section != SECTION_SCREEN) {
        report_gui_stray_parameter_f60fc();
        return;
    }
    loaded = EF_U8(0x004198d0u + g_cfg_value * TEXT_STYLE_SIZE + TEXT_STYLE_LOADED) != 0;
    if (!loaded)
        font = 0;
    if (g_gui_section == SECTION_ICON) {
        EF_WINDOW(g_gui_window)->text_font = (uint8_t)
            ((EF_WINDOW(g_gui_window)->text_font & ~ICON_FONT_MASK) | (font << 1));
        return;
    }
    EF_ICON(g_gui_icon)->task_font = (uint8_t)((EF_ICON(g_gui_icon)->task_font & FONT_MASK) | (font << 4));
    g_gui_icon_defaults.task_font = (uint8_t)((g_gui_icon_defaults.task_font & FONT_MASK) |
                                     (EF_ICON(g_gui_icon)->task_font & ~FONT_MASK));
}

/* 0xca46c, 376 bytes. "SpriteDef NAME X Y WIDTH HEIGHT": a named part of the
 * 256x256 source picture. Mistakes are reported but the sprite is stored. */
void define_gui_sprite(void)
{
    char name[68];
    int32_t x, y, width, height;
    ef_gui_sprite *sprite;

    if (g_gui_sprite_count >= MAXIMUM_SPRITES)
        guest_callptr4c_x(g_gui_error_hook, TOO_MANY_SPRITES, g_cfg_file_name,
                         g_cfg_line_number, MAXIMUM_SPRITES);
    name[0] = 0;
    x = y = width = height = 0;
    if (guest_fn_df26f_x(ef_guest_address(g_cfg_text), SPRITE_FORMAT, name, &x, &y,
                         &width, &height) != 5)
        guest_callptr4c_x(g_gui_error_hook, BAD_SPRITE_LINE, g_cfg_file_name,
                         g_cfg_line_number, ef_guest_address(g_cfg_text));
    if (strlen_ds(ef_guest_address(name)) > SPRITE_NAME_SIZE)
        guest_callptr5_x(g_gui_error_hook, SPRITE_NAME_TOO_LONG, g_cfg_file_name,
                         g_cfg_line_number, ef_guest_address(name), SPRITE_NAME_SIZE);
    if (x + width > SOURCE_PICTURE_SIZE || y + height > SOURCE_PICTURE_SIZE)
        guest_callptr7_x(g_gui_error_hook, SPRITE_OUTSIDE_PICTURE, g_cfg_file_name,
                         g_cfg_line_number, ef_guest_address(g_cfg_text), 256u, 192u, 0u);
    sprite = &g_gui_sprites[g_gui_sprite_count];
    copy_string_9d749(ef_guest_address(sprite->name), ef_guest_address(name));
    sprite->x = (uint16_t)x;
    sprite->y = (uint16_t)y;
    sprite->width = (uint16_t)width;
    sprite->height = (uint16_t)height;
    g_gui_sprite_count++;
}

/* 0xf7518, 98 bytes. Merge the pending flag word into the second flag field, or clear it (mode 2 skips the refresh). */
void merge_gui_unselect_mask(void)
{
    ef_addr32 rec;

    if (g_gui_section != 2)
        guest_fn_f6124_x();
    rec = g_gui_icon;
    if (g_cfg_value != 0xffffu) {
        uint16_t flags = EF_U16(0x0046438cu);

        g_gui_icon_defaults.unselect_mask = (uint16_t)(g_gui_icon_defaults.unselect_mask | flags);
        EF_ICON(rec)->unselect_mask = (uint16_t)(EF_ICON(rec)->unselect_mask | flags);
        return;
    }
    g_gui_icon_defaults.unselect_mask = 0;
    EF_ICON(rec)->unselect_mask = 0;
}

/* 0xf75e0, 119 bytes. Merge the pending flag word into the active record, or clear it. */
void merge_gui_call_mask(void)
{
    uint8_t mode = g_gui_section;

    if (mode == 1) {
        EF_WINDOW(g_gui_window)->call_mask = (uint16_t)(EF_WINDOW(g_gui_window)->call_mask | EF_U16(0x0046438cu));
        return;
    }
    if (mode != 2)
        return;
    if (g_cfg_value != 0xffffu) {
        uint16_t flags = EF_U16(0x0046438cu);
        ef_addr32 rec = g_gui_icon;

        g_gui_icon_defaults.call_mask = (uint16_t)(g_gui_icon_defaults.call_mask | flags);
        EF_ICON(rec)->call_mask = (uint16_t)(EF_ICON(rec)->call_mask | flags);
        return;
    }
    g_gui_icon_defaults.call_mask = 0;
    EF_ICON(g_gui_icon)->call_mask = 0;
}

/* 0xf79b0, 62 bytes. OR the mask at 0x46438c into the flag words. */
void merge_gui_open_mask(void)
{
    uint16_t mask;
    ef_addr32 object;

    if (g_gui_section != 2u)
        guest_fn_f6124();
    object = g_gui_icon;
    mask = EF_U16(0x0046438cu);
    g_gui_icon_defaults.open_mask = (uint16_t)(g_gui_icon_defaults.open_mask | mask);
    EF_ICON(object)->open_mask = (uint16_t)(EF_ICON(object)->open_mask | mask);
}

/* 0xf8010, 132 bytes. Merge the two 2-bit fields of the mask at 0x46438c into the object flag bytes. */
void set_gui_sprite_position(void)
{
    uint8_t low;
    uint8_t high;
    ef_addr32 object;
    uint8_t value;

    if (g_gui_section != 2u)
        guest_fn_f6124();
    object = g_gui_icon;
    low = (uint8_t)((EF_U8(0x0046438cu) & 3u) << 4);
    EF_ICON(object)->align = (uint8_t)((EF_ICON(object)->align & 0xcfu) | low);
    high = (uint8_t)(((g_cfg_value & 0xcu) >> 2) & 3u);
    high = (uint8_t)(high << 6);
    EF_ICON(object)->align = (uint8_t)((EF_ICON(object)->align & 0x3fu) | high);
    value = (uint8_t)((g_gui_icon_defaults.align & 0xcfu) | low);
    g_gui_icon_defaults.align = (uint8_t)((value & 0x3fu) | high);
}

/* 0xca5e4, 60 bytes. Clear the flag bytes of records from the start index upward. */
void clear_gui_sprites(void)
{
    uint16_t start = EF_U16(0x000abf20u);
    int32_t offset;

    g_gui_sprite_count = start;
    if ((int32_t)start >= 0x41)
        return;
    offset = (int32_t)start * 25;
    do {
        offset += 0x19;
        EF_U8(0x00137265u + (uint32_t)offset) = 0;
    } while (offset < 0x659);
}
