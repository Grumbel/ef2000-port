/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

/* Watcom's register ABI maps these arguments to DX and AL for OUT DX,AL. */
static void output_port(uint32_t port, uint32_t value);
#pragma aux output_port parm [edx] [eax] modify [] = "out dx,al"

void guest_outp_x(uint32_t port, uint32_t value)
{
    output_port(port, value);
}

static uint32_t input_port(uint32_t port);
#pragma aux input_port parm [edx] value [eax] modify [eax] = "in al,dx"

uint32_t guest_inp_x(uint32_t port)
{
    return input_port(port);
}

/* The hybrid keeps these DOS dispatchers in the original image: they execute
 * the X-32 interrupt thunk and preserve its flags/register-block quirks. */
static void call_int386x_original(uint32_t intno, uint32_t in,
                                  uint32_t out, uint32_t sregs);
#pragma aux call_int386x_original parm [eax] [edx] [ebx] [ecx] \
    modify [eax ecx edx esi edi] = \
    "mov esi,eax" \
    "mov edi,edx" \
    "mov edx,ebx" \
    "mov ebx,ecx" \
    "mov eax,0x0009c47a" \
    "call eax"

void guest_dos_int_x(uint32_t intno, uint32_t in, uint32_t out,
                     uint32_t sregs)
{
    call_int386x_original(intno, in, out, sregs);
}

void guest_dos_intdos_x(uint32_t in, uint32_t out, uint32_t sregs)
{
    intdos_2b0(in, out);
    (void)sregs;
}

static uint32_t read_display_io_base(void);
#pragma aux read_display_io_base = \
    "mov bx,63h" "push ds" "push ebx" \
    "mov eax,3501h" "call dos_int21_register_gate" \
    "mov ds,bx" \
    "mov ecx,400h" "mov eax,3503h" "call dos_int21_register_gate" \
    "mov bx,ds" "mov ecx,0ffffffffh" \
    "mov eax,3505h" "call dos_int21_register_gate" \
    "pop ebx" "movzx ebx,bx" "mov eax,[ebx]" "mov bx,ds" "pop ds" \
    "push ds" "push eax" \
    "mov eax,3502h" "call dos_int21_register_gate" \
    "pop eax" "pop ds" \
    value [eax] modify exact [eax ebx ecx edx]

/* 0x1112ed. Discover the display I/O base through the extender probe,
 * then wait for the requested number of complete retrace intervals. */
uint32_t wait_display_retrace_1112ed(uint32_t count)
{
    uint32_t base = read_display_io_base();
    uint32_t port = base + 6u;
    uint8_t sample = (uint8_t)base;

    while (count != 0u) {
        do {
            sample = (uint8_t)input_port(port);
        } while ((sample & 8u) == 0u);
        do {
            sample = (uint8_t)input_port(port);
        } while ((sample & 8u) != 0u);
        --count;
    }
    return (base & 0xffffff00u) | sample;
}
