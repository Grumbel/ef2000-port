/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifdef EF_DECOMP_NATIVE
#define g_dig_output_converter EF_U32(0x0017e270u)
#define g_dig_mix_source_start EF_U32(0x0017e274u)
#define g_dig_mix_source_end EF_U32(0x0017e278u)
#define g_dig_mix_buffer_start EF_U32(0x0017e27cu)
#define g_dig_mix_buffer_end EF_U32(0x0017e280u)
#define g_dig_resample_fraction EF_U32(0x0017e284u)
#define g_dig_resample_step EF_U32(0x0017e288u)
#define g_dig_resample_next_step EF_U32(0x0017e28cu)
#define g_dig_resample_tolerance EF_U32(0x004dd7e4u)
#else
extern uint32_t g_dig_output_converter;
extern ef_addr32 g_dig_mix_source_start;
extern ef_addr32 g_dig_mix_source_end;
extern ef_addr32 g_dig_mix_buffer_start;
extern ef_addr32 g_dig_mix_buffer_end;
extern uint32_t g_dig_resample_fraction;
extern uint32_t g_dig_resample_step;
extern uint32_t g_dig_resample_next_step;
extern uint32_t g_dig_resample_tolerance;
#endif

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

#ifndef EF_DECOMP_NATIVE
extern uint8_t g_dig_pan_curve[128];
#endif

static int32_t clamp_sample_control(int32_t value)
{
    if (value < 0)
        return 0;
    if (value > 127)
        return 127;
    return value;
}

/* 0x10535c. Update per-channel gains or rebuild the 8-bit PCM gain tables. */
void EF_CDECL update_dig_sample_gain_10535c(ef_addr32 sample)
{
    int32_t volume = EF_S32(sample + 0x40u);
    int32_t pan = EF_S32(sample + 0x44u);
    ef_addr32 driver;
    uint32_t format, output_format;
    int32_t effective, gain;
    unsigned left, right, i;
    int split_channels;
    int signed_pcm;

    if (volume < 0 || volume > 127) {
        volume = clamp_sample_control(volume);
        EF_S32(sample + 0x40u) = volume;
    }
    if (pan < 0 || pan > 127) {
        pan = clamp_sample_control(pan);
        EF_S32(sample + 0x44u) = pan;
    }

    driver = EF_U32(sample);
    effective = (int32_t)((uint32_t)volume * EF_U32(driver + 0x68u)) / 127;
    effective = clamp_sample_control(effective);
    format = EF_U32(sample + 0x34u);
    if (format == 1 || format == 3) {
        EF_S32(sample + 0x48u) = effective * g_dig_pan_curve[127 - pan] / 127;
        EF_S32(sample + 0x448u) = effective * g_dig_pan_curve[pan] / 127;
        return;
    }

    gain = effective == 0 ? 0 : effective + 1;
    output_format = EF_U32(driver + 0x18u);
    split_channels = output_format == 2 || output_format == 3 ||
        (output_format <= 1 && (format == 2 || format == 3));
    left = split_channels ? g_dig_pan_curve[127 - pan] : 0;
    right = split_channels ? g_dig_pan_curve[pan] : 0;
    signed_pcm = (EF_U8(sample + 0x38u) & 1u) != 0;
    for (i = 0; i < 256; ++i) {
        int32_t input = signed_pcm ? (int8_t)i : (int32_t)i - 128;
        int32_t scaled = input * gain * 2;

        if (split_channels) {
            EF_S32(sample + 0x48u + i * 4u) = (scaled * (int32_t)left) >> 7;
            EF_S32(sample + 0x448u + i * 4u) = (scaled * (int32_t)right) >> 7;
        } else {
            EF_S32(sample + 0x48u + i * 4u) = scaled;
        }
    }
}

#ifdef EF_DECOMP_NATIVE
#include "../standalone/digital_audio.h"
#endif

extern uint32_t g_dig_service_active;
extern uint32_t g_dig_service_irq_enabled;
extern uint32_t g_dig_service_irq_state;
extern ef_addr32 g_dig_service_driver;
extern ef_addr32 g_dig_service_sample;
extern uint32_t g_dig_service_samples_left;
extern int32_t g_dig_service_buffer_index;
extern uint32_t g_dig_service_mixed_samples;
extern uint16_t g_dig_service_buffer_message[4];

/* 0x105648. Mix into the newly available digital-audio buffer. */
void EF_CDECL service_digital_audio_105648(ef_addr32 driver)
{
    ef_addr32 state;

    if (g_dig_service_active != 0)
        return;

    g_dig_service_active = 1;
    g_dig_service_driver = driver;
    if (g_dig_service_irq_enabled != 0)
        g_dig_service_irq_state = AIL_disable_interrupts(0);

    state = g_dig_service_driver;
    if (EF_U32(state + 0x54u) != 0) {
        g_dig_service_buffer_index = EF_S16(EF_U32(state + 0x34u));
        if (g_dig_service_buffer_index != -1 &&
            (uint32_t)g_dig_service_buffer_index != EF_U32(state + 0x38u)) {
            EF_U32(state + 0x38u) = (uint32_t)g_dig_service_buffer_index;
            clear_buffer_117aa2(state);

            state = g_dig_service_driver;
            g_dig_service_mixed_samples = 0;
            g_dig_service_samples_left = EF_U32(state + 0x60u);
            g_dig_service_sample = EF_U32(state + 0x5cu);
            while (g_dig_service_samples_left != 0) {
                if (EF_U32(g_dig_service_sample + 4u) == 4u) {
                    ++g_dig_service_mixed_samples;
                    mix_digital_sample_1177f4(g_dig_service_sample);
                }
                --g_dig_service_samples_left;
                g_dig_service_sample += 0x894u;
            }

            state = g_dig_service_driver;
            EF_U32(state + 0x64u) = g_dig_service_mixed_samples;
            convert_dig_output_buffer_117a0f(state, (uint32_t)g_dig_service_buffer_index ^ 1u);

            state = g_dig_service_driver;
            if ((EF_U8(state + 0x1cu) & 0x10u) != 0) {
                g_dig_service_buffer_message[2] = 0;
                g_dig_service_buffer_message[3] = (uint16_t)g_dig_service_buffer_index ^ 1u;
                guest_fn_101f88(EF_U32(state), 0x405u,
                                ef_guest_address(g_dig_service_buffer_message), 0);
            }

            state = g_dig_service_driver;
            if (EF_U32(state + 0x64u) != 0) {
                EF_U32(state + 0x58u) = 0;
            } else {
                uint32_t idle_count = EF_U32(state + 0x58u);

                EF_U32(state + 0x58u) = idle_count + 1u;
                if (idle_count == 2u)
                    stop_object_105334(state);
            }
        }
    }
    if (g_dig_service_irq_enabled != 0)
        AIL_restore_interrupts(g_dig_service_irq_state);
    g_dig_service_active = 0;
}
