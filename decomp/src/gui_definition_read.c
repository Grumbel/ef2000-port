/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_gui_report.h"
#include "ef_gui_options_096.h"

/* Notify routines of the GUI definition reader's main pass (descriptor
 * table 0x1621b4). "Window"/"Menu" open a window record (0xdc bytes),
 * "Icon" and the system keys (Title, Close, Back, ...) append icon records
 * (0xa4 bytes) to it. Parameters then go to the record named by the
 * context byte: 1 for the window, 2 for the icon. Icon parameters are also
 * kept in a defaults record that seeds the next icon of the window. */

#define GUI_CONTEXT_WINDOW 1u
#define GUI_CONTEXT_ICON 2u
#define GUI_DEFAULTS ef_guest_address(&g_gui_icon_defaults)      /* icon defaults record */
#define GUI_TEMPLATE ef_guest_address(&g_gui_icon_template)      /* next system icon */
#define GUI_OFF_SPRITE 0x0041ef98u              /* template sprite names */
#define GUI_ON_SPRITE 0x0041ef87u
#define GUI_SYSTEM_ICON_HELP 0x00137214u    /* per icon kind */


#define CFG_VALUE EF_U32(0x0046438cu)
#define CFG_TEXT 0x004643b7u
#define CFG_LINE ((uint32_t)EF_U16(0x0016007cu))
#define CFG_KEY 0x00464396u


static void copy_guest_bytes(ef_addr32 destination, ef_addr32 source, uint32_t count)
{
    while (count-- != 0u)
        EF_U8(destination++) = EF_U8(source++);
}

/* 0xf614c, 38 bytes. Report a window parameter given inside an icon. */
void report_gui_window_parameter_f614c(void)
{
    GUI_REPORT3(0x00192ca0u, g_cfg_file_name, CFG_LINE, CFG_KEY);
}

/* 0xf6174, 51 bytes. Report a window position given after "InFrontOf". */
void report_gui_late_position_f6174(void)
{
    if (g_gui_placed_in_front != 0u)
        GUI_REPORT3(0x00192cf8u, g_cfg_file_name, CFG_LINE, g_gui_window);
}

/* 0xa7754, 64 bytes. Clear the icon defaults of a new window. */
void reset_gui_icon_defaults(void)
{
    fill_bytes_b3fb0(GUI_DEFAULTS, 0u, (uint32_t)sizeof(ef_gui_icon));
    g_gui_icon_defaults.fill = (uint8_t)((g_gui_icon_defaults.fill & 0xc7u) | 0x20u);
    g_gui_icon_defaults.selected_background_colour = 0x35u;
    g_gui_icon_defaults.background_colour = 0x10u;
}

/* 0xa7794, 216 bytes. Give the defaults their own text buffer when the
 * text is editable (flag 0x10) or limited (flag 0x20). Allocation failures
 * report the routine record (21 bytes each at 0x41e960) being defined. */
void prepare_gui_icon_defaults_a7794(void)
{
    uint8_t flags;

    g_gui_icon_defaults.next = 0u;
    fill_bytes_b3fb0(ef_guest_address(g_gui_icon_defaults.name), 0u, 0x11u);
    flags = g_gui_icon_defaults.flags;
    if ((flags & 0x10u) != 0u) {
        g_gui_icon_defaults.text = alloc_zeroed_ab840((uint32_t)g_gui_icon_defaults.text_length + 1u);
        if (g_gui_icon_defaults.text == 0u)
            GUI_REPORT1(0x0018d420u,
                        0x0041e960u + ((uint32_t)g_registered_callback_count - 1u) * 21u);
        EF_U8(g_gui_icon_defaults.text) = 0u;
    } else if ((flags & 0x20u) != 0u) {
        g_gui_icon_defaults.text = alloc_zeroed_ab840((uint32_t)g_gui_icon_defaults.text_length + 1u);
        if (g_gui_icon_defaults.text == 0u)
            GUI_REPORT1(0x0018d470u,
                        0x0041e960u + ((uint32_t)g_registered_callback_count - 1u) * 21u);
    } else {
        g_gui_icon_defaults.text = 0u;
    }
    g_gui_icon_defaults.help = 0u;
}

/* 0xa786c, 30 bytes. Seed an icon record from the defaults. */
void copy_gui_icon_defaults_a786c(ef_addr32 icon)
{
    prepare_gui_icon_defaults_a7794();
    copy_blocks_e9a24((uint32_t)sizeof(ef_gui_icon), GUI_DEFAULTS, icon);
}

/* 0xa6ab4, 80 bytes. Clear the system icon template. */
void reset_gui_icon_template(void)
{
    fill_bytes_b3fb0(GUI_TEMPLATE, 0u, (uint32_t)sizeof(ef_gui_icon));
    g_gui_icon_template.selected_background_colour = 0x35u;
    g_gui_icon_template.fill = (uint8_t)((g_gui_icon_template.fill & 0xc7u) | 0x20u);
    EF_U8(GUI_OFF_SPRITE) = 0u;
    EF_U8(GUI_ON_SPRITE) = 0u;
    g_gui_icon_template.background_colour = 0x10u;
}

/* 0xa6b04, 33 bytes. Resolve the template's sprite names for an icon. */
void resolve_gui_icon_sprites_a6b04(ef_addr32 icon)
{
    EF_ICON(icon)->off_sprite = (uint16_t)find_name_index_ca780(GUI_OFF_SPRITE);
    EF_ICON(icon)->on_sprite = (uint16_t)find_name_index_ca780(GUI_ON_SPRITE);
}

/* 0xa6b28, 246 bytes. Append a copy of the template to a window's icon
 * list (next pointer at +0x21) and lay the window out again. */
ef_addr32 append_gui_icon_a6b28(ef_addr32 window)
{
    ef_addr32 last = EF_WINDOW(window)->icons;
    uint16_t entries = (uint16_t)(g_gui_entries_defined + 1u);
    ef_addr32 icon;

    g_gui_entries_defined = entries;
    g_gui_icon_number = (uint16_t)(g_gui_icon_number + 1u);
    if (entries > g_gui_entries_counted)
        GUI_REPORT2(0x0018d170u, (uint32_t)entries, (uint32_t)g_gui_entries_counted);
    icon = alloc_zeroed_ab840((uint32_t)sizeof(ef_gui_icon));
    g_gui_icon = icon;
    if (icon == 0u)
        GUI_REPORT0(0x0018d1b8u);
    if (last == 0u) {
        EF_WINDOW(window)->icons = icon;
    } else {
        while (EF_ICON(last)->next != 0u)
            last = EF_ICON(last)->next;
        EF_ICON(last)->next = icon;
    }
    clamp_icon_to_window(window, icon);
    copy_blocks_e9a24((uint32_t)sizeof(ef_gui_icon), GUI_TEMPLATE, icon);
    EF_ICON(icon)->number = g_gui_icon_number;
    EF_ICON(icon)->next = 0u;
    EF_ICON(icon)->window = g_gui_window;
    EF_ICON(icon)->window_number = EF_WINDOW(g_gui_window)->number;
    resolve_gui_icon_sprites_a6b04(icon);
    if (EF_ICON_KIND(icon) != 0u) {
        lay_out_window_components(window);
        place_system_icons(window);
        EF_WINDOW(window)->state |= EF_WINDOW_HAS_PARTS;
    } else {
        EF_WINDOW(window)->state |= EF_WINDOW_HAS_ICONS;
    }
    return icon;
}

