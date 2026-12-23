/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Calls of the AIL library with a trace line. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x103244, 52 bytes. Trace wrapper for 0x1141a0. */
void AIL_set_sequence_loop_count(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001942b4u, a, b);
    guest_fn_1141a0(a, b);
}

/* 0x1033c8, 52 bytes. Trace wrapper for 0x1142cc. */
void AIL_set_XMIDI_master_volume(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194350u, a, b);
    guest_fn_1142cc(a, b);
}

/* 0x103504, 44 bytes. Trace wrapper for 0x113c24. */
void AIL_set_GTL_filename_prefix(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001943e0u, a);
    guest_fn_113c24(a);
}

/* 0x1037e0, 52 bytes. Trace wrapper for 0x11458c. */
void AIL_branch_index(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194524u, a, b);
    guest_fn_11458c(a, b);
}

/* 0x103b5c, 52 bytes. Trace wrapper for 0x114878. */
void AIL_release_channel(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001946c8u, a, b);
    AIL_API_release_channel(a, b);
}

/* 0x103b90, 58 bytes. Trace wrapper for 0x114994. */
void AIL_map_sequence_channel(uint32_t a, uint32_t b, uint32_t c)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001946e8u, a, b, c);
    guest_fn_114994(a, b, c);
}

/* 0x101ddc, 53 bytes. AIL trace wrapper for 0x104694 (cdecl, all arguments on the stack). */
uint32_t AIL_shutdown(void)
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
uint32_t EF_CDECL AIL_set_preference(uint32_t a0, uint32_t a1)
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
uint32_t AIL_get_real_vect(uint32_t a0)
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
void AIL_set_real_vect(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193950u, a, b);
    guest_fn_111142(a, b);
}

/* 0x101f08, 58 bytes. AIL trace wrapper for 0x1111b1 (cdecl, all arguments on the stack). */
uint32_t AIL_set_USE16_ISR(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193970u, a0, a1, a2);
    return guest_fn_1111b1_t(a0, a1, a2);
}

/* 0x101f44, 44 bytes. Trace wrapper for 0x1111ca. */
void AIL_restore_USE16_ISR(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193990u, a);
    guest_fn_1111ca(a);
}

/* 0x101f88, 106 bytes. AIL trace wrapper for 0x11124c with result trace (cdecl, all arguments on the stack). */
uint32_t AIL_call_driver(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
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
void AIL_delay(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001939d4u, a);
    AIL_API_delay(a);
}

/* 0x102144, 84 bytes. AIL trace wrapper for 0x111365 with result trace (cdecl, all arguments on the stack). */
uint32_t AIL_register_timer(uint32_t a0)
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
uint32_t AIL_set_timer_user(uint32_t a0, uint32_t a1)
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
void EF_CDECL AIL_set_timer_period(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193aa8u, a, b);
    guest_fn_1114c7(a, b);
}

/* 0x102228, 52 bytes. Trace wrapper for 0x1114f7. */
void AIL_set_timer_frequency(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ac8u, a, b);
    guest_fn_1114f7(a, b);
}

/* 0x10225c, 52 bytes. Trace wrapper for 0x111527. */
void EF_CDECL AIL_set_timer_divisor(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ae8u, a, b);
    guest_fn_111527(a, b);
}

/* 0x1022dc, 44 bytes. Trace wrapper for 0x11141f. */
void AIL_start_timer(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193b24u, a);
    guest_fn_11141f(a);
}

/* 0x102330, 44 bytes. Trace wrapper for 0x111473. */
void EF_CDECL AIL_stop_timer(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193b54u, a);
    guest_fn_111473(a);
}

/* 0x102384, 44 bytes. Trace wrapper for 0x1113d4. */
void EF_CDECL AIL_release_timer_handle(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193b80u, a);
    guest_fn_1113d4(a);
}

/* 0x1023b0, 38 bytes. AIL trace wrapper for 0x1113fb (no arguments, tail call). */
uint32_t AIL_release_all_timers(void)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ba0u);
    return guest_fn_1113fb_t();
}

/* 0x1023d8, 84 bytes. AIL trace wrapper for 0x104504 with result trace (cdecl, all arguments on the stack). */
uint32_t AIL_get_IO_environment(uint32_t a0)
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
uint32_t AIL_install_driver(uint32_t a0, uint32_t a1)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193bdcu, a0, a1);
    result = AIL_API_install_driver(a0, a1);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193940u, result);
    return result;
}

/* 0x102488, 44 bytes. Trace wrapper for 0x104464. */
void AIL_uninstall_driver(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193bfcu, a);
    guest_fn_104464(a);
}

/* 0x1024b4, 84 bytes. AIL trace wrapper for 0x106514 with result trace (cdecl, all arguments on the stack). */
uint32_t AIL_install_DIG_INI(uint32_t a0)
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
uint32_t AIL_install_DIG_driver_file(uint32_t a0, uint32_t a1)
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
uint32_t AIL_allocate_sample_handle(uint32_t a0)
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
void AIL_release_sample_handle(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193cc8u, a);
    guest_fn_106634(a);
}

