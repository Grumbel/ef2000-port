/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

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
#define GUI_PLACED_IN_FRONT EF_U8(0x0041f2ddu)
#define GUI_WINDOW_TABLE 0x0041edfcu            /* 1-based pointer table */
#define GUI_ICON_NUMBER EF_U16(0x0041eec6u)     /* icons in this window */
#define GUI_DEFAULTS 0x0041ec28u                /* icon defaults record */
#define GUI_TEMPLATE 0x0041ecd8u                /* next system icon */
#define GUI_OFF_SPRITE 0x0041ef98u              /* template sprite names */
#define GUI_ON_SPRITE 0x0041ef87u
#define GUI_SYSTEM_ICON_ROUTINES 0x00137214u    /* per icon kind */

#define GUI_WINDOW_SIZE 0xdcu
#define GUI_ICON_SIZE 0xa4u

#define CFG_VALUE EF_U32(0x0046438cu)
#define CFG_TEXT 0x004643b7u
#define CFG_LINE ((uint32_t)EF_U16(0x0016007cu))
#define CFG_KEY 0x00464396u

#define TEMPLATE_KIND EF_U8(0x0041ed64u)        /* icon +0x8c, low 5 bits */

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
    if (GUI_PLACED_IN_FRONT != 0u)
        GUI_REPORT3(0x00192cf8u, g_cfg_file_name, CFG_LINE, g_gui_window);
}

/* 0xa7754, 64 bytes. Clear the icon defaults of a new window. */
void reset_gui_icon_defaults_a7754(void)
{
    fill_bytes_b3fb0(GUI_DEFAULTS, 0u, GUI_ICON_SIZE);
    EF_U8(0x0041ec46u) = (uint8_t)((EF_U8(0x0041ec46u) & 0xc7u) | 0x20u);
    EF_U8(0x0041eca9u) = 0x35u;
    EF_U8(0x0041eca5u) = 0x10u;
}

/* 0xa7794, 216 bytes. Give the defaults their own text buffer when the
 * text is editable (flag 0x10) or limited (flag 0x20). Allocation failures
 * report the routine record (21 bytes each at 0x41e960) being defined. */
void prepare_gui_icon_defaults_a7794(void)
{
    uint8_t flags;

    EF_U32(0x0041ec49u) = 0u;
    fill_bytes_b3fb0(0x0041ec67u, 0u, 0x11u);
    flags = g_gui_new_control_flags;
    if ((flags & 0x10u) != 0u) {
        EF_U32(0x0041ec4fu) = alloc_zeroed_ab840((uint32_t)EF_U16(0x0041ec65u) + 1u);
        if (EF_U32(0x0041ec4fu) == 0u)
            GUI_REPORT1(0x0018d420u,
                        0x0041e960u + ((uint32_t)g_registered_callback_count - 1u) * 21u);
        EF_U8(EF_U32(0x0041ec4fu)) = 0u;
    } else if ((flags & 0x20u) != 0u) {
        EF_U32(0x0041ec4fu) = alloc_zeroed_ab840((uint32_t)EF_U16(0x0041ec65u) + 1u);
        if (EF_U32(0x0041ec4fu) == 0u)
            GUI_REPORT1(0x0018d470u,
                        0x0041e960u + ((uint32_t)g_registered_callback_count - 1u) * 21u);
    } else {
        EF_U32(0x0041ec4fu) = 0u;
    }
    EF_U32(0x0041ecbdu) = 0u;
}

/* 0xa786c, 30 bytes. Seed an icon record from the defaults. */
void copy_gui_icon_defaults_a786c(ef_addr32 icon)
{
    prepare_gui_icon_defaults_a7794();
    copy_blocks_e9a24(GUI_ICON_SIZE, GUI_DEFAULTS, icon);
}

/* 0xa6ab4, 80 bytes. Clear the system icon template. */
void reset_gui_icon_template_a6ab4(void)
{
    fill_bytes_b3fb0(GUI_TEMPLATE, 0u, GUI_ICON_SIZE);
    EF_U8(0x0041ed59u) = 0x35u;
    EF_U8(0x0041ecf6u) = (uint8_t)((EF_U8(0x0041ecf6u) & 0xc7u) | 0x20u);
    EF_U8(GUI_OFF_SPRITE) = 0u;
    EF_U8(GUI_ON_SPRITE) = 0u;
    EF_U8(0x0041ed55u) = 0x10u;
}

/* 0xa6b04, 33 bytes. Resolve the template's sprite names for an icon. */
void resolve_gui_icon_sprites_a6b04(ef_addr32 icon)
{
    EF_U16(icon + 0x55u) = (uint16_t)find_name_index_ca780(GUI_OFF_SPRITE);
    EF_U16(icon + 0x57u) = (uint16_t)find_name_index_ca780(GUI_ON_SPRITE);
}

/* 0xa6b28, 246 bytes. Append a copy of the template to a window's icon
 * list (next pointer at +0x21) and lay the window out again. */
