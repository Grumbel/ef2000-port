/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Software interrupts, segment registers and I/O ports of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0x2b0, 116 bytes. intdos: run DOS interrupt 0x21 with the registers from the block IN (EAX, EBX, ECX, EDX, ESI, EDI at +0..+0x14) and the current segment registers, storing the resulting registers into OUT (+0..+0x14; unlike 0x9c47a the carry flag word at +0x18 is not written). */
void intdos_2b0(uint32_t in, uint32_t out)
{
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    guest_dos_intdos_x(in, out, (uint32_t)(uintptr_t)sregs);
}

/* 0x8b8, 327 bytes. EAX = interrupt number word, EDX = register block. Fills the DOS/4GW real-mode call structure at 0x196170 from the block, issues int 21h AX=0x2511 and copies the resulting registers back into the block. */
void guest_fn_8b8(uint32_t code, ef_addr32 block)
{
	uint32_t in[7];
	uint32_t out[7];
#ifndef EF_DECOMP_NATIVE
	uint8_t sregs[12];
#endif

	EF_U16(0x196170u) = (uint16_t)code;
	EF_U32(0x19617au) = EF_U32(block + 0x1c);
	EF_U32(0x19617eu) = EF_U32(block + 0x14);
	EF_U16(0x196172u) = EF_U16(block + 0x24);
	EF_U16(0x196174u) = EF_U16(block + 0x22);
	EF_U16(0x196176u) = EF_U16(block + 0x26);
	EF_U16(0x196178u) = EF_U16(block + 0x28);
	g_x32_dos_registers[0] = 0x2511u;
	g_x32_dos_registers[1] = EF_U32(block + 0x10);
	g_x32_dos_registers[2] = EF_U32(block + 0x18);
	g_x32_dos_registers[3] = 0x196170u;
	g_x32_dos_registers[4] = EF_U32(block + 4);
	g_x32_dos_registers[5] = EF_U32(block);
#ifndef EF_DECOMP_NATIVE
	segread_9be0d((uint32_t)(uintptr_t)sregs);
#endif
	in[0] = g_x32_dos_registers[0];
	in[1] = g_x32_dos_registers[1];
	in[2] = g_x32_dos_registers[2];
	in[3] = g_x32_dos_registers[3];
	in[4] = g_x32_dos_registers[4];
	in[5] = g_x32_dos_registers[5];
	in[6] = 0u;
#ifdef EF_DECOMP_NATIVE
	native_real_mode_call(in, out);
#else
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
#endif
	g_x32_dos_registers[0] = out[0];
	g_x32_dos_registers[1] = out[1];
	g_x32_dos_registers[2] = out[2];
	g_x32_dos_registers[3] = out[3];
	g_x32_dos_registers[4] = out[4];
	g_x32_dos_registers[5] = out[5];
	EF_U32(block + 0x1c) = g_x32_dos_registers[0];
	EF_U32(block + 0x14) = EF_U32(0x19617eu);
	EF_U32(block + 0x10) = g_x32_dos_registers[1];
	EF_U32(block + 0x18) = g_x32_dos_registers[2];
	EF_U32(block + 4) = g_x32_dos_registers[4];
	EF_U32(block) = g_x32_dos_registers[5];
	EF_U16(block + 0x24) = EF_U16(0x196172u);
	EF_U16(block + 0x22) = EF_U16(0x196174u);
	EF_U16(block + 0x26) = EF_U16(0x196176u);
	EF_U16(block + 0x28) = EF_U16(0x196178u);
}

/* 0x9be0d, 40 bytes. Store the current segment registers into the 12-byte record at OUT (ES, CS, SS, DS, FS, GS as words, like segread). */
void segread_9be0d(ef_addr32 out)
{
    EF_U16(out + 2u) = (uint16_t)guest_seg_x(1u);
    EF_U16(out + 6u) = (uint16_t)guest_seg_x(3u);
    EF_U16(out) = (uint16_t)guest_seg_x(0u);
    EF_U16(out + 4u) = (uint16_t)guest_seg_x(2u);
    EF_U16(out + 8u) = (uint16_t)guest_seg_x(4u);
    EF_U16(out + 0xau) = (uint16_t)guest_seg_x(5u);
}

/* 0x9c430, 8 bytes. inp: read a byte from the I/O port PORT. */
uint32_t inp_9c430(uint32_t port)
{
    return guest_inp_x(port) & 0xffu;
}

/* 0x9c446, 27 bytes. int386: int386x with a freshly read segment block. */
uint32_t int386_9c446(uint32_t intno, uint32_t in, uint32_t out)
{
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    return int386x_9c461(intno, in, out, (uint32_t)(uintptr_t)sregs);
}

/* 0x9c461, 25 bytes. int386x: perform software interrupt INTNO with the register blocks IN/OUT and the segment block SREGS; returns the EAX the interrupt produced. */
uint32_t int386x_9c461(uint32_t intno, uint32_t in, uint32_t out, uint32_t sregs)
{
    int386x_core_9c47a(intno, in, out, sregs);
    return EF_U32(out);
}

/* 0x9c47a, 56 bytes. The software interrupt dispatcher behind int386x (registers ESI = interrupt number, EDI = input register block, EDX = output register block, EBX = segment register block): load the registers and the ES/DS selectors from the input blocks, run "int N" through the stub table at 0x9c558 (0x9c4b2), then store EAX..ESI/EDI and the carry flag (as 0/-1) into the output block at +0..+0x18 and the returned ES/DS back into the segment block. */
void int386x_core_9c47a(uint32_t intno, uint32_t in, uint32_t out, uint32_t sregs)
{
    guest_dos_int_x(intno, in, out, sregs);
}

