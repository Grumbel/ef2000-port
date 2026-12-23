/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

extern char g_iff_stripped_extension[5];
extern char g_iff_primary_directory[10];
extern char g_iff_secondary_directory[10];
#ifdef EF_DECOMP_NATIVE
#define g_iff_stripped_extension 0x0018ee2cu
#define g_iff_primary_directory 0x0018ee34u
#define g_iff_secondary_directory 0x0018ee40u
#endif
#ifdef EF_DECOMP_NATIVE
#define g_pattern_file_prefix 0x00190ad4u
#define g_pattern_size_error 0x00190ad8u
#define g_pattern_default_text EF_U32(0x0015f934u)
#define g_pattern_entry_count EF_U32(0x0015f93cu)
#define g_pattern_table_block EF_U32(0x0015f940u)
#define g_pattern_counts 0x00431ed0u
#define g_pattern_script_sections 0x0015f944u
#else
extern char g_pattern_file_prefix[4];
extern char g_pattern_size_error[22];
extern ef_addr32 g_pattern_default_text;
extern uint32_t g_pattern_entry_count;
extern ef_addr32 g_pattern_table_block;
extern uint8_t g_pattern_counts[32];
extern uint8_t g_pattern_script_sections[];
#endif
#define PATTERN_COUNT_BYTES 32u

typedef struct {
    char text[0x400];
    char path[0x90];
} ef_pattern_file_work;

EF_STATIC_ASSERT(pattern_path_offset, offsetof(ef_pattern_file_work, path) == 0x400);
EF_STATIC_ASSERT(pattern_work_size, sizeof(ef_pattern_file_work) == 0x490);

/* 0xc3364. Look for an IFF file by name and in the two fallback directories. */
uint32_t find_data_size_c3364(ef_addr32 buf, ef_addr32 name)
{
    uint32_t size;
    copy_string_9d749(buf, name);
    lowercase_string(buf);
    if (strstr_e7d27(buf, ef_guest_address(g_iff_stripped_extension)) != 0u)
        EF_U8(buf + strlen_ds(buf) - 4u) = 0u;
    copy_string_9d749(buf, name);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, buf);
    g_iff_file_size = size;
    if (size != 0u)
        return size;
    build_default_path_9c980(buf);
    if (EF_U8(buf) != 0u)
        strcat_9ca57(buf, ef_guest_address(g_iff_primary_directory));
    strcat_9ca57(buf, name);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, buf);
    g_iff_file_size = size;
    if (size != 0u)
        return size;
    build_default_path_9c980(buf);
    if (EF_U8(buf) != 0u)
        strcat_9ca57(buf, ef_guest_address(g_iff_secondary_directory));
    strcat_9ca57(buf, name);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, buf);
    g_iff_file_size = size;
    if (size != 0u)
        return size;
    copy_string_9d749(buf, name);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, buf);
    g_iff_file_size = size;
    return size;
}

/* 0xe4010. Parse a replacement pattern file or its embedded defaults. */
void load_pattern_file_e4010(uint32_t name)
{
    ef_pattern_file_work work;
    uint32_t t = (uint32_t)(uintptr_t)work.text;
    uint32_t p = (uint32_t)(uintptr_t)work.path;
    uint32_t size, old;
    build_default_path_9c980(p);
    strcat_9ca57(p, ef_guest_address(g_pattern_file_prefix));
    strcat_9ca57(p, name);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, p);
    if (size != 0u) {
        if (size > 0x3ffu)
            guest_callptr1_x(g_gui_error_hook, ef_guest_address(g_pattern_size_error));
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, t);
        ((char *)&work)[size] = 0;
    } else {
        copy_string_9d749(t, g_pattern_default_text);
    }
    old = g_pattern_table_block;
    g_pattern_entry_count = 0u;
    if (old != 0u)
        tail_jump_c3f80(old);
    g_pattern_table_block = 0u;
    fill_bytes_b3fb0(ef_guest_address(g_pattern_counts), 0u, PATTERN_COUNT_BYTES);
    run_text_script_1093d8(t, ef_guest_address(g_pattern_script_sections), 7u);
    init_pattern_buffer_e40e4();
}

/* 0xe3eec, 12 bytes. [loadsetupsupershape] section handler: word 0x132ad2
 * takes the 0x9ddfc result for the line. */
void load_setup_supershape_e3eec(ef_addr32 line)
{
    g_setup_shape_page = (uint16_t)call_9de08_9ddfc(line);
}

/* 0xe3ef8, 5 bytes. [preloadsupershapes] section handler: tail jump to
 * 0x9ddfc with the line. */
uint32_t preload_supershapes_e3ef8(ef_addr32 line)
{
    return call_9de08_9ddfc(line);
}

/* 0xe3ffc, 20 bytes. Copy a name to the scratch string and run 0x107310. */
void set_scratch_name_e3ffc(ef_addr32 name)
{
    copy_string_9d749(0x0017d368u, name);
    guest_fn_107310_s();
}
