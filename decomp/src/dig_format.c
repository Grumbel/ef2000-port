/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Output format and DMA buffer selection for the AIL digital driver. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Digital driver state; see ail_driver.c. */
#define DIG_INFO           0x04u  /* driver info: format flags, then format records */
#define DIG_BUFFER         0x08u  /* two real-mode seg:off half-buffer pointers */
#define DIG_BUFFER_SIZE    0x10u  /* bytes per DMA half buffer */
#define DIG_RATE           0x14u  /* sample rate */
#define DIG_FORMAT         0x18u  /* 0 mono 8, 1 mono 16, 2 stereo 8, 3 stereo 16 */
#define DIG_FORMAT_FIELD   0x1cu
#define DIG_DMA_SEGMENT    0x20u  /* real-mode segment << 16 */
#define DIG_HALF_0         0x2cu  /* linear address of the first half buffer */
#define DIG_HALF_1         0x30u
#define DIG_CHANNELS       0x3cu
#define DIG_SAMPLE_BYTES   0x40u
#define DIG_ACTIVE         0x54u
#define DIG_SAMPLE_LIST    0x5cu
#define DIG_SAMPLE_COUNT   0x60u

#define SAMPLE_SIZE        0x894u
#define SAMPLE_STATUS      0x004u
#define SAMPLE_SAVED       0x890u  /* status saved across the reconfiguration */
#define SAMPLE_PLAYING     4u
#define SAMPLE_STOPPED     8u

/* Format records of the driver info, 14 bytes each from +0. */
#define FORMAT_SIZE        14u
#define FORMAT_RATES       0x10u  /* three words */
#define FORMAT_MIN_BUFFER  0x16u
#define FORMAT_MAX_BUFFER  0x18u
#define FORMAT_FIELD       0x1au

#define g_dig_use_stereo    EF_U32(0x004dd7e8u)
#define g_dig_use_16_bits   EF_U32(0x004dd7ecu)
#define g_dig_rate_pref     EF_U32(0x004dd7d0u)  /* 0..2 picks a rate, else Hz */
#define g_dig_buffer_size   EF_S32(0x004dd7d4u)
#define g_dig_latency       EF_S32(0x004dd7d8u)  /* milliseconds */
#define g_dig_vdm           EF_U32(0x004dd814u)
#define AIL_ERROR_TEXT      0x004dd6b0u
#define TEXT_VDM_BUFFER     0x001948f0u /* "Minimum DMA buffer size too large for VDM\n" */
#define TEXT_VDM_BUFFER_LEN 43u
#define VDM_MAX_BUFFER      0x800

static ef_addr32 sample_at(ef_addr32 state, int32_t i)
{
    return EF_U32(state + DIG_SAMPLE_LIST) + (uint32_t)i * SAMPLE_SIZE;
}

static ef_addr32 format_record(ef_addr32 state)
{
    return EF_U32(state + DIG_INFO) + EF_U32(state + DIG_FORMAT) * FORMAT_SIZE;
}

/* Linear address of a real-mode seg:off pointer. */
static uint32_t real_to_linear(uint32_t pointer)
{
    return (pointer >> 16) * 16u + (pointer & 0xffffu) + g_runtime_segment_base;
}

static void reset_output(ef_addr32 state)
{
    clear_buffer_117aa2(0, 0, 0, 0, state);
    convert_dig_output_buffer_117a0f(state, 0);
    convert_dig_output_buffer_117a0f(state, 1);
}

/* Rate of the current format: one of its three rates by index, or the one
 * nearest the preferred rate (the later on ties). */
static uint32_t pick_rate(ef_addr32 format)
{
    uint32_t rates[3];
    int32_t best = 0x7fffffff;
    uint32_t pick = 0;
    uint32_t i;

    for (i = 0; i < 3u; i++)
        rates[i] = EF_U16(format + FORMAT_RATES + i * 2u);
    if (g_dig_rate_pref <= 2u)
        return rates[g_dig_rate_pref];
    for (i = 0; i < 3u; i++) {
        int32_t distance = (int32_t)abs_a28f2((int32_t)(g_dig_rate_pref - rates[i]));

        if (distance <= best) {
            best = distance;
            pick = i;
        }
    }
    return rates[pick];
}

/* 0x10585c, 1079 bytes. Choose the output format: the first one the driver
 * supports, trying the preferred stereo/16-bit combination first, then its
 * rate, the channel count and sample size, and a half-buffer size: the power
 * of two from 8 up to half the buffer size nearest the latency's bytes,
 * within the format's limits. Under a VDM the buffer is capped at 0x800
 * bytes; a format whose minimum is larger fails with an error text and 0.
 * The DMA buffer is rounded up to a 4K boundary there. Writes the two half
 * buffer pointers and their linear addresses. A running driver has its
 * samples stopped and output halted around this and restarted after
 * (cdecl, state on the stack); returns 1. */
