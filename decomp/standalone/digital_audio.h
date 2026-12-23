/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_native_audio.h"
#include <string.h>

/* The .SAM files are unsigned mono bytes. Supply the stereo kernel that
 * 0x1177f4 normally selects from the DOS driver's assembly table. The
 * recovered mixer handles repeats, sample positions and end callbacks. */
void mix_pcm(ef_mix_cursors *cursors, ef_addr32 history, uint32_t selector)
{
    uint32_t phase = 0;
    uint32_t step = (selector & 0x20u) ? g_dig_resample_step : 1;
    uint32_t fraction = (selector & 0x20u) ? g_dig_resample_fraction : 0;
    while (cursors->source < g_dig_mix_source_end &&
           cursors->destination < g_dig_mix_buffer_end) {
        uint32_t offset = EF_U8(cursors->source) * 4u;
        EF_S32(cursors->destination) += EF_S32(history + offset);
        EF_S32(cursors->destination + 4u) += EF_S32(history + 0x400u + offset);
        cursors->destination += 8u;
        phase += fraction;
        cursors->source += step + (phase < fraction);
    }
}

ef_addr32 call_sample_callback(ef_addr32 callback, ef_addr32 sample,
                               ef_addr32 destination)
{
    guest_callptr1_x(callback, sample);
    return destination;
}

void ef_native_audio_install(ef_addr32 driver)
{
    ef_addr32 samples = driver + 0x80u;
    memset(ef_guest_memory_ptr(driver), 0, EF_AUDIO_DRIVER_BYTES);
    EF_U16(driver + 0x14u) = EF_AUDIO_RATE;
    EF_U32(driver + 0x18u) = 3; /* stereo, 16 bit */
    EF_U32(driver + 0x4cu) = EF_AUDIO_SAMPLES * 4u;
    EF_U32(driver + 0x50u) = samples + EF_AUDIO_CHANNELS * 0x894u;
    EF_U32(driver + 0x5cu) = samples;
    EF_U32(driver + 0x60u) = EF_AUDIO_CHANNELS;
    EF_U32(driver + 0x68u) = 127;
    for (unsigned i = 0; i < EF_AUDIO_CHANNELS; ++i) {
        ef_addr32 sample = samples + i * 0x894u;
        EF_U32(sample) = driver;
        AIL_API_release_sample_handle(sample);
    }
}

void ef_native_audio_mix(ef_addr32 driver, int16_t output[EF_AUDIO_SAMPLES])
{
    int32_t *buffer = ef_guest_memory_ptr(EF_U32(driver + 0x50u));
    memset(buffer, 0, EF_AUDIO_SAMPLES * sizeof(*buffer));
    for (unsigned i = 0; i < EF_AUDIO_CHANNELS; ++i) {
        ef_addr32 sample = EF_U32(driver + 0x5cu) + i * 0x894u;
        if (AIL_API_sample_status(sample) == 4u)
            mix_digital_sample_1177f4(sample);
    }
    for (unsigned i = 0; i < EF_AUDIO_SAMPLES; ++i) {
        int32_t value = buffer[i];
        output[i] = value > 32767 ? 32767 : value < -32768 ? -32768 : (int16_t)value;
    }
}
