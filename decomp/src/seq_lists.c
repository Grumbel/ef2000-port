/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Views.c sequence lists: the twenty 0x9c-byte records at 0x19bf80 read
 * from views\seq2.dat. (views_sequences.c holds the bounded GCC host probe
 * of the same reader.) */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define LIST_RECORDS 0x0019bf80u
#define LIST_SIZE 0x9cu
#define LIST_COUNT 20
#define CAMERA_RECORDS 0x0019cbb0u
#define CAMERA_SIZE 0xa1u
#define CAMERA_COUNT 40

/* fistp of an already truncated value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]

static int32_t read_scaled(ef_addr32 token, ef_addr32 scale_address)
{
    float scale = *(const float *)ef_guest_memory_ptr(scale_address);
    return store_integer(truncate_9d72c(parse_decimal_9d55d(token, 0u) * scale));
}

/* 0x2ff44, 720 bytes. Reset the list records (default name "NONE" at +0x3c,
 * default word at +0), then parse seq2.dat: each '#' line starts a record
 * with three string lines (+0x00, +0x1e, +0x3c), an ON flag (+0x4b) and
 * camera lines "name scale length" up to END. Each name is resolved
 * against the forty camera records (word list at +0x4c, terminated by
 * 0xffff); scale*50 goes to the words at +0x60 and length*32 to the
 * dwords at +0x74. Unknown names are reported through the fatal handler
 * and stored as -1. Afterwards the stream and file are released and the
 * view-sequence state is reset. The original does not bound the entry
 * count; a failed open is fatal (the original then continues with the
 * caller's EBP as stream). */
void read_sequence_lists_2ff44(void)
{
    char path[0x64];
    uint32_t handle;
    ef_addr32 stream;
    ef_addr32 token;
    uint16_t default_index = EF_U16(0x00182710u);
    int16_t count;
    int16_t i;

    for (i = 0; i < LIST_COUNT; ++i) {
        ef_addr32 rec = LIST_RECORDS + (int32_t)i * LIST_SIZE;
        EF_U32(rec + 0x3cu) = EF_U32(0x00182708u);
        EF_U8(rec + 0x40u) = EF_U8(0x0018270cu);
        EF_U16(rec) = default_index;
    }
    build_default_path_9c980(ef_guest_address(path));
    count = 0;
    strcat_9ca57(ef_guest_address(path), 0x00182714u);
    handle = open_resource_9ccb8(ef_guest_address(path));
    if (handle == UINT32_MAX)
        guest_fatal_arg(0x00182724u, ef_guest_address(path));
    stream = new_stream_9d114(handle);
    token = stream + 0x400u;
    EF_U8(stream) = 'c';
    while (EF_U8(stream) != 0 && count < LIST_COUNT) {
        ef_addr32 rec;
        int16_t entry;

        read_text_line_9d1e8(stream);
        read_next_token_9d278(stream);
        if (ascii_stricmp_9d524(0x0018274cu, token) != 0)
            continue;
        rec = LIST_RECORDS + (int32_t)count * LIST_SIZE;
        read_next_token_9d278(stream);
        copy_string_9d749(rec, token);
        read_text_line_9d1e8(stream);
        read_next_token_9d278(stream);
        read_next_token_9d278(stream);
        copy_string_9d749(rec + 0x1eu, token);
        read_text_line_9d1e8(stream);
        read_next_token_9d278(stream);
        read_next_token_9d278(stream);
        copy_string_9d749(rec + 0x3cu, token);
        read_text_line_9d1e8(stream);
        read_next_token_9d278(stream);
        read_next_token_9d278(stream);
        EF_U8(rec + 0x4bu) = ascii_stricmp_9d524(token, 0x00182750u) == 0;
        for (entry = 0;; ++entry) {
            int16_t camera = -1;
            int16_t k;
            ef_addr32 slot;

            read_text_line_9d1e8(stream);
            read_next_token_9d278(stream);
            if (ascii_stricmp_9d524(token, 0x00182754u) == 0)
                break;
            for (k = 0; k < CAMERA_COUNT; ++k) {
                if (ascii_stricmp_9d524(token, CAMERA_RECORDS + (int32_t)k * CAMERA_SIZE) == 0) {
                    camera = k;
                    break;
                }
            }
            if (camera == -1)
                guest_fatal_arg(0x00182758u, token);
            slot = rec + (int32_t)entry * 2;
            EF_U16(slot + 0x4cu) = (uint16_t)camera;
            read_next_token_9d278(stream);
            EF_U16(slot + 0x60u) = (uint16_t)read_scaled(token, 0x0018278bu);
            read_next_token_9d278(stream);
            EF_S32(rec + (int32_t)entry * 4 + 0x74u) = read_scaled(token, 0x0018278fu);
        }
        EF_U16(rec + (int32_t)entry * 2 + 0x4cu) = 0xffffu;
        ++count;
    }
    tail_jump_9d088(stream);
    close_request_9ce84(handle);
    EF_U8(0x0019e5e0u) = 1;
    g_scene_control_code = 0x49;
    g_key_view_preset_cursor = 0xffffu;
    EF_U8(0x0019e555u) = 1;
    g_key_view_save_requested = 0;
    g_camera_view_keep_target_yaw = 0;
    g_ui_alternate_message = 0;
    EF_U16(0x0019e5e5u) = (uint16_t)g_watched_unit;
}
