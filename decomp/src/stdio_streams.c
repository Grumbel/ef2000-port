/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Streams of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include <stdarg.h>

/* 0xbc287, 200 bytes. fopen core: open the file NAME with the mode string MODE into the stream record FILE (ECX; flags dword +0xc, handle +0x10, buffer fields +4/+8/+0x14), SHARE (EBX) being passed on to the low-level open (0xfa4a9). The first mode character selects read (open flags from the write bit, no creation) or write/append (flags 0x21/0x22 plus 0x10 for append, 0x40 otherwise, permissions 0x180); the text/binary bit 0x40 of the stream flags adds 0x200 or 0x100. On failure (handle -1) release the record and return 0; for append seek to the end (0xf2183). Updates the stream flags (0xfa7d2) and returns FILE. */
uint32_t fopen_core_bc287(ef_addr32 name, ef_addr32 mode, uint32_t share, ef_addr32 file)
{
    uint32_t flags, perm, c;
    EF_U8(file + 0xcu) = (uint8_t)(EF_U8(file + 0xcu) & 0xfcu);
    EF_U32(file + 0xcu) = EF_U32(file + 0xcu) | parse_open_mode_bc1d3(mode);
    c = to_lower_ascii(EF_U8(mode)) & 0xffu;
    if (c == 0x72u) {
        flags = (EF_U8(file + 0xcu) & 2u) ? 2u : 0u;
        flags |= (EF_U8(file + 0xcu) & 0x40u) ? 0x200u : 0x100u;
        perm = 0u;
    } else {
        flags = ((EF_U8(file + 0xcu) & 1u) != 0u ? 1u : 0u) + 0x21u;
        flags |= (c == 0x61u) ? 0x10u : 0x40u;
        flags |= (EF_U8(file + 0xcu) & 0x40u) ? 0x200u : 0x100u;
        perm = 0x180u;
    }
    EF_U32(file + 0x10u) = (uint32_t)open_shared_fa4a9(name, flags, share, perm);
    if (EF_U32(file + 0x10u) == 0xffffffffu) {
        release_list_node_fa77b(file);
        return 0u;
    }
    EF_U32(file + 4u) = 0u;
    EF_U32(file + 8u) = 0u;
    EF_U32(file + 0x14u) = 0u;
    if (c == 0x61u)
        fseek_f2183(file, 0u, 2u);
    update_flags_fa7d2(file);
    return file;
}

/* 0xbc4da, 137 bytes. Close a stream record: flush when flagged, release its handle, optionally run 0xfa9a0, free the buffer and remove a temporary file. Returns the accumulated status (-1 for an unused record). */
uint32_t close_stream_record_bc4da(uint32_t rec, uint32_t extra)
{
    uint8_t tmp[0x10];
    uint32_t status = 0u;
    if (EF_U32(rec + 0xcu) == 0u)
        return 0xffffffffu;
    if (EF_U8(rec + 0xdu) & 0x10u)
        status = (uint32_t)stream_flush_fa8a0(rec);
    {
        int32_t pos = file_position_f227f(rec);
        if (pos != -1)
            lseek_fa95f(EF_U32(rec + 0x10u), (uint32_t)pos, 0u);
    }
    if (extra != 0u)
        status |= guest_tail_fa9a0(EF_U32(rec + 0x10u));
    if (EF_U8(rec + 0xcu) & 0x8u) {
        heap_free_find_fa9d2(EF_U32(rec + 0x8u));
        EF_U32(rec + 0x8u) = 0u;
    }
    if (EF_U8(rec + 0xdu) & 0x8u) {
        make_temp_name_bc471((uint32_t)(uintptr_t)tmp, EF_U8(rec + 0x19u));
        tail_jump_cbc9b((uint32_t)(uintptr_t)tmp);
    }
    return status;
}

