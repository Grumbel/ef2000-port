/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Calls of the AIL library with a trace line. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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

/* 0x101ddc, 53 bytes. AIL trace wrapper for 0x104694 (cdecl, all arguments on the stack). */
uint32_t trace_call_101ddc(void)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001938e8u);
    result = guest_fn_104694_t();
    if (g_ail_trace_enabled == 1u)
        return open_list_node_bc421(g_ail_trace_stream); /* tail jump into 0xbc421 */
    return result;
}

/* 0x101e14, 92 bytes. AIL trace wrapper for 0x1041e4 with result trace (cdecl, all arguments on the stack). */
uint32_t EF_CDECL trace_call_101e14(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001938f8u, a0, a1);
    result = guest_fn_1041e4_t(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x101e80, 84 bytes. AIL trace wrapper for 0x111118 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_101e80(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193924u, a0);
    result = guest_fn_111118_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x101ed4, 52 bytes. Trace wrapper for 0x111142. */
void trace_call_101ed4(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193950u, a, b);
    guest_fn_111142(a, b);
}

/* 0x101f08, 58 bytes. AIL trace wrapper for 0x1111b1 (cdecl, all arguments on the stack). */
uint32_t trace_call_101f08(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193970u, a0, a1, a2);
    return guest_fn_1111b1_t(a0, a1, a2);
}

/* 0x101f44, 44 bytes. Trace wrapper for 0x1111ca. */
void trace_call_101f44(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193990u, a);
    guest_fn_1111ca(a);
}

/* 0x101f88, 106 bytes. AIL trace wrapper for 0x11124c with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_101f88(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001939acu, a0, a1, a2, a3);
    result = guest_fn_11124c_t(a0, a1, a2, a3);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x101ff4, 44 bytes. Trace wrapper for 0x1112ed. */
void trace_call_101ff4(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001939d4u, a);
    wait_display_retrace_1112ed(a);
}

/* 0x102144, 84 bytes. AIL trace wrapper for 0x111365 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_102144(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193a70u, a0);
    result = guest_fn_111365_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193a60u, result);
    return result;
}

/* 0x102198, 92 bytes. AIL trace wrapper for 0x1113ac with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_102198(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193a8cu, a0, a1);
    result = guest_fn_1113ac_t(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193a60u, result);
    return result;
}

/* 0x1021f4, 52 bytes. Trace wrapper for 0x1114c7. */
void EF_CDECL trace_call_1021f4(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193aa8u, a, b);
    guest_fn_1114c7(a, b);
}

/* 0x102228, 52 bytes. Trace wrapper for 0x1114f7. */
void trace_call_102228(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ac8u, a, b);
    guest_fn_1114f7(a, b);
}

/* 0x10225c, 52 bytes. Trace wrapper for 0x111527. */
void EF_CDECL trace_call_10225c(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ae8u, a, b);
    guest_fn_111527(a, b);
}

/* 0x1022dc, 44 bytes. Trace wrapper for 0x11141f. */
void trace_call_1022dc(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193b24u, a);
    guest_fn_11141f(a);
}

/* 0x102330, 44 bytes. Trace wrapper for 0x111473. */
void EF_CDECL trace_call_102330(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193b54u, a);
    guest_fn_111473(a);
}

/* 0x102384, 44 bytes. Trace wrapper for 0x1113d4. */
void EF_CDECL trace_call_102384(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193b80u, a);
    guest_fn_1113d4(a);
}

/* 0x1023b0, 38 bytes. AIL trace wrapper for 0x1113fb (no arguments, tail call). */
uint32_t trace_call_1023b0(void)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ba0u);
    return guest_fn_1113fb_t();
}

/* 0x1023d8, 84 bytes. AIL trace wrapper for 0x104504 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_1023d8(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193bbcu, a0);
    result = guest_fn_104504_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x10242c, 92 bytes. AIL trace wrapper for 0x104200 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_10242c(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193bdcu, a0, a1);
    result = install_driver_104200(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x102488, 44 bytes. Trace wrapper for 0x104464. */
void trace_call_102488(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193bfcu, a);
    guest_fn_104464(a);
}

/* 0x1024b4, 84 bytes. AIL trace wrapper for 0x106514 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_1024b4(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193c18u, a0);
    result = guest_fn_106514_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x102508, 92 bytes. AIL trace wrapper for 0x106464 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_102508(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193c34u, a0, a1);
    result = guest_fn_106464_t(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x102590, 84 bytes. AIL trace wrapper for 0x1065c8 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_102590(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193c7cu, a0);
    result = guest_fn_1065c8_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x102644, 44 bytes. Trace wrapper for 0x106634. */
void trace_call_102644(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193cc8u, a);
    guest_fn_106634(a);
}

/* 0x102670, 44 bytes. Trace wrapper for 0x106644. */
void trace_call_102670(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193cecu, a);
    reset_stream_block_106644(a);
}

