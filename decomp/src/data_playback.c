/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"

void native_decode_playback_frame(ef_addr32 frame, ef_addr32 packed)
{
    /* The compressed block begins eight bytes after the RJ base. Its
     * length was just read into the guest stack cell by 0xeaaf4. */
    uint32_t decoded = native_decode_rj(frame, packed,
                                        EF_U32(native_playback_size_cell), packed - frame);
    if (g_data_playback_planar_layout) {
        if (decoded != g_video_frame_bytes)
            native_menu_boundary(0xc38ccu);
    } else {
        /* Validate the four variable-length planes before writing pixels. */
        uint32_t pos = 0;
        for (unsigned plane = 0; plane < 4; ++plane) {
            uint32_t pixels = g_video_frame_bytes / 4u;
            if (decoded - pos < 2u)
                native_menu_boundary(0x10dfecu);
            uint32_t runs = EF_U16(frame + pos);
            pos += 2u;
            while (runs--) {
                if (decoded - pos < 4u)
                    native_menu_boundary(0x10dfecu);
                uint32_t skip = EF_U16(frame + pos);
                uint32_t bytes = 2u * EF_U16(frame + pos + 2u);
                pos += 4u;
                if (bytes > decoded - pos || skip + bytes > pixels)
                    native_menu_boundary(0x10dfecu);
                pixels -= skip + bytes;
                pos += bytes;
            }
        }
    }
}
#endif

/* 0xeac48, 453 bytes. EAX=signed argument count, EDX=pointer vector.
 * Preserve EBX/ECX/ESI/EDI/EBP; return zero in EAX. The optional callback
 * is invoked with EAX=-1 and no stack arguments; its result is unused. */
uint32_t initialize_data_playback_eac48(int32_t count, ef_addr32 arguments)
{
    ef_addr32 option[10];
    int32_t i;
    int32_t interval;

    for (i = 0; i < 10; i++) {
        option[i] = 0x001915a4u; /* original empty string */
        if (i < count) {
            ef_addr32 value = EF_U32(arguments + (uint32_t)i * 4u);
            if (value != 0u)
                option[i] = value;
        }
    }
    build_data_path_eabe8(option[1]);
    open_data_file_eaab0();
    interval = parse_int(option[2]);
    if (interval > 0)
        interval = parse_int(option[2]);
    else
        interval = 0;
    g_data_playback_tick_interval = (uint16_t)interval;
    g_data_playback_screen_buffer = get_work_frame_a();
    clear_work_frame_a();
    /* These helpers use only their stack inputs; their four register
     * parameters in the existing declarations are unused ABI placeholders. */
    if ((uint16_t)compare_remapped_palette_d660c(0x00484164u) != 0u)
        set_black_palette_d65e8();
    read_data_block_eaaf4();
    g_data_playback_rewind_position = seek_context_9cee8(0u, g_data_playback_file_context);
#ifdef EF_DECOMP_NATIVE
    native_decode_playback_frame(0x00464580u, 0x00474360u);
#else
    guest_fn_f9ee0_x(0x00464580u, 0x00474360u);
#endif
    if (g_data_playback_planar_layout != 0u)
        unpack_planes_c38cc(0x00464580u);
    else
        decode_planes_10dfec(g_data_playback_screen_buffer, 0x00464580u);

    if (guest_strcmp(option[5], 0x001915a8u) != 0 ||
        (uint16_t)compare_remapped_palette_d660c(0x00484164u) != 0u) {
        flip_video_page();
        load_buffer_from_frame_a();
        flip_video_page();
        load_buffer_from_frame_a();
        flip_video_page();
        load_buffer_from_frame_a();
        flip_video_page();
    }
    if (guest_strcmp(option[5], 0x001915b8u) == 0 && option[6] != 0u) {
#ifdef EF_DECOMP_NATIVE
        native_menu_boundary(0xeac48u);
#else
        (void)guest_callptr_eax_ret_x(option[6], 0xffffffffu);
#endif
    }

    g_data_playback_fade_applied = 0u;
    memcpy_dc832(0x00425c8cu, 0x00484164u, 0x300u);
    if (guest_strcmp(option[4], 0x001915c8u) != 0) {
        if (guest_strcmp(option[4], 0x001915d4u) == 0) {
            set_black_palette_d65e8();
            fade_palette_in_de580(0x00425c8cu);
            g_data_playback_fade_applied = 1u;
        } else {
            apply_palette_d663c(0x00425c8cu);
        }
    }
    g_data_playback_pass = 2u;
    g_data_playback_last_tick = field_10dfe0();
    return 0u;
}

