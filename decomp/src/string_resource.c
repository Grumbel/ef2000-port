/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* String tables in resource files. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe330c, 183 bytes. Decode a run/literal stream from the resource into DST until COUNT bytes are produced: each record is a run length (fill with FILL), a literal length and that many literal bytes; the stream (a 16-bit length followed by the data, at most 0x800 bytes) is read with 0xe3170. Reports an error through 0x132a74 when a record reads past the end of the data. */
void decode_run_literal_e330c(uint32_t fill, uint32_t dst, uint32_t count)
{
    uint8_t buf[0x800];
    uint16_t len = 0u;
    const uint8_t *p = buf;
    const uint8_t *end;
    uint16_t left = (uint16_t)count;
    read_resource_e3170((uint32_t)(uintptr_t)&len, 2u);
    read_resource_e3170((uint32_t)(uintptr_t)buf, len);
    end = buf + len;
    while (left != 0u) {
        uint16_t run = *p++;
        uint16_t lit;
        if (run != 0u) {
            do {
                EF_U8(dst) = (uint8_t)fill;
                dst++;
                run--;
                left--;
            } while (run != 0u);
        }
        lit = *p++;
        if (lit != 0u) {
            do {
                EF_U8(dst) = *p++;
                dst++;
                lit--;
                left--;
            } while (lit != 0u);
        }
        if (p > end)
            guest_callptr1_x(g_gui_error_hook, 0x00190910u);
    }
}

/* 0xe3444, 163 bytes. Finish the open resource file 0x15f8f8 (when not -1): read two file positions around the call to 0xe36bc, append them (4 bytes each, through the writer at [0x42922c]), rewrite the 2-byte header at 0x15f900, close the file and mark it closed. */
void finish_resource_file_e3444(void)
{
    uint32_t pos_a;
    uint32_t pos_b;
    uint32_t h = g_resource_write_handle;
    if (h == 0xffffffffu)
        return;
    pos_a = seek_end_a7ae0(h, 0u);
    write_string_table_e36bc();
    pos_b = seek_end_a7ae0(g_resource_write_handle, 0u);
    seek_start_a7ab4(g_resource_write_handle, 2u);
    guest_callptr_eaxedx_x(g_resource_write_hook, (uint32_t)(uintptr_t)&pos_b, 4u);
    guest_callptr_eaxedx_x(g_resource_write_hook, (uint32_t)(uintptr_t)&pos_a, 4u);
    seek_start_a7ab4(g_resource_write_handle, 0u);
    guest_callptr_eaxedx_x(g_resource_write_hook, 0x0015f900u, 2u);
    close_handle_a7990(g_resource_write_handle);
    g_resource_write_handle = 0xffffffffu;
}

/* 0xe36bc, 205 bytes. Write the string table of the resource being built through the writer at [0x42922c]: the 2-byte count word 0x15eea0, the count * 2 bytes at 0x428090, the total length (4 bytes) of strings 1..count-1 with their terminators, and then those strings (with terminator) from the pointer table [0x428860]. Reports an error through 0x132a74 when fewer than two strings exist. */
void write_string_table_e36bc(void)
{
    uint32_t total = 0u;
    int16_t i;
    if (g_shape_count < 2)
        guest_callptr1_x(g_gui_error_hook, 0x00190938u);
    guest_callptr_eaxedx_x(g_resource_write_hook, 0x0015eea0u, 2u);
    guest_callptr_eaxedx_x(g_resource_write_hook, 0x00428090u, (uint16_t)((uint16_t)g_shape_count * 2u));
    for (i = 1; i < g_shape_count; i++)
        total += strlen_ds(EF_U32(g_shape_names + (uint32_t)(int32_t)i * 4u)) + 1u;
    guest_callptr_eaxedx_x(g_resource_write_hook, (uint32_t)(uintptr_t)&total, 4u);
    for (i = 1; i < g_shape_count; i++) {
        uint32_t s = EF_U32(g_shape_names + (uint32_t)(int32_t)i * 4u);
        guest_callptr_eaxedx_x(g_resource_write_hook, s, (uint16_t)(strlen_ds(s) + 1u));
    }
}