/* 0x102670, 44 bytes. Trace wrapper for 0x106644. */
void AIL_init_sample(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193cecu, a);
    AIL_API_init_sample(a);
}

/* 0x1026fc, 58 bytes. AIL trace wrapper for 0x106718 (cdecl, all arguments on the stack). */
uint32_t AIL_set_sample_address(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d28u, a0, a1, a2);
    return guest_fn_106718_t(a0, a1, a2);
}

/* 0x102738, 58 bytes. AIL trace wrapper for 0x106740 (cdecl, all arguments on the stack). */
uint32_t AIL_set_sample_type(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d50u, a0, a1, a2);
    return guest_fn_106740_t(a0, a1, a2);
}

/* 0x102774, 44 bytes. Trace wrapper for 0x10683c. */
void AIL_start_sample(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d74u, a);
    AIL_API_start_sample(a);
}

/* 0x1027a0, 44 bytes. Trace wrapper for 0x10687c. */
void EF_CDECL AIL_stop_sample(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193d8cu, a);
    AIL_API_stop_sample(a);
}

/* 0x1027cc, 44 bytes. Trace wrapper for 0x106894. */
void AIL_resume_sample(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193da4u, a);
    AIL_API_resume_sample(a);
}

/* 0x1027f8, 44 bytes. Trace wrapper for 0x1068b8. */
void AIL_end_sample(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193dc0u, a);
    AIL_API_end_sample(a);
}

/* 0x102824, 52 bytes. Trace wrapper for 0x10677c. */
void EF_CDECL AIL_set_sample_playback_rate(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193dd8u, a, b);
    guest_fn_10677c(a, b);
}

/* 0x102858, 52 bytes. Trace wrapper for 0x10679c. */
void EF_CDECL AIL_set_sample_volume(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e00u, a, b);
    AIL_API_set_sample_volume(a, b);
}

/* 0x10288c, 52 bytes. Trace wrapper for 0x1067cc. */
void AIL_set_sample_pan(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e20u, a, b);
    guest_fn_1067cc(a, b);
}

/* 0x1028c0, 52 bytes. Trace wrapper for 0x10682c. */
void EF_CDECL AIL_set_sample_loop_count(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193e40u, a, b);
    guest_fn_10682c(a, b);
}

/* 0x1028f4, 84 bytes. AIL trace wrapper for 0x106708 with result trace (cdecl, all arguments on the stack). */
uint32_t AIL_sample_status(uint32_t a0)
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
void AIL_set_digital_master_volume(uint32_t a, uint32_t b)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193ef4u, a, b);
    AIL_API_set_digital_master_volume(a, b);
}

/* 0x102dbc, 92 bytes. AIL trace wrapper for 0x106938 with result trace (cdecl, all arguments on the stack). */
uint32_t EF_CDECL AIL_register_EOS_callback(uint32_t a0, uint32_t a1)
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
uint32_t AIL_install_MDI_INI(uint32_t a0)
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
uint32_t AIL_install_MDI_driver_file(uint32_t a0, uint32_t a1)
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
uint32_t AIL_allocate_sequence_handle(uint32_t a0)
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
uint32_t AIL_init_sequence(uint32_t a0, uint32_t a1, uint32_t a2)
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
void AIL_start_sequence(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001941fcu, a);
    guest_fn_11402c(a);
}

/* 0x103148, 44 bytes. Trace wrapper for 0x114058. */
void AIL_stop_sequence(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194218u, a);
    guest_fn_114058(a);
}

/* 0x1031a0, 44 bytes. Trace wrapper for 0x114170. */
void AIL_end_sequence(uint32_t a)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194250u, a);
    guest_fn_114170(a);
}

/* 0x1031cc, 58 bytes. AIL trace wrapper for 0x1141b0 (cdecl, all arguments on the stack). */
uint32_t AIL_set_sequence_tempo(uint32_t a0, uint32_t a1, uint32_t a2)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194268u, a0, a1, a2);
    return guest_fn_1141b0_t(a0, a1, a2);
}

/* 0x1034b0, 84 bytes. AIL trace wrapper for 0x113b78 with result trace (cdecl, all arguments on the stack). */
uint32_t AIL_MDI_driver_type(uint32_t a0)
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
uint32_t AIL_sequence_position(uint32_t a0, uint32_t a1, uint32_t a2)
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
uint32_t AIL_lock_channel(uint32_t a0)
{
    uint32_t result;
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x001946b0u, a0);
    result = AIL_API_lock_channel(a0);
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00193914u, result);
    return result;
}

/* 0x103c28, 81 bytes. AIL trace wrapper for 0x1149e0 (cdecl, all arguments on the stack). */
uint32_t AIL_send_channel_voice_message(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    if (g_ail_trace_enabled == 1u)
        guest_fn_bc400(g_ail_trace_stream, 0x00194734u, a0, a1, a2, a3, a4);
    return guest_fn_1149e0_t(a0, a1, a2, a3, a4);
}
