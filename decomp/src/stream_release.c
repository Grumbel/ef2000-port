/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Closing, flushing and buffering the streams of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xbc450, 21 bytes. */
uint32_t release_by_key_bc450(ef_addr32 key, uint32_t extra)
{
    uint32_t result = close_stream_record_bc4da(key, extra);

    release_list_node_fa77b(key);
    return result;
}

/* 0xea4a7, 16 bytes. Flush the stream VALUE (0xfa8a0), or every stream when
 * it is 0 (0x10ddf7). */
uint32_t flush_stream_or_all(uint32_t value)
{
    if (value != 0)
        return guest_tail_fa8a0(value);
    return (uint32_t)guest_fn_10ddf7_s();
}

/* 0xfa89a, 6 bytes. */
uint32_t get_global_fa89a(void)
{
    return EF_U32(0x00132a3cu);
}

/* 0x108ffa, 35 bytes. Decrement a use counter (+0xc) and, while it was non-zero, call the object's handler (first dword); returns the handler result, or -1 when the counter was zero or flag 2 (+0x10) is set. */
uint32_t release_ref_108ffa(ef_addr32 obj)
{
    uint32_t count = EF_U32(obj + 0xcu);
    uint32_t result;
    EF_U32(obj + 0xcu) = count - 1u;
    if (count == 0u)
        return 0xffffffffu;
    result = guest_callptr_eax_ret_x(EF_U32(obj), obj);
    if (EF_U8(obj + 0x10u) & 2u)
        return 0xffffffffu;
    return result;
}

/* 0x10ddf7, 5 bytes. fflush(NULL): the original loads the mask -1 and falls
 * through into the stream walk, which flushes every open stream. */
int32_t flush_all_streams_10ddf7(void)
{
    return count_matching_streams(0xffffffffu);
}

/* 0x11159a, 29 bytes. Set a file's buffer: fully buffered for a given buffer, else line buffered. */
int32_t set_default_file_buffer_11159a(ef_addr32 file, ef_addr32 buffer)
{
    return set_file_buffer_f22af(file, buffer, buffer != 0 ? 0x100u : 0x400u, 0x1000u);
}

/* 0x115984. Close the file handle in EAX (0xfa9a0). */
uint32_t close_file(uint32_t a)
{
    return guest_tail_fa9a0(a);
}

/* 0xfa7d2, 49 bytes. When a stream's file is a device, mark it so (0x20)
 * and, unless a buffering mode is set, make it line buffered (2). */
void mark_device_stream(ef_addr32 file)
{
    uint8_t flags;
    if (EF_U8(file + 0xdu) & 0x20u)
        return;
    if (is_device_handle_1101be(EF_U32(file + 0x10u)) == 0)
        return;
    flags = (uint8_t)(EF_U8(file + 0xdu) | 0x20u);
    EF_U8(file + 0xdu) = flags;
    if ((flags & 7u) == 0)
        EF_U8(file + 0xdu) = (uint8_t)(flags | 2u);
}
