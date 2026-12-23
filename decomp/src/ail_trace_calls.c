/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Calls of the AIL library with a trace line. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x103244, 52 bytes. Trace wrapper for 0x1141a0. */
void trace_call_103244(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001942b4u, a, b);
    guest_fn_1141a0(a, b);
}

/* 0x1033c8, 52 bytes. Trace wrapper for 0x1142cc. */
void trace_call_1033c8(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194350u, a, b);
    guest_fn_1142cc(a, b);
}

/* 0x103504, 44 bytes. Trace wrapper for 0x113c24. */
void trace_call_103504(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001943e0u, a);
    guest_fn_113c24(a);
}

/* 0x1037e0, 52 bytes. Trace wrapper for 0x11458c. */
void trace_call_1037e0(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194524u, a, b);
    guest_fn_11458c(a, b);
}

/* 0x103b5c, 52 bytes. Trace wrapper for 0x114878. */
void trace_call_103b5c(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001946c8u, a, b);
    release_midi_channel_114878(a, b);
}

/* 0x103b90, 58 bytes. Trace wrapper for 0x114994. */
void trace_call_103b90(uint32_t a, uint32_t b, uint32_t c)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001946e8u, a, b, c);
    guest_fn_114994(a, b, c);
}