/* 0xf2183, 252 bytes. fseek: reposition STREAM (EAX) by OFFSET (EDX) from WHENCE (EBX; 0 start, 1 current, 2 end). A stream with write/read state (flags 6 in byte +0xc) is flushed first when flag 0x10 is set (a failed flush with whence 0 and a negative offset reports error 9); otherwise a relative seek is made absolute and the buffer emptied, then the mode bits are cleared and the file seeks (0xfa95f). For idle streams whence 0/1 first try to move the buffer window (0xf2141) and only seek the file when that fails, whence 2 resets the buffer and seeks, other values report error 9. Returns 0, or -1 on failure. */
uint32_t fseek_f2183(ef_addr32 stream, uint32_t offset, uint32_t whence)
{
    uint32_t r;
    uint32_t edi;
    if ((EF_U8(stream + 0xcu) & 6u) != 0u) {
        if ((EF_U8(stream + 0xdu) & 0x10u) != 0u) {
            if (stream_flush_fa8a0(stream) != 0) {
                if (whence == 0u && (int32_t)offset < 0)
                    store_through_ebd30(9u);
                return 0xffffffffu;
            }
        } else {
            if (whence == 1u)
                offset -= EF_U32(stream + 4u);
            EF_U32(stream) = EF_U32(stream + 8u);
            EF_U32(stream + 4u) = 0u;
        }
        EF_U8(stream + 0xcu) &= 0xebu;
        r = lseek_fa95f(EF_U32(stream + 0x10u), offset, whence);
        return r == 0xffffffffu ? r : 0u;
    }
    if (whence == 1u) {
        edi = EF_U32(stream + 4u);
        if (advance_window_f2141((int32_t)offset, stream) == 0u)
            return 0u;
        r = lseek_fa95f(EF_U32(stream + 0x10u), offset - edi, whence);
        return r == 0xffffffffu ? r : 0u;
    }
    if (whence == 0u) {
        edi = offset - (call_fa95f_from_start(EF_U32(stream + 0x10u)) - EF_U32(stream + 4u));
        if (advance_window_f2141((int32_t)edi, stream) == 0u)
            return 0u;
        r = lseek_fa95f(EF_U32(stream + 0x10u), offset, whence);
        return r == 0xffffffffu ? r : 0u;
    }
    if (whence == 2u) {
        EF_U32(stream) = EF_U32(stream + 8u);
        EF_U8(stream + 0xcu) &= 0xefu;
        EF_U32(stream + 4u) = 0u;
        r = lseek_fa95f(EF_U32(stream + 0x10u), offset, whence);
        return r == 0xffffffffu ? r : 0u;
    }
    store_through_ebd30(9u);
    return 0xffffffffu;
}

/* 0xfa6d3, 168 bytes. Allocate a stream slot (26 bytes): reuse a node from the free list at 0x4644e0 (keeping its 0x4000 flag), else take an unused slot of the table 0x160424..0x16062c (flags & 3 clear) with a fresh 8-byte list node, else allocate node and slot together (flag 0x4003). The slot is cleared, flagged 3 and linked into the list at 0x485f9c. Returns the slot, or 0 after reporting error 5. */
ef_addr32 alloc_stream_slot_fa6d3(void)
{
    uint32_t node = EF_U32(0x004644e0u);
    uint32_t slot;
    uint32_t flags;
    if (node != 0u) {
        slot = EF_U32(node + 4u);
        flags = (EF_U32(slot + 0xcu) & 0x4003u) | 3u;
        EF_U32(0x004644e0u) = EF_U32(node);
    } else {
        slot = 0x00160424u;
        for (;;) {
            if (slot >= 0x0016062cu) {
                node = allocate_heap_fc795(0x22u);
                flags = 0x4003u;
                slot = node;
                if (node == 0u) {
                    store_through_ebd30(5u);
                    return 0u;
                }
                slot = node + 8u;
                break;
            }
            if ((EF_U8(slot + 0xcu) & 3u) == 0u) {
                node = allocate_heap_fc795(8u);
                if (node == 0u) {
                    store_through_ebd30(5u);
                    return 0u;
                }
                flags = 3u;
                break;
            }
            slot += 0x1au;
        }
    }
    fill_bytes_b3fb0(slot, 0u, 0x1au);
    EF_U32(slot + 0xcu) = flags;
    EF_U32(node + 4u) = slot;
    EF_U32(node) = g_open_stream_list;
    g_open_stream_list = node;
    return slot;
}

/* 0xf2141, 66 bytes. Advance a window cursor by count; wrap and report 1 when out of range. */
uint32_t advance_window_f2141(int32_t count, ef_addr32 window)
{
    EF_U8(window + 0xcu) = (uint8_t)(EF_U8(window + 0xcu) & 0xefu);
    if (count <= EF_S32(window + 4u) &&
        count >= EF_S32(window + 8u) - EF_S32(window)) {
        int32_t remaining = EF_S32(window + 4u) - count;

        EF_S32(window) = EF_S32(window) + count;
        EF_S32(window + 4u) = remaining;
        return 0;
    }
    EF_S32(window + 4u) = 0;
    EF_U32(window) = EF_U32(window + 8u);
    return 1;
}