ef_addr32 append_gui_icon_a6b28(ef_addr32 window)
{
    ef_addr32 last = EF_U32(window + 0x91u);
    uint16_t entries = (uint16_t)(g_gui_entries_defined + 1u);
    ef_addr32 icon;

    g_gui_entries_defined = entries;
    GUI_ICON_NUMBER = (uint16_t)(GUI_ICON_NUMBER + 1u);
    if (entries > g_gui_entries_counted)
        GUI_REPORT2(0x0018d170u, (uint32_t)entries, (uint32_t)g_gui_entries_counted);
    icon = alloc_zeroed_ab840(GUI_ICON_SIZE);
    g_gui_screen = icon;
    if (icon == 0u)
        GUI_REPORT0(0x0018d1b8u);
    if (last == 0u) {
        EF_U32(window + 0x91u) = icon;
    } else {
        while (EF_U32(last + 0x21u) != 0u)
            last = EF_U32(last + 0x21u);
        EF_U32(last + 0x21u) = icon;
    }
    clamp_box_to_container_a69d0(window, icon);
    copy_blocks_e9a24(GUI_ICON_SIZE, GUI_TEMPLATE, icon);
    EF_U16(icon + 0x25u) = GUI_ICON_NUMBER;
    EF_U32(icon + 0x21u) = 0u;
    EF_U32(icon + 0x51u) = g_gui_window;
    EF_U8(icon + 0x50u) = EF_U8(g_gui_window + 0x10u);
    resolve_gui_icon_sprites_a6b04(icon);
    if ((EF_U8(icon + 0x8cu) & 0x1fu) != 0u) {
        layout_window_scrollbars_a5764(window);
        walk_children_a66a0(window);
        EF_U8(window + 0x3bu) |= 0x20u;
    } else {
        EF_U8(window + 0x3bu) |= 0x40u;
    }
    return icon;
}

/* 0xa61ec, 434 bytes. "Window": start a window record. */
void define_gui_window_a61ec(void)
{
    uint16_t index;
    ef_addr32 window;

    for (index = 1u; index <= g_gui_windows_defined; ++index) {
        ef_addr32 other = EF_U32(GUI_WINDOW_TABLE + (uint32_t)index * 4u);

        if (other != 0u && ascii_stricmp_9d524(CFG_TEXT, other) == 0)
            GUI_REPORT3(0x0018d094u, g_cfg_file_name, CFG_LINE, CFG_TEXT);
    }
    g_gui_section = GUI_CONTEXT_WINDOW;
    GUI_ICON_NUMBER = 0u;
    g_gui_windows_defined = (uint16_t)(g_gui_windows_defined + 1u);
    reset_gui_icon_defaults_a7754();
    if (g_gui_windows_defined > g_gui_windows_counted)
        GUI_REPORT0(0x0018d0dcu);
    g_gui_window = alloc_zeroed_ab840(GUI_WINDOW_SIZE);
    if (g_gui_window == 0u)
        GUI_REPORT0(0x0018d114u);
    window = g_gui_window;
    EF_U32(GUI_WINDOW_TABLE + (uint32_t)g_gui_windows_defined * 4u) = window;
    EF_U8(window + 0x3bu) |= 0x08u;
    copy_string_9d749(window, CFG_TEXT);

    window = g_gui_window;
    EF_U16(window + 0x6du) = 4u;
    EF_U16(window + 0x6fu) = 4u;
    EF_U8(window + 0xc2u) = 0x0cu;
    EF_U16(window + 0xd0u) = 4u;
    EF_U16(window + 0xd2u) = 4u;
    EF_U16(window + 0xd4u) = 8u;
    EF_U16(window + 0xd6u) = 0x80u;
    EF_U16(window + 0xd8u) = 0x78u;
    EF_U32(window + 0x9fu) = 0u;
    EF_U8(window + 0x10u) = (uint8_t)g_gui_windows_defined;
    EF_U32(window + 0xa3u) = 0x3ff00000u;   /* high dword of 1.0 */
    GUI_PLACED_IN_FRONT = 0u;
    EF_U8(window + 0xc4u) = (uint8_t)((EF_U8(window + 0xc4u) & 0xf8u) | 3u);
    EF_U32(window + 0x95u) = g_selected_title_bitmap;
    EF_U16(window + 0x99u) = (uint16_t)g_selected_title_width;
    EF_U16(window + 0x9bu) = (uint16_t)g_selected_title_height;
    EF_U16(window + 0x9du) = (uint16_t)g_selected_title_width;
}

