/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

#ifdef __WATCOMC__
static uint8_t read_gameport(void);
#pragma aux read_gameport = "mov dx,201h" "in al,dx" \
    value [al] modify exact [eax edx]

/* The RC timing loop uses one port read per sample. Keep its instruction
 * cadence and the CX test in STI's interrupt shadow in the device primitive. */
static uint32_t time_gameport_axes(uint32_t control, uint32_t limit, uint32_t *counts);
#pragma aux time_gameport_axes = \
    "push ebp" "push edx" "mov dx,201h" \
    "xor esi,esi" "xor edi,edi" "xor ebx,ebx" "xor ebp,ebp" \
    "cli" "out dx,al" "in al,dx" "xchg ebx,ebx" \
    "sample:" "in al,dx" \
    "ror al,1" "adc esi,0" "ror al,1" "adc edi,0" \
    "ror al,1" "adc ebx,0" "ror al,1" "adc ebp,0" \
    "test al,ah" "loopne sample" \
    "sti" "jcxz expired" \
    "pop edx" "mov [edx],esi" "mov [edx+4],edi" \
    "mov [edx+8],ebx" "mov [edx+12],ebp" "pop ebp" \
    "mov eax,-1" "jmp done" \
    "expired:" "pop edx" "pop ebp" "xor eax,eax" "done:" \
    parm [eax] [ecx] [edx] value [eax] modify exact [eax ebx ecx edx esi edi]
#elif defined(EF_DECOMP_NATIVE)
#include "ef_platform.h"
#define read_gameport platform_gameport_read
#define time_gameport_axes platform_gameport_time
#else
/* Host tests without a gameport: port 0x201 reads as a disconnected
 * device (0xff), so the stability check never passes and no axis is timed. */
static uint8_t read_gameport(void)
{
    return 0xffu;
}

static uint32_t time_gameport_axes(uint32_t control, uint32_t limit, uint32_t *counts)
{
    (void)control;
    (void)limit;
    (void)counts;
    return 0;
}
#endif

static int gameport_ready(void)
{
    unsigned attempt;

    for (attempt = 0; attempt < 20; ++attempt) {
        uint8_t first = read_gameport();
        uint8_t second = read_gameport();
        if (first == second && (second & 3u) == 0)
            return 1;
    }
    return 0;
}

/* 0xd66c2, 358 bytes. Read active-low buttons and average enabled axes. */
uint32_t poll_gameport_d66c2(void)
{
    uint8_t buttons = (uint8_t)~read_gameport();
    uint32_t counts[4];
    uint32_t channel;
    uint32_t slot;
    uint32_t enabled;

    for (channel = 3; channel != 0; --channel)
        g_gameport_extra_buttons[channel - 1] = (buttons & (0x10u << channel)) ? 0xff : 0;
    g_mouse_button_down = (buttons & 0x10u) ? 0xff : 0;

    if (!gameport_ready() ||
        !time_gameport_axes(g_gameport_control, g_gameport_sample_limit, counts))
        return 0;

    g_gameport_sample_offset = (g_gameport_sample_offset + 4u) & 12u;
    slot = g_gameport_sample_offset / 4u;
    enabled = g_gameport_control;
    for (channel = 0; channel < 4; ++channel) {
        ef_gameport_axis *axis = &g_gameport_axes[channel];
        if ((enabled & (0x1000u << channel)) == 0)
            continue;
        axis->samples[slot] = counts[channel];
        if (channel == 3)
            g_gameport_axis_four_first_sample = axis->samples[0];
        axis->average = (axis->samples[0] + axis->samples[1] +
                         axis->samples[2] + axis->samples[3]) / 4u;
    }
    return UINT32_MAX;
}
