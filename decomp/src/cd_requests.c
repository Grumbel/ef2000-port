/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* CD audio: requests to the CD-ROM driver through MSCDEX. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xddbe0, 168 bytes. Set up CD audio once: allocate the DOS buffers for the
 * control blocks (7 bytes each), the request header (0x1a bytes) and one of
 * 0x800 bytes, look for CD drives and read the track table when there is
 * one. Registers the exit handler 0xde374. Returns whether a CD drive is
 * available. */
uint8_t init_cd_audio(void)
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
        if (cd_find_drives() != 0u)
            read_cd_track_table_ddce8();
        push_handler_9c3cf(0x000de374u);
    }
    return g_cd_available;
}

/* 0xddd48, 288 bytes. Read the audio disk info: IOCTL input (command 3) with
 * control code 0x0a through the MSCDEX device request 0x2f/0x1510. The reply
 * holds the first and last track at +1 and +2 and the lead-out as frames,
 * seconds and minutes at +3..+5, stored as a sector number less 150 in
 * 0x4260ac. */
void cd_read_disk_info(void)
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

/* 0xdde80, 231 bytes. Read where TRACK (low byte) starts: IOCTL input with
 * control code 0x0b. Returns the sector number 4500 * minutes + 75 * seconds
 * + frames - 150. */
int32_t cd_read_track_start(uint32_t value)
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

/* 0xde3b4, 251 bytes. Play the CD from the track table entry START (EAX, low
 * 16 bits signed; table at 0x425fd0) to the end of the disc: stop the audio,
 * then send command 0x84 (play audio) with the start sector at +0xe and the
 * sector count at +0x12. While the driver answers with status 0x300 it is
 * playing; otherwise try the next entry, up to the track count. An entry of
 * -1 ends the search. */
void cd_play_from_track(uint32_t start)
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
        cd_stop_audio();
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

/* 0xa9cd0, 58 bytes. While CD audio plays, compare the channel info with the
 * expected value in word 0x426124 and start the track in word 0x426126 again
 * when they differ. */
void keep_cd_track_playing(void)
{
    uint32_t value;

    if (g_use_data_directory == 0 || g_cd_audio_playing == 0)
        return;
    value = cd_read_channel_info();
    EF_U32(0x00419158u) = value;
    if ((int32_t)value != EF_S16(0x00426124u))
        guest_fn_de3b4(EF_S16(0x00426126u));
}

/* 0xaae6c, 124 bytes. Set g_data_on_cd when the drive letter of the default
 * path, or the letter in 0x41955c, is one of the CD drives (only when byte
 * 0x1371ec is 5). */
void detect_data_on_cd(void)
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

/* 0xf41a8, 27 bytes. When the game data is on the CD, remember the current
 * track and stop the audio. */
void suspend_cd_music(void)
{
    if (g_data_on_cd == 0)
        return;
    EF_U32(0x00161e2cu) = (uint32_t)EF_S16(0x00426126u);
    cd_stop_audio();
}

/* 0xf41c4, 22 bytes. When the game data is on the CD, play the remembered
 * track again. */
void resume_cd_music(void)
{
    if (g_data_on_cd == 0)
        return;
    guest_fn_de3b4(EF_S16(0x00161e2cu));
}

/* 0xddc88, 96 bytes. Ask MSCDEX (0x2f/0x1500) for the number of CD drives
 * (BX) and the first one (CX). Returns the number of drives. */
uint32_t cd_find_drives(void)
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

/* Send the request at the real-mode address ADDRESS to the CD driver. */
static void send_cd_request(uint32_t address)
{
    EF_U16(0x004260d6u) = (uint16_t)(address >> 16);
    g_cd_int_ebx = address & 0xffffu;
    g_cd_int_eax = 0x1510;
    g_cd_int_ecx = (uint32_t)g_cd_drive_number;
    g_cd_int_edx = 0;
    guest_fn_8b8(0x2f, 0x004260b4u);
}

/* 0xde12c, 141 bytes. Reset the drive: IOCTL output (command 0x0c) with
 * control code 2. */
void cd_reset_drive(void)
{
    uint32_t address = guest_fn_604_x(g_cd_transfer_block);
    ef_addr32 reply = g_cd_transfer_block;
    ef_addr32 request;
    EF_U8(reply) = 2;
    request = g_cd_request_header;
    EF_U8(request) = 0x1a;
    EF_U8(request + 2u) = 0x0c;
    EF_U16(request + 0x12u) = 0x0b;
    EF_U8(request + 1u) = g_cd_subunit;
    EF_U16(request + 0x10u) = (uint16_t)(address >> 16);
    EF_U16(request + 0xeu) = (uint16_t)address;
    send_cd_request(guest_fn_604_x(request));
}

/* 0xde2d8, 153 bytes. Read the audio Q-channel info: IOCTL input with
 * control code 0x0c. Returns the first byte of the reply block. */
uint32_t cd_read_channel_info(void)
{
    uint32_t address = guest_fn_604_x(g_cd_transfer_block);
    ef_addr32 reply = g_cd_transfer_block;
    ef_addr32 request;
    EF_U8(reply) = 0x0c;
    request = g_cd_request_header;
    EF_U8(request) = 0x1a;
    EF_U16(request + 0x12u) = 0x0b;
    EF_U8(request + 2u) = 3;
    EF_U8(request + 1u) = g_cd_subunit;
    EF_U16(request + 0x10u) = (uint16_t)(address >> 16);
    EF_U16(request + 0xeu) = (uint16_t)address;
    send_cd_request(guest_fn_604_x(request));
    return EF_U8(g_cd_transfer_block);
}

/* 0xde4b0, 125 bytes. Stop the audio: command 0x85. */
void cd_stop_audio(void)
{
    ef_addr32 request;
    g_cd_audio_playing = 0;
    guest_fn_b3fb0(EF_U32(0x0042609cu), 0, 0x16);
    request = EF_U32(0x0042609cu);
    EF_U8(request + 2u) = 0x85;
    EF_U8(request) = 0x16;
    EF_U8(request + 1u) = g_cd_subunit;
    send_cd_request(guest_fn_604_x(request));
}