/* 0xeab44, 162 bytes. Timed record pump: when the clock 0x10dfe0 has advanced by at least the interval word 0x484466 since 0x484154, re-reads the data block (0xeaaf4), hands the record buffers to 0xf9ee0 and 0x10dfec, and then either steps the pass counter word 0x484468, or, when it reaches the limit word 0x484162, resets it to 2 and rewinds the stream by the position held in 0x484150. Returns 1 while running, 0 after the rewind. */
uint32_t pump_records_eab44(void)
{
    int32_t now = (int32_t)field_10dfe0();
    uint32_t ctx;
    uint32_t pos;
    uint16_t pass;
    EF_U32(0x00484158u) = (uint32_t)now;
    if (now - (int32_t)g_data_playback_last_tick < (int32_t)g_data_playback_tick_interval)
        return 1u;
    g_data_playback_last_tick = (uint32_t)now;
    read_data_block_eaaf4();
#ifdef EF_DECOMP_NATIVE
    native_decode_playback_frame(0x00464580u, 0x00474360u);
    decode_planes_10dfec(g_data_playback_screen_buffer, 0x00464580u);
#else
    guest_fn_f9ee0_x(0x00464580u, 0x00474360u);
    guest_fn_10dfec_x(g_data_playback_screen_buffer, 0x00464580u);
#endif
    pass = g_data_playback_pass;
    if (pass != EF_U16(0x00484162u)) {
        g_data_playback_pass = (uint16_t)(pass + 1u);
        return 1u;
    }
    g_data_playback_pass = 2u;
    ctx = g_data_playback_file_context;
    pos = seek_context_9cee8(0u, ctx);
    seek_context_9cee8(g_data_playback_rewind_position - pos, ctx);
    return 0u;
}

/* 0xeae10, 54 bytes. Release the pending handle and the status message. */
void release_pending_handle_eae10(void)
{
    if (g_data_playback_fade_applied != 0)
        guest_fn_de648_w(0x00425c8cu);
    if (g_data_playback_file_context != 0xffffffffu) {
        guest_fn_9ce84(g_data_playback_file_context);
        g_data_playback_file_context = 0xffffffffu;
    }
}

/* 0xeaab0, 65 bytes. Open the data file and read its 0x306-byte header. */
void open_data_file_eaab0(void)
{
    g_data_playback_file_context = guest_fn_9ccb8(0x004644f0u);
    if (g_data_playback_file_context == 0xffffffffu)
        guest_report_parser_enum_error(0x00191550u, 0x004644f0u, 0);
    guest_fn_9cde8(0x00484160u, 0x306u, g_data_playback_file_context);
}

/* 0xeaaf4, 79 bytes. Read the data file's size-prefixed block into 0x474368. */
void read_data_block_eaaf4(void)
{
    uint32_t size = 0x20000u;

#ifdef EF_DECOMP_NATIVE
    ef_addr32 cell = native_playback_size_cell;
    EF_U32(cell) = size;
    guest_fn_9cde8(cell, 4u, g_data_playback_file_context);
    size = EF_U32(cell);
#else
    guest_fn_9cde8(ef_guest_address(&size), 4u, g_data_playback_file_context);
#endif
    if (size > 0xfde8u)
        ui_report_missing_record(0x00191568u);
    guest_fn_9cde8(0x00474368u, size, g_data_playback_file_context);
}
