/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Paths joined and split. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x8fd70, 55 bytes. Build a path from the default directory and three parts. */
void build_path_8fd70(ef_addr32 buffer, ef_addr32 first, ef_addr32 second, ef_addr32 third)
{
    copy_string_9d749(buffer, guest_fn_9c858(0x0018aa6cu));
    guest_fn_9ca57(buffer, first);
    guest_fn_9ca57(buffer, second);
    guest_fn_9ca57(buffer, third);
}

/* 0xe7cec, 59 bytes. Build a path from the default directory plus two parts, appending the third part unless it equals the string at 0x190c50. */
void build_path_with_name_e7cec(ef_addr32 part_a, ef_addr32 part_b, ef_addr32 name, ef_addr32 buffer)
{
    build_default_path_9c980(buffer);
    guest_fn_9ca57(buffer, part_a);
    guest_fn_9ca57(buffer, part_b);
    if ((uint32_t)guest_strcmp(name, 0x00190c50u) != 0)
        append_two_e7cd0(buffer, name);
}

/* 0xe7fc0, 263 bytes. _splitpath: normalise '/' to '\\' in place and split into drive, directory, name and extension (each output optional). */
void split_path_e7fc0(ef_addr32 path, ef_addr32 drive, ef_addr32 dir, ef_addr32 name, ef_addr32 ext)
{
    ef_addr32 p;
    ef_addr32 colon;
    ef_addr32 base;
    ef_addr32 dot;

    for (p = path; EF_U8(p) != 0; p++) {
        if (EF_U8(p) == 0x2f)
            EF_U8(p) = 0x5c;
    }
    colon = find_char(path, 0x3a);
    if (colon != 0) {
        colon++;
        if (drive != 0) {
            uint32_t n = colon - path;
            copy_padded(drive, path, n);
            EF_U8(drive + n) = 0;
        }
        path = colon;
    } else if (drive != 0) {
        EF_U8(drive) = 0;
    }
    base = find_last_char(path, 0x5c);
    if (base == 0)
        base = find_char(path, 0x3a);
    if (base == 0) {
        base = path;
        if (dir != 0)
            EF_U8(dir) = 0;
    } else {
        base++;
        if (dir != 0) {
            uint8_t saved = EF_U8(base);
            EF_U8(base) = 0;
            copy_string_9d749(dir, path);
            EF_U8(base) = saved;
        }
    }
    dot = find_last_char(base, 0x2e);
    if (dot == 0) {
        if (name != 0)
            copy_string_9d749(name, base);
        if (ext != 0)
            EF_U8(ext) = 0;
    } else {
        EF_U8(dot) = 0;
        if (name != 0)
            copy_string_9d749(name, base);
        EF_U8(dot) = 0x2e;
        if (ext != 0)
            copy_string_9d749(ext, dot);
    }
}

/* 0xe80d0, 202 bytes. _makepath: join drive, directory, name and extension into path, adding the missing separators and normalising '/' to '\\'. */
void make_path_e80d0(ef_addr32 path, ef_addr32 drive, ef_addr32 dir, ef_addr32 name, ef_addr32 ext)
{
    ef_addr32 p;

    EF_U8(path) = 0;
    if (drive != 0 && EF_U8(drive) != 0) {
        guest_fn_9ca57(path, drive);
        if (EF_U8(path + strlen_ds(path) - 1u) != 0x3a)
            guest_fn_9ca57(path, 0x00190c5cu);
    }
    if (dir != 0 && EF_U8(dir) != 0) {
        guest_fn_9ca57(path, dir);
        for (p = path; EF_U8(p) != 0; p++) {
            if (EF_U8(p) == 0x2f)
                EF_U8(p) = 0x5c;
        }
        if (EF_U8(path + strlen_ds(path) - 1u) != 0x5c)
            guest_fn_9ca57(path, 0x00190c60u);
    }
    if (name != 0 && EF_U8(name) != 0) {
        guest_fn_9ca57(path, name);
        if (ext != 0 && EF_U8(ext) != 0) {
            if (EF_U8(ext) != 0x2e)
                guest_fn_9ca57(path, 0x00190c64u);
            guest_fn_9ca57(path, ext);
        }
    }
}