/* 0x10f107, 137 bytes. fgetc: read the next byte of a stream (refilling when the count runs out); in text mode skip a CR and treat Ctrl-Z as end of file. */
int32_t stream_fgetc_10f107(ef_addr32 stream)
{
    int32_t ch;

    if ((EF_U8(stream + 0xcu) & 1u) == 0) {
        guest_fn_ebe6d(4);
        EF_U8(stream + 0xcu) = (uint8_t)(EF_U8(stream + 0xcu) | 0x20u);
        ch = -1;
    } else {
        EF_S32(stream + 4u) = EF_S32(stream + 4u) - 1;
        if (EF_S32(stream + 4u) < 0) {
            ch = stream_getc(stream);
        } else {
            ef_addr32 p = EF_U32(stream);
            ch = EF_U8(p);
            EF_U32(stream) = p + 1u;
        }
    }
    if ((EF_U8(stream + 0xcu) & 0x40u) == 0) {
        if (ch == 0xd) {
            EF_S32(stream + 4u) = EF_S32(stream + 4u) - 1;
            if (EF_S32(stream + 4u) < 0) {
                ch = stream_getc(stream);
            } else {
                ef_addr32 p = EF_U32(stream);
                ch = EF_U8(p);
                EF_U32(stream) = p + 1u;
            }
        }
        if (ch == 0x1a) {
            EF_U8(stream + 0xcu) = (uint8_t)(EF_U8(stream + 0xcu) | 0x10u);
            ch = -1;
        }
    }
    return ch;
}

/* The three variadic wrappers require the Watcom stack va_list. */
#ifndef EF_DECOMP_NATIVE
/* 0xbc400, 33 bytes. fprintf (cdecl, variadic). */
int32_t stream_printf_bc400(ef_addr32 stream, ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t arg_cursor;
    int32_t result;

    va_start(ap, fmt);
    arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    result = stream_vprintf_fa815(stream, fmt, (uint32_t)(uintptr_t)&arg_cursor);
    va_end(ap);
    return result;
}

/* 0xcd12e, 34 bytes. printf to the standard output stream at 0x16043e (cdecl, variadic). */
int32_t stdout_printf_cd12e(ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t arg_cursor;
    int32_t result;

    va_start(ap, fmt);
    arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    result = stream_vprintf_fa815(0x0016043eu, fmt, (uint32_t)(uintptr_t)&arg_cursor);
    va_end(ap);
    return result;
}

/* 0xfa485, 36 bytes. open: forward name, flags and the optional permission argument to 0xfa4a9 with share mode 0 (cdecl, variadic). */
int32_t open_file_fa485(ef_addr32 name, uint32_t flags, ...)
{
    va_list ap;
    uint32_t mode;

    va_start(ap, flags);
    mode = *(uint32_t *)ap[0];
    va_end(ap);
    return guest_fn_fa4a9_x(name, flags, 0, mode);
}

#endif

/* 0xfa77b, 57 bytes. Move the node owning object from the list at 0x485f9c to the free list. */
void release_list_node_fa77b(ef_addr32 object)
{
    ef_addr32 link = 0x00485f9cu;
    ef_addr32 node;

    for (;;) {
        node = EF_U32(link);
        if (node == 0)
            return;
        if (EF_U32(node + 4u) == object)
            break;
        link = node;
    }
    EF_U8(object + 0xcu) = (uint8_t)(EF_U8(object + 0xcu) | 3u);
    EF_U32(link) = EF_U32(node);
    {
        uint32_t old = EF_U32(0x004644e0u);

        EF_U32(0x004644e0u) = node;
        EF_U32(node) = old;
    }
}

/* 0xfa815, 133 bytes. vfprintf: format into a stream through 0xed133 with the putc callback at 0xfa804, temporarily making an unbuffered-flagged stream line-buffered, flushing it afterwards; returns the character count or -1 on a stream error. */
int32_t stream_vprintf_fa815(ef_addr32 stream, ef_addr32 fmt, ef_addr32 args)
{
    uint32_t saved = EF_U32(stream + 0xcu) & 0x30u;
    int32_t count;
    int32_t unbuffered = 0;

    EF_U8(stream + 0xcu) &= 0xcf;
    if (EF_U32(stream + 8u) == 0)
        alloc_stream_buffer_10f071(stream);
    if ((EF_U8(stream + 0xdu) & 4) != 0) {
        EF_U8(stream + 0xdu) &= 0xfa;
        EF_U8(stream + 0xdu) |= 1;
        unbuffered = 1;
    }
    count = (int32_t)format_output_ed133(stream, fmt, args,
        EF_CODE_ADDRESS(format_stream_putc_fa804, 0x000fa804u));
    if (unbuffered != 0) {
        EF_U8(stream + 0xdu) &= 0xfa;
        EF_U8(stream + 0xdu) |= 4;
        stream_flush_fa8a0(stream);
    }
    if ((EF_U8(stream + 0xcu) & 0x20) != 0)
        count = -1;
    EF_U32(stream + 0xcu) |= saved;
    return count;
}

