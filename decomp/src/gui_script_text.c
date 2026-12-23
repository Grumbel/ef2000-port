/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lines, words and handlers of the GUI scripts. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xf2c78, 87 bytes. Read the next script line (after leading blanks) from dword 0x485924 into 0x485956. */
void read_script_line_f2c78(void)
{
    ef_addr32 p = g_remote_script_cursor;
    uint32_t i = 0;
    uint8_t c;
    while (EF_U8(p) == 9 || EF_U8(p) == 0x20)
        ++p;
    do {
        c = EF_U8(p);
        ++p;
        EF_U8(0x00485956u + i) = c;
        ++i;
    } while (EF_U8(p - 1u) != 0x0a);
    EF_U8(0x00485956u + i) = 0;
    EF_U16(0x001616eau) = 0;
    EF_U8(0x001616ecu) = (uint8_t)(EF_U8(0x001616ecu) + 1u);
    g_remote_script_cursor = p;
}

/* 0xf2cd0, 131 bytes. Copy the next token of the line at 0x485956 to 0x48592c. */
void read_script_token_f2cd0(void)
{
    int16_t position = (int16_t)EF_U16(0x001616eau);
    uint32_t i = 0;
    uint8_t c;
    for (;;) {
        c = EF_U8(0x00485956u + (uint32_t)(int32_t)position);
        if (c == 0x20 || c == 0x28 || c == 9 || c == 0x2c || c == 0x29 || c == 0x3d)
            ++position;
        else
            break;
    }
    do {
        ++i;
        EF_U8(0x0048592bu + i) = EF_U8(0x00485956u + (uint32_t)(int32_t)position);
        c = EF_U8(0x0048592bu + i);
        ++position;
    } while (!(c == 0x20 || c == 9 || c == 0x0d || c == 0x2c || c == 0x29 || c == 0x3d));
    EF_U8(0x0048592bu + i) = 0;
    EF_U16(0x001616eau) = (uint16_t)position;
}

/* 0xf2dfc, 86 bytes. Save the current path, restart the driver and abort when it fails. */
void restart_driver_f2dfc(void)
{
    uint8_t saved[0x64];

    read_script_token_f2cd0();
    copy_string_9d749(ef_guest_address(saved), 0x0048592cu);
    strip_extension(ef_guest_address(saved));
    select_buffer_146e40();
    if ((uint16_t)guest_fn_c34cc_ret(0x0048592cu) == 0) {
        guest_fn_c3f80(g_remote_script);
        guest_report_parser_enum_error(0x00191900u, 0x0048592cu, 0);
    }
}

/* 0xf45d8, 104 bytes. Read one character from the buffer at 0x485e59 (see 0xe774). */
uint8_t read_buffered_char_f45d8(void)
{
    uint32_t position;
    uint8_t c;
    for (;;) {
        position = EF_U32(0x00161eb4u);
        if ((int32_t)position >= EF_S32(0x00161eb0u)) {
            uint32_t got;
            EF_U32(0x00161eb4u) = 0;
            got = guest_fn_9cde8(0x00485e59u, 0x100u, EF_U32(0x00485de4u));
            position = EF_U32(0x00161eb4u);
            EF_U32(0x00161eb0u) = got;
            if (got == 0)
                EF_U8(0x00485e59u) = 0;
        }
        c = EF_U8(0x00485e59u + position);
        ++position;
        /* ORIGINAL BUG: as in 0xe774, a carriage return re-reads the same position. */
        if (c == 0x0d)
            continue;
        break;
    }
    if (c == 0x1a)
        c = 0;
    EF_U32(0x00161eb4u) = position;
    return c;
}

/* 0xf478c, 100 bytes. Run the handler of the table entry whose name matches the current one. */
void run_matching_handler_f478c(void)
{
    uint8_t done = 0;
    int32_t i = 0;

    do {
        ef_addr32 name = EF_U32(0x00161e34u + (uint32_t)((int32_t)(int16_t)i * 8));

        if (name != 0) {
            if ((uint32_t)ascii_stricmp_9d524(name, 0x00485e08u) == 0) {
                guest_callptr_eaxedx_x(EF_U32(0x00161e38u + (uint32_t)((int32_t)(int16_t)i * 8)), 0, 1);
                done = 1;
            } else {
                i++;
            }
        } else {
            guest_report_parser_enum_error(0x00191c74u, 0x00485e08u, g_gui_script_line);
        }
    } while (done == 0);
}

/* 0xf57d4, 78 bytes. Take a node from the free list at 0x485df8 (or allocate one) and push it on the list at 0x485df4. */
ef_addr32 push_node_f57d4(void)
{
    ef_addr32 node = EF_U32(0x00485df8u);
    ef_addr32 head;
    if (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        EF_U32(0x00485df8u) = next;
        if (next != 0)
            EF_U32(next) = 0;
    } else {
        node = lookup_id_b3f58((int16_t)take_pool_block_b3db0(0x6b));
    }
    head = EF_U32(0x00485df4u);
    EF_U32(node) = 0;
    EF_U32(node + 4u) = head;
    if (head != 0)
        EF_U32(head) = node;
    EF_U32(0x00485df4u) = node;
    return node;
}

/* 0xf2d54, 31 bytes. The string at 0x48592c ends with ':'. */
uint8_t path_ends_with_colon(void)
{
    int16_t length = (int16_t)strlen_ds(0x0048592cu);
    return EF_U8(0x0048592bu + (uint32_t)(int32_t)length) == 0x3au;
}

/* 0xf2dcc, 46 bytes. Truncate the string at the last '.'. */
void strip_extension(ef_addr32 text)
{
    int16_t i = (int16_t)strlen_ds(text);
    while (i > 0) {
        ef_addr32 p = text + (uint32_t)(int32_t)i;
        if (EF_U8(p) == 0x2eu) {
            EF_U8(p) = 0;
            return;
        }
        --i;
    }
}

/* 0xf2e54, 30 bytes. 0xf2cd0(), 0x9d749(0x485908, 0x48592c), byte 0x4859de = 1. */
void copy_path_f2e54(void)
{
    read_script_token_f2cd0();
    copy_string_9d749(0x00485908u, 0x0048592cu);
    EF_U8(0x004859deu) = 1;
}
