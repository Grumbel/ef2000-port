/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The string pool, its file and the status text. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x7a4a4, 106 bytes. Load the mission text into the arena: the file "dat"
 * in a quick mission, else reserve 0x4000 bytes. */
void load_mission_text(void)
{
    if ((uint32_t)g_quick_mission_flag != 0) {
        ef_addr32 text = build_status_description(0x00187ba8u);
        uint32_t length = guest_callptr_eaxedx_ret_x(g_resource_size_hook, text, 0u);
        ef_addr32 copy;

        if (length == 0)
            guest_report_parser_enum_error(0x00187bacu, text, 0);
        copy = arena_alloc_e2a94(length);
        g_buffer_start = copy;
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, text, copy);
    } else {
        g_buffer_start = arena_alloc_e2a94(0x4000u);
    }
    g_buffer_cursor = g_buffer_start;
}

/* 0x7a51c, 46 bytes. Append a string to the string pool at 0x1f8e94. */
void pool_append_7a51c(ef_addr32 text)
{
    copy_string_9d749(g_buffer_cursor, text);
    g_buffer_cursor = g_buffer_cursor + strlen_ds(text) + 1u;
    check_buffer_capacity();
}

/* 0x7a54c, 54 bytes. Copy the pool string into 0x1f8f14 and advance the pool. */
ef_addr32 pool_take_7a54c(void)
{
    copy_string_9d749(0x001f8f14u, g_buffer_cursor);
    g_buffer_cursor = g_buffer_cursor + strlen_ds(0x001f8f14u) + 1u;
    check_buffer_capacity();
    return 0x001f8f14u;
}

/* 0x7a5bc, 50 bytes. Write the string pool to its ".dat" file. */
void flush_pool_7a5bc(void)
{
    if ((uint32_t)g_quick_mission_flag != 0)
        return;
    (void)write_whole_file_b3d00(build_status_description(0x00187ba8u), g_buffer_start,
                                 g_buffer_cursor - g_buffer_start);
}

/* 0x7a5f0, 121 bytes. Append a word to the recorder table from the stream or a 73-byte record. */
void record_word_7a5f0(uint32_t index)
{
    if ((uint32_t)g_quick_mission_flag != 0) {
        uint16_t word = (uint16_t)buffer_read_word();
        ef_addr32 table = g_active_plane_aux;

        EF_U16(table + (uint32_t)((int32_t)(int16_t)EF_U16(table) * 6) + 6u) = word;
    } else {
        ef_addr32 table = g_active_plane_aux;
        ef_addr32 record = g_scenery_name_table + index * 73u;
        int16_t slot = (int16_t)EF_U16(table);

        EF_U16(table + (uint32_t)((int32_t)slot * 6) + 6u) = EF_U16(record + 0x3eu);
        slot = (int16_t)EF_U16(table);
        buffer_write_word((int16_t)((int32_t)EF_U32(table + (uint32_t)((int32_t)slot * 6) + 4u) >> 16));
    }
}

/* 0x7aa2c, 15 bytes. Register the status description built for the string at 0x187c00. */
void register_status_description_7aa2c(void)
{
    register_string_3c6c0(build_status_description(0x00187c00u));
}

/* 0x7a510, 10 bytes. Free the buffer at dword 0x1f8e90. */
uint32_t free_name_buffer(void)
{
    return guest_fn_e2af4(g_buffer_start);
}