/* 0xe378c, 220 bytes. Open the resource file NAME (handle stored in dword 0x15f8fc), read its count word into 0x15f900 and, when non-zero, allocate and fill with 0xff two tables (0x7d0 and 0xfa0 bytes, pointers in 0x429224/0x429228), read two dwords (the second wins), seek to it, load the string table (0xe3868) and seek to offset 10. Returns 1 on success, 0 when the open fails or the count is zero (the handle is then closed and reset to -1). */
uint8_t open_resource_file_e378c(uint32_t name)
{
    uint32_t pos[2];
    uint32_t h = (uint32_t)open_slot_a7900(name);
    g_resource_read_handle = h;
    if (h == 0xffffffffu)
        return 0u;
    read_resource_e3170(0x0015f900u, 2u);
    if (g_resource_entry_count == 0u) {
        close_handle_a7990(g_resource_read_handle);
        g_resource_read_handle = 0xffffffffu;
        return 0u;
    }
    g_resource_string_ids = arena_take_e29e8(0x7d0u);
    fill_bytes_b3fb0(g_resource_string_ids, 0xffu, 0x7d0u);
    g_resource_strings = arena_take_e29e8(0xfa0u);
    fill_bytes_b3fb0(g_resource_strings, 0xffu, 0xfa0u);
    read_resource_e3170((uint32_t)(uintptr_t)&pos[0], 4u);
    read_resource_e3170((uint32_t)(uintptr_t)&pos[0], 4u);
    seek_start_a7ab4(g_resource_read_handle, pos[0]);
    load_string_table_e3868();
    seek_start_a7ab4(g_resource_read_handle, 10u);
    return 1u;
}

/* 0xe3868, 160 bytes. Load the string table from the resource stream: the entry count word (0x15f902), a 2 * count byte header into the buffer at [0x429224], then a size dword, an arena block of that size and the packed zero-terminated strings; entry i (1..count-1) of the pointer table at [0x429228] points at the i-th string and entry 0 at the constant 0x190944. */
void load_string_table_e3868(void)
{
    uint32_t size = 0u;
    uint32_t block;
    int16_t i;
    read_resource_e3170(0x0015f902u, 2u);
    read_resource_e3170(g_resource_string_ids, (uint16_t)(EF_U16(0x0015f902u) * 2u));
    read_resource_e3170((uint32_t)(uintptr_t)&size, 4u);
    block = arena_take_e29e8(size);
    read_resource_e3170(block, (uint16_t)size);
    for (i = 1; i < (int16_t)EF_U16(0x0015f902u); i++) {
        EF_U32(g_resource_strings + (uint32_t)(int32_t)i * 4u) = block;
        if (EF_U8(block) != 0u) {
            uint8_t c;
            do {
                c = EF_U8(block + 1u);
                block++;
            } while (c != 0u);
        }
        block++;
    }
    EF_U32(g_resource_strings) = 0x00190944u;
}

/* 0xe3e50, 153 bytes. Parse a text-slot definition "N=name" at TEXT (EAX): read the slot number N, expect '=' and skip blanks (a number below 1 is reported with 0x190a7c through 0x132a74), then build default path + 0x15f910 (when the path is non-empty) + the remaining text + 0x190a54 and store it as slot N - 1 (0xcd724). */
void define_text_slot_e3e50(ef_addr32 text)
{
    char buf[0x90];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    ef_addr32 cur = text;
    uint32_t c = (uint32_t)(uintptr_t)&cur;
    uint32_t n = parse_decimal_1092b0(c);
    expect_byte_109328(c, 0x3du);
    skip_class_chars(c);
    if ((int32_t)n < 1)
        guest_callptr2_x(g_gui_error_hook, 0x00190a7cu, n);
    build_default_path_9c980(b);
    if (buf[0] != 0)
        (void)strcat_9ca57(b, 0x0015f910u);
    (void)strcat_9ca57(b, cur);
    (void)strcat_9ca57(b, 0x00190a54u);
    set_text_slot_cd724((int16_t)(n - 1u), b);
}