/* 0xa63a0, 18 bytes. "Menu": a window flagged as a menu. */
void define_gui_menu_a63a0(void)
{
    define_gui_window_a61ec();
    EF_U8(g_gui_window + 0xc1u) = 1u;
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
    for (icon = EF_U32(g_gui_window + 0x91u); icon != 0u; icon = EF_U32(icon + 0x21u)) {
        if (ascii_stricmp_9d524(icon + 0x3fu, CFG_TEXT) == 0)
            GUI_REPORT4(0x0018d3ccu, g_cfg_file_name, CFG_LINE, CFG_TEXT, g_gui_window);
    }
    g_gui_section = GUI_CONTEXT_ICON;
    reset_gui_icon_template_a6ab4();
    copy_gui_icon_defaults_a786c(GUI_TEMPLATE);
    TEMPLATE_KIND &= 0xe0u;
    copy_string_9d749(0x0041ed17u, CFG_TEXT);
    EF_U32(0x0041ed72u) = g_selected_title_bitmap;
    EF_U16(0x0041ed76u) = (uint16_t)g_selected_title_width;
    EF_U16(0x0041ed78u) = (uint16_t)g_selected_title_height;
    EF_U16(0x0041ed7au) = (uint16_t)g_selected_title_width;
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf61a8, 72 bytes. "xpos". */
void set_gui_xpos_f61a8(void)
{
    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        report_gui_late_position_f6174();
        EF_U16(g_gui_window + 0x41u) = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        EF_U16(GUI_DEFAULTS + 0u) = (uint16_t)g_cfg_value;
        EF_U16(g_gui_screen + 0u) = (uint16_t)g_cfg_value;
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
        EF_U16(g_gui_window + 0x43u) = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        EF_U16(GUI_DEFAULTS + 2u) = (uint16_t)g_cfg_value;
        EF_U16(g_gui_screen + 2u) = (uint16_t)g_cfg_value;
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
        EF_U16(g_gui_window + 0x45u) = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        if ((int32_t)g_cfg_value < 0)
            g_cfg_value = 0u;
        EF_U16(GUI_DEFAULTS + 4u) = (uint16_t)g_cfg_value;
        EF_U16(g_gui_screen + 4u) = (uint16_t)g_cfg_value;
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
        EF_U16(g_gui_window + 0x47u) = (uint16_t)g_cfg_value;
        break;
    case GUI_CONTEXT_ICON:
        if ((int32_t)g_cfg_value < 0)
            g_cfg_value = 0u;
        EF_U16(GUI_DEFAULTS + 6u) = (uint16_t)g_cfg_value;
        EF_U16(g_gui_screen + 6u) = (uint16_t)g_cfg_value;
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
        EF_U16(g_gui_window + 0x65u) = (uint16_t)g_cfg_value;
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
        EF_U16(g_gui_window + 0x67u) = (uint16_t)g_cfg_value;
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
    ef_addr32 icon = g_gui_screen;

    EF_U8(0x0041ec46u) = (uint8_t)((EF_U8(0x0041ec46u) & 0xf8u) |
                                   (EF_U8(icon + 0x1eu) & 0x07u));
    EF_U8(0x0041eca5u) = EF_U8(icon + 0x7du);
}

static void set_gui_background_mode(ef_addr32 icon, uint8_t colour, uint8_t mode)
{
    EF_U8(icon + 0x7du) = colour;
    EF_U8(icon + 0x1eu) = (uint8_t)((EF_U8(icon + 0x1eu) & 0xf8u) | mode);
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
            EF_U8(window + 0xc2u) = colour;
            EF_U8(window + 0xc4u) |= 0x01u;
        } else {
            EF_U8(window + 0xc2u) = 0u;
            EF_U8(window + 0xc4u) &= 0xfeu;
        }
        break;
    }
    case GUI_CONTEXT_ICON:
        if (colour == 0u)
            set_gui_background_mode(g_gui_screen, 0u, 1u);
        else if (colour == 2u || colour == 0x0fu)
            set_gui_background_mode(g_gui_screen, colour, 2u);
        else if (colour > 0x0du)
            set_gui_background_mode(g_gui_screen, 0x35u, 4u);
        else
            set_gui_background_mode(g_gui_screen, 0x10u, 4u);
        copy_gui_background_default();
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}

static void set_gui_selected_mode(ef_addr32 icon, uint8_t colour, uint8_t mode)
{
    EF_U8(icon + 0x81u) = colour;
    EF_U8(icon + 0x1eu) = (uint8_t)((EF_U8(icon + 0x1eu) & 0xc7u) | mode);
}

/* 0xf653c, 225 bytes. "Bkds": background when selected (+0x1e bits 3-5);
 * colour 0 clears the normal background instead. */
void set_gui_selected_background_f653c(void)
{
    uint8_t colour;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        format_global_option_line();
        break;
    case GUI_CONTEXT_ICON:
        colour = (uint8_t)g_cfg_value;
        if (colour == 0u)
            set_gui_background_mode(g_gui_screen, 0u, 1u);
        else if (colour == 2u)
            set_gui_selected_mode(g_gui_screen, colour, 0x10u);
        else if (colour > 0x0du)
            set_gui_selected_mode(g_gui_screen, 0x35u, 0x20u);
        else
            set_gui_selected_mode(g_gui_screen, 0x10u, 0x20u);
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
    uint8_t mode = (uint8_t)((EF_U8(icon + 0x83u) != 0u ? 2u : 0u) |
                             (EF_U8(icon + 0x7fu) != 0u ? 1u : 0u));

    EF_U8(icon + 0x85u) = (uint8_t)((EF_U8(icon + 0x85u) & 0x9fu) | (mode << 5));
    EF_U8(0x0041ecadu) = (uint8_t)((EF_U8(0x0041ecadu) & 0x9fu) |
                                   (EF_U8(icon + 0x85u) & 0x60u));
}

static void default_gui_line_width(ef_addr32 icon)
{
    EF_U8(icon + 0x86u) = (uint8_t)((EF_U8(icon + 0x86u) & 0xf0u) | 2u);
    EF_U8(0x0041ecaeu) = (uint8_t)((EF_U8(0x0041ecaeu) & 0xf0u) | 2u);
}

