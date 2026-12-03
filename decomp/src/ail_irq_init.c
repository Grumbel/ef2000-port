/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stdint.h>
#include "ef_abi.h"
#include "ef_globals.h"
#ifndef __WATCOMC__
#include "ef_mem.h"
#endif

#ifdef __WATCOMC__
static uint16_t read_ail_data_selector(void);
#pragma aux read_ail_data_selector = "mov ax,ds" value [ax] modify exact [ax]

/* Keep the protected selector loaded through the real-mode query. */
static uint64_t query_ail_irq_vectors(uint32_t *realmode_vector);
#pragma aux query_ail_irq_vectors = \
    "push es" "push eax" "mov ecx,8" "push ecx" \
    "mov eax,2502h" "call dos_int21_register_gate" \
    "pop ecx" "push ebx" "push es" \
    "mov eax,2503h" "call dos_int21_register_gate" \
    "pop edx" "pop eax" "pop ecx" "pop es" \
    "mov [ecx],ebx" "movzx edx,dx" \
    parm [eax] value [edx eax] modify exact [eax ebx ecx edx]

static void install_ail_irq(uint32_t protected_offset, uint32_t realmode_vector);
#pragma aux install_ail_irq = \
    "push ds" "mov bx,cs" "mov ds,bx" "mov cl,8" \
    "mov edx,110de6h" "mov eax,2506h" "call dos_int21_register_gate" \
    "pop ds" parm [ebx] [ecx] modify exact [eax ebx ecx edx]

static void initialize_ail_irq_tables_body(void);
static void initialize_ail_irq_tables_critical(void);
#pragma aux initialize_ail_irq_tables_critical = \
    "push es" "pushfd" "cli" "push ds" "pop es" "cld" \
    "call initialize_ail_irq_tables_body" \
    "mov ecx,esp" "test byte ptr [ecx+1],2" "cli" "jz short restore_flags" \
    "sti" "restore_flags:" "popfd" "pop es" modify exact [eax ecx edx]

/* 0x110fd4. Keep the saved flags and segment outside the C stack frame. */
void initialize_ail_irq_tables_110fd4(void)
{
    initialize_ail_irq_tables_critical();
}

static void initialize_ail_irq_tables_body(void)
#else
/* The standalone probe supplies a virtual interrupt boundary and RAM. */
#define g_ail_timer_states ((volatile uint32_t *)ef_guest_memory_ptr(0x0017d664u))
#define g_ail_timer_elapsed ((volatile uint32_t *)ef_guest_memory_ptr(0x0017d6a4u))
#define g_ail_timer_periods ((volatile uint32_t *)ef_guest_memory_ptr(0x0017d6e4u))
#define g_ail_timer_pending ((volatile uint32_t *)ef_guest_memory_ptr(0x0017d724u))
#define g_ail_saved_irq_offset EF_U32(0x0017d7a4u)
#define g_ail_saved_irq_selector EF_U16(0x0017d7a8u)
#define g_ail_saved_realmode_irq EF_U32(0x0017d7aau)
#define g_ail_timer_minimum EF_U32(0x0017d7b2u)
#define g_ail_irq_depth EF_U32(0x0017d7b6u)
#define g_ail_timer_lock_depth EF_U32(0x0017d7bau)
#define g_ail_timer_data_selector EF_U16(0x0017d7beu)
#define g_ail_timer_divisor EF_U32(0x0017d7c0u)

void initialize_ail_irq_tables_110fd4(void)
#endif
{
    uint32_t i;
    uint64_t original_protected_vector;
    uint32_t original_realmode_vector;
#ifdef __WATCOMC__
    g_ail_timer_data_selector = read_ail_data_selector();
#else
    g_ail_timer_data_selector = guest_ail_irq_enter_110fd9();
#endif
    register_code_ranges_111575();
    g_ail_irq_depth = 0u;
    g_ail_timer_lock_depth = 0u;
    g_ail_timer_minimum = UINT32_MAX;
    g_ail_timer_divisor = UINT32_MAX;
    for (i = 0u; i < 16u; i++)
        g_ail_timer_states[i] = 0u;
    for (i = 0u; i < 16u; i++)
        g_ail_timer_elapsed[i] = 0u;
    for (i = 0u; i < 16u; i++)
        g_ail_timer_periods[i] = 0u;
    for (i = 0u; i < 16u; i++)
        g_ail_timer_pending[i] = 0u;
    /* Original AX=2502h returns protected ES:EBX, then AX=2503h returns
     * the real-mode EBX. Preserve both values in their original slots. */
#ifdef __WATCOMC__
    original_protected_vector = query_ail_irq_vectors(&original_realmode_vector);
#else
    original_protected_vector = guest_ail_irq8_vector_query_11105b(8u);
    original_realmode_vector = guest_ail_irq8_realmode_query_111065(8u);
#endif
    g_ail_saved_irq_offset = (uint32_t)original_protected_vector;
    g_ail_saved_irq_selector = (uint16_t)(original_protected_vector >> 32u);
    g_ail_saved_realmode_irq = original_realmode_vector;
    /* AX=2506h receives CL=8, EDX=original 0x110de6 handler, DS=CS. */
#ifdef __WATCOMC__
    install_ail_irq((uint32_t)original_protected_vector, original_realmode_vector);
#else
    guest_ail_irq8_install_111097(8u, 0x00110de6u,
                                 guest_ail_code_selector_111089());
#endif
    g_ail_timer_states[15] = 2u;
    /* 0x1021f4 wraps original 0x1114c7, 0x110f6f and 0x110f0c. */
#ifdef __WATCOMC__
    trace_call_1021f4(0x3cu, 0xd68du);
#else
    guest_ail_timer_setup_1110ab(0x3cu, 0xd68du);
    /* Original 0x1110b3..0x1110c4 restores interrupt flags and registers. */
    guest_ail_irq_exit_1110b3();
#endif
}