/* 0xfa8a0, 191 bytes. fflush: write out a dirty write buffer, or seek back over unread input; resets the buffer position and returns 0 or -1. */
int32_t stream_flush_fa8a0(ef_addr32 stream)
{
    int32_t result = 0;

    if ((EF_U8(stream + 0xdu) & 0x10) != 0) {
        EF_U8(stream + 0xdu) &= 0xef;
        if ((EF_U8(stream + 0xcu) & 2) != 0 && EF_U32(stream + 8u) != 0) {
            int32_t written = (int32_t)guest_fn_110393_x(EF_U32(stream + 0x10u), EF_U32(stream + 8u), EF_U32(stream + 4u));
            if (written == -1) {
                EF_U8(stream + 0xcu) |= 0x20;
                result = written;
            } else if (written != (int32_t)EF_U32(stream + 4u)) {
                guest_fn_ebe6d(0xc);
                EF_U8(stream + 0xcu) |= 0x20;
                result = -1;
            }
        }
    } else if (EF_U32(stream + 8u) != 0) {
        EF_U8(stream + 0xcu) &= 0xef;
        if ((EF_U8(stream + 0xdu) & 0x20) == 0) {
            int32_t pos = (int32_t)EF_U32(stream + 4u);
            if (pos != 0)
                pos = (int32_t)lseek_fa95f(EF_U32(stream + 0x10u), (uint32_t)(-pos), 1u);
            if (pos == -1) {
                EF_U8(stream + 0xcu) |= 0x20;
                result = pos;
            }
        }
    }
    EF_U32(stream + 4u) = 0;
    EF_U32(stream) = EF_U32(stream + 8u);
    return result;
}

/* 0x10ddfc, 47 bytes. Count list entries (list at dword 0x485f9f) whose flags in +0xc match the mask; flush those with bit 0x10 in +0xd via 0xfa8a0. */
int32_t count_matching_streams(uint32_t mask)
{
    int32_t count = 0;
    ef_addr32 node = g_open_stream_list;
    while (node != 0) {
        ef_addr32 stream = EF_U32(node + 4u);
        if (EF_U32(stream + 0xcu) & mask) {
            ++count;
            if (EF_U8(stream + 0xdu) & 0x10u)
                guest_fn_fa8a0(stream);
        }
        node = EF_U32(node);
    }
    return count;
}

/* 0x10f071, 119 bytes. Allocate the buffer of a stream record. */
ef_addr32 alloc_stream_buffer_10f071(ef_addr32 stream)
{
    uint8_t flags;

    update_flags_fa7d2(stream);
    if (EF_U32(stream + 0x14u) == 0) {
        flags = EF_U8(stream + 0xdu);
        if (flags & 2u)
            EF_U32(stream + 0x14u) = 0x86;
        else if (flags & 4u)
            EF_U32(stream + 0x14u) = 1;
        else
            EF_U32(stream + 0x14u) = 0x1000;
    }
    EF_U32(stream + 8u) = allocate_heap_fc795(EF_U32(stream + 0x14u));
    if (EF_U32(stream + 8u) == 0) {
        EF_U32(stream + 0x14u) = 1;
        EF_U32(stream + 8u) = stream + 0x18u;
        EF_U8(stream + 0xdu) = (uint8_t)((EF_U8(stream + 0xdu) & 0xf8u) | 4u);
    } else {
        EF_U8(stream + 0xcu) |= 8u;
    }
    EF_U32(stream + 4u) = 0;
    EF_U32(stream) = EF_U32(stream + 8u);
    return EF_U32(stream + 8u);
}