/* 0xf6620, 246 bytes. "Box": box colour; colour 0 clears the width. */
void set_gui_box_f6620(void)
{
    uint8_t colour = (uint8_t)g_cfg_value;
    ef_addr32 icon;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        format_global_option_line();
        break;
    case GUI_CONTEXT_ICON:
        icon = g_gui_screen;
        EF_U8(icon + 0x7fu) = colour;
        update_gui_box_flags(icon);
        EF_U8(0x0041eca7u) = colour;
        if (colour == 0u) {
            EF_U8(0x0041ecaeu) &= 0xf0u;
            EF_U8(icon + 0x86u) &= 0xf0u;
        } else if ((EF_U8(icon + 0x86u) & 0x0fu) == 0u) {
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
        format_global_option_line();
        break;
    case GUI_CONTEXT_ICON:
        icon = g_gui_screen;
        EF_U8(icon + 0x83u) = (uint8_t)g_cfg_value;
        update_gui_box_flags(icon);
        EF_U8(0x0041ecabu) = (uint8_t)g_cfg_value;
        if ((EF_U8(icon + 0x86u) & 0x0fu) == 0u)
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
        format_global_option_line();
        break;
    case GUI_CONTEXT_ICON:
        width = (uint8_t)(g_cfg_value & 0x0fu);
        EF_U8(g_gui_screen + 0x86u) = (uint8_t)((EF_U8(g_gui_screen + 0x86u) & 0xf0u) | width);
        EF_U8(0x0041ecaeu) = (uint8_t)((EF_U8(0x0041ecaeu) & 0xf0u) | width);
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
        format_global_option_line();
    if (g_cfg_text_length > 0x80u)
        GUI_REPORT3(0x00192d70u, g_cfg_file_name, CFG_LINE, 0x80u);
    set_record_name_a7510(g_gui_screen, CFG_TEXT);
    if (EF_U8(g_gui_screen + 0x7eu) == 0u)
        EF_U8(g_gui_screen + 0x7eu) = 0x0eu;
    if (EF_U8(g_gui_screen + 0x82u) == 0u)
        EF_U8(g_gui_screen + 0x82u) = 0x10u;
}

/* 0xf68e4, 32 bytes. "OffSprite". */
void set_gui_off_sprite_f68e4(void)
{
    uint16_t sprite = (uint16_t)find_name_index_ca780(CFG_TEXT);

    EF_U16(g_gui_screen + 0x55u) = sprite;
    EF_U16(0x0041ec7du) = sprite;
}

/* 0xf6904, 32 bytes. "OnSprite". */
void set_gui_on_sprite_f6904(void)
{
    uint16_t sprite = (uint16_t)find_name_index_ca780(CFG_TEXT);

    EF_U16(g_gui_screen + 0x57u) = sprite;
    EF_U16(0x0041ec7fu) = sprite;
}

/* 0xf6dbc, 19 bytes. Size of a system icon. */
void size_gui_system_icon_f6dbc(ef_addr32 icon)
{
    EF_U16(icon + 4u) = 0x0fu;
    EF_U16(icon + 6u) = 0x0fu;
    EF_U16(icon + 8u) = 0x10u;
}

/* 0xf6dd0, 97 bytes. Size and colours of a system icon. */
void style_gui_system_icon_f6dd0(ef_addr32 icon)
{
    EF_U16(icon + 4u) = 0x0fu;
    EF_U16(icon + 6u) = 0x0fu;
    EF_U16(icon + 8u) = 0x10u;
    EF_U8(icon + 0x85u) &= 0x9fu;
    EF_U16(icon + 0x0eu) = 0x10u;
    EF_U16(icon + 0x10u) = 0x24u;
    EF_U8(icon + 0x86u) = (uint8_t)((EF_U8(icon + 0x86u) & 0xf0u) | 1u);
    EF_U8(icon + 0x7fu) = 0x0bu;
    EF_U8(icon + 0x83u) = 0x0fu;
    EF_U8(icon + 0x1eu) = (uint8_t)((EF_U8(icon + 0x1eu) & 0xc0u) | 9u);
}

/* Start a system icon of the given kind (+0x8c bits 0-4) in the
 * template. */
static void start_gui_system_icon(uint8_t kind)
{
    reset_gui_icon_template_a6ab4();
    TEMPLATE_KIND = (uint8_t)((TEMPLATE_KIND & 0xe0u) | kind);
    style_gui_system_icon_f6dd0(GUI_TEMPLATE);
}

/* Finish a system icon: its draw routine, name and sprite names. */
static void name_gui_system_icon(ef_addr32 name, uint32_t name_size,
                                 ef_addr32 off_sprite, uint32_t off_size,
                                 ef_addr32 on_sprite, uint32_t on_size)
{
    EF_U32(0x0041ed6du) =
        EF_U32(GUI_SYSTEM_ICON_ROUTINES + (uint32_t)(TEMPLATE_KIND & 0x1fu) * 4u);
    copy_guest_bytes(0x0041ed17u, name, name_size);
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
    copy_string_9d749(g_gui_window + 0x12u, CFG_TEXT);
    EF_U8(g_gui_window + 0x3au) |= 0x01u;
    reset_gui_icon_template_a6ab4();
    EF_U16(0x0041ece6u) = 0x1010u;
    EF_U16(0x0041ece8u) = 0x2024u;
    TEMPLATE_KIND = (uint8_t)((TEMPLATE_KIND & 0xe0u) | 9u);
    EF_U16(0x0041ecdeu) = 0x12u;
    EF_U8(0x0041ecf6u) &= 0xc7u;
    g_gui_part_routine = 0x000e1d14u;
    EF_U16(0x0041ece0u) = 0x1050u;
    copy_guest_bytes(0x0041ed17u, 0x00192970u, 6u);
    EF_U8(0x0041ed63u) = (uint8_t)((EF_U8(0x0041ed63u) & 0x0fu) |
                                   (((EF_U8(g_gui_window + 0xcbu) >> 1) & 0x0fu) << 4));
    EF_U8(0x0041ecf4u) = (uint8_t)((EF_U8(0x0041ecf4u) | 1u) & 0xf1u);
    EF_U32(0x0041ed72u) = g_unselected_title_bitmap;
    EF_U16(0x0041ed76u) = (uint16_t)g_unselected_title_width;
    EF_U16(0x0041ed78u) = (uint16_t)g_unselected_title_height;
    EF_U16(0x0041ed7au) = (uint16_t)g_unselected_title_width;
    title = append_gui_icon_a6b28(g_gui_window);
    set_record_name_a7510(title, g_gui_window + 0x12u);
    update_widget_metrics_a63c0(title);

    width = EF_U16(g_gui_window + 0x45u);
    if ((EF_U8(g_gui_window + 0x3au) & 0x40u) != 0u)
        width = (uint16_t)(width - 0x44u);   /* room for the close icon */
    EF_U16(title + 4u) = width;
    if (EF_U16(title + 4u) < 0x50u)
        EF_U16(title + 4u) = 0x50u;
    compute_box_padding_a66cc(title, 0u);
    if ((uint32_t)EF_U16(title + 0x2fu) + 6u < (uint32_t)EF_U16(title + 4u))
        EF_U16(title + 0x2bu) = 6u;
    else if (EF_U16(title + 0x2fu) >= EF_U16(title + 4u))
        EF_U16(title + 0x2bu) = 0u;
    else
        EF_U16(title + 0x2bu) = (uint16_t)(EF_U16(title + 4u) - EF_U16(title + 0x2fu));
    EF_U16(g_gui_window + 0xc5u) = EF_U16(g_gui_window + 0x45u);
}

/* 0xf6af4, 214 bytes. "Close": close icon; shortens the title bar. */
void define_gui_close_f6af4(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    if ((EF_U8(g_gui_window + 0x3au) & 0x01u) != 0u) {
        ef_addr32 title = find_widget_checked_a78bc(g_gui_window, 0x00192970u);

        EF_U16(title + 4u) = (uint16_t)(EF_U16(g_gui_window + 0x45u) - 0x12u);
    }
    start_gui_system_icon(1u);
    EF_U16(0x0041ece0u) = 0x20u;
    EF_U8(g_gui_window + 0x3au) |= 0x40u;
    g_gui_part_routine = 0x000f1840u;
    name_gui_system_icon(0x00192978u, 6u, 0x00192978u, 6u, 0x00192db8u, 8u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6bcc, 155 bytes. "Back": send-to-back icon. */
void define_gui_back_f6bcc(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    start_gui_system_icon(2u);
    EF_U8(g_gui_window + 0x3au) |= 0x20u;
    g_gui_part_routine = 0x000a4b4cu;
    name_gui_system_icon(0x00192980u, 5u, 0x00192980u, 5u, 0x00192dc0u, 7u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6c68, 170 bytes. "Fullsize": maximise icon. */
void define_gui_fullsize_f6c68(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    start_gui_system_icon(3u);
    EF_U16(0x0041ece0u) = 0x20u;
    EF_U8(g_gui_window + 0x3au) |= 0x80u;
    g_gui_part_routine = 0x000a534cu;
    name_gui_system_icon(0x00192988u, 9u, 0x00192dc8u, 9u, 0x00192dd4u, 11u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6d14, 167 bytes. "Resize": resize corner icon. */
void define_gui_resize_f6d14(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    start_gui_system_icon(4u);
    EF_U8(g_gui_window + 0x3bu) |= 0x01u;
    g_gui_part_routine = 0x000f12f0u;
    EF_U16(0x0041ece0u) = 0xc0u;
    name_gui_system_icon(0x00192994u, 7u, 0x001927a0u, 7u, 0x00192de0u, 9u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* Scroll-bar parts without sprites: kind in +0x8c bits 0-4 and the bits
 * of KEEP; its draw routine is selected by the kind bits in MASK. */
static void start_gui_scroll_part(uint8_t set, uint8_t keep, ef_addr32 routine)
{
    uint8_t kind;

    reset_gui_icon_template_a6ab4();
    size_gui_system_icon_f6dbc(GUI_TEMPLATE);
    kind = (uint8_t)(TEMPLATE_KIND | set);
    TEMPLATE_KIND = kind;
    g_gui_part_routine = routine;
    TEMPLATE_KIND = (uint8_t)(kind & keep);
    EF_U32(0x0041ed6du) =
        EF_U32(GUI_SYSTEM_ICON_ROUTINES + (uint32_t)(kind & set) * 4u);
}

/* Final scroll-bar part: the slider, drawn with colour 0x35/0x3f. */
static void append_gui_scroll_slider(uint8_t set, uint8_t keep, ef_addr32 routine,
                                     ef_addr32 name)
{
    uint8_t kind;

    reset_gui_icon_template_a6ab4();
    size_gui_system_icon_f6dbc(GUI_TEMPLATE);
    EF_U16(0x0041ece0u) = 0xc6u;
    g_gui_part_routine = routine;
    kind = (uint8_t)(TEMPLATE_KIND | set);
    TEMPLATE_KIND = kind;
    EF_U8(0x0041ecf6u) = (uint8_t)((EF_U8(0x0041ecf6u) & 0xc0u) | 0x1bu);
    EF_U8(0x0041ed59u) = 0x3fu;
    EF_U8(0x0041ed55u) = 0x35u;
    copy_guest_bytes(0x0041ed17u, name, 8u);
    TEMPLATE_KIND &= keep;
    EF_U32(0x0041ed6du) =
        EF_U32(GUI_SYSTEM_ICON_ROUTINES + (uint32_t)(kind & set) * 4u);
    (void)append_gui_icon_a6b28(g_gui_window);
}

/* 0xf6e34, 623 bytes. "Yscroll": up and down arrows, bar and slider. */
void define_gui_yscroll_f6e34(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_U8(g_gui_window + 0x3au) |= 0x04u;

    start_gui_system_icon(5u);
    g_gui_part_routine = 0x000f1520u;
    EF_U8(0x0041ece1u) |= 0x04u;
    name_gui_system_icon(0x00192decu, 3u, 0x0019273cu, 3u, 0x00192df0u, 5u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_system_icon(6u);
    EF_U8(0x0041ece1u) |= 0x04u;
    g_gui_part_routine = 0x000f1570u;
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
    EF_U8(g_gui_window + 0x3au) |= 0x08u;

    start_gui_system_icon(7u);
    g_gui_part_routine = 0x000f13c8u;
    EF_U8(0x0041ece1u) |= 0x04u;
    name_gui_system_icon(0x0019286cu, 5u, 0x0019271cu, 5u, 0x00192e10u, 7u);
    (void)append_gui_icon_a6b28(g_gui_window);

    start_gui_system_icon(8u);
    g_gui_part_routine = 0x000f1418u;
    EF_U8(0x0041ece1u) |= 0x04u;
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
void set_gui_offscreen_f7314(void) { set_gui_window_flag(0x3au, 0x10u); }

/* 0xf7330, 27 bytes. "NoOverlap". */
void set_gui_no_overlap_f7330(void) { set_gui_window_flag(0x3bu, 0x02u); }

/* 0xf734c, 27 bytes. "Moveable". */
void set_gui_moveable_f734c(void) { set_gui_window_flag(0x3au, 0x02u); }

/* 0xf7368, 27 bytes. "Open": open at startup. */
void set_gui_open_f7368(void) { set_gui_window_flag(0x3bu, 0x04u); }

/* 0xf7384, 27 bytes. "Is3d". */
void set_gui_3d_f7384(void) { set_gui_window_flag(0x3cu, 0x01u); }

/* 0xf73a0, 30 bytes. "NoJump": +0xc4 bits 1-2 are the stacking mode. */
void set_gui_no_jump_f73a0(void) { set_gui_window_flag(0xc4u, 0x06u); }

/* 0xf73c0, 45 bytes. "JumpToFront". */
void set_gui_jump_to_front_f73c0(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_U8(g_gui_window + 0xc4u) = (uint8_t)((EF_U8(g_gui_window + 0xc4u) & 0xf9u) | 0x02u);
}

/* 0xf73f0, 51 bytes. "Style": +0x3c bits 1-2. */
void set_gui_style_f73f0(void)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_U8(g_gui_window + 0x3cu) = (uint8_t)((EF_U8(g_gui_window + 0x3cu) & 0xf9u) |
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
    parent = find_registered_a4678(CFG_TEXT);
    if (parent == 0u)
        GUI_REPORT3(0x00192e28u, g_cfg_file_name, CFG_LINE, CFG_TEXT);
    window = g_gui_window;
    EF_U8(window + 0x11u) = EF_U8(parent + 0x10u);
    EF_U16(window + 0x3du) = EF_U16(window + 0x41u);
    EF_U16(window + 0x3fu) = EF_U16(window + 0x43u);
    EF_U16(window + 0x41u) = (uint16_t)(EF_U16(parent + 0x41u) + EF_U16(window + 0x3du));
    EF_U16(window + 0x43u) = (uint16_t)(EF_U16(parent + 0x43u) + EF_U16(window + 0x3fu));
    EF_U8(parent + 0x3bu) |= 0x10u;
    GUI_PLACED_IN_FRONT = 1u;
}

/* Icon event masks: the value is ORed into the icon and its defaults;
 * 0xffff clears both. */
static void merge_gui_icon_mask(uint32_t offset, ef_addr32 default_mask)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    if (g_cfg_value == 0xffffu) {
        EF_U16(default_mask) = 0u;
        EF_U16(g_gui_screen + offset) = 0u;
    } else {
        EF_U16(default_mask) = (uint16_t)(EF_U16(default_mask) | (uint16_t)g_cfg_value);
        EF_U16(g_gui_screen + offset) =
            (uint16_t)(EF_U16(g_gui_screen + offset) | (uint16_t)g_cfg_value);
    }
}

/* 0xf74b4, 98 bytes. "Select". */
void merge_gui_select_mask_f74b4(void) { merge_gui_icon_mask(0x0eu, 0x0041ec36u); }

/* 0xf757c, 98 bytes. "Toggle". */
void merge_gui_toggle_mask_f757c(void) { merge_gui_icon_mask(0x12u, 0x0041ec3au); }

/* 0xf79f0, 62 bytes. "CloseMask". */
void merge_gui_close_mask_f79f0(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U16(0x0041ec3eu) = (uint16_t)(EF_U16(0x0041ec3eu) | (uint16_t)g_cfg_value);
    EF_U16(g_gui_screen + 0x16u) = (uint16_t)(EF_U16(g_gui_screen + 0x16u) | (uint16_t)g_cfg_value);
}

/* 0xf7658, 58 bytes. "Routine": window or icon routine (0x464388). */
void set_gui_routine_f7658(void)
{
    uint32_t routine = g_cfg_routine;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        EF_U32(g_gui_window + 0xadu) = routine;
        break;
    case GUI_CONTEXT_ICON:
        EF_U32(0x0041ec99u) = routine;
        EF_U32(g_gui_screen + 0x71u) = routine;
        break;
    default:
        break;
    }
}

/* 0xf7694, 28 bytes. "Routineoff": later icons get no routine. */
void clear_gui_routine_f7694(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U32(0x0041ec99u) = 0u;
}

static void set_gui_window_routine(uint32_t offset)
{
    if (g_gui_section != GUI_CONTEXT_WINDOW)
        report_gui_window_parameter_f614c();
    EF_U32(g_gui_window + offset) = g_cfg_routine;
}

/* 0xf76b0, 0xf76d8, 0xf7700, 0xf7728, 37 bytes each. "Redraw", "Update",
 * "OnOpen", "OnClose" window routines. */
void set_gui_redraw_routine_f76b0(void) { set_gui_window_routine(0xb1u); }
void set_gui_update_routine_f76d8(void) { set_gui_window_routine(0xb5u); }
void set_gui_open_routine_f7700(void) { set_gui_window_routine(0xb9u); }
void set_gui_close_routine_f7728(void) { set_gui_window_routine(0xbdu); }

/* 0xa4600, 64 bytes. Number (1-based) of a counted window name, or 0. */
uint32_t find_gui_window_number_a4600(ef_addr32 name)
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
        icon = g_gui_screen;
        while (EF_U16(icon + offset + slot * 2u) != 0u && slot < 5u)
            ++slot;
        if (slot >= 5u)
            GUI_REPORT2(full_format, icon + 0x3fu, 5u);
        number = (uint16_t)find_gui_window_number_a4600(ef_guest_address(name));
        if (number == 0u)
            GUI_REPORT2(unknown_format, g_gui_screen + 0x3fu, ef_guest_address(name));
        EF_U16(g_gui_screen + offset + slot * 2u) = number;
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
        format_global_option_line();
    collect_gui_window_list(0x59u, 0u, 0x00192e80u, 0x00192ec4u);
}

/* 0xf7864, 331 bytes. "CloseWindow": windows the icon closes (+0x63),
 * kept in the defaults too. The first list of an icon clears both. */
void set_gui_close_windows_f7864(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    if (EF_U16(0x0041eebau) != 0u) {
        fill_bytes_b3fb0(0x0041ec8bu, 0u, 10u);
        fill_bytes_b3fb0(g_gui_screen + 0x63u, 0u, 10u);
        EF_U16(0x0041eebau) = 0u;
    }
    collect_gui_window_list(0x63u, 0x0041ec8bu, 0x00192efcu, 0x00192f40u);
}

/* 0xf7a30, 82 bytes. "esg": icon +0x85 bits 0-4. */
void set_gui_esg_f7a30(void)
{
    uint8_t value;

    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    value = (uint8_t)(g_cfg_value & 0x1fu);
    EF_U8(g_gui_screen + 0x85u) = (uint8_t)((EF_U8(g_gui_screen + 0x85u) & 0xe0u) | value);
    EF_U8(0x0041ecadu) = (uint8_t)((EF_U8(0x0041ecadu) & 0xe0u) | value);
}

/* 0xf7a84, 27 bytes. "Selected": starts selected. */
void set_gui_selected_f7a84(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U8(g_gui_screen + 0x1du) |= 0x01u;
}

/* 0xf7aa0, 34 bytes. "Disable": this and later icons start disabled. */
void set_gui_disabled_f7aa0(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U8(g_gui_screen + 0x1du) |= 0x40u;
    g_gui_new_control_flags |= 0x40u;
}

/* 0xf7ac4, 25 bytes. "Enable": later icons start enabled. */
void set_gui_enabled_f7ac4(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    g_gui_new_control_flags &= 0xbfu;
}

/* 0xf7b5c, 108 bytes. "Data": a private copy of the text at +0x87. */
void set_gui_data_f7b5c(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U32(g_gui_screen + 0x87u) = alloc_zeroed_ab840(strlen_ds(CFG_TEXT) + 1u);
    if (EF_U32(g_gui_screen + 0x87u) == 0u)
        GUI_REPORT1(0x00192fc0u, CFG_TEXT);
    copy_string_9d749(EF_U32(g_gui_screen + 0x87u), CFG_TEXT);
    EF_U32(0x0041ecafu) = EF_U32(g_gui_screen + 0x87u);
}

/* 0xf7cb8, 92 bytes. "Include": queue another definition file (16 at
 * most, 9-byte names at 0x41e8d0). */
void queue_gui_include_f7cb8(void)
{
    uint16_t count;

    if (EF_U16(0x0041eec4u) >= 0x10u)
        GUI_REPORT2(0x00193004u, g_cfg_file_name, CFG_LINE);
    count = EF_U16(0x0041eec4u);
    EF_U16(0x0041eec4u) = (uint16_t)(count + 1u);
    copy_string_9d749(0x0041e8d0u + (uint32_t)count * 9u, CFG_TEXT);
}

/* 0xf7d14, 112 bytes. "Task"/"Screen": like Data, with +0x8b type 1. */
void set_gui_task_f7d14(void)
{
    ef_addr32 icon;

    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U32(g_gui_screen + 0x87u) = alloc_zeroed_ab840(strlen_ds(CFG_TEXT) + 1u);
    if (EF_U32(g_gui_screen + 0x87u) == 0u)
        GUI_REPORT1(0x00193030u, CFG_TEXT);
    icon = g_gui_screen;
    EF_U8(icon + 0x8bu) = (uint8_t)((EF_U8(icon + 0x8bu) & 0xf0u) | 1u);
    copy_string_9d749(EF_U32(icon + 0x87u), CFG_TEXT);
}

/* Give the icon a text buffer of CFG_VALUE characters (at most 0x80). */
static void allocate_gui_icon_text(ef_addr32 twice_format, ef_addr32 long_format,
                                   ef_addr32 failed_format, uint8_t with_place)
{
    ef_addr32 icon = g_gui_screen;

    if (EF_U32(icon + 0x27u) != 0u) {
        if (with_place)
            GUI_REPORT3(twice_format, g_cfg_file_name, CFG_LINE, icon + 0x3fu);
        else
            GUI_REPORT1(twice_format, icon + 0x3fu);
    }
    if ((int32_t)g_cfg_value > 0x80)
        GUI_REPORT4(long_format, g_cfg_file_name, CFG_LINE, g_gui_screen + 0x3fu, 0x80u);
    icon = g_gui_screen;
    EF_U32(icon + 0x27u) = alloc_zeroed_ab840(g_cfg_value + 1u);
    if (EF_U32(icon + 0x27u) == 0u) {
        if (with_place)
            GUI_REPORT3(failed_format, g_cfg_file_name, CFG_LINE, icon + 0x3fu);
        else
            GUI_REPORT1(failed_format, icon + 0x3fu);
    }
    icon = g_gui_screen;
    EF_U8(EF_U32(icon + 0x27u)) = 0u;
    EF_U16(icon + 0x3du) = (uint16_t)g_cfg_value;
}

/* 0xf7d84, 257 bytes. "Editable": an editable text of CFG_VALUE
 * characters; later icons get the same (defaults flag 0x10). */
void set_gui_editable_f7d84(void)
{
    ef_addr32 icon;

    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    allocate_gui_icon_text(0x0019306cu, 0x001930bcu, 0x00193104u, 1u);
    icon = g_gui_screen;
    EF_U8(icon + 0x1du) |= 0x10u;
    EF_U16(icon + 0x08u) = 0x10u;
    EF_U16(0x0041ec30u) = 0x10u;
    EF_U16(0x0041ec65u) = (uint16_t)g_cfg_value;
    g_gui_new_control_flags |= 0x10u;
}

/* 0xf7e88, 194 bytes. "TextLen": a fixed text buffer (defaults flag
 * 0x20). */
void set_gui_text_length_f7e88(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    allocate_gui_icon_text(0x00193168u, 0x001931a0u, 0x001931e8u, 0u);
    EF_U16(0x0041ec65u) = (uint16_t)g_cfg_value;
    g_gui_new_control_flags |= 0x20u;
}

/* 0xf7f4c, 34 bytes. "EditableOff". */
void clear_gui_editable_f7f4c(void)
{
    EF_U16(0x0041ec65u) = 0u;
    EF_U16(0x0041ec30u) = 0u;
    g_gui_new_control_flags &= 0xefu;
}

/* 0xf7f70, 27 bytes. "TextLenOff". */
void clear_gui_text_length_f7f70(void)
{
    EF_U16(0x0041ec65u) = 0u;
    g_gui_new_control_flags &= 0xdfu;
}

/* 0xf7f8c, 129 bytes. "TextPos": +0x1c bits 0-1 horizontal and bits 2-3
 * vertical text alignment, from value bits 0-1 and 2-3. */
void set_gui_text_position_f7f8c(void)
{
    uint8_t across;
    uint8_t down;
    ef_addr32 icon;

    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    across = (uint8_t)(g_cfg_value & 3u);
    down = (uint8_t)((((int32_t)(g_cfg_value & 0x0cu) >> 2) & 3) << 2);
    icon = g_gui_screen;
    EF_U8(icon + 0x1cu) = (uint8_t)((EF_U8(icon + 0x1cu) & 0xfcu) | across);
    EF_U8(icon + 0x1cu) = (uint8_t)((EF_U8(icon + 0x1cu) & 0xf3u) | down);
    EF_U8(0x0041ec44u) = (uint8_t)((EF_U8(0x0041ec44u) & 0xfcu) | across);
    EF_U8(0x0041ec44u) = (uint8_t)((EF_U8(0x0041ec44u) & 0xf3u) | down);
}

/* 0xf8094, 39 bytes. "Return": value returned by the icon (+0x6d). */
void set_gui_return_value_f8094(void)
{
    if (g_gui_section != GUI_CONTEXT_ICON)
        format_global_option_line();
    EF_U32(0x0041ec95u) = g_cfg_value;
    EF_U32(g_gui_screen + 0x6du) = g_cfg_value;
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
        format_global_option_line();
    if (g_cfg_text_length < 2u) {
        uint8_t ch = EF_U8(CFG_TEXT);

        for (i = 0u; EF_U8(0x0015b62cu + i) != 0xffu; ++i) {
            if (EF_U8(0x0015b62cu + i) == ch) {
                EF_U8(g_gui_screen + 0x99u) = (uint8_t)i;
                return;
            }
        }
        for (i = 0u; EF_U8(0x0015b6adu + i) != 0xffu; ++i) {
            if (EF_U8(0x0015b6adu + i) == ch) {
                EF_U8(g_gui_screen + 0x99u) = (uint8_t)i;
                return;
            }
        }
        return;
    }
    for (i = 0u; EF_U8(0x00161ebcu + i * 5u) != 0u; ++i) {
        if (ascii_stricmp_9d524(CFG_TEXT, EF_U32(0x00161eb8u + i * 5u)) == 0) {
            EF_U8(g_gui_screen + 0x99u) = EF_U8(0x00161ebcu + i * 5u);
            return;
        }
    }
}

/* 0xf7ca4, 18 bytes. "SKey": a hot key that also works with shift. */
void set_gui_shift_key_f7ca4(void)
{
    set_gui_key_f7bc8();
    EF_U8(g_gui_screen + 0x8cu) |= 0x20u;
}

/* 0xabd2c, 184 bytes. "Help": a private copy of the help text for the
 * window (+0xcc) or the icon (+0x95); elsewhere it is a stray key. */
void set_gui_help_abd2c(void)
{
    ef_addr32 help;

    switch (g_gui_section) {
    case GUI_CONTEXT_WINDOW:
        help = alloc_zeroed_ab840((uint32_t)g_cfg_text_length + 2u);
        EF_U32(g_gui_window + 0xccu) = help;
        if (help == 0u)
            GUI_REPORT1(0x0018da94u, g_gui_window);
        copy_string_9d749(EF_U32(g_gui_window + 0xccu), CFG_TEXT);
        break;
    case GUI_CONTEXT_ICON:
        help = alloc_zeroed_ab840((uint32_t)g_cfg_text_length + 2u);
        EF_U32(g_gui_screen + 0x95u) = help;
        if (help == 0u)
            GUI_REPORT2(0x0018dad0u, g_gui_screen + 0x3fu, g_gui_window);
        copy_string_9d749(EF_U32(g_gui_screen + 0x95u), CFG_TEXT);
        break;
    default:
        report_gui_stray_parameter_f60fc();
        break;
    }
}
