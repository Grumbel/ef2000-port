/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Streams of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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
