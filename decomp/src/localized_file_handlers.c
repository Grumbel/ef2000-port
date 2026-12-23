/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x9cf2c, 72 bytes. Construct the selected-language candidate path.
 * FRAME is the destination in the caller's 0x90-byte local buffer.
 * If NAME already starts with the default directory, do not duplicate it. */
void build_localized_path_9cf2c(ef_addr32 frame, ef_addr32 name)
{
    ef_addr32 suffix = name;
    uint32_t prefix_length = g_localized_default_prefix_length;
    if (prefix_length != 0 &&
        compare_strings_e5c03(name, 0x0040d0c0u, prefix_length) == 0)
        suffix += g_localized_default_prefix_length;
    copy_string_9d749(frame, 0x0040d150u);
    (void)strcat_9ca57(frame, suffix);
}

/* Shared with the Linux probe, which supplies a guest-memory frame. These
 * helpers are not original guest entry points or extra guest arguments. */
uint32_t size_localized_file_in_frame(ef_addr32 name, ef_addr32 frame)
{
    uint32_t size;
    build_localized_path_9cf2c(frame, name);
    size = find_in_archives_9cb20(frame);
    if (size == 0)
        size = find_in_archives_9cb20(name);
    return size;
}

uint32_t load_localized_file_in_frame(ef_addr32 name, ef_addr32 dest,
                                      ef_addr32 frame)
{
    build_localized_path_9cf2c(frame, name);
    if (find_in_archives_9cb20(frame) != 0)
        return try_handlers_9cbc4(frame, dest);
    return try_handlers_9cbc4(name, dest);
}

/* 0x9cf74,48 bytes. EAX name, EAX size, all non-EAX GPRs preserved.
 * The unchecked 144-byte local is uninitialized in the original. */
uint32_t size_localized_file_9cf74(ef_addr32 name)
{
    uint8_t frame[144];
    return size_localized_file_in_frame(name, ef_guest_address(frame));
}

/* 0x9cfa4,56 bytes. EAX name, EDX destination, AL success; preserves
 * EBX/ECX/ESI/EDI/EBP. In particular ECX survives the read callback. */
uint8_t load_localized_file_9cfa4(ef_addr32 name, ef_addr32 dest)
{
    uint8_t frame[144];
    return (uint8_t)load_localized_file_in_frame(name, dest,
                                               ef_guest_address(frame));
}

/* 0xea4c0, 75 bytes. Rewrite a "$...:...$" template in place. */
void rewrite_template_ea4c0(void)
{
    ef_addr32 start = find_char(0x001329ecu, 0x24);
    ef_addr32 colon;
    ef_addr32 dollar;
    if (start == 0)
        return;
    colon = find_char(start, 0x3a);
    if (colon == 0)
        return;
    copy_string_9d749(start, colon + 2u);
    dollar = find_char(start, 0x24);
    if (dollar == 0)
        return;
    copy_string_9d749(dollar - 1u, dollar + 1u);
}
