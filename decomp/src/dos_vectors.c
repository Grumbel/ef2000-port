/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Interrupt vectors of the DOS extender: read, replace and restore. */

#include "ef_abi.h"
#include "ef_dos_calls.h"
#include "ef_dos_extender_calls.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* As run_dos_int_ex, but with the selector DS instead of the data segment of the program. */
static void run_dos_int_ds(uint32_t intno, uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx, uint32_t ds, uint32_t *out)
{
    uint32_t in[7];
    uint16_t sregs[6];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    sregs[3] = (uint16_t)ds;
    in[0] = eax;
    in[1] = ebx;
    in[2] = ecx;
    in[3] = edx;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    guest_dos_int_x(intno, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

/* 0x235, 50 bytes through the shared return paths at 0x25d and 0x266. This
 * entry is also the taken target of the JAE at 0x231. Its first compare
 * chooses whether to grow the X-32 break before exchanging the logical break. */
uint32_t install_timer_vector_235(uint32_t value)
{
	uint32_t carry;
	uint32_t skip = value <= EF_U32(0x120cd0u);
	return set_timer_vector_23b(value, skip, &carry);
}

/* 0x23b, 44 bytes. X-32 break fragment: EAX is the requested logical break; SKIP represents incoming CF|ZF. Unless skipped, INT 21h AX=0x3508 receives the request in ECX. Save returned EAX at 0x132a40 and returned ECX (the committed rounded break) at 0x120cd0. Exchange the requested logical break with 0x132a30. Carry indicates service failure. Historical function name retained. */
uint32_t set_timer_vector_23b(uint32_t requested, uint32_t skip, uint32_t *carry)
{
	uint32_t old;

	if (!skip) {
		uint32_t out[7];

		run_dos_int_ex(0x21u, (requested & 0xffff0000u) | 0x3508u,
                       0u, requested, 0u, out);
		if (out[6] != 0u) {
			*carry = 1u;
			return 0xffffffffu;
		}
		EF_U32(0x132a40u) = out[0];
		EF_U32(0x120cd0u) = out[2];
	}
	old = _curbrk;
	_curbrk = requested;
	*carry = 0u;
	return old;
}

/* Shared body of the DOS-extender int 21h wrappers at 0x3f8/0x484: fill the register block at 0x196148 and run int 21h with it, storing the results back. */
static void dosx_call_196148(uint32_t func, uint32_t ecx_in, uint32_t edx_in, uint32_t seg)
{
	uint32_t in[7];
	uint32_t out[7];
	uint32_t i;
	g_x32_dos_registers[0] = func;
	g_x32_dos_registers[2] = ecx_in;
	g_x32_dos_registers[3] = edx_in;
	g_x32_dos_segments[3] = (uint16_t)seg;
	for (i = 0u; i < 6u; i++)
		in[i] = g_x32_dos_registers[i];
	in[6] = 0u;
	/* DOS runs with the ES and DS of the shared block and updates them. */
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, ef_guest_address(g_x32_dos_segments));
	for (i = 0u; i < 6u; i++)
		g_x32_dos_registers[i] = out[i];
}

/* 0x3f8, 140 bytes. DOS-extender int 21h AX=2502h (get protected-mode interrupt vector) through the register block at 0x196148. */
void dosx_int21_2502_3f8(uint32_t vector, uint32_t offset, uint32_t selector)
{
	dosx_call_196148(0x2502u, vector, offset, selector);
}

/* 0x484, 140 bytes. DOS-extender int 21h AX=2506h (set the real and protected mode vector A) through the register block at 0x196148. The handler is SELECTOR:C; the original ignores B (EDX). */
void dosx_int21_2506_484(uint32_t a, uint32_t b, uint32_t c, uint32_t selector)
{
	(void)b;
	dosx_call_196148(0x2506u, a, c, selector);
}

/* 0x9c8b4, 84 bytes. (stack arg: value) Saves the value at 0x132a9c and
 * the entry ESP / SS / DS at 0x132aa0 / 0x132aa4 / 0x132aa6. With DS = CS,
 * DOS-extender INT 21h AX=2533h installs vector 3 at 0x9c908 (IRET), and
 * vectors 6, 9, 10, 11, 12, 13 and 14 at 0x9c909 (STI; CLD; ...).
 * Native C cannot read the original protected-mode entry stack/registers or
 * execute that interrupt: its optional startup probe supplies explicitly
 * synthetic context and an inert vector registry. */
void install_trap_handlers_9c8b4(uint32_t value)
{
	static const uint8_t vec[8] = { 3u, 6u, 9u, 10u, 11u, 12u, 13u, 14u };
	uint32_t i;
	EF_U32(0x132a9cu) = value;

#if defined(EF_DECOMP_NATIVE)
	{
		uint32_t esp;
		uint16_t ss, ds;
		extern void ef_decomp_x32_trap_context(uint32_t *, uint16_t *, uint16_t *);
		ef_decomp_x32_trap_context(&esp, &ss, &ds);
		EF_U32(0x132aa0u) = esp;
		EF_U16(0x132aa4u) = ss;
		EF_U16(0x132aa6u) = ds;
	}
	for (i = 0u; i < 8u; i++) {
		extern void ef_decomp_x32_virtual_trap(uint32_t, uint32_t);
		ef_decomp_x32_virtual_trap(vec[i], i == 0u ? 0x9c908u : 0x9c909u);
	}
#else
	EF_U32(0x132aa0u) = 0u; /* caller ESP, not modelled in C */
	for (i = 0; i < 8u; i++)
		md_int21_regs(0x2533u, 0u, vec[i], i == 0u ? 0x9c908u : 0x9c909u, 0u, 0);
#endif
}

/* 0xeddfe, 33 bytes. Implicit-register fragment (no inputs): install the handler at 0x160a3c for interrupt 0x35 through DOS function 0x25 (int 21h, AX = 0x2535, EDX = 0x160a3c), then store the word at 0x160a82 as the dword at 0x160a3c and issue the call once more with EBX = 1. */
void install_int35_eddfe(void)
{
	uint32_t out[7];

	run_dos_int_ex(0x21u, 0x2535u, 0u, 0u, 0x160a3cu, out);
	EF_U32(0x160a3cu) = g_saved_x87_machine_status;
	run_dos_int_ex(0x21u, out[0], 1u, 0u, 0x160a3cu, out);
}

/* 0xfcc01, 31 bytes. Far-call thunk: remap the return address in the caller frame when its segment matches. */
void remap_frame_fcc01(uint32_t ebp)
{
    if (EF_U16(0x17bf74) == EF_U16(ebp + 0x14))
        EF_U32(ebp + 0x10) = remap_handler_c4310(EF_U32(ebp + 0x10));
}

/* 0xfcc6f, 45 bytes. Interrupt handler: remap the saved return address in the interrupt frame. */
void remap_iret_frame_fcc6f(uint32_t ebp)
{
    uint32_t f = EF_U32(ebp + 0x10);

    if (EF_U16(f + 0xe) == 2 && EF_U16(f + 0x14) == EF_U16(0x17bf74))
        EF_U32(f + 0x10) = remap_handler_c4310(EF_U32(f + 0x10));
}

/* 0x1110c5, 83 bytes. Restore the timer interrupt: reprogram the timer with divisor 0 (the default rate), restore the saved real-mode vector 8 (dword 0x17d7aa) with int 21h AX=0x2505 and the saved protected-mode vector 8 (offset dword 0x17d7a4, selector word 0x17d7a8) with AX=0x2504. Interrupts are disabled around the sequence and the caller's interrupt flag is restored. */
void restore_timer_vector_1110c5(void)
{
	uint32_t out[7];
	uint32_t flags = AIL_API_disable_interrupts();

	set_timer_divisor_110f0c(0u);
	run_dos_int_ex(0x21u, 0x2505u, g_ail_saved_realmode_irq, 8u, 0u, out);
	run_dos_int_ds(0x21u, 0x2504u, g_ail_saved_irq_selector, 8u, g_ail_saved_irq_offset, g_ail_saved_irq_selector, out);
	AIL_API_restore_interrupts(flags);
}

/* 0x111118, 42 bytes. cdecl: look up interrupt INTNO with the DOS extender calls 0x2502 (protected-mode vector, result discarded) and 0x2503 (real-mode vector) and return the real-mode vector held in EBX. */
uint32_t AIL_API_get_real_vect(uint32_t intno)
{
    uint32_t out[7];
    run_dos_int_ex(0x21u, 0x2502u, 0u, intno & 0xffu, 0u, out);
    run_dos_int_ex(0x21u, 0x2503u, 0u, intno & 0xffu, 0u, out);
    return out[1];
}

/* 0x111142, 26 bytes. DOS4G set real-mode interrupt vector (int 21h, AX = 0x2505) for interrupt number CL = NUM (low byte) with EBX = VALUE; cdecl. */
void AIL_API_set_real_vect(uint32_t num, uint32_t value)
{
    uint32_t in[7];
    uint32_t out[7];
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    in[0] = 0x2505u;
    in[1] = value;
    in[2] = num & 0xffu;
    in[3] = 0u;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

/* 0x11ce30, 242 bytes. Restores the saved interrupt 0x23 handlers (DOS-extender int 21h/2504-2505h, or DPMI int 31h/0201,0205, or the vector setter) and clears the saved vector. */
void restore_int23_11ce30(void)
{
    uint32_t out[7];

    if (EF_U32(0x0017e5e4u) == 0u && EF_U16(0x0017e5e8u) == 0u) {
        return;
    }
    if (g_break_vector_cleanup == 0x0011cfdfu) {
        g_break_vector_cleanup = 0x0011cfe4u;
    } else if (g_break_vector_cleanup == 0x0011ce30u) {
        g_break_vector_cleanup = 0x000eb259u;
    }
    if (g_dos_extender_mode >= 2u && g_dos_extender_mode <= 8u) {
        uint32_t dx = EF_U16(0x0017e5e8u);
        uint32_t ebx = (EF_U32(0x0017e5e4u) << 16) | dx;
        run_dos_int_ex(0x21u, 0x2505u, ebx, 0x23u, dx, out);
        run_dos_int_ds(0x21u, 0x2504u, ebx, 0x23u, EF_U32(0x0017e5f0u), EF_U16(0x0017e5f4u), out);
    } else if (dpmi_present_11cda5() == 1u) {
        run_dos_int_ex(0x31u, 0x0201u, 0x23u, EF_U16(0x0017e5e8u), EF_U32(0x0017e5e4u), out);
        run_dos_int_ex(0x31u, 0x0205u, 0x23u, EF_U16(0x0017e5f4u), EF_U32(0x0017e5f0u), out);
    } else {
        set_dos_vector_11d614(0x23u, EF_U32(0x0017e5e4u), EF_U16(0x0017e5e8u));
    }
    EF_U16(0x0017e5e8u) = 0u;
    EF_U32(0x0017e5e4u) = 0u;
}

/* 0x11d614, 43 bytes. Register parameters AL = interrupt vector, EBX = handler offset, ECX = handler selector. Sets a DOS interrupt vector (INT 21h AH=25h). When the extender mode byte at 0x132a5e is 2..8, the vector number is passed in CL and AL is 4 (AX = 0x2504) instead. EBX is clobbered by the mode byte, the handler offset travels in EDX. */
void set_dos_vector_11d614(uint32_t vector, uint32_t offset, uint32_t selector)
{
	uint32_t in[7] = {0};
	uint32_t out[7] = {0};
	uint16_t sregs[6];
	uint8_t mode = g_dos_extender_mode;
	segread_9be0d((uint32_t)(uintptr_t)sregs);
	sregs[3] = (uint16_t)selector; /* DS:EDX is the handler */
	in[3] = offset;
	if (mode >= 2u && mode <= 8u) {
		in[0] = 0x2504u;
		in[2] = vector & 0xffu;
	} else {
		in[0] = 0x2500u | (vector & 0xffu);
		in[2] = selector;
	}
	in[1] = mode;
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

/* Shared body of 0x120bc0 and 0x120c06: save the interrupt vector VEC (DOS get-vector, AH = 0x35) as offset 0x17ee36 / selector 0x17ee34, then install the handler at HANDLER in the code segment (AH = 0x25). */
static void md_swap_int_vector(uint32_t vec, uint32_t handler)
{
	uint32_t in[7];
	uint32_t out[7];
	uint8_t sregs[12];

	segread_9be0d((uint32_t)(uintptr_t)sregs);
	in[0] = 0x3500u | (vec & 0xffu);
	in[1] = 0u; in[2] = 0u; in[3] = 0u; in[4] = 0u; in[5] = 0u; in[6] = 0u;
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
	g_saved_x87_vector_offset = out[1];
	g_saved_x87_vector_selector = (uint16_t)guest_seg_x(0u); /* ES as returned by the get-vector call */
	in[0] = 0x2500u | (vec & 0xffu);
	in[1] = 0u; in[2] = 0u;
	in[3] = handler;
	in[4] = 0u; in[5] = 0u; in[6] = 0u;
	segread_9be0d((uint32_t)(uintptr_t)sregs);
	*(uint16_t *)(sregs + 6) = *(uint16_t *)(sregs + 2); /* DS = CS */
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

/* 0x120bc0, 45 bytes. Hook the interrupt vector whose number is the byte at 0x17f05c with the handler at 0x120822, remembering the old vector at 0x17ee34/0x17ee36. */
void hook_interrupt_120bc0(void)
{
	md_swap_int_vector(g_x87_vector_number, 0x00120822u);
}

/* 0x120c06, 62 bytes. Same as 0x120bc0 for the vector number at 0x17f05e; the handler is 0x120815 when the byte at 0x17f05f is 0x20 and 0x120822 otherwise. */
void hook_interrupt_120c06(void)
{
	md_swap_int_vector(EF_U8(0x0017f05eu), g_x87_delivery_mode == 0x20u ? 0x00120815u : 0x00120822u);
}

/* 0x324, 35 bytes. DOS call 0x2503 with one argument; returns the result word. */
uint32_t dos_call_2503_324(uint32_t a)
{
    g_x32_dos_registers[0] = 0x2503;
    g_x32_dos_registers[2] = a;
    guest_fn_2b0(0x00196148u, 0x00196148u);
    return g_x32_dos_registers[1];
}

/* 0x3d0, 37 bytes. DOS call 0x2505 with two arguments. */
void dos_call_2505_3d0(uint32_t a, uint32_t b)
{
    g_x32_dos_registers[1] = b;
    g_x32_dos_registers[2] = a;
    g_x32_dos_registers[0] = 0x2505;
    guest_fn_2b0(0x00196148u, 0x00196148u);
}