/* 0xea17c, 36 bytes. Build a path from a record's first name, an extra part and the record's second name. */
void build_path_from_record_ea17c(ef_addr32 buffer, ef_addr32 record, ef_addr32 extra)
{
    build_path_9c9c0(buffer, EF_U32(record + 4u));
    guest_fn_9ca57(buffer, extra);
    guest_fn_9ca57(buffer, EF_U32(record + 8u));
}

/* 0x9c9c0, 86 bytes. Build a search path: default directory + separator + name. */
void build_path_9c9c0(ef_addr32 buffer, ef_addr32 name)
{
    ef_addr32 directory;

    EF_U8(buffer) = 0;
    if (g_temporary_directory == 0)
        g_temporary_directory = guest_fn_9c858(0x0018b154u);
    directory = g_temporary_directory;
    if (directory != 0) {
        copy_string_9d749(buffer, directory);
        guest_fn_9ca57(buffer, 0x0018b158u);
    }
    guest_fn_9ca57(buffer, name);
    guest_fn_eb478(buffer);
}

/* 0x9dc88,110 bytes. Lower-case at most eight base-name characters and
 * build the path. EBX is an output: caller 9de22 retains its high word
 * while replacing BH/BL in the size calculation, later narrowed to BX. */
uint32_t append_base_name_9dc88(ef_addr32 scratch, ef_addr32 path, ef_addr32 name)
{
    int16_t i = 0;
    uint32_t returned_bx = name;

    for (;;) {
        uint8_t c = EF_U8(name + (uint32_t)(int32_t)i);

        if (c == 0)
            break;
        returned_bx = c;
        if (c == 0x2e || (int32_t)i == 8)
            break;
        if (c >= 0x41 && c <= 0x5a)
            c = (uint8_t)(c + 0x20);
        returned_bx = (uint32_t)(int32_t)i;
        i++;
        EF_U8(scratch + returned_bx) = c;
    }
    EF_U8(scratch + (uint32_t)(int32_t)i) = 0;
    copy_string_9d749(path, 0x0041719au);
    guest_fn_9ca57(path, scratch);
    guest_fn_9ca57(path, 0x0018b2a0u);
    return returned_bx;
}

/* 0xeabe8, 93 bytes. Build the data file path from the default path, a name and a suffix. */
void build_data_path_eabe8(ef_addr32 name)
{
    build_default_path_9c980(0x004644f0u);
    guest_fn_9ca57(0x004644f0u, 0x0019157cu);
    guest_fn_9ca57(0x004644f0u, name);
    guest_fn_9ca57(0x004644f0u, 0x00191584u);
#ifdef EF_DECOMP_NATIVE
    if (!guest_callptr_eax_ret_x(g_resource_size_hook, 0x004644f0u))
#else
    if (guest_callptr_eax_ret_x(g_resource_size_hook, 0x004644f0u) == 0)
#endif
        guest_report_parser_enum_error(0x0019158cu, 0x004644f0u, 0);
}

/* 0xabaf0, 13 bytes. Build the default path into a buffer. */
void build_default_path_abaf0(ef_addr32 buffer)
{
    build_path_9c9c0(buffer, 0x0018da80u);
}

/* 0xd7070, 20 bytes. */
ef_addr32 build_path_d7070(ef_addr32 second)
{
    build_path_d7040(0x00420e11u, second);
    return 0x00420e11u;
}

/* 0x9c980, 63 bytes. Build the default path string in buffer. */
void build_default_path_9c980(ef_addr32 buffer)
{
    EF_U8(buffer) = 0;
    if (g_temporary_directory == 0)
        g_temporary_directory = guest_fn_9c858_arg(0x0018b154u);
    if (g_temporary_directory != 0)
        copy_string_9d749(buffer, g_temporary_directory);
    guest_fn_eb478(buffer);
}

/* 0xd7040, 47 bytes. Build "<default path><first><second>" with a fixed separator. */
void build_path_d7040(ef_addr32 buffer, ef_addr32 second)
{
    build_default_path_9c980(buffer);
    guest_fn_9ca57(buffer, 0x0018f984u);
    guest_fn_9ca57(buffer, second);
    guest_fn_9ca57(buffer, 0x0018f990u);
}
