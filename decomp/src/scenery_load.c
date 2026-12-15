/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct scenery_path_parts {
    char directory[80];
    char extension[12];
    char basename[12];
    /* The unbounded splitter can spill the basename into this slot. */
    char drive[8];
} scenery_path_parts;

EF_STATIC_ASSERT(scenery_extension_offset, offsetof(scenery_path_parts, extension) == 0x50);
EF_STATIC_ASSERT(scenery_basename_offset, offsetof(scenery_path_parts, basename) == 0x5c);
EF_STATIC_ASSERT(scenery_drive_offset, offsetof(scenery_path_parts, drive) == 0x68);

EF_STATIC_ASSERT(scenery_path_parts_size, sizeof(scenery_path_parts) == 0x70);

typedef uint32_t scenery_resource_reader(ef_addr32 path, ef_addr32 buffer);
#ifdef __WATCOMC__
#pragma aux scenery_resource_reader parm [eax] [edx] value [eax] modify [eax ecx edx]
#endif

#ifndef EF_DECOMP_NATIVE
extern char g_scenery_source_path[80];
#endif
#ifndef EF_DECOMP_NATIVE
extern char g_scenery_save_path[80];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_scenery_name_slot;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_scenery_stream_slot;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_scenery_initialized;
#endif
#ifndef EF_DECOMP_NATIVE
extern ef_addr32 g_scenery_name_table;
#endif
#ifndef EF_DECOMP_NATIVE
extern int32_t g_scenery_name_count;
#endif

#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_empty_component[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_save_extension[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_low_extension[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_high_extension[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_trigger_extension[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_low_load_error[];
#endif
#ifndef EF_DECOMP_NATIVE
extern const char g_scenery_high_load_error[];
#endif

/* 0x7ab00. Prepare one scenery stream and return its slot or -1. */
uint32_t load_scenery_stream_7ab00(ef_addr32 filename)
{
    scenery_path_parts parts;
    ef_addr32 source = ef_guest_address(g_scenery_source_path);
    ef_addr32 save = ef_guest_address(g_scenery_save_path);
    ef_addr32 empty = ef_guest_address(g_scenery_empty_component);
    ef_addr32 directory = ef_guest_address(parts.directory);
    ef_addr32 extension = ef_guest_address(parts.extension);
    ef_addr32 basename = ef_guest_address(parts.basename);
    ef_addr32 drive = ef_guest_address(parts.drive);
    ef_addr32 path;
    ef_addr32 plane;
    uint32_t slot;

    clear_buffer_7a3e8();
    alloc_work_area_3c410();
    if (g_scenery_initialized == 0) {
        g_scenery_name_slot = 0;
        g_active_plane_aux = arena_take_e29e8(0xc02);
        fill_bytes_b3fb0(g_active_plane_aux, 0, 0xc02);
    }

    copy_string_9d749(source, filename);
    split_path_e7fc0(source, drive, directory, basename, extension);
    parts.basename[8] = '\0';
    make_path_e80d0(source, drive, directory, basename, extension);
    make_path_e80d0(save, empty, empty, basename,
                    ef_guest_address(g_scenery_save_extension));

    register_status_description_7aa2c();
    if (process_name_table_7a738() != 0)
        return UINT32_MAX;

    g_scenery_name_count = EF_S16(g_scenery_name_table);
    forward_value_1a2e78();
    pick_random_pair_7aa3c();

    plane = g_active_plane_low;
    path = build_status_description(ef_guest_address(g_scenery_low_extension));
    if ((uint8_t)((scenery_resource_reader *)(uintptr_t)g_resource_load_hook)(
            path, plane) == 0) {
        path = build_status_description(empty);
        guest_callptr2_x(g_gui_error_hook, ef_guest_address(g_scenery_low_load_error), path);
    }
    plane = g_active_plane_high;
    path = build_status_description(ef_guest_address(g_scenery_high_extension));
    if ((uint8_t)((scenery_resource_reader *)(uintptr_t)g_resource_load_hook)(
            path, plane) == 0) {
        guest_callptr1_x(g_gui_error_hook, ef_guest_address(g_scenery_high_load_error));
    }
    if (build_scenery_map_7a844() != 0)
        return UINT32_MAX;

    path = build_status_description(ef_guest_address(g_scenery_trigger_extension));
    activate_object_3cc94(path);
    slot = g_scenery_stream_slot++;
    release_block_12afc4();
    g_scenery_initialized = 1;
    return slot;
}