/* 0x10f1bf, 171 bytes. Refill a stream buffer (_filbuf): allocate it if missing, flush stdout-style linked streams, then read from the handle (or take a pushed-back console character for an unbuffered console stream); sets EOF (0x10) or error (0x20) flags; returns the byte count in the stream's count field. */
int32_t stream_refill_10f1bf(ef_addr32 stream)
{
    uint32_t flags;
    int32_t count;

    if (EF_U32(stream + 8u) == 0)
        alloc_stream_buffer_10f071(stream);
    if ((EF_U8(stream + 0xdu) & 0x20) != 0 && (EF_U8(stream + 0xdu) & 6) != 0)
        count_matching_streams(0x2000u);
    flags = EF_U32(stream + 0xcu);
    EF_U32(stream) = EF_U32(stream + 8u);
    EF_U8(stream + 0xcu) &= 0xfb;
    if ((flags & 0x2400u) == 0x2400u && EF_U32(stream + 0x10u) == 0) {
        int32_t ch;
        EF_U32(stream + 4u) = 0;
        ch = (int32_t)guest_fn_11d63f_x();
        if (ch != -1) {
            EF_U8(EF_U32(stream)) = (uint8_t)ch;
            EF_U32(stream + 4u) = 1;
        }
    } else {
        uint32_t want;
        if ((EF_U8(stream + 0xdu) & 4) != 0)
            want = 1;
        else
            want = EF_U32(stream + 0x14u);
        EF_U32(stream + 4u) = guest_fn_10f0e8_x(EF_U32(stream + 0x10u), EF_U32(stream), want);
    }
    count = EF_S32(stream + 4u);
    if (count <= 0) {
        if (count == 0) {
            EF_U8(stream + 0xcu) |= 0x10;
        } else {
            EF_U32(stream + 4u) = 0;
            EF_U8(stream + 0xcu) |= 0x20;
        }
    }
    return EF_S32(stream + 4u);
}

/* 0x10f43b, 164 bytes. fputc: store a character in the stream buffer (expanding newline to CR LF on text streams), flushing when full or line buffered; returns the character or -1. */
int32_t stream_fputc_10f43b(uint32_t c, ef_addr32 stream)
{
    uint32_t mask = 0x400u;

    if ((EF_U8(stream + 0xcu) & 2) == 0) {
        guest_fn_ebe6d(4);
        EF_U8(stream + 0xcu) |= 0x20;
        return -1;
    }
    if (EF_U32(stream + 8u) == 0)
        alloc_stream_buffer_10f071(stream);
    if (c == 10u) {
        mask = 0x600u;
        if ((EF_U8(stream + 0xcu) & 0x40) == 0) {
            EF_U8(stream + 0xdu) |= 0x10;
            EF_U8(EF_U32(stream)) = 0x0d;
            EF_U32(stream) += 1u;
            EF_U32(stream + 4u) += 1u;
            if (EF_U32(stream + 4u) == EF_U32(stream + 0x14u)) {
                if (guest_tail_fa8a0(stream) != 0)
                    return -1;
            }
        }
    }
    EF_U8(stream + 0xdu) |= 0x10;
    EF_U8(EF_U32(stream)) = (uint8_t)c;
    EF_U32(stream) += 1u;
    EF_U32(stream + 4u) += 1u;
    if ((mask & EF_U32(stream + 0xcu)) != 0 || EF_U32(stream + 4u) == EF_U32(stream + 0x14u)) {
        if (guest_tail_fa8a0(stream) != 0)
            return -1;
    }
    return (int32_t)(c & 0xffu);
}

/* 0x11580e, 99 bytes. fgets: read at most n-1 characters up to and including a newline into buf from stream; returns buf, or 0 on end of file or error before any character. */
ef_addr32 stream_fgets_11580e(ef_addr32 buf, int32_t n, ef_addr32 stream)
{
    uint32_t saved = EF_U32(stream + 0xcu) & 0x30u;
    ef_addr32 p = buf;
    int32_t c = 0; /* ORIGINAL BUG: the original leaves this uninitialised when n <= 1 */
    int32_t left = n;

    EF_U8(stream + 0xcu) &= 0xcf;
    for (;;) {
        left--;
        if (left <= 0)
            break;
        c = stream_fgetc_10f107(stream);
        if (c == -1)
            break;
        EF_U8(p) = (uint8_t)c;
        p++;
        if ((uint8_t)c == 0x0a)
            break;
    }
    if (c == -1 && (p == buf || (EF_U8(stream + 0xcu) & 0x20) != 0))
        buf = 0;
    else
        EF_U8(p) = 0;
    EF_U32(stream + 0xcu) |= saved;
    return buf;
}

/* 0x115989, 61 bytes. Size of an open file: remember the position, seek to the end, seek back; -1 when the position query fails. */
uint32_t file_size_115989(uint32_t handle)
{
    uint32_t pos = lseek_fa95f(handle, 0, 1);
    uint32_t size;

    if (pos == 0xffffffffu)
        return pos;
    size = lseek_fa95f(handle, 0, 2);
    lseek_fa95f(handle, pos, 0);
    return size;
}
