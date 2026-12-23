/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Five numbered output files and their names. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa7900, 72 bytes. Open a resource through the first free one of five slots (name A). */
int32_t open_slot_a7900(uint32_t stack_arg)
{
    uint32_t i;

    for (i = 0; i < 5; i++) {
        if (EF_U32(0x001371a4u + i * 4u) == 0) {
            uint32_t h = guest_fn_bc36a_w(stack_arg, 0x0018d52cu);
            EF_U32(0x001371a4u + i * 4u) = h;
            if (h == 0)
                return -1;
            return (int32_t)(i + 0x64u);
        }
    }
    return -1;
}

/* 0xa7948, 72 bytes. Open a resource through the first free one of five slots (name B). */
int32_t open_slot_a7948(uint32_t stack_arg)
{
    uint32_t i;

    for (i = 0; i < 5; i++) {
        if (EF_U32(0x001371a4u + i * 4u) == 0) {
            uint32_t h = guest_fn_bc36a_w(stack_arg, 0x0018d530u);
            EF_U32(0x001371a4u + i * 4u) = h;
            if (h == 0)
                return -1;
            return (int32_t)(i + 0x64u);
        }
    }
    return -1;
}

/* 0xbc471, 105 bytes. Build a temp file name "t" + four hex digits + "_" + two hex digits + ".tmp". */
void make_temp_name_bc471(ef_addr32 name, uint32_t index)
{
    uint32_t id = guest_fn_fa89a_x();
    uint32_t pos;

    EF_U8(name) = 't';
    for (pos = 4; pos != 0; pos--) {
        EF_U8(name + pos) = (uint8_t)guest_fn_bc465_x(id & 0xfu);
        id >>= 4;
    }
    EF_U8(name + 5u) = '_';
    EF_U8(name + 6u) = (uint8_t)guest_fn_bc465_x((index >> 4) & 0xfu);
    EF_U8(name + 8u) = '.';
    EF_U8(name + 9u) = 't';
    EF_U8(name + 0xau) = 'm';
    EF_U8(name + 0xbu) = 'p';
    EF_U8(name + 0xcu) = 0;
    EF_U8(name + 7u) = (uint8_t)guest_fn_bc465_x(index & 0xfu);
}

/* 0xcac, 38 bytes. Open a file through 0x9c2d3 and abort when it fails. */
uint32_t open_checked_cac(uint32_t name, uint32_t mode)
{
    uint32_t handle = guest_fn_9c2d3(name, mode);

    if (handle == 0xffffffffu)
        ui_report_missing_record(0x0017f1a4u);
    return handle;
}

/* 0xa7990, 65 bytes. Close a handle (100..105) and clear its slot. */
void close_handle_a7990(uint32_t stack_handle)
{
    uint32_t index = stack_handle;

    if ((int32_t)index < 0x64 || (int32_t)index > 0x69 || EF_U32(0x00137014u + index * 4u) == 0)
        ui_report_missing_record(0x0018d534u);
    guest_fn_bc421(EF_U32(0x00137014u + index * 4u));
    EF_U32(0x001371a4u + (index - 0x64u) * 4u) = 0;
}

/* 0xa79d4, 69 bytes. Read from a handle (100..105). */
uint32_t read_handle_a79d4(uint32_t stack_handle, uint32_t stack_count, uint32_t stack_buffer)
{
    if ((int32_t)stack_handle < 0x64 || (int32_t)stack_handle > 0x69
        || EF_U32(0x00137014u + stack_handle * 4u) == 0)
        ui_report_missing_record(0x0018d534u);
    return guest_fn_f1d90(stack_buffer, 1, stack_count, EF_U32(0x001371a4u + (stack_handle - 0x64u) * 4u));
}

/* 0xa7a1c, 69 bytes. Write to a handle (100..105). */
uint32_t write_handle_a7a1c(uint32_t stack_handle, uint32_t stack_count, uint32_t stack_buffer)
{
    if ((int32_t)stack_handle < 0x64 || (int32_t)stack_handle > 0x69
        || EF_U32(0x00137014u + stack_handle * 4u) == 0)
        ui_report_missing_record(0x0018d534u);
    return guest_fn_f1f5a(stack_buffer, 1, stack_count, EF_U32(0x001371a4u + (stack_handle - 0x64u) * 4u));
}

/* 0xa7a64, 77 bytes. Seek a handle (100..105) and flush it. */
void seek_handle_a7a64(uint32_t first, uint32_t second, uint32_t handle)
{
    if ((int32_t)handle < 0x64 || (int32_t)handle > 0x69 || EF_U32(0x00137014u + handle * 4u) == 0)
        ui_report_missing_record(0x0018d534u);
    guest_fn_f2183(EF_U32(0x001371a4u + (handle - 0x64u) * 4u), first, second);
    guest_fn_f227f(EF_U32(0x001371a4u + (handle - 0x64u) * 4u));
}

/* 0xa7b3c, 42 bytes. File size: open the named file in a handle slot, seek to its end, close it and return the end position, or -1 when it cannot be opened (stack argument, callee cleans up). */
int32_t file_size_a7b3c(ef_addr32 name)
{
    int32_t handle;
    int32_t size;
    handle = open_slot_a7900(name);
    if (handle == -1)
        return handle;
    size = (int32_t)seek_end_a7ae0((uint32_t)handle, 0);
    close_handle_a7990((uint32_t)handle);
    return size;
}

/* 0xa7ab4, 18 bytes. Seek a handle to its start. */
uint32_t seek_start_a7ab4(uint32_t stack_a, uint32_t stack_b)
{
    return guest_fn_a7a64_r(stack_b, 0, stack_a);
}

/* 0xa7ac8, 21 bytes. Seek a handle relative to the current position. */
uint32_t seek_current_a7ac8(uint32_t stack_a, uint32_t stack_b)
{
    return guest_fn_a7a64_r(stack_b, 1, stack_a);
}

/* 0xa7ae0, 21 bytes. Seek a handle to its end (returns the size). */
uint32_t seek_end_a7ae0(uint32_t stack_a, uint32_t stack_b)
{
    return guest_fn_a7a64_r(stack_b, 2, stack_a);
}

/* 0xa7b70, 16 bytes. */
ef_addr32 default_path_a7b70(void)
{
    build_default_path_9c980(0x00419560u);
    return 0x00419560u;
}