/* 0xa61ec, 434 bytes. "Window": start a window record. */
void define_gui_window_a61ec(void)
{
    uint16_t index;
    ef_addr32 window;

    for (index = 1u; index <= g_gui_windows_defined; ++index) {
        ef_addr32 other = g_gui_windows[index];

        if (other != 0u && ascii_stricmp_9d524(CFG_TEXT, other) == 0)
            GUI_REPORT3(0x0018d094u, g_cfg_file_name, CFG_LINE, CFG_TEXT);
    }
    g_gui_section = GUI_CONTEXT_WINDOW;
    g_gui_icon_number = 0u;
    g_gui_windows_defined = (uint16_t)(g_gui_windows_defined + 1u);
    reset_gui_icon_defaults();
    if (g_gui_windows_defined > g_gui_windows_counted)
        GUI_REPORT0(0x0018d0dcu);
    g_gui_window = alloc_zeroed_ab840((uint32_t)sizeof(ef_gui_window));
    if (g_gui_window == 0u)
        GUI_REPORT0(0x0018d114u);
    window = g_gui_window;
    g_gui_windows[g_gui_windows_defined] = window;
    EF_WINDOW(window)->state |= EF_WINDOW_DEFINED;
    copy_string_9d749(window, CFG_TEXT);

    window = g_gui_window;
    EF_WINDOW(window)->scroll_step_x = 4u;
    EF_WINDOW(window)->scroll_step_y = 4u;
    EF_WINDOW(window)->background_colour = 0x0cu;
    EF_WINDOW(window)->text_margin_right = 4u;
    EF_WINDOW(window)->text_margin_left = 4u;
    EF_WINDOW(window)->text_margin_top = 8u;
    EF_WINDOW(window)->text_indent = 0x80u;
    EF_WINDOW(window)->text_first_tab = 0x78u;
    EF_WINDOW(window)->number = (uint8_t)g_gui_windows_defined;
    EF_WINDOW(window)->scale = 1.0;
    g_gui_placed_in_front = 0u;
    EF_WINDOW(window)->fill = (uint8_t)((EF_WINDOW(window)->fill & 0xf8u) | 3u);
    EF_WINDOW(window)->background_bitmap = g_selected_title_bitmap;
    EF_WINDOW(window)->background_width = (uint16_t)g_selected_title_width;
    EF_WINDOW(window)->background_height = (uint16_t)g_selected_title_height;
    EF_WINDOW(window)->background_stride = (uint16_t)g_selected_title_width;
}

/* 0xa63a0, 18 bytes. "Menu": a window flagged as a menu. */
void define_gui_menu_a63a0(void)
{
    define_gui_window_a61ec();
    EF_WINDOW(g_gui_window)->is_menu = 1u;
}

