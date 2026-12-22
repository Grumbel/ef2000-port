/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_gui_report.h"

/* Notify routines of the GUI definition reader (descriptor table
 * 0x161fb8). The first pass over a definition file only counts windows,
 * definition entries and text bytes so the reader can size its tables:
 *   word 0x41eed8  windows seen, names copied to 17-byte slots at 0x41efa9
 *   word 0x41eed0  definition entries (icons, titles, scroll bars, ...)
 *   word 0x41eece  icons reported by PReportIcons
 *   dword 0x41ecd0 text bytes, each string with its terminator
 * The settings parser leaves the value text at 0x4643b7, its length in
 * word 0x464394 and a routine value in 0x464388. */

#define GUI_WINDOW_LIMIT 0x28u

/* 0xf5fb0, 75 bytes. "Window"/"Menu": count the window and keep its name.
 * Past 0x28 windows the error hook reports "Too many windows". */
void count_gui_window_f5fb0(void)
{
    uint16_t count = (uint16_t)(g_ui_state_word_41eed8 + 1u);

    g_ui_state_word_41eed8 = count;
    if (count > GUI_WINDOW_LIMIT)
        GUI_REPORT1(0x00192ba4u, GUI_WINDOW_LIMIT);
    count = g_ui_state_word_41eed8;
    copy_string_9d749(0x0041efa9u + (uint32_t)count * 17u, 0x004643b7u);
}

/* 0xf5ffc, 0xf6024, 0xf604c, 37 bytes each. Store the parsed routine in
 * the current callback record (21 bytes per g_registered_callback_count)
 * at +0, +4 or +8. */
void store_gui_routine0_f5ffc(void)
{
    EF_U32(0x0041e969u + (uint32_t)g_registered_callback_count * 21u) = g_cfg_routine;
}

void store_gui_routine1_f6024(void)
{
    EF_U32(0x0041e96du + (uint32_t)g_registered_callback_count * 21u) = g_cfg_routine;
}

void store_gui_routine2_f604c(void)
{
    EF_U32(0x0041e971u + (uint32_t)g_registered_callback_count * 21u) = g_cfg_routine;
}

/* 0xf6074, 8 bytes. "Icon", "back", "close", ...: one more entry. */
void count_gui_entry_f6074(void)
{
    g_ui_state_word_41eed0 = (uint16_t)(g_ui_state_word_41eed0 + 1u);
}

/* 0xf607c, 42 bytes. "title": an entry plus its non-empty text. */
void count_gui_title_f607c(void)
{
    uint16_t length = g_cfg_text_length;

    if (length != 0u)
        g_ui_state_dword_41ecd0 += (uint32_t)length + 1u;
    g_ui_state_word_41eed0 = (uint16_t)(g_ui_state_word_41eed0 + 1u);
}

/* 0xf60a8, 35 bytes. "Text": text bytes of the current entry. */
void count_gui_text_f60a8(void)
{
    uint16_t length = g_cfg_text_length;

    if (length != 0u)
        g_ui_state_dword_41ecd0 += (uint32_t)length + 1u;
}

/* 0xf60cc, 35 bytes. "Submenu": an entry with the ">" marker text. */
void count_gui_submenu_f60cc(void)
{
    g_ui_state_dword_41ecd0 += strlen_ds(0x00192be4u) + 1u;
    g_ui_state_word_41eed0 = (uint16_t)(g_ui_state_word_41eed0 + 1u);
}

/* 0xf60f0, 9 bytes. "xscroll"/"yscroll": a scroll bar takes five entries. */
void count_gui_scroll_f60f0(void)
{
    g_ui_state_word_41eed0 = (uint16_t)(g_ui_state_word_41eed0 + 5u);
}

/* 0xf60fc, 38 bytes. Report a parameter outside any icon or window. */
void report_gui_stray_parameter_f60fc(void)
{
    GUI_REPORT3(0x00192be8u, g_cfg_file_name, (uint32_t)g_cfg_line_number,
                0x00464396u);
}

/* 0xa6a90, 33 bytes. "PReportIcons": report the entry and icon counts. */
void report_gui_counts_a6a90(void)
{
    GUI_REPORT2(0x0018d14cu, (uint32_t)g_ui_state_word_41eed0,
                (uint32_t)g_ui_state_word_41eece);
}
