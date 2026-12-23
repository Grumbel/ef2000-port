/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Requests to the CD-ROM driver. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xddbe0, 168 bytes. One-time mouse/cursor setup: on the first call allocate the cursor buffers (7, 0x1a, 7 and 0x800 bytes) into 0x4260b0..0x4260a8, report an error through 0x132a74 when one of the first two allocations fails, probe the mouse driver (0xddc88) and, when present, finish the setup (0xddce8). Registers the handler 0xde374. Returns the byte at 0x15ee99. */
uint8_t init_mouse_ddbe0(void)
{
    if (EF_U8(0x0015ee9cu) == 0u) {
        g_cd_audio_playing = 0u;
        EF_U8(0x0015ee9cu) = 1u;
        g_cd_control_block = alloc_aligned_510(7u);
        g_cd_request_header = alloc_aligned_510(0x1au);
        EF_U32(0x0042609cu) = g_cd_request_header;
        g_cd_transfer_block = g_cd_control_block;
        EF_U32(0x004260a0u) = alloc_aligned_510(7u);
        EF_U32(0x004260a8u) = alloc_aligned_510(0x800u);
        if (g_cd_control_block == 0u || g_cd_request_header == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x0019053cu);
        if (query_mouse_ddc88() != 0u)
            read_cd_track_table_ddce8();
        push_handler_9c3cf(0x000de374u);
    }
    return g_cd_available;
}

/* 0xddd48, 288 bytes. Build the real-mode call block for a disk request: the request record at 0x4260a0 gets command byte 0x0a and the control record at 0x426098 command 0x1a, drive byte 0x15ee98, 3, offset word +0xe = low 4 bits of the real-mode address of the first record (0x604), segment word +0x10 and +0x12 = 7; the real-mode registers at 0x4260b4 take the segment/offset of the control record (0x4260d6/0x4260c4), 0x1510 in 0x4260d0, word 0x42611e >> 16 in 0x4260cc and 0 in 0x4260c8 before the interrupt shim 0x8b8(0x2f). The request's sector is then computed as 4500 * (+3 dword >> 16) + 75 * byte +4 + byte +3 (stored in 0x4260ac minus 0x96 at the end), the start/end words 0x42611c/0x42611a come from bytes +1/+2 and the count word 0x426122 is end - start + 1. */
void setup_disk_request_ddd48(void)
{
    ef_addr32 req = EF_U32(0x004260a0u);
    ef_addr32 ctl;
    uint32_t r = encode_runtime_segment_offset(req);
    uint32_t r2;
    int32_t hi;
    uint32_t sector;
    uint32_t start, end;
    EF_U8(req) = 0x0au;
    ctl = g_cd_request_header;
    EF_U8(ctl) = 0x1au;
    EF_U8(ctl + 1u) = g_cd_subunit;
    EF_U8(ctl + 2u) = 3u;
    EF_U16(ctl + 0x12u) = 7u;
    EF_U16(ctl + 0xeu) = (uint16_t)(r & 0xfu);
    EF_U16(ctl + 0x10u) = (uint16_t)((int32_t)r >> 16);
    r2 = encode_runtime_segment_offset(ctl);
    EF_U16(0x004260d6u) = (uint16_t)((int32_t)r2 >> 16);
    g_cd_int_ebx = r2 & 0xffffu;
    g_cd_int_eax = 0x1510u;
    g_cd_int_ecx = (uint32_t)g_cd_drive_number;
    g_cd_int_edx = 0u;
    guest_fn_8b8(0x2fu, 0x004260b4u);
    req = EF_U32(0x004260a0u);
    hi = (int32_t)EF_U32(req + 3u) >> 16;
    sector = (uint32_t)hi * 4500u;
    sector = sector + (uint32_t)EF_U8(req + 4u) * 75u;
    EF_U32(0x004260acu) = sector;
    sector = sector + EF_U8(req + 3u);
    start = EF_U8(req + 1u);
    g_cd_first_track = (int16_t)start;
    EF_U32(0x004260acu) = sector;
    end = EF_U8(req + 2u);
    EF_U16(0x0042611au) = (uint16_t)end;
    EF_U32(0x004260acu) = sector - 0x96u;
    g_cd_track_count = (int16_t)(end - (start & 0xffffu) + 1u);
}

