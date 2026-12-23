/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static uint16_t swap16(uint16_t value)
{
    return (uint16_t)((value >> 8) | (value << 8));
}

/* Four short code entries, including a shared return branch at c5369, in the renderer's threaded
 * stream interpreter omitted from the Ghidra function inventory. Original
 * implicit ABI: EBX in/out byte cursor; AX contains decoded word on exit. */

/* c5369, 9 bytes, shared special branch of c5372: write fixed 0x00bf. */
uint16_t renderer_write_special_word_c5369(ef_addr32 cursor)
{
    EF_U16(cursor) = 0x00bfu;
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return 0x00bfu;
}

/* c5384, 12 bytes, generic BE16 to guest LE16 conversion. */
uint16_t renderer_swap_word_c5384(ef_addr32 cursor)
{
    uint16_t value = swap16(EF_U16(cursor));
    EF_U16(cursor) = value;
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return value;
}

/* c53b4, 27 bytes: relative index biased by 2000 minus origin, multiplied
 * by the 48-byte vertex-record stride (wrap to 16 bits). */
uint16_t renderer_index_biased_c53b4(ef_addr32 cursor)
{
    uint16_t value = swap16(EF_U16(cursor));
    value = (uint16_t)((uint32_t)(uint16_t)(value + 2000u - g_scene_index_base) * 48u);
    EF_U16(cursor) = value;
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return value;
}

/* c53cf, 16 bytes: absolute index, 48-byte vertex-record stride. */
uint16_t renderer_index_absolute_c53cf(ef_addr32 cursor)
{
    uint16_t value = swap16(EF_U16(cursor));
    value = (uint16_t)((uint32_t)value * 48u);
    EF_U16(cursor) = value;
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return value;
}

#ifdef __WATCOMC__
static uint64_t swapped_record_registers(uint32_t offset, uint32_t slot);
#pragma aux swapped_record_registers = "nop" \
    parm [eax] [edx] value [edx eax] modify exact [eax edx]

static uint64_t normalize_swapped_record(ef_addr32 record);
#pragma aux normalize_swapped_record parm [esi] value [edx eax] modify exact [eax edx]

static uint64_t normalize_swapped_record(ef_addr32 record)
{
    uint16_t slot = (uint16_t)(swap16(EF_U16(record + 0x10u)) << 2);
    uint16_t offset;
    EF_U16(record + 0x10u) = slot;
    offset = swap16(EF_U16(record + 0x20u));
    EF_U16(record + 0x20u) = offset;
    return swapped_record_registers(offset, slot);
}

static void tail_swapped_record(ef_addr32 record);
#pragma aux tail_swapped_record = \
    "push edx" "call normalize_swapped_record" "mov edi,edx" "pop edx" \
    "lea ebx,[esi+20h]" "add ebx,eax" \
    "jmp dword ptr g_swapped_renderer_dispatch[edi]" \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc4e3b. The selected handler returns directly to the scene interpreter. */
void dispatch_swapped_c4e3b(ef_addr32 record)
{
    tail_swapped_record(record);
}
#endif

/* 0xc5390, 12 bytes. Return the swapped AX and advance EBX by two. */
uint16_t swap_word_c5390(ef_addr32 cursor)
{
    uint16_t v = EF_U16(cursor);

    EF_U16(cursor) = (uint16_t)((v << 8) | (v >> 8));
    v = EF_U16(cursor);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return v;
}

/* 0xc539c, 12 bytes. Return the swapped AX and advance EBX by two. */
uint16_t swap_word_c539c(ef_addr32 cursor)
{
    uint16_t v = EF_U16(cursor);

    EF_U16(cursor) = (uint16_t)((v << 8) | (v >> 8));
    v = EF_U16(cursor);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return v;
}

/* 0xc53a8, 12 bytes. Return the swapped AX and advance EBX by two. */
uint16_t swap_word_c53a8(ef_addr32 cursor)
{
    uint16_t v = EF_U16(cursor);

    EF_U16(cursor) = (uint16_t)((v << 8) | (v >> 8));
    v = EF_U16(cursor);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 2
    }
#endif
    return v;
}

/* 0xc53df, 15 bytes. Return the swapped EAX and advance EBX by four. */
uint32_t swap_dword_c53df(ef_addr32 cursor)
{
    uint32_t v = EF_U32(cursor);

    EF_U32(cursor) = (v << 24) | ((v & 0xff00u) << 8) | ((v >> 8) & 0xff00u) | (v >> 24);
    v = EF_U32(cursor);
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
    __asm {
        mov ebx, cursor
        add ebx, 4
    }
#endif
    return v;
}