/* 0x1026fc, 58 bytes. AIL trace wrapper for 0x106718 (cdecl, all arguments on the stack). */
uint32_t trace_call_1026fc(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d28u, a0, a1, a2);
    return guest_fn_106718_t(a0, a1, a2);
}

/* 0x102738, 58 bytes. AIL trace wrapper for 0x106740 (cdecl, all arguments on the stack). */
uint32_t trace_call_102738(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d50u, a0, a1, a2);
    return guest_fn_106740_t(a0, a1, a2);
}

/* 0x102774, 44 bytes. Trace wrapper for 0x10683c. */
void trace_call_102774(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d74u, a);
    stop_selected_10683c(a);
}

/* 0x1027a0, 44 bytes. Trace wrapper for 0x10687c. */
void EF_CDECL trace_call_1027a0(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d8cu, a);
    pause_object_10687c(a);
}

/* 0x1027cc, 44 bytes. Trace wrapper for 0x106894. */
void trace_call_1027cc(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193da4u, a);
    resume_object_106894(a);
}

/* 0x1027f8, 44 bytes. Trace wrapper for 0x1068b8. */
void trace_call_1027f8(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193dc0u, a);
    deactivate_record_1068b8(a);
}

/* 0x102824, 52 bytes. Trace wrapper for 0x10677c. */
void EF_CDECL trace_call_102824(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193dd8u, a, b);
    guest_fn_10677c(a, b);
}

/* 0x102858, 52 bytes. Trace wrapper for 0x10679c. */
void EF_CDECL trace_call_102858(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e00u, a, b);
    set_field_10679c(a, b);
}

/* 0x10288c, 52 bytes. Trace wrapper for 0x1067cc. */
void trace_call_10288c(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e20u, a, b);
    guest_fn_1067cc(a, b);
}

/* 0x1028c0, 52 bytes. Trace wrapper for 0x10682c. */
void EF_CDECL trace_call_1028c0(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e40u, a, b);
    guest_fn_10682c(a, b);
}

/* 0x1028f4, 84 bytes. AIL trace wrapper for 0x106708 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_1028f4(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e64u, a0);
    result = guest_fn_106708_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193a60u, result);
    return result;
}

/* 0x102a98, 52 bytes. Trace wrapper for 0x106988. */
void trace_call_102a98(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ef4u, a, b);
    set_and_notify_106988(a, b);
}

/* 0x102dbc, 92 bytes. AIL trace wrapper for 0x106938 with result trace (cdecl, all arguments on the stack). */
uint32_t EF_CDECL trace_call_102dbc(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194074u, a0, a1);
    result = guest_fn_106938_t(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x102f60, 84 bytes. AIL trace wrapper for 0x113af0 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_102f60(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x0019412cu, a0);
    result = guest_fn_113af0_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x102fb4, 92 bytes. AIL trace wrapper for 0x113a40 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_102fb4(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194148u, a0, a1);
    result = guest_fn_113a40_t(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x10303c, 84 bytes. AIL trace wrapper for 0x113c7c with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_10303c(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194190u, a0);
    result = guest_fn_113c7c_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x1030bc, 95 bytes. AIL trace wrapper for 0x113d10 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_1030bc(uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001941d8u, a0, a1, a2);
    result = guest_fn_113d10_t(a0, a1, a2);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x10311c, 44 bytes. Trace wrapper for 0x11402c. */
void trace_call_10311c(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001941fcu, a);
    guest_fn_11402c(a);
}

/* 0x103148, 44 bytes. Trace wrapper for 0x114058. */
void trace_call_103148(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194218u, a);
    guest_fn_114058(a);
}

/* 0x1031a0, 44 bytes. Trace wrapper for 0x114170. */
void trace_call_1031a0(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194250u, a);
    guest_fn_114170(a);
}

/* 0x1031cc, 58 bytes. AIL trace wrapper for 0x1141b0 (cdecl, all arguments on the stack). */
uint32_t trace_call_1031cc(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194268u, a0, a1, a2);
    return guest_fn_1141b0_t(a0, a1, a2);
}

/* 0x1034b0, 84 bytes. AIL trace wrapper for 0x113b78 with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_1034b0(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001943c4u, a0);
    result = guest_fn_113b78_t(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x103778, 102 bytes. AIL trace wrapper for 0x11451c with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_103778(uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001944ecu, a0, a1, a2);
    result = guest_fn_11451c_t(a0, a1, a2);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194514u, EF_U32(a2) + 1u, EF_U32(a1) + 1u);
    return result;
}

/* 0x103b08, 84 bytes. AIL trace wrapper for 0x1146ec with result trace (cdecl, all arguments on the stack). */
uint32_t trace_call_103b08(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001946b0u, a0);
    result = lock_midi_channel_1146ec(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x103c28, 81 bytes. AIL trace wrapper for 0x1149e0 (cdecl, all arguments on the stack). */
uint32_t trace_call_103c28(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194734u, a0, a1, a2, a3, a4);
    return guest_fn_1149e0_t(a0, a1, a2, a3, a4);
}