/* 0xdde80, 231 bytes. Issue the DOS call 0x2f for the date/time request with the low byte of VALUE: fills the request block 0x4260b0 (bytes 0xb, VALUE) and the register block 0x426098 (0x1a, fields +0x10/+0xe from the block address, +0x12 = 7), stores the converted address in 0x4260c4/0x4260d6 and the call parameters 0x4260c8..0x4260d0, runs 0x8b8 on 0x4260b4 and returns the packed result 4500 * word(+4) + 75 * byte(+3) + byte(+2) - 150 of the reply block. */
int32_t dos_date_request_dde80(uint32_t value)
{
    uint32_t blk = g_cd_control_block;
    uint32_t regs;
    uint32_t r = encode_runtime_segment_offset(blk);
    int32_t v;
    EF_U8(blk) = 0x0bu;
    EF_U8(blk + 1u) = (uint8_t)value;
    regs = g_cd_request_header;
    EF_U8(regs) = 0x1au;
    EF_U16(regs + 0x12u) = 7u;
    EF_U8(regs + 2u) = 3u;
    EF_U8(regs + 1u) = g_cd_subunit;
    EF_U16(regs + 0x10u) = (uint16_t)(r >> 16);
    EF_U16(regs + 0x0eu) = (uint16_t)(r & 0xfu);
    r = encode_runtime_segment_offset(regs);
    EF_U16(0x004260d6u) = (uint16_t)(r >> 16);
    g_cd_int_ebx = r & 0xffffu;
    g_cd_int_eax = 0x1510u;
    g_cd_int_ecx = (uint32_t)(int32_t)g_cd_drive_number;
    g_cd_int_edx = 0u;
    guest_fn_8b8(0x2fu, 0x004260b4u);
    blk = g_cd_control_block;
    v = (int16_t)EF_U16(blk + 4u);
    return v * 4500 + (int32_t)EF_U8(blk + 3u) * 75 + (int32_t)EF_U8(blk + 2u) - 150;
}

/* 0xde3b4, 251 bytes. Send the queued mouse request blocks starting at index START (EAX, low 16 bits signed; dword table at 0x425fd0): while the byte 0x15ee99 is set and the table entry is not -1, reset the mouse state (0xde4b0), build the 0x16-byte request at [0x42609c] (command 0x16, device byte 0x15ee98, subcommand 0x84, the entry at +0xe and the distance 0x4260ac - entry at +0x12), fill the real-mode call block 0x4260b4 (0x1510, the encoded request address, the dword 0x42611e high half) and issue call 0x2f (0x8b8); stop when the reply word at +3 is 0x300 or the index reaches the word at 0x426122, otherwise advance to the next entry. */
void send_mouse_requests_de3b4(uint32_t start)
{
    uint32_t ecx = start;
    if (g_cd_available == 0u)
        return;
    for (;;) {
        uint32_t ent = 0x00425fd0u + (uint32_t)((int32_t)(int16_t)ecx * 4);
        ef_addr32 blk;
        uint32_t tab;
        uint32_t enc;
        if (EF_U32(ent) == 0xffffffffu)
            return;
        mouse_request_de4b0();
        g_cd_audio_playing = 1u;
        blk = EF_U32(0x0042609cu);
        fill_bytes_b3fb0(blk, 0u, 0x16u);
        tab = EF_U32(ent);
        EF_U8(blk + 1u) = g_cd_subunit;
        EF_U32(blk + 0xeu) = tab;
        EF_U8(blk + 2u) = 0x84u;
        EF_U8(blk) = 0x16u;
        EF_U32(blk + 0x12u) = EF_U32(0x004260acu) - tab;
        enc = encode_runtime_segment_offset(blk);
        g_cd_int_eax = 0x1510u;
        g_cd_int_ebx = enc & 0xffffu;
        EF_U16(0x004260d6u) = (uint16_t)((int32_t)enc >> 16);
        g_cd_int_ecx = (uint32_t)g_cd_drive_number;
        g_cd_int_edx = 0u;
        guest_fn_8b8(0x2fu, 0x004260b4u);
        blk = EF_U32(0x0042609cu);
        if (((int32_t)EF_U32(blk + 1u) >> 16) == 0x300)
            return;
        if ((int16_t)ecx >= g_cd_track_count)
            return;
        ecx++;
    }
}

/* 0xa9cd0, 58 bytes. Track a mouse request and refresh the cursor when its value changed. */
void update_mouse_request_a9cd0(void)
{
    uint32_t value;

    if (g_use_data_directory == 0 || g_cd_audio_playing == 0)
        return;
    value = mouse_request_de2d8();
    EF_U32(0x00419158u) = value;
    if ((int32_t)value != EF_S16(0x00426124u))
        guest_fn_de3b4(EF_S16(0x00426126u));
}

