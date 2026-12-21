/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_AUDIO_H
#define EF_NATIVE_AUDIO_H

#include "ef_types.h"

/* Standalone replacement for the AIL digital output driver. Keep handles
 * and the accumulator in guest RAM, and submit interleaved stereo to SDL. */
enum {
    EF_AUDIO_RATE = 22050,
    EF_AUDIO_CHANNELS = 14,
    EF_AUDIO_FRAMES = 512,
    EF_AUDIO_SAMPLES = 2 * EF_AUDIO_FRAMES,
    EF_AUDIO_DRIVER_BYTES = 0x80 + EF_AUDIO_CHANNELS * 0x894 + EF_AUDIO_SAMPLES * 4
};
void ef_native_audio_install(ef_addr32 driver);
void ef_native_audio_mix(ef_addr32 driver, int16_t output[EF_AUDIO_SAMPLES]);

#endif