uint32_t configure_dig_format_10585c(ef_addr32 state)
{
    uint32_t active = EF_U32(state + DIG_ACTIVE);
    uint32_t preference, i;
    ef_addr32 format, buffer;
    int32_t min_size, max_size, limit, size, best, pick;
    uint32_t dma;

    if (active != 0u) {
        for (i = 0; (int32_t)i < EF_S32(state + DIG_SAMPLE_COUNT); i++) {
            ef_addr32 sample = sample_at(state, (int32_t)i);

            EF_U32(sample + SAMPLE_SAVED) = EF_U32(sample + SAMPLE_STATUS);
            if (EF_U32(sample + SAMPLE_STATUS) == SAMPLE_PLAYING)
                EF_U32(sample + SAMPLE_STATUS) = SAMPLE_STOPPED;
        }
        stop_object_105334(state);
        reset_output(state);
    }

    /* The original only defines preferences 0..3. */
    preference = g_dig_use_stereo * 2u | g_dig_use_16_bits;
    for (i = 0; i < 4u; i++) {
        if (EF_U8(EF_U32(state + DIG_INFO) + (i ^ preference)) != 0u) {
            EF_U32(state + DIG_FORMAT) = i ^ preference;
            break;
        }
    }
    format = format_record(state);
    EF_U32(state + DIG_FORMAT_FIELD) = EF_U32(format + FORMAT_FIELD);
    EF_U32(state + DIG_RATE) = pick_rate(format);

    switch (EF_U32(state + DIG_FORMAT)) {
    case 0:
        EF_U32(state + DIG_CHANNELS) = 1;
        EF_U32(state + DIG_SAMPLE_BYTES) = 1;
        break;
    case 1:
        EF_U32(state + DIG_CHANNELS) = 1;
        EF_U32(state + DIG_SAMPLE_BYTES) = 2;
        break;
    case 2:
        EF_U32(state + DIG_CHANNELS) = 2;
        EF_U32(state + DIG_SAMPLE_BYTES) = 1;
        break;
    case 3:
        EF_U32(state + DIG_CHANNELS) = 2;
        EF_U32(state + DIG_SAMPLE_BYTES) = 2;
        break;
    }
    EF_U32(state + DIG_BUFFER_SIZE) =
        (uint32_t)((int32_t)(EF_U32(state + DIG_RATE) * (uint32_t)g_dig_latency) / 1000) *
        EF_U32(state + DIG_SAMPLE_BYTES) * EF_U32(state + DIG_CHANNELS);

    format = format_record(state);
    min_size = EF_U16(format + FORMAT_MIN_BUFFER);
    max_size = EF_U16(format + FORMAT_MAX_BUFFER);
    if (g_dig_vdm != 0u) {
        if (max_size > VDM_MAX_BUFFER)
            max_size = VDM_MAX_BUFFER;
        if (min_size > VDM_MAX_BUFFER) {
            for (i = 0; i < TEXT_VDM_BUFFER_LEN; i++)
                EF_U8(AIL_ERROR_TEXT + i) = EF_U8(TEXT_VDM_BUFFER + i);
            return 0;
        }
    }

    /* The original leaves the pick unset when half the buffer size is
     * below 8. */
    best = 0x7fffffff;
    pick = 0;
    limit = g_dig_buffer_size / 2;
    for (size = 8; size <= limit; size += size) {
        int32_t distance = (int32_t)abs_a28f2(size - EF_S32(state + DIG_BUFFER_SIZE));

        if (distance <= best) {
            pick = size;
            best = distance;
        }
    }
    if (pick < min_size)
        pick = min_size;
    if (max_size < pick)
        pick = max_size;
    EF_U32(state + DIG_BUFFER_SIZE) = (uint32_t)pick;

    dma = EF_U32(state + DIG_DMA_SEGMENT);
    if (g_dig_vdm != 0u)
        dma = (((dma >> 12) + 0xfffu) & 0xff000u) << 12;
    buffer = EF_U32(state + DIG_BUFFER);
    EF_U32(buffer) = dma;
    EF_U32(buffer + 4u) = dma + EF_U32(state + DIG_BUFFER_SIZE);
    EF_U32(state + DIG_HALF_0) = real_to_linear(EF_U32(EF_U32(state + DIG_BUFFER)));
    EF_U32(state + DIG_HALF_1) = real_to_linear(EF_U32(EF_U32(state + DIG_BUFFER) + 4u));

    if (active != 0u) {
        for (i = 0; (int32_t)i < EF_S32(state + DIG_SAMPLE_COUNT); i++) {
            ef_addr32 sample = sample_at(state, (int32_t)i);

            EF_U32(sample + SAMPLE_STATUS) = EF_U32(sample + SAMPLE_SAVED);
        }
        reset_output(state);
        guest_fn_1052f0(state);
    }
    return 1;
}