/* 0xaae6c, 124 bytes. Set flag 0x137206 when the default key letter matches a slot in mode 5. */
void match_default_key_aae6c(void)
{
    uint8_t letter = (uint8_t)to_upper_ascii((int32_t)EF_U8(default_path_a7b70()));
    int16_t count;

    g_data_on_cd = 0;
    if (EF_U8(0x001371ecu) != 5)
        return;
    count = (int16_t)g_cd_drive_count;
    if (count > 0) {
        int16_t i = 0;

        do {
            int32_t slot = (int32_t)(int16_t)g_cd_first_drive + (int32_t)i;

            if (slot == (int32_t)letter - 0x41 || slot == (int32_t)EF_U8(0x0041955cu) - 0x41) {
                g_data_on_cd = 1;
                return;
            }
            i++;
        } while (i < (int16_t)g_cd_drive_count);
    }
}

/* 0xf41a8, 27 bytes. With the flag set, remember the request value and refresh the cursor. */
void remember_request_f41a8(void)
{
    if (g_data_on_cd == 0)
        return;
    EF_U32(0x00161e2cu) = (uint32_t)EF_S16(0x00426126u);
    mouse_request_de4b0();
}

/* 0xf41c4, 22 bytes. With the flag set, apply the saved request value. */
void apply_request_f41c4(void)
{
    if (g_data_on_cd == 0)
        return;
    guest_fn_de3b4(EF_S16(0x00161e2cu));
}

/* 0xddc88, 96 bytes. */
uint32_t query_mouse_ddc88(void)
{
    g_cd_int_eax = 0x1500;
    guest_fn_8b8(0x2f, 0x004260b4u);
    if (g_cd_int_ebx == 0) {
        g_cd_available = 0;
    } else {
        g_cd_available = 1;
        EF_U16(0x0042611eu) = EF_U16(0x004260c4u);
        g_cd_drive_count = EF_U16(0x004260c4u);
        g_cd_drive_number = EF_U16(0x004260ccu);
        g_cd_first_drive = EF_U16(0x004260ccu);
    }
    return g_cd_int_ebx;
}

/* Common tail of the three mouse-request builders. */
static void mouse_request_tail(uint32_t cursor)
{
    EF_U16(0x004260d6u) = (uint16_t)(cursor >> 16);
    g_cd_int_ebx = cursor & 0xffffu;
    g_cd_int_eax = 0x1510;
    g_cd_int_ecx = (uint32_t)g_cd_drive_number;
    g_cd_int_edx = 0;
    guest_fn_8b8(0x2f, 0x004260b4u);
}

/* 0xde12c, 141 bytes. */
void mouse_request_de12c(void)
{
    uint32_t cursor = guest_fn_604_x(g_cd_transfer_block);
    ef_addr32 reply = g_cd_transfer_block;
    ef_addr32 request;
    EF_U8(reply) = 2;
    request = g_cd_request_header;
    EF_U8(request) = 0x1a;
    EF_U8(request + 2u) = 0x0c;
    EF_U16(request + 0x12u) = 0x0b;
    EF_U8(request + 1u) = g_cd_subunit;
    EF_U16(request + 0x10u) = (uint16_t)(cursor >> 16);
    EF_U16(request + 0xeu) = (uint16_t)cursor;
    mouse_request_tail(guest_fn_604_x(request));
}

/* 0xde2d8, 153 bytes. */
uint32_t mouse_request_de2d8(void)
{
    uint32_t cursor = guest_fn_604_x(g_cd_transfer_block);
    ef_addr32 reply = g_cd_transfer_block;
    ef_addr32 request;
    EF_U8(reply) = 0x0c;
    request = g_cd_request_header;
    EF_U8(request) = 0x1a;
    EF_U16(request + 0x12u) = 0x0b;
    EF_U8(request + 2u) = 3;
    EF_U8(request + 1u) = g_cd_subunit;
    EF_U16(request + 0x10u) = (uint16_t)(cursor >> 16);
    EF_U16(request + 0xeu) = (uint16_t)cursor;
    mouse_request_tail(guest_fn_604_x(request));
    return EF_U8(g_cd_transfer_block);
}

/* 0xde4b0, 125 bytes. */
void mouse_request_de4b0(void)
{
    ef_addr32 request;
    g_cd_audio_playing = 0;
    guest_fn_b3fb0(EF_U32(0x0042609cu), 0, 0x16);
    request = EF_U32(0x0042609cu);
    EF_U8(request + 2u) = 0x85;
    EF_U8(request) = 0x16;
    EF_U8(request + 1u) = g_cd_subunit;
    mouse_request_tail(guest_fn_604_x(request));
}