/* 0xa7604, 335 bytes. "Icon": start an icon of the current window. */
void define_gui_icon_a7604(void)
{
    ef_addr32 icon;

    if (g_gui_window == 0u)
        GUI_REPORT3(0x0018d2d0u, g_cfg_file_name, CFG_LINE, CFG_TEXT);
    if (g_cfg_text_length > 0x10u)
        GUI_REPORT4(0x0018d32cu, g_cfg_file_name, CFG_LINE, CFG_TEXT, 0x10u);
    if (g_cfg_text_length == 0u)
        GUI_REPORT2(0x0018d388u, g_cfg_file_name, CFG_LINE);
    for (icon = EF_WINDOW(g_gui_window)->icons; icon != 0u; icon = EF_ICON(icon)->next) {
        if (ascii_stricmp_9d524(EF_ICON_NAME(icon), CFG_TEXT) == 0)
            GUI_REPORT4(0x0018d3ccu, g_cfg_file_name, CFG_LINE, CFG_TEXT, g_gui_window);
    }
    g_gui_section = GUI_CONTEXT_ICON;
    reset_gui_icon_template();
    copy_gui_icon_defaults_a786c(GUI_TEMPLATE);
    g_gui_icon_template.kind &= 0xe0u;
    copy_string_9d749(ef_guest_address(g_gui_icon_template.name), CFG_TEXT);
    g_gui_icon_template.background_bitmap = g_selected_title_bitmap;
    g_gui_icon_template.background_width = (uint16_t)g_selected_title_width;
    g_gui_icon_template.background_height = (uint16_t)g_selected_title_height;
    g_gui_icon_template.background_stride = (uint16_t)g_selected_title_width;
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf61a8, 72 bytes. "xpos". */
void set_gui_xpos_f61a8(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_late_position_f6174();
        EF_WINDOW(g_gui_window)->x = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        g_gui_icon_defaults.x = (uint16_t)g_cfg_value;
        EF_ICON(g_gui_icon)->x = (uint16_t)g_cfg_value;
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* 0xf61f0, 73 bytes. "ypos". */
void set_gui_ypos_f61f0(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_late_position_f6174();
        EF_WINDOW(g_gui_window)->y = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        g_gui_icon_defaults.y = (uint16_t)g_cfg_value;
        EF_ICON(g_gui_icon)->y = (uint16_t)g_cfg_value;
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* Window sizes are kept within 1 .. screen size - 1. */
static void clamp_gui_window_size(int32_t limit)
{
    if ((int32_t)g_cfg_value < 0)
        g_cfg_value = 1u;
    if ((int32_t)g_cfg_value >= limit)
        g_cfg_value = (uint32_t)(limit - 1);
}

/* 0xf623c, 139 bytes. "xsize". */
void set_gui_xsize_f623c(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        clamp_gui_window_size((int32_t)g_video_width);
        EF_WINDOW(g_gui_window)->width = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        if ((int32_t)g_cfg_value < 0)
            g_cfg_value = 0u;
        g_gui_icon_defaults.width = (uint16_t)g_cfg_value;
        EF_ICON(g_gui_icon)->width = (uint16_t)g_cfg_value;
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* 0xf6324, 139 bytes. "ysize". */
void set_gui_ysize_f6324(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        clamp_gui_window_size((int32_t)g_video_height);
        EF_WINDOW(g_gui_window)->height = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        if ((int32_t)g_cfg_value < 0)
            g_cfg_value = 0u;
        g_gui_icon_defaults.height = (uint16_t)g_cfg_value;
        EF_ICON(g_gui_icon)->height = (uint16_t)g_cfg_value;
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* Work areas are kept within 1 .. 0xffff. */
static void clamp_gui_work_size(void)
{
    if ((int32_t)g_cfg_value < 0)
        g_cfg_value = 1u;
    if ((int32_t)g_cfg_value >= 0xffff)
        g_cfg_value = 0xffffu;
}

/* 0xf62c8, 91 bytes. "WorkXsize": window only. */
void set_gui_work_xsize_f62c8(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        clamp_gui_work_size();
        EF_WINDOW(g_gui_window)->work_width = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        report_gui_window_parameter_f614c();
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* 0xf63b0, 91 bytes. "WorkYsize": window only. */
void set_gui_work_ysize_f63b0(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        clamp_gui_work_size();
        EF_WINDOW(g_gui_window)->work_height = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        report_gui_window_parameter_f614c();
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* Icon +0x1e bits 0-2 select the background (1 none, 2 own colour,
 * 4 shaded); the defaults keep the same bits and colour. */
static void copy_gui_background_default(void)
{
    ef_addr32 icon = g_gui_icon;

    g_gui_icon_defaults.fill = (uint8_t)((g_gui_icon_defaults.fill & 0xf8u) |
                                   (EF_ICON(icon)->fill & 0x07u));
    g_gui_icon_defaults.background_colour = EF_ICON(icon)->background_colour;
}

static void set_gui_background_mode(ef_addr32 icon, uint8_t colour, uint8_t mode)
{
    EF_ICON(icon)->background_colour = colour;
    EF_ICON(icon)->fill = (uint8_t)((EF_ICON(icon)->fill & 0xf8u) | mode);
}

/* 0xf640c, 301 bytes. "Bkd"/"BackgroundColour". Colours 2 and 15 are used
 * as they are; other non-zero colours select the shaded fill with colour
 * 0x35 above 13, else 0x10. */
void set_gui_background_f640c(void)
{
    uint8_t colour = (uint8_t)g_cfg_value;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW: {
        ef_addr32 window = g_gui_window;

        if (g_cfg_value != 0u) {
            EF_WINDOW(window)->background_colour = colour;
            EF_WINDOW(window)->fill |= 0x01u;
        } else {
            EF_WINDOW(window)->background_colour = 0u;
            EF_WINDOW(window)->fill &= 0xfeu;
        }
        break;
    }
    case GUI_CONTEXT_ICON:
        if (colour == 0u)
            set_gui_background_mode(g_gui_icon, 0u, 1u);
        else if (colour == 2u || colour == 0x0fu)
            set_gui_background_mode(g_gui_icon, colour, 2u);
        else if (colour > 0x0du)
            set_gui_background_mode(g_gui_icon, 0x35u, 4u);
        else
            set_gui_background_mode(g_gui_icon, 0x10u, 4u);
        copy_gui_background_default();
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

static void set_gui_selected_mode(ef_addr32 icon, uint8_t colour, uint8_t mode)
{
    EF_ICON(icon)->selected_background_colour = colour;
    EF_ICON(icon)->fill = (uint8_t)((EF_ICON(icon)->fill & 0xc7u) | mode);
}

/* 0xf653c, 225 bytes. "Bkds": background when selected (+0x1e bits 3-5);
 * colour 0 clears the normal background instead. */
void set_gui_selected_background_f653c(void)
{
    uint8_t colour;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_icon_parameter();
        break;
    case GUI_CONTEXT_ICON:
        colour = (uint8_t)g_cfg_value;
        if (colour == 0u)
            set_gui_background_mode(g_gui_icon, 0u, 1u);
        else if (colour == 2u)
            set_gui_selected_mode(g_gui_icon, colour, 0x10u);
        else if (colour > 0x0du)
            set_gui_selected_mode(g_gui_icon, 0x35u, 0x20u);
        else
            set_gui_selected_mode(g_gui_icon, 0x10u, 0x20u);
        copy_gui_background_default();
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* Icon +0x85 bits 5-6: a box is drawn normally (bit 5) or when selected
 * (bit 6); +0x86 low nibble is the line width, 2 once a box is set. */
static void update_gui_box_flags(ef_addr32 icon)
{
    uint8_t mode = (uint8_t)((EF_ICON(icon)->selected_box_colour != 0u ? 2u : 0u) |
                             (EF_ICON(icon)->box_colour != 0u ? 1u : 0u));

    EF_ICON(icon)->box = (uint8_t)((EF_ICON(icon)->box & 0x9fu) | (mode << 5));
    g_gui_icon_defaults.box = (uint8_t)((g_gui_icon_defaults.box & 0x9fu) |
                                   (EF_ICON(icon)->box & 0x60u));
}

static void default_gui_line_width(ef_addr32 icon)
{
    EF_ICON(icon)->line_style = (uint8_t)((EF_ICON(icon)->line_style & 0xf0u) | 2u);
    g_gui_icon_defaults.line_style = (uint8_t)((g_gui_icon_defaults.line_style & 0xf0u) | 2u);
}

/* 0xf6620, 246 bytes. "Box": box colour; colour 0 clears the width. */
void set_gui_box_f6620(void)
{
    uint8_t colour = (uint8_t)g_cfg_value;
    ef_addr32 icon;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_icon_parameter();
        break;
    case GUI_CONTEXT_ICON:
        icon = g_gui_icon;
        EF_ICON(icon)->box_colour = colour;
        update_gui_box_flags(icon);
        g_gui_icon_defaults.box_colour = colour;
        if (colour == 0u) {
            g_gui_icon_defaults.line_style &= 0xf0u;
            EF_ICON(icon)->line_style &= 0xf0u;
        } else if ((EF_ICON(icon)->line_style & 0x0fu) == 0u) {
            default_gui_line_width(icon);
        }
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* 0xf6718, 236 bytes. "Boxs": box colour when selected. */
void set_gui_selected_box_f6718(void)
{
    ef_addr32 icon;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_icon_parameter();
        break;
    case GUI_CONTEXT_ICON:
        icon = g_gui_icon;
        EF_ICON(icon)->selected_box_colour = (uint8_t)g_cfg_value;
        update_gui_box_flags(icon);
        g_gui_icon_defaults.selected_box_colour = (uint8_t)g_cfg_value;
        if ((EF_ICON(icon)->line_style & 0x0fu) == 0u)
            default_gui_line_width(icon);
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* 0xf6804, 100 bytes. "Line": box line width. */
void set_gui_line_width_f6804(void)
{
    uint8_t width;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_icon_parameter();
        break;
    case GUI_CONTEXT_ICON:
        width = (uint8_t)(g_cfg_value & 0x0fu);
        EF_ICON(g_gui_icon)->line_style = (uint8_t)((EF_ICON(g_gui_icon)->line_style & 0xf0u) | width);
        g_gui_icon_defaults.line_style = (uint8_t)((g_gui_icon_defaults.line_style & 0xf0u) | width);
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

/* 0xf6868, 121 bytes. "Text": icon text, at most 0x80 characters, with
 * default text colours 0xe and 0x10. */
void set_gui_text_f6868(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    if (g_cfg_text_length > 0x80u)
        GUI_REPORT3(0x00192d70u, g_cfg_file_name, CFG_LINE, 0x80u);
    store_icon_text(g_gui_icon, CFG_TEXT);
    if (EF_ICON(g_gui_icon)->text_colour == 0u)
        EF_ICON(g_gui_icon)->text_colour = 0x0eu;
    if (EF_ICON(g_gui_icon)->selected_text_colour == 0u)
        EF_ICON(g_gui_icon)->selected_text_colour = 0x10u;
}

/* 0xf68e4, 32 bytes. "OffSprite". */
void set_gui_off_sprite_f68e4(void)
{
    uint16_t sprite = (uint16_t)find_name_index_ca780(CFG_TEXT);

    EF_ICON(g_gui_icon)->off_sprite = sprite;
    g_gui_icon_defaults.off_sprite = sprite;
}

/* 0xf6904, 32 bytes. "OnSprite". */
void set_gui_on_sprite_f6904(void)
{
    uint16_t sprite = (uint16_t)find_name_index_ca780(CFG_TEXT);

    EF_ICON(g_gui_icon)->on_sprite = sprite;
    g_gui_icon_defaults.on_sprite = sprite;
}

/* 0xf6dbc, 19 bytes. Size of a system icon. */
void size_gui_system_icon_f6dbc(ef_addr32 icon)
{
    EF_ICON(icon)->width = 0x0fu;
    EF_ICON(icon)->height = 0x0fu;
    EF_ICON(icon)->call_mask = EF_GUI_CLICK;
}

/* 0xf6dd0, 97 bytes. Size and colours of a system icon. */
void style_gui_system_icon_f6dd0(ef_addr32 icon)
{
    EF_ICON(icon)->width = 0x0fu;
    EF_ICON(icon)->height = 0x0fu;
    EF_ICON(icon)->call_mask = EF_GUI_CLICK;
    EF_ICON(icon)->box &= 0x9fu;
    EF_ICON(icon)->select_mask = EF_GUI_CLICK;
    EF_ICON(icon)->unselect_mask = EF_GUI_LEAVING | EF_GUI_RELEASE;
    EF_ICON(icon)->line_style = (uint8_t)((EF_ICON(icon)->line_style & 0xf0u) | 1u);
    EF_ICON(icon)->box_colour = 0x0bu;
    EF_ICON(icon)->selected_box_colour = 0x0fu;
    EF_ICON(icon)->fill = (uint8_t)((EF_ICON(icon)->fill & 0xc0u) | 9u);
}

/* Start a system icon of the given kind (+0x8c bits 0-4) in the
 * template. */
static void start_gui_system_icon(uint8_t kind)
{
    reset_gui_icon_template();
    g_gui_icon_template.kind = (uint8_t)((g_gui_icon_template.kind & 0xe0u) | kind);
    style_gui_system_icon_f6dd0(GUI_TEMPLATE);
}

/* Finish a system icon: its draw routine, name and sprite names. */
static void name_gui_system_icon(ef_addr32 name, uint32_t name_size,
                                 ef_addr32 off_sprite, uint32_t off_size,
                                 ef_addr32 on_sprite, uint32_t on_size)
{
    g_gui_icon_template.help =
        EF_U32(GUI_SYSTEM_ICON_HELP + (uint32_t)(g_gui_icon_template.kind & 0x1fu) * 4u);
    copy_guest_bytes(ef_guest_address(g_gui_icon_template.name), name, name_size);
    if (off_size != 0u)
        copy_guest_bytes(GUI_OFF_SPRITE, off_sprite, off_size);
    if (on_size != 0u)
        copy_guest_bytes(GUI_ON_SPRITE, on_sprite, on_size);
}

/* 0xf6924, 462 bytes. "Title": a title bar icon spanning the window. */
void define_gui_title_f6924(void)
{
    ef_addr32 title;
    uint16_t width;

    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    copy_string_9d749(ef_guest_address(EF_WINDOW(g_gui_window)->title), CFG_TEXT);
    EF_WINDOW(g_gui_window)->parts |= EF_WINDOW_TITLE;
    reset_gui_icon_template();
    g_gui_icon_template.select_mask = EF_GUI_CLICK | EF_GUI_RIGHT_CLICK;
    g_gui_icon_template.unselect_mask = EF_GUI_LEAVING | EF_GUI_RELEASE | EF_GUI_RIGHT_RELEASE;
    g_gui_icon_template.kind = (uint8_t)((g_gui_icon_template.kind & 0xe0u) | 9u);
    g_gui_icon_template.height = 0x12u;
    g_gui_icon_template.fill &= 0xc7u;
    g_gui_icon_template.routine = 0x000e1d14u;
    g_gui_icon_template.call_mask = EF_GUI_CLICK | EF_GUI_DRAG | EF_GUI_RIGHT_CLICK;
    copy_guest_bytes(ef_guest_address(g_gui_icon_template.name), 0x00192970u, 6u);
    g_gui_icon_template.task_font = (uint8_t)((g_gui_icon_template.task_font & 0x0fu) |
                                   (((EF_WINDOW(g_gui_window)->text_font >> 1) & 0x0fu) << 4));
    g_gui_icon_template.align = (uint8_t)((g_gui_icon_template.align | 1u) & 0xf1u);
    g_gui_icon_template.background_bitmap = g_unselected_title_bitmap;
    g_gui_icon_template.background_width = (uint16_t)g_unselected_title_width;
    g_gui_icon_template.background_height = (uint16_t)g_unselected_title_height;
    g_gui_icon_template.background_stride = (uint16_t)g_unselected_title_width;
    title = append_gui_icon_a6b28(g_gui_window);
    store_icon_text(title, ef_guest_address(EF_WINDOW(g_gui_window)->title));
    measure_icon_text(title);

    width = (uint16_t)EF_WINDOW(g_gui_window)->width;
    if ((EF_WINDOW(g_gui_window)->parts & EF_WINDOW_CLOSE) != 0u)
        width = (uint16_t)(width - 0x44u);   /* room for the close icon */
    EF_ICON(title)->width = width;
    if (EF_ICON(title)->width < 0x50u)
        EF_ICON(title)->width = 0x50u;
    align_icon_text(title, 0u);
    if ((uint32_t)EF_ICON(title)->text_width + 6u < (uint32_t)EF_ICON(title)->width)
        EF_ICON(title)->text_x = 6u;
    else if (EF_ICON(title)->text_width >= EF_ICON(title)->width)
        EF_ICON(title)->text_x = 0u;
    else
        EF_ICON(title)->text_x = (uint16_t)(EF_ICON(title)->width - EF_ICON(title)->text_width);
    EF_WINDOW(g_gui_window)->title_width = (uint16_t)EF_WINDOW(g_gui_window)->width;
}

/* 0xf6af4, 214 bytes. "Close": close icon; shortens the title bar. */
void define_gui_close_f6af4(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    if ((EF_WINDOW(g_gui_window)->parts & EF_WINDOW_TITLE) != 0u) {
        ef_addr32 title = find_gui_icon(g_gui_window, 0x00192970u);

        EF_ICON(title)->width = (uint16_t)((uint16_t)EF_WINDOW(g_gui_window)->width - 0x12u);
    }
    start_gui_system_icon(1u);
    g_gui_icon_template.call_mask = EF_GUI_RELEASE;
    EF_WINDOW(g_gui_window)->parts |= EF_WINDOW_CLOSE;
    g_gui_icon_template.routine = 0x000f1840u;
    name_gui_system_icon(0x00192978u, 6u, 0x00192978u, 6u, 0x00192db8u, 8u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6bcc, 155 bytes. "Back": send-to-back icon. */
void define_gui_back_f6bcc(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    start_gui_system_icon(2u);
    EF_WINDOW(g_gui_window)->parts |= EF_WINDOW_BACK;
    g_gui_icon_template.routine = 0x000a4b4cu;
    name_gui_system_icon(0x00192980u, 5u, 0x00192980u, 5u, 0x00192dc0u, 7u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6c68, 170 bytes. "Fullsize": maximise icon. */
void define_gui_fullsize_f6c68(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    start_gui_system_icon(3u);
    g_gui_icon_template.call_mask = EF_GUI_RELEASE;
    EF_WINDOW(g_gui_window)->parts |= EF_WINDOW_FULLSIZE;
    g_gui_icon_template.routine = 0x000a534cu;
    name_gui_system_icon(0x00192988u, 9u, 0x00192dc8u, 9u, 0x00192dd4u, 11u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6d14, 167 bytes. "Resize": resize corner icon. */
void define_gui_resize_f6d14(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    start_gui_system_icon(4u);
    EF_WINDOW(g_gui_window)->state |= EF_WINDOW_RESIZE;
    g_gui_icon_template.routine = 0x000f12f0u;
    g_gui_icon_template.call_mask = EF_GUI_DRAG | EF_GUI_DRAG_ON;
    name_gui_system_icon(0x00192994u, 7u, 0x001927a0u, 7u, 0x00192de0u, 9u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* Scroll-bar parts without sprites: kind in +0x8c bits 0-4 and the bits
 * of KEEP; its draw routine is selected by the kind bits in MASK. */
static void start_gui_scroll_part(uint8_t set, uint8_t keep, ef_addr32 routine)
{
    uint8_t kind;

    reset_gui_icon_template();
    size_gui_system_icon_f6dbc(GUI_TEMPLATE);
    kind = (uint8_t)(g_gui_icon_template.kind | set);
    g_gui_icon_template.kind = kind;
    g_gui_icon_template.routine = routine;
    g_gui_icon_template.kind = (uint8_t)(kind & keep);
    g_gui_icon_template.help =
        EF_U32(GUI_SYSTEM_ICON_HELP + (uint32_t)(kind & set) * 4u);
}

/* Final scroll-bar part: the slider, drawn with colour 0x35/0x3f. */
static void append_gui_scroll_slider(uint8_t set, uint8_t keep, ef_addr32 routine,
                                     ef_addr32 name)
{
    uint8_t kind;

    reset_gui_icon_template();
    size_gui_system_icon_f6dbc(GUI_TEMPLATE);
    g_gui_icon_template.call_mask = EF_GUI_ENTERING | EF_GUI_LEAVING | EF_GUI_DRAG | EF_GUI_DRAG_ON;
    g_gui_icon_template.routine = routine;
    kind = (uint8_t)(g_gui_icon_template.kind | set);
    g_gui_icon_template.kind = kind;
    g_gui_icon_template.fill = (uint8_t)((g_gui_icon_template.fill & 0xc0u) | 0x1bu);
    g_gui_icon_template.selected_background_colour = 0x3fu;
    g_gui_icon_template.background_colour = 0x35u;
    copy_guest_bytes(ef_guest_address(g_gui_icon_template.name), name, 8u);
    g_gui_icon_template.kind &= keep;
    g_gui_icon_template.help =
        EF_U32(GUI_SYSTEM_ICON_HELP + (uint32_t)(kind & set) * 4u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6e34, 623 bytes. "Yscroll": up and down arrows, bar and slider. */
void define_gui_yscroll_f6e34(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_WINDOW(g_gui_window)->parts |= EF_WINDOW_YSCROLL;

    start_gui_system_icon(5u);
    g_gui_icon_template.routine = 0x000f1520u;
    g_gui_icon_template.call_mask |= EF_GUI_REPEAT;
    name_gui_system_icon(0x00192decu, 3u, 0x0019273cu, 3u, 0x00192df0u, 5u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_system_icon(6u);
    g_gui_icon_template.call_mask |= EF_GUI_REPEAT;
    g_gui_icon_template.routine = 0x000f1570u;
    name_gui_system_icon(0x00192df8u, 5u, 0x00192704u, 5u, 0x00192e00u, 7u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_scroll_part(0x0du, 0xedu, 0x000f1548u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_scroll_part(0x0fu, 0xefu, 0x000f15f4u);
    (void)append_gui_icon_a6b28(g_gui_window);

    append_gui_scroll_slider(0x0eu, 0xeeu, 0x000f1728u, 0x00192e08u);
}

/* 0xf70a4, 623 bytes. "Xscroll": left and right arrows, bar and slider. */
void define_gui_xscroll_f70a4(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_WINDOW(g_gui_window)->parts |= EF_WINDOW_XSCROLL;

    start_gui_system_icon(7u);
    g_gui_icon_template.routine = 0x000f13c8u;
    g_gui_icon_template.call_mask |= EF_GUI_REPEAT;
    name_gui_system_icon(0x0019286cu, 5u, 0x0019271cu, 5u, 0x00192e10u, 7u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_system_icon(8u);
    g_gui_icon_template.routine = 0x000f1418u;
    g_gui_icon_template.call_mask |= EF_GUI_REPEAT;
    name_gui_system_icon(0x00192874u, 6u, 0x00192734u, 6u, 0x00192e18u, 8u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_scroll_part(0x0au, 0xeau, 0x000f13f0u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_scroll_part(0x0cu, 0xecu, 0x000f149cu);
    (void)append_gui_icon_a6b28(g_gui_window);

    append_gui_scroll_slider(0x0bu, 0xebu, 0x000f1678u, 0x00192e20u);
}

/* Window flag keys: each sets bits of the current window. */
static void set_gui_window_flag(uint32_t offset, uint8_t bits)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_U8(g_gui_window + offset) |= bits;
}

/* 0xf7314, 27 bytes. "Offscreen". */
void set_gui_offscreen_f7314(void) { set_gui_window_flag(offsetof(ef_gui_window, parts), EF_WINDOW_OFFSCREEN); }

/* 0xf7330, 27 bytes. "NoOverlap". */
void set_gui_no_overlap_f7330(void) { set_gui_window_flag(offsetof(ef_gui_window, state), EF_WINDOW_NO_OVERLAP); }

/* 0xf734c, 27 bytes. "Moveable". */
void set_gui_moveable_f734c(void) { set_gui_window_flag(offsetof(ef_gui_window, parts), EF_WINDOW_MOVEABLE); }

/* 0xf7368, 27 bytes. "Open": open at startup. */
void set_gui_open_f7368(void) { set_gui_window_flag(offsetof(ef_gui_window, state), EF_WINDOW_OPEN); }

/* 0xf7384, 27 bytes. "Is3d". */
void set_gui_3d_f7384(void) { set_gui_window_flag(offsetof(ef_gui_window, style), EF_WINDOW_3D); }

/* 0xf73a0, 30 bytes. "NoJump": +0xc4 bits 1-2 are the stacking mode. */
void set_gui_no_jump_f73a0(void) { set_gui_window_flag(offsetof(ef_gui_window, fill), EF_WINDOW_STACKING); }

/* 0xf73c0, 45 bytes. "JumpToFront". */
void set_gui_jump_to_front_f73c0(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_WINDOW(g_gui_window)->fill = (uint8_t)((EF_WINDOW(g_gui_window)->fill & 0xf9u) | 0x02u);
}

/* 0xf73f0, 51 bytes. "Style": +0x3c bits 1-2. */
void set_gui_style_f73f0(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_WINDOW(g_gui_window)->style = (uint8_t)((EF_WINDOW(g_gui_window)->style & 0xf9u) |
                                          ((g_cfg_value & 3u) << 1));
}

/* 0xf7424, 141 bytes. "InFrontOf": place the window relative to an
 * earlier one, whose position offsets are kept at +0x3d/+0x3f. */
void place_gui_in_front_f7424(void)
{
    ef_addr32 parent;
    ef_addr32 window;

    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    parent = lookup_gui_window(CFG_TEXT);
    if (parent == 0u)
        GUI_REPORT3(0x00192e28u, g_cfg_file_name, CFG_LINE, CFG_TEXT);
    window = g_gui_window;
    EF_WINDOW(window)->parent = EF_WINDOW(parent)->number;
    EF_WINDOW(window)->parent_dx = (uint16_t)EF_WINDOW(window)->x;
    EF_WINDOW(window)->parent_dy = (uint16_t)EF_WINDOW(window)->y;
    EF_WINDOW(window)->x = (uint16_t)((uint16_t)EF_WINDOW(parent)->x + EF_WINDOW(window)->parent_dx);
    EF_WINDOW(window)->y = (uint16_t)((uint16_t)EF_WINDOW(parent)->y + EF_WINDOW(window)->parent_dy);
    EF_WINDOW(parent)->state |= EF_WINDOW_HAS_CHILDREN;
    g_gui_placed_in_front = 1u;
}

/* Icon event masks: the value is ORed into the icon and its defaults;
 * 0xffff clears both. */
static void merge_gui_icon_mask(uint32_t offset, ef_addr32 default_mask)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    if (g_cfg_value == 0xffffu) {
        EF_U16(default_mask) = 0u;
        EF_U16(g_gui_icon + offset) = 0u;
    } else {
        EF_U16(default_mask) = (uint16_t)(EF_U16(default_mask) | (uint16_t)g_cfg_value);
        EF_U16(g_gui_icon + offset) =
            (uint16_t)(EF_U16(g_gui_icon + offset) | (uint16_t)g_cfg_value);
    }
}

/* 0xf74b4, 98 bytes. "Select". */
void merge_gui_select_mask_f74b4(void) { merge_gui_icon_mask(offsetof(ef_gui_icon, select_mask), ef_guest_address(&g_gui_icon_defaults.select_mask)); }

/* 0xf757c, 98 bytes. "Toggle". */
void merge_gui_toggle_mask_f757c(void) { merge_gui_icon_mask(offsetof(ef_gui_icon, toggle_mask), ef_guest_address(&g_gui_icon_defaults.toggle_mask)); }

/* 0xf79f0, 62 bytes. "CloseMask". */
void merge_gui_close_mask_f79f0(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    g_gui_icon_defaults.close_mask = (uint16_t)(g_gui_icon_defaults.close_mask | (uint16_t)g_cfg_value);
    EF_ICON(g_gui_icon)->close_mask = (uint16_t)(EF_ICON(g_gui_icon)->close_mask | (uint16_t)g_cfg_value);
}

/* 0xf7658, 58 bytes. "Routine": window or icon routine (0x464388). */
void set_gui_routine_f7658(void)
{
    uint32_t routine = g_cfg_routine;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        EF_WINDOW(g_gui_window)->routine = routine;
        break;
    case GUI_CONTEXT_ICON:
        g_gui_icon_defaults.routine = routine;
        EF_ICON(g_gui_icon)->routine = routine;
        break;
    default:
        break;
    }
}

/* 0xf7694, 28 bytes. "Routineoff": later icons get no routine. */
void clear_gui_routine_f7694(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    g_gui_icon_defaults.routine = 0u;
}

static void set_gui_window_routine(uint32_t offset)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_U32(g_gui_window + offset) = g_cfg_routine;
}

/* 0xf76b0, 0xf76d8, 0xf7700, 0xf7728, 37 bytes each. "Redraw", "Update",
 * "OnOpen", "OnClose" window routines. */
void set_gui_redraw_routine_f76b0(void) { set_gui_window_routine(offsetof(ef_gui_window, redraw_routine)); }
void set_gui_update_routine_f76d8(void) { set_gui_window_routine(offsetof(ef_gui_window, update_routine)); }
void set_gui_open_routine_f7700(void) { set_gui_window_routine(offsetof(ef_gui_window, open_routine)); }
void set_gui_close_routine_f7728(void) { set_gui_window_routine(offsetof(ef_gui_window, close_routine)); }

/* 0xa4600, 64 bytes. Number (1-based) of a counted window name, or 0. */
uint32_t find_counted_window_number(ef_addr32 name)
{
    ef_addr32 slot = 0x0041efa9u;
    int32_t number;

    for (number = 1; number <= (int32_t)g_gui_windows_counted; ++number) {
        slot += 17u;
        if (guest_strcmp(slot, name) == 0)
            return (uint32_t)number;
    }
    return 0u;
}

#define GUI_IS_SPACE(c) ((EF_U8(0x00195af0u + (uint8_t)((c) + 1u)) & 2u) != 0u)

/* Collect window names separated by spaces into up to five word slots of
 * the icon at OFFSET; a full list or an unknown name is reported. */
static void collect_gui_window_list(uint32_t offset, ef_addr32 also,
                                    ef_addr32 full_format, ef_addr32 unknown_format)
{
    char name[0x14];
    ef_addr32 text = CFG_TEXT;

    while (EF_U8(text) != 0u) {
        uint32_t length = 0u;
        uint32_t slot = 0u;
        uint16_t number;
        ef_addr32 icon;

        while (EF_U8(text + length) != 0u && !GUI_IS_SPACE(EF_U8(text + length))) {
            name[length] = (char)EF_U8(text + length);
            ++length;
        }
        name[length] = 0u;
        icon = g_gui_icon;
        while (EF_U16(icon + offset + slot * 2u) != 0u && slot < 5u)
            ++slot;
        if (slot >= 5u)
            GUI_REPORT2(full_format, EF_ICON_NAME(icon), 5u);
        number = (uint16_t)find_counted_window_number(ef_guest_address(name));
        if (number == 0u)
            GUI_REPORT2(unknown_format, EF_ICON_NAME(g_gui_icon), ef_guest_address(name));
        EF_U16(g_gui_icon + offset + slot * 2u) = number;
        if (also != 0u)
            EF_U16(also + slot * 2u) = number;
        text += length;
        while (GUI_IS_SPACE(EF_U8(text)))
            ++text;
    }
}

/* 0xf7750, 273 bytes. "OpenWindow": windows the icon opens (+0x59). */
void set_gui_open_windows_f7750(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    collect_gui_window_list(offsetof(ef_gui_icon, open_windows), 0u, 0x00192e80u, 0x00192ec4u);
}

/* 0xf7864, 331 bytes. "CloseWindow": windows the icon closes (+0x63),
 * kept in the defaults too. The first list of an icon clears both. */
void set_gui_close_windows_f7864(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    if (EF_U16(0x0041eebau) != 0u) {
        fill_bytes_b3fb0(ef_guest_address(g_gui_icon_defaults.close_windows), 0u, 10u);
        fill_bytes_b3fb0(g_gui_icon + 0x63u, 0u, 10u);
        EF_U16(0x0041eebau) = 0u;
    }
    collect_gui_window_list(offsetof(ef_gui_icon, close_windows), ef_guest_address(g_gui_icon_defaults.close_windows), 0x00192efcu, 0x00192f40u);
}

/* 0xf7a30, 82 bytes. "esg": icon +0x85 bits 0-4. */
void set_gui_esg_f7a30(void)
{
    uint8_t value;

    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    value = (uint8_t)(g_cfg_value & 0x1fu);
    EF_ICON(g_gui_icon)->box = (uint8_t)((EF_ICON(g_gui_icon)->box & 0xe0u) | value);
    g_gui_icon_defaults.box = (uint8_t)((g_gui_icon_defaults.box & 0xe0u) | value);
}

/* 0xf7a84, 27 bytes. "Selected": starts selected. */
void set_gui_selected_f7a84(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    EF_ICON(g_gui_icon)->flags |= EF_ICON_SELECTED;
}

/* 0xf7aa0, 34 bytes. "Disable": this and later icons start disabled. */
void set_gui_disabled_f7aa0(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    EF_ICON(g_gui_icon)->flags |= EF_ICON_DISABLED;
    g_gui_icon_defaults.flags |= EF_ICON_DISABLED;
}

/* 0xf7ac4, 25 bytes. "Enable": later icons start enabled. */
void set_gui_enabled_f7ac4(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    g_gui_icon_defaults.flags &= (uint8_t)~EF_ICON_DISABLED;
}

/* 0xf7b5c, 108 bytes. "Data": a private copy of the text at +0x87. */
void set_gui_data_f7b5c(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    EF_ICON(g_gui_icon)->data = alloc_zeroed_ab840(strlen_ds(CFG_TEXT) + 1u);
    if (EF_ICON(g_gui_icon)->data == 0u)
        GUI_REPORT1(0x00192fc0u, CFG_TEXT);
    copy_string_9d749(EF_ICON(g_gui_icon)->data, CFG_TEXT);
    g_gui_icon_defaults.data = EF_ICON(g_gui_icon)->data;
}

/* 0xf7cb8, 92 bytes. "Include": queue another definition file (16 at
 * most, 9-byte names at 0x41e8d0). */
void queue_gui_include_f7cb8(void)
{
    uint16_t count;

    if (g_gui_include_count >= 0x10u)
        GUI_REPORT2(0x00193004u, g_cfg_file_name, CFG_LINE);
    count = g_gui_include_count;
    g_gui_include_count = (uint16_t)(count + 1u);
    copy_string_9d749(0x0041e8d0u + (uint32_t)count * 9u, CFG_TEXT);
}

/* 0xf7d14, 112 bytes. "Task"/"Screen": like Data, with +0x8b type 1. */
void set_gui_task_f7d14(void)
{
    ef_addr32 icon;

    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    EF_ICON(g_gui_icon)->data = alloc_zeroed_ab840(strlen_ds(CFG_TEXT) + 1u);
    if (EF_ICON(g_gui_icon)->data == 0u)
        GUI_REPORT1(0x00193030u, CFG_TEXT);
    icon = g_gui_icon;
    EF_ICON(icon)->task_font = (uint8_t)((EF_ICON(icon)->task_font & 0xf0u) | 1u);
    copy_string_9d749(EF_ICON(icon)->data, CFG_TEXT);
}

/* Give the icon a text buffer of CFG_VALUE characters (at most 0x80). */
static void allocate_gui_icon_text(ef_addr32 twice_format, ef_addr32 long_format,
                                   ef_addr32 failed_format, uint8_t with_place)
{
    ef_addr32 icon = g_gui_icon;

    if (EF_ICON(icon)->text != 0u) {
        if (with_place)
            GUI_REPORT3(twice_format, g_cfg_file_name, CFG_LINE, EF_ICON_NAME(icon));
        else
            GUI_REPORT1(twice_format, EF_ICON_NAME(icon));
    }
    if ((int32_t)g_cfg_value > 0x80)
        GUI_REPORT4(long_format, g_cfg_file_name, CFG_LINE, EF_ICON_NAME(g_gui_icon), 0x80u);
    icon = g_gui_icon;
    EF_ICON(icon)->text = alloc_zeroed_ab840(g_cfg_value + 1u);
    if (EF_ICON(icon)->text == 0u) {
        if (with_place)
            GUI_REPORT3(failed_format, g_cfg_file_name, CFG_LINE, EF_ICON_NAME(icon));
        else
            GUI_REPORT1(failed_format, EF_ICON_NAME(icon));
    }
    icon = g_gui_icon;
    EF_U8(EF_ICON(icon)->text) = 0u;
    EF_ICON(icon)->text_length = (uint16_t)g_cfg_value;
}

/* 0xf7d84, 257 bytes. "Editable": an editable text of CFG_VALUE
 * characters; later icons get the same (defaults flag 0x10). */
void set_gui_editable_f7d84(void)
{
    ef_addr32 icon;

    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    allocate_gui_icon_text(0x0019306cu, 0x001930bcu, 0x00193104u, 1u);
    icon = g_gui_icon;
    EF_ICON(icon)->flags |= EF_ICON_EDITABLE;
    EF_ICON(icon)->call_mask = EF_GUI_CLICK;
    g_gui_icon_defaults.call_mask = EF_GUI_CLICK;
    g_gui_icon_defaults.text_length = (uint16_t)g_cfg_value;
    g_gui_icon_defaults.flags |= EF_ICON_EDITABLE;
}

/* 0xf7e88, 194 bytes. "TextLen": a fixed text buffer (defaults flag
 * 0x20). */
void set_gui_text_length_f7e88(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    allocate_gui_icon_text(0x00193168u, 0x001931a0u, 0x001931e8u, 0u);
    g_gui_icon_defaults.text_length = (uint16_t)g_cfg_value;
    g_gui_icon_defaults.flags |= EF_ICON_TEXT_LENGTH;
}

/* 0xf7f4c, 34 bytes. "EditableOff". */
void clear_gui_editable_f7f4c(void)
{
    g_gui_icon_defaults.text_length = 0u;
    g_gui_icon_defaults.call_mask = 0u;
    g_gui_icon_defaults.flags &= (uint8_t)~EF_ICON_EDITABLE;
}

/* 0xf7f70, 27 bytes. "TextLenOff". */
void clear_gui_text_length_f7f70(void)
{
    g_gui_icon_defaults.text_length = 0u;
    g_gui_icon_defaults.flags &= (uint8_t)~EF_ICON_TEXT_LENGTH;
}

/* 0xf7f8c, 129 bytes. "TextPos": +0x1c bits 0-1 horizontal and bits 2-3
 * vertical text alignment, from value bits 0-1 and 2-3. */
void set_gui_text_position_f7f8c(void)
{
    uint8_t across;
    uint8_t down;
    ef_addr32 icon;

    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    across = (uint8_t)(g_cfg_value & 3u);
    down = (uint8_t)((((int32_t)(g_cfg_value & 0x0cu) >> 2) & 3) << 2);
    icon = g_gui_icon;
    EF_ICON(icon)->align = (uint8_t)((EF_ICON(icon)->align & 0xfcu) | across);
    EF_ICON(icon)->align = (uint8_t)((EF_ICON(icon)->align & 0xf3u) | down);
    g_gui_icon_defaults.align = (uint8_t)((g_gui_icon_defaults.align & 0xfcu) | across);
    g_gui_icon_defaults.align = (uint8_t)((g_gui_icon_defaults.align & 0xf3u) | down);
}

/* 0xf8094, 39 bytes. "Return": value returned by the icon (+0x6d). */
void set_gui_return_value_f8094(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    g_gui_icon_defaults.return_value = g_cfg_value;
    EF_ICON(g_gui_icon)->return_value = g_cfg_value;
}

/* 0xf80bc, 8 bytes. "SeeBitsDrawn" debug switch. */
void set_gui_see_bits_drawn_f80bc(void)
{
    EF_U8(0x00137268u) = 1u;
}

/* 0xf80c4, 8 bytes. "RedrawEveryCycle" debug switch. */
void set_gui_redraw_every_cycle_f80c4(void)
{
    EF_U8(0x0013727cu) = 1u;
}

/* 0xf7bc8, 219 bytes. "Key": the icon's hot key (+0x99). One character
 * is looked up in the 0xff-terminated character tables 0x15b62c and
 * then 0x15b6ad; longer text is a key name in the table 0x161eb8 of
 * 5-byte {name, code} entries ending with code 0. Unknown keys are
 * ignored. */
void set_gui_key_f7bc8(void)
{
    uint32_t i;

    if (g_gui_section != GUI_CONTEXT_ICON)
        report_gui_icon_parameter();
    if (g_cfg_text_length < 2u) {
        uint8_t ch = EF_U8(CFG_TEXT);

        for (i = 0u; EF_U8(0x0015b62cu + i) != 0xffu; ++i) {
            if (EF_U8(0x0015b62cu + i) == ch) {
                EF_ICON(g_gui_icon)->key = (uint8_t)i;
                return;
            }
        }
        for (i = 0u; EF_U8(0x0015b6adu + i) != 0xffu; ++i) {
            if (EF_U8(0x0015b6adu + i) == ch) {
                EF_ICON(g_gui_icon)->key = (uint8_t)i;
                return;
            }
        }
        return;
    }
    for (i = 0u; EF_U8(0x00161ebcu + i * 5u) != 0u; ++i) {
        if (ascii_stricmp_9d524(CFG_TEXT, EF_U32(0x00161eb8u + i * 5u)) == 0) {
            EF_ICON(g_gui_icon)->key = EF_U8(0x00161ebcu + i * 5u);
            return;
        }
    }
}

/* 0xf7ca4, 18 bytes. "SKey": a hot key that also works with shift. */
void set_gui_shift_key_f7ca4(void)
{
    set_gui_key_f7bc8();
    EF_ICON(g_gui_icon)->kind |= 0x20u;
}

/* 0xabd2c, 184 bytes. "Help": a private copy of the help text for the
 * window (+0xcc) or the icon (+0x95); elsewhere it is a stray key. */
void set_gui_help_abd2c(void)
{
    ef_addr32 help;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        help = alloc_zeroed_ab840((uint32_t)g_cfg_text_length + 2u);
        EF_WINDOW(g_gui_window)->help = help;
        if (help == 0u)
            GUI_REPORT1(0x0018da94u, g_gui_window);
        copy_string_9d749(EF_WINDOW(g_gui_window)->help, CFG_TEXT);
        break;
    case GUI_CONTEXT_ICON:
        help = alloc_zeroed_ab840((uint32_t)g_cfg_text_length + 2u);
        EF_ICON(g_gui_icon)->help = help;
        if (help == 0u)
            GUI_REPORT2(0x0018dad0u, EF_ICON_NAME(g_gui_icon), g_gui_window);
        copy_string_9d749(EF_ICON(g_gui_icon)->help, CFG_TEXT);
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}
