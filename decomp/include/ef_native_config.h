/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_CONFIG_H
#define EF_NATIVE_CONFIG_H

/* Map the parser's named globals into the same bounded guest RAM used
 * by startup and the option callbacks. Never truncate a host pointer. */
#include "ef_mem.h"

#define g_cfg_current_language EF_U8(0x00464439u)
#define g_cfg_cursor EF_U32(0x00464384u)
#define g_cfg_descriptors EF_U32(0x00464380u)
#define g_cfg_file_name EF_U32(0x00464390u)
#define g_cfg_key_addr 0x00464396u
#define g_cfg_key ((uint8_t *)ef_guest_memory_ptr(g_cfg_key_addr))
#define g_cfg_language EF_U8(0x00464438u)
#define g_cfg_line_number EF_U16(0x0016007cu)
#define g_cfg_routine EF_U32(0x00464388u)
#define g_cfg_text_addr 0x004643b7u
#define g_cfg_text ((uint8_t *)ef_guest_memory_ptr(g_cfg_text_addr))
#define g_cfg_text_length EF_U16(0x00464394u)
#define g_cfg_value EF_U32(0x0046438cu)
#define g_character_class_table_addr 0x195af0u
#define g_character_class_table ((uint8_t *)ef_guest_memory_ptr(g_character_class_table_addr))
#define g_clock_callback EF_U32(0x0015b620u)
#define g_gui_error_hook EF_U32(0x00132a74u)
#define g_mode_input_enabled_a EF_U8(0x0015bac6u)
#define g_mode_input_enabled_b EF_U8(0x0015bac7u)
#define g_sound_effects_on EF_U8(0x0012b070u)
#define g_tactical_indicator_source EF_U8(0x001a5c0bu)
#define g_ui_status_flag_a EF_U8(0x00420e10u)
#define g_ui_status_flag_b EF_U8(0x00420a71u)
#define g_ui_status_flag_c EF_U8(0x00420a72u)

void native_config_boundary(void);
/* Nonzero when the last failed config line was one the original reports
 * through 0xe8784 and skips; other native failures are unsupported. */
uint8_t native_config_line_reported(void);
#endif