/* 0xe34e8, 467 bytes. Read back the saved table blocks through the indirect readers; returns whether a record id is set. */
uint8_t read_saved_tables_e34e8(void)
{
    ef_addr32 rd = g_resource_write_hook;
    ef_addr32 rx = EF_U32(0x00429220u);

    guest_callptr_eaxedx_x(rd, 0x0015f904u, 8);
    if (EF_U16(0x0015f904u) != 0)
        EF_U16(0x0015f904u) = 0;
    guest_callptr_eaxedx_x(rd, 0x001590a8u, 2);
    guest_callptr_eaxedx_x(rd, 0x001590acu, 2);
    guest_callptr_eaxedx_x(rd, 0x001590b0u, 2);
    guest_callptr_eaxedx_x(rd, 0x00146e50u, 2);
    guest_callptr_eaxedx_x(rd, 0x00146e56u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr_eaxedx_x(rd, 0x00147e56u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr_eaxedx_x(rd, 0x00148e58u, g_renderer_handler_count);
    guest_callptr3r_x(rx, 0, 0x00149658u, g_renderer_handler_count);
    guest_callptr3r_x(rx, 1, 0x00149e58u, g_renderer_handler_count);
    guest_callptr_eaxedx_x(rd, 0x0014ae58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr3r_x(rx, 0, 0x0014be58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr3r_x(rx, 0, 0x0014ce58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr3r_x(rx, 0, 0x0014de58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr3r_x(rx, 0, 0x0014ee58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_callptr_eaxedx_x(rd, 0x00150e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    guest_callptr_eaxedx_x(rd, 0x00152e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    guest_callptr_eaxedx_x(rd, 0x00154e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    g_resource_entry_count = (uint16_t)(g_resource_entry_count + 1);
    return g_resource_write_handle != 0xffffffffu;
}

/* 0xe3908, 51 bytes. Search a word table backwards for a value, using slot 0 as the sentinel. */
uint32_t find_word_backwards_e3908(uint32_t value)
{
    ef_addr32 table = g_resource_string_ids;
    uint32_t index = value;

    EF_U16(table) = (uint16_t)value;
    index = (index & 0xffff0000u) | EF_U16(0x0015f902u);
    do {
        index--;
    } while (EF_U16(table + (uint32_t)((int32_t)(int16_t)index * 2)) != (uint16_t)value);
    g_resource_string_ids = table;
    return index;
}

/* 0xe393c, 401 bytes. Stream the saved table blocks (sizes scale with the count at 0x146e50). */
void stream_saved_tables_e393c(void)
{
    uint32_t n;

    guest_fn_e3170_w(0x0015f904u, 8);
    guest_fn_e3170_w(0x001590a8u, 2);
    guest_fn_e3170_w(0x001590acu, 2);
    guest_fn_e3170_w(0x001590b0u, 2);
    guest_fn_e3170_w(0x00146e50u, 2);
    n = g_renderer_handler_count;
    guest_fn_e3170_w(0x00146e56u, (n * 2u) & 0xffffu);
    guest_fn_e3170_w(0x00147e56u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e3170_w(0x00148e58u, g_renderer_handler_count);
    guest_fn_e330c_w(0, 0x00149658u, g_renderer_handler_count);
    guest_fn_e330c_w(1, 0x00149e58u, g_renderer_handler_count);
    guest_fn_e3170_w(0x0014ae58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014be58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014ce58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014de58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e330c_w(0, 0x0014ee58u, (g_renderer_handler_count * 2u) & 0xffffu);
    guest_fn_e3170_w(0x00150e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    guest_fn_e3170_w(0x00152e58u, (g_renderer_handler_count * 4u) & 0xffffu);
    guest_fn_e3170_w(0x00154e58u, (g_renderer_handler_count * 4u) & 0xffffu);
}

/* 0xe3ad0, 134 bytes. Reload the halfword table one step at a time; returns whether more steps remain. */
uint8_t reload_halfword_table_e3ad0(void)
{
    if (g_resource_entry_count != 0) {
        int16_t count;
        int16_t i;

        guest_fn_e393c_w();
        count = (int16_t)g_renderer_handler_count;
        for (i = 0; i < count; i++) {
            int32_t r = guest_fn_e3908_w(EF_S32(0x0014ae56u + (uint32_t)i * 2u) >> 16);

            EF_U16(0x0014ae58u + (uint32_t)i * 2u) =
                load_shape_de864(EF_U32(g_resource_strings + (uint32_t)(int32_t)(int16_t)r * 4u));
        }
        set_params_and_run_c4654(g_renderer_roll, g_renderer_heading, g_renderer_pitch);
        g_resource_entry_count = (uint16_t)(g_resource_entry_count - 1);
    }
    return g_resource_entry_count != 0;
}

/* 0xe3b58, 34 bytes. Release the saved handle, if any. */
void release_saved_handle_e3b58(void)
{
    int32_t handle = (int32_t)g_resource_read_handle;

    if (handle != -1) {
        close_handle_a7990((uint32_t)handle);
        g_resource_read_handle = -1;
    }
}

/* 0xe3170, 45 bytes. Read from the resource handle and abort when the count is short. */
void read_resource_e3170(uint32_t buffer, uint16_t count)
{
    if (guest_fn_a79d4_ret(g_resource_read_handle, count, buffer) != count)
        ui_report_missing_record(0x001908e0u);
}