/* 0x1111e1, 4 bytes. Save the flags register and disable interrupts (PUSHF; POP EAX; CLI). The native build has no interrupt flag and always reports enabled interrupts (0x202). */
#ifdef __WATCOMC__
static uint32_t save_flags_and_disable(void);
#pragma aux save_flags_and_disable = "pushfd" "pop eax" "cli" value [eax] modify exact [eax]
#endif

uint32_t AIL_API_disable_interrupts(void)
{
#ifdef __WATCOMC__
	return save_flags_and_disable();
#else
	disable_interrupts_11f2d3();
	return 0x202u;
#endif
}

/* 0x1111e5, 21 bytes. Restore the interrupt flag from a saved flags image (cdecl FLAGS): interrupts are enabled when bit 9 (0x200) is set, otherwise left disabled. */
#ifdef __WATCOMC__
/* STI is explicit because POPF cannot set the flag in user mode. */
static void restore_flags(uint32_t flags);
#pragma aux restore_flags = "test ah,2" "cli" "jz short restore" "sti" "restore:" "push eax" "popfd" parm [eax] modify exact []
#endif

void AIL_API_restore_interrupts(uint32_t flags)
{
#ifdef __WATCOMC__
	restore_flags(flags);
#else
	(void)flags;
#endif
}

/* 0x117b0c, 10 bytes. outp: write the byte VALUE to the I/O port PORT. */
void outp_117b0c(uint32_t port, uint32_t value)
{
    guest_outp_x(port, value & 0xffu);
}

/* 0xa00, 95 bytes. Issue request 0x2503 and report whether the returned code byte is 0xcf. */
uint8_t request_returns_cf_a00(uint32_t argument)
{
    uint32_t result;

    g_x32_dos_registers[0] = 0x2503u;
    g_x32_dos_registers[2] = argument;
    guest_fn_2b0(0x00196148u, 0x00196148u);
    result = g_x32_dos_registers[1];
    if (result == 0)
        return 1;
    return EF_U8((result >> 12) + (result & 0xffffu) + g_runtime_segment_base) == 0xcfu;
}

/* 0x880, 53 bytes. Issue DOS service 0x350b and return the result register. */
uint32_t dos_call_350b_880(void)
{
    g_x32_dos_registers[0] = 0x350b;
    guest_fn_2b0(0x00196148u, 0x00196148u);
    if (EF_U32(0x00196160u) != 0)
        ui_report_missing_record(0x0017f128u);
    return g_x32_dos_registers[0];
}

/* 0xa9c, 60 bytes. Issue DOS service 0x2505 with two register values. */
void dos_call_2505_a9c(uint32_t first, uint32_t second)
{
    g_x32_dos_registers[1] = second;
    g_x32_dos_registers[2] = first;
    g_x32_dos_registers[0] = 0x2505;
    guest_fn_2b0(0x00196148u, 0x00196148u);
    if (EF_U32(0x00196160u) != 0)
        ui_report_missing_record(0x0017f140u);
}

/* 0xc74, 55 bytes. Issue DOS service 0x3502 with a sign-extended 16-bit argument. */
void dos_call_3502_c74(int16_t value)
{
    g_x32_dos_registers[0] = 0x3502;
    g_x32_dos_registers[1] = (uint32_t)(int32_t)value;
    guest_fn_2b0(0x00196148u, 0x00196148u);
    if (EF_U32(0x00196160u) != 0)
        ui_report_missing_record(0x0017f188u);
}

/* 0xc24, 38 bytes. DOS call 0x3503 with a signed word and a second argument. */
void dos_call_3503_c24(int16_t a, uint32_t b)
{
    g_x32_dos_registers[2] = b;
    g_x32_dos_registers[1] = (uint32_t)(int32_t)a;
    g_x32_dos_registers[0] = 0x3503;
    guest_fn_2b0(0x00196148u, 0x00196148u);
}

/* 0x11f2d3, 2 bytes. Disable interrupts (nothing to do in the native build). */
#ifdef __WATCOMC__
static void clear_interrupt_flag(void);
#pragma aux clear_interrupt_flag = "cli" modify exact []
#endif

void disable_interrupts_11f2d3(void)
{
#ifdef __WATCOMC__
	clear_interrupt_flag();
#endif
}

/* 0x11f2d5, 2 bytes. Enable interrupts (nothing to do in the native build). */
#ifdef __WATCOMC__
static void set_interrupt_flag(void);
#pragma aux set_interrupt_flag = "sti" modify exact []
#endif

void enable_interrupts_11f2d5(void)
{
#ifdef __WATCOMC__
	set_interrupt_flag();
#endif
}

/* 0xb04, 72 bytes. */
void init_far_stub_b04(void)
{
    uint32_t block;
    uint32_t selector;
    ef_addr32 stub;
    EF_U32(0x00120d24u) = guest_fn_a60();
    EF_U32(0x0019613cu) = guest_fn_510(6);
    selector = guest_fn_604_x(EF_U32(0x0019613cu));
    block = EF_U32(0x00120d24u);
    guest_fn_a9c(block, selector);
    stub = EF_U32(0x0019613cu);
    EF_U8(stub) = 0x9au;
    EF_U8(stub + 5u) = 0xcfu;
    guest_fn_9c3cf(0xad8u);
}
