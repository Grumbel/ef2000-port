/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

extern uint32_t g_dig_output_converter;
extern ef_addr32 g_dig_mix_source_start;
extern ef_addr32 g_dig_mix_source_end;
extern ef_addr32 g_dig_mix_buffer_start;
extern ef_addr32 g_dig_mix_buffer_end;
extern uint32_t g_dig_resample_fraction;
extern uint32_t g_dig_resample_step;
extern uint32_t g_dig_resample_next_step;
extern uint32_t g_dig_resample_tolerance;

typedef struct {
    ef_addr32 source;
    ef_addr32 destination;
} ef_mix_cursors;
EF_STATIC_ASSERT(ef_mix_destination_offset, offsetof(ef_mix_cursors, destination) == 4);

/* The kernel returns its new cursors in ESI and EDI. EBP is the table
 * selector and may be reused by the kernel after the dispatch. */
void mix_pcm(ef_mix_cursors *cursors, ef_addr32 history, uint32_t selector);
ef_addr32 call_sample_callback(ef_addr32 callback, ef_addr32 sample,
                                      ef_addr32 destination);
#ifdef __WATCOMC__
#pragma aux mix_pcm = \
    "push ds" \
    "push es" \
    "push ebp" \
    "push eax" \
    "mov ebp, ecx" \
    "mov esi, [eax]" \
    "mov edi, [eax+4]" \
    "xor eax, eax" \
    "xor ebx, ebx" \
    "mov ecx, 80000000h" \
    "call dword ptr cs:[ebp*4+115bc8h]" \
    "pop eax" \
    "pop ebp" \
    "pop es" \
    "pop ds" \
    "mov [eax], esi" \
    "mov [eax+4], edi" \
    parm [eax] [edx] [ecx] modify exact [eax ebx ecx edx esi edi]

/* Callbacks receive the same sample pointer in EAX and on the stack. */
#pragma aux call_sample_callback = \
    "push ds" \
    "push es" \
    "push esi" \
    "mov esi, esp" \
    "mov ecx, eax" \
    "push eax" \
    "call edx" \
    "mov esp, esi" \
    "pop esi" \
    "pop es" \
    "pop ds" \
    parm [edx] [eax] [edi] value [edi] modify exact [eax ebx ecx edx edi]
#endif

/* 0x1177f4. Mix a playing sample into the digital driver's build buffer. */
void EF_CDECL mix_digital_sample_1177f4(ef_addr32 sample)
{
    ef_addr32 driver = EF_U32(sample);
    uint32_t format = EF_U32(sample + 0x34u);
    uint32_t driver_format = EF_U32(driver + 0x18u);
    uint32_t options = EF_U32(sample + 0x38u);
    uint32_t selector = 0;
    int32_t rate = EF_S32(sample + 0x3cu);
    uint32_t ratio, difference;
    ef_mix_cursors cursors;

    if (driver_format == 2 || driver_format == 3)
        selector |= 1;
    if (format == 2 || format == 3)
        selector |= 2 | ((options & 2) ? 4 : 0);
    if (format == 1 || format == 3)
        selector |= 8;
    if ((selector & 3) == 2 || EF_U32(sample + 0x40u) != 127 ||
        EF_U32(driver + 0x68u) != 127 || EF_U32(sample + 0x44u) != 64)
        selector |= 0x40;
    if (((selector & 0x40u) == 0 || (selector & 8u) != 0) && (options & 1u))
        selector |= 0x10;
    g_dig_output_converter = selector;

    ratio = (uint32_t)(((uint64_t)(rate > 0 ? rate : 1) << 16) /
                       EF_U16(driver + 0x14u));
    difference = ratio - 0x10000u;
    if ((int32_t)difference <= 0)
        difference = 0u - difference;
    if (difference > g_dig_resample_tolerance) {
        uint32_t whole = ratio >> 16;
        unsigned shift = ((selector & 2u) != 0) + ((selector & 8u) != 0);

        g_dig_resample_fraction = ratio << 16;
        g_dig_resample_step = whole << shift;
        g_dig_resample_next_step = (whole + 1u) << shift;
        g_dig_output_converter |= 0x20;
    }

    g_dig_mix_buffer_start = EF_U32(driver + 0x50u);
    g_dig_mix_buffer_end = g_dig_mix_buffer_start + EF_U32(driver + 0x4cu);
    cursors.destination = g_dig_mix_buffer_start;
    do {
        uint32_t slot = EF_U32(sample + 0x28u) * 4u;
        ef_addr32 base = EF_U32(sample + 0x08u + slot);
        ef_addr32 callback;
        uint32_t loops;

        g_dig_mix_source_start = base + EF_U32(sample + 0x18u + slot);
        g_dig_mix_source_end = base + EF_U32(sample + 0x10u + slot);
        callback = EF_U32(sample + 0x848u);
        if (callback != 0)
            cursors.destination = call_sample_callback(callback, sample, cursors.destination);
        cursors.source = g_dig_mix_source_start;
        mix_pcm(&cursors, sample + 0x48u, g_dig_output_converter);

        slot = EF_U32(sample + 0x28u) * 4u;
        EF_U32(sample + 0x18u + slot) = cursors.source - EF_U32(sample + 0x08u + slot);
        if (cursors.source < g_dig_mix_source_end)
            break;

        callback = EF_U32(sample + 0x84cu);
        if (callback != 0)
            cursors.destination = call_sample_callback(callback, sample, cursors.destination);
        loops = EF_U32(sample + 0x30u);
        if (loops == 1) {
            uint32_t alternate = EF_U32(sample + 0x28u) ^ 1u;
            uint32_t offset = alternate * 4u;

            if (EF_U32(sample + 0x20u + offset) != 0) {
                EF_U32(sample + 4u) = 2;
                callback = EF_U32(sample + 0x850u);
                if (callback != 0)
                    call_sample_callback(callback, sample, cursors.destination);
                break;
            }
            if (EF_U32(sample + 0x10u + offset) == 0 ||
                EF_U32(sample + 0x18u + offset) != 0)
                break;
            EF_U32(sample + 0x28u) = alternate;
        } else if (loops != 0) {
            EF_U32(sample + 0x30u) = loops - 1u;
        }

        slot = EF_U32(sample + 0x28u) * 4u;
        EF_U32(sample + 0x18u + slot) = 0;
    } while (cursors.destination < g_dig_mix_buffer_end);
}
