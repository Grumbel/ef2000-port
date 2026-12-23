/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#if defined(EF_DECOMP_HOST_TEST) || defined(EF_DECOMP_NATIVE)
#define g_dig_output_converter EF_U32(0x0017e270u)
#else
extern uint32_t g_dig_output_converter;
#endif

#ifdef __WATCOMC__
/* The converter bank is stored in the guest code segment. Its entries
 * consume EAX (selector), EBX, ECX, ESI and EDI directly. */
static void dispatch_converter(uint32_t selector, ef_addr32 extra,
                               uint32_t samples, ef_addr32 source,
                               ef_addr32 destination);
#pragma aux dispatch_converter = \
    "push ds" \
    "push es" \
    "call dword ptr cs:[eax*4+1159c8h]" \
    "pop es" \
    "pop ds" \
    parm [eax] [ebx] [ecx] [esi] [edi] modify exact [eax ebx ecx edx esi edi]
#else
static void dispatch_converter(uint32_t selector, ef_addr32 extra,
                               uint32_t samples, ef_addr32 source,
                               ef_addr32 destination)
{
    const ef_addr32 table = 0x001159c8u;
    dig_output_converter_host(EF_U32(table + selector * 4u),
                              extra, samples, source, destination);
}
#endif

/* 0x117a0f. Select the converter and address the requested DMA buffer. */
void EF_CDECL convert_dig_output_buffer_117a0f(ef_addr32 driver, uint32_t buffer)
{
    uint32_t options = EF_U32(driver + 0x1cu);
    uint32_t format = EF_U32(driver + 0x18u);
    uint32_t selector = options & 0x0fu;
    ef_addr32 source;
    uint32_t samples;
    ef_addr32 destination;
    ef_addr32 extra = driver;

    if (format == 2u || format == 3u)
        selector |= 0x10u;
    if (format == 1u || format == 3u)
        selector |= 0x20u;
    if (EF_U32(driver + 0x64u) > 1u)
        selector |= 0x40u;
    g_dig_output_converter = selector;

    source = EF_U32(driver + 0x50u);
    samples = EF_U32(driver + 0x48u);
    if (options & 0x20u) {
        uint32_t stride = EF_U32(driver + 0x10u);
        uint32_t offset = (stride >> 1) * buffer;

        g_dig_output_converter |= 0x08u;
        destination = EF_U32(driver + 0x2cu) + offset;
        extra = destination + stride;
    } else {
        destination = EF_U32(driver + 0x2cu + buffer * 4u);
        if (options & 0x08u)
            extra = destination + (EF_U32(driver + 0x10u) >> 1);
    }
    dispatch_converter(g_dig_output_converter, extra, samples, source, destination);
}

/* 0x117aa2, 44 bytes. Zero the buffer at +0x50 (length at +0x4c) of a record (cdecl, record on the stack). */
void clear_buffer_117aa2(ef_addr32 rec)
{
    uint32_t i;
    uint32_t length = EF_U32(rec + 0x4cu);
    ef_addr32 buf = EF_U32(rec + 0x50u);
    for (i = 0; i < length; i++)
        EF_U8(buf + i) = 0;
}
