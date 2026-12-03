/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"

/* Watcom's register ABI maps these arguments to DX and AL for OUT DX,AL. */
static void output_port(uint32_t port, uint32_t value);
#pragma aux output_port parm [edx] [eax] modify [] = "out dx,al"

void guest_outp_x(uint32_t port, uint32_t value)
{
    output_port(port, value);
}

static void output_port_word(uint32_t port, uint32_t value);
#pragma aux output_port_word parm [edx] [eax] modify [] = "out dx,ax"

void guest_outpw_x(uint32_t port, uint32_t value)
{
    output_port_word(port, value);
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

typedef struct ail_realmode_frame {
    uint16_t vector;
    uint16_t segments[4];
    uint16_t command_low;
    uint16_t command_high;
    uint16_t dx_low;
    uint16_t dx_high;
} ail_realmode_frame;

typedef struct ail_driver_call_registers {
    uint32_t ax;
    uint32_t bx;
    uint32_t cx;
    uint32_t si;
    uint32_t di;
} ail_driver_call_registers;

typedef char ail_realmode_frame_size[(sizeof(ail_realmode_frame) == 18) ? 1 : -1];
typedef char ail_call_di_offset[(offsetof(ail_driver_call_registers, di) == 16) ? 1 : -1];

static void invoke_ail_realmode(ail_realmode_frame *frame,
                                ail_driver_call_registers *registers);
#pragma aux invoke_ail_realmode = \
    "push ds" "push es" "push eax" \
    "push ds" "pop es" \
    "mov ebx,[eax+4]" "mov ecx,[eax+8]" \
    "mov esi,[eax+12]" "mov edi,[eax+16]" \
    "mov eax,2511h" "call dos_int21_register_gate" \
    "pop edx" "pop es" "pop ds" \
    "mov [edx],eax" "mov [edx+4],ebx" "mov [edx+8],ecx" \
    "mov [edx+12],esi" "mov [edx+16],edi" \
    parm [edx] [eax] modify exact [eax ebx ecx edx esi edi]

static void clear_ail_direction(void);
#pragma aux clear_ail_direction = "cld" modify exact []

/* 0x11124c. Marshal the optional word registers and call the driver
 * through the X-32 real-mode bridge. DX returns in the bridge frame. */
int32_t call_ail_driver_11124c(uint32_t initial_si, uint32_t initial_dx,
                             ef_addr32 driver, uint32_t command,
                             ef_addr32 input, ef_addr32 output)
{
    ail_realmode_frame frame;
    ail_driver_call_registers registers;
    ef_addr32 header;

    guest_fn_101e70();
    clear_ail_direction();

    frame.vector = 0x66u;
    frame.segments[0] = 0u;
    frame.segments[1] = 0u;
    frame.segments[2] = 0u;
    frame.segments[3] = 0u;
    frame.command_low = (uint16_t)command;
    frame.command_high = (uint16_t)(command >> 16);
    frame.dx_low = 0u;
    frame.dx_high = 0u;
    registers.cx = 0u;
    registers.si = initial_si;
    registers.di = (ef_addr32)(&frame + 1);
    if (input != 0u) {
        registers.cx = EF_U16(input + 4u);
        frame.dx_low = EF_U16(input + 6u);
        frame.dx_high = (uint16_t)(initial_dx >> 16);
        registers.si = (registers.si & 0xffff0000u) | EF_U16(input + 8u);
        registers.di = (registers.di & 0xffff0000u) | EF_U16(input + 10u);
    }
    header = EF_U32(driver + 8u);
    registers.bx = (uint32_t)(int32_t)(int16_t)EF_U16(header + 0x32u);
    invoke_ail_realmode(&frame, &registers);

    if (output != 0u) {
        EF_U16(output) = (uint16_t)registers.ax;
        EF_U16(output + 2u) = (uint16_t)registers.bx;
        EF_U16(output + 4u) = (uint16_t)registers.cx;
        EF_U16(output + 8u) = (uint16_t)registers.si;
        EF_U16(output + 10u) = (uint16_t)registers.di;
        EF_U16(output + 6u) = frame.dx_low;
    }
    guest_fn_101e78();
    return (int16_t)registers.ax;
}
