/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"

#ifdef __WATCOMC__
typedef struct read_stream {
    ef_addr32 cursor;
    uint32_t available;
    ef_addr32 buffer;
    uint8_t flags;
    uint8_t buffering;
    uint16_t reserved;
    uint32_t handle;
    uint32_t buffer_size;
} read_stream;

EF_STATIC_ASSERT(read_stream_flags_offset, offsetof(read_stream, flags) == 0xc);
EF_STATIC_ASSERT(read_stream_handle_offset, offsetof(read_stream, handle) == 0x10);
EF_STATIC_ASSERT(read_stream_buffer_size_offset, offsetof(read_stream, buffer_size) == 0x14);

enum {
    stream_readable = 0x01,
    stream_eof = 0x10,
    stream_error = 0x20,
    stream_binary = 0x40,
    stream_unbuffered = 0x04
};

/* Preserve the runtime's DS-relative copy even when ES is a different selector. */
static void copy_stream_bytes(ef_addr32 destination, ef_addr32 source, uint32_t count);
#pragma aux copy_stream_bytes = \
    "push es" "mov ax,ds" "mov es,ax" "mov eax,ecx" "shr ecx,2" \
    "rep movsd" "mov cl,al" "and cl,3" "rep movsb" "pop es" \
    parm [edi] [esi] [ecx] modify exact [eax ecx esi edi]

static uint32_t read_binary_stream(read_stream *stream, ef_addr32 address,
                                   ef_addr32 destination, uint32_t remaining)
{
    uint32_t transferred = 0;

    while (remaining != 0) {
        uint32_t amount = stream->available;
        if (amount != 0) {
            if (amount > remaining)
                amount = remaining;
            copy_stream_bytes(destination, stream->cursor, amount);
            stream->cursor += amount;
            stream->available -= amount;
        } else if (remaining >= stream->buffer_size || (stream->buffering & stream_unbuffered)) {
            uint32_t request = remaining;
            if (!(stream->buffering & stream_unbuffered) && request > 512)
                request &= ~511u;
            amount = dos_read_10f0e8(stream->handle, destination, request);
            if (amount == UINT32_MAX) {
                stream->flags |= stream_error;
                break;
            }
            if (amount == 0) {
                stream->flags |= stream_eof;
                break;
            }
        } else {
            if (stream_refill_10f1bf(address) == 0)
                break;
            continue;
        }
        destination += amount;
        remaining -= amount;
        transferred += amount;
    }
    return transferred;
}

static int read_stream_byte(read_stream *stream, ef_addr32 address)
{
    ef_addr32 cursor;
    if (stream->available == 0 && stream_refill_10f1bf(address) == 0)
        return -1;

    cursor = stream->cursor;
    --stream->available;
    ++stream->cursor;
    return EF_U8(cursor);
}

static uint32_t read_text_stream(read_stream *stream, ef_addr32 address,
                                 ef_addr32 destination, uint32_t remaining)
{
    uint32_t transferred = 0;

    while (transferred != remaining) {
        int byte = read_stream_byte(stream, address);
        if (byte == '\r')
            byte = read_stream_byte(stream, address);
        if (byte < 0)
            break;
        if (byte == 0x1a) {
            stream->flags |= stream_eof;
            break;
        }
        EF_U8(destination + transferred) = (uint8_t)byte;
        ++transferred;
    }
    return transferred;
}

/* 0xf1d90. Read complete elements, leaving any partial element in the buffer. */
uint32_t read_stream_elements_f1d90(ef_addr32 destination, uint32_t element_size,
                                  uint32_t count, ef_addr32 stream_address)
{
    read_stream *stream = ef_guest_memory_ptr(stream_address);
    uint32_t remaining;
    uint32_t transferred;

    if (!(stream->flags & stream_readable)) {
        store_through_ebd30(4);
        stream->flags |= stream_error;
        return 0;
    }

    remaining = element_size * count;
    if (remaining == 0)
        return 0;
    if (stream->buffer == 0)
        alloc_stream_buffer_10f071(stream_address);

    if (stream->flags & stream_binary)
        transferred = read_binary_stream(stream, stream_address, destination, remaining);
    else
        transferred = read_text_stream(stream, stream_address, destination, remaining);
    return transferred / element_size;
}
#endif
