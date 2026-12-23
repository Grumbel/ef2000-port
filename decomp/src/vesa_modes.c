/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Video modes of the VESA BIOS. */

#include <stddef.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

typedef struct vesa_bios_registers {
    uint32_t edi;
    uint32_t reserved[6];
    uint32_t eax;
    uint16_t flags;
    uint16_t es;
} vesa_bios_registers;

typedef char vesa_eax_offset[(offsetof(vesa_bios_registers, eax) == 0x1c) ? 1 : -1];
typedef char vesa_es_offset[(offsetof(vesa_bios_registers, es) == 0x22) ? 1 : -1];

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#define VESA_BIOS_REGISTERS EF_NATIVE_VESA_BIOS_REGISTERS
#define VESA_UNSUPPORTED_MESSAGE EF_NATIVE_VESA_UNSUPPORTED_MESSAGE
#define RELEASE_VESA_BUFFERS 0x000fc440u
#define g_vesa_bios_registers \
    (*(vesa_bios_registers *)ef_guest_memory_ptr(VESA_BIOS_REGISTERS))
#else
extern ef_addr32 g_vesa_controller_info;
extern ef_addr32 g_vesa_mode_info;
extern ef_addr32 g_vesa_linear_mapping;
extern vesa_bios_registers g_vesa_bios_registers;
extern char g_vesa_unsupported_message;
#define VESA_BIOS_REGISTERS (ef_guest_address(&g_vesa_bios_registers))
#define VESA_UNSUPPORTED_MESSAGE (ef_guest_address(&g_vesa_unsupported_message))
#define RELEASE_VESA_BUFFERS ((ef_addr32)release_vesa_buffers)
#endif

/* 0xfc478, 106 bytes. VESA call 0x4f01 for mode ECX; true when the BIOS answers 0x4f. */
uint8_t query_video_mode_fc478(uint32_t mode)
{
    uint32_t regs;
    guest_fn_b3fb0(g_vesa_mode_info, 0, 0x100);
    EF_U32(0x00164630u) = mode;
    g_vesa_bios_registers.eax = 0x4f01;
    regs = guest_fn_604_x(g_vesa_mode_info);
    g_vesa_bios_registers.edi = regs & 0xffffu;
    g_vesa_bios_registers.es = (uint16_t)(regs >> 16);
    guest_fn_8b8(0x10u, VESA_BIOS_REGISTERS);
    return (g_vesa_bios_registers.eax & 0xffffu) == 0x4f;
}

/* 0xfc4e4, 80 bytes. Find the first VESA mode in the list whose info has bit 7 set; returns dword +0x28 of its info. */
uint32_t find_linear_mode_fc4e4(void)
{
    ef_addr32 mode = EF_U32(g_vesa_controller_info + 0xeu);
    while (EF_U16(mode) != 0 && EF_U16(mode) != 0xffffu) {
        ef_addr32 info;
        query_video_mode_fc478(EF_U16(mode));
        info = g_vesa_mode_info;
        if ((EF_U16(info) & 0x80u) != 0)
            return EF_U32(info + 0x28u);
        mode += 2u;
        if (EF_U16(mode) == 0)
            break;
    }
    return 0;
}

/* 0xfc534. Allocate the DOS buffers on the first request, query the
 * VESA controller, and make its far mode-list pointer usable in X-32. */
void initialize_vesa_fc534(void)
{
    uint32_t dos_pointer, modes;
    ef_addr32 physical_base;

    if (g_vesa_controller_info != 0u)
        return;

    g_vesa_controller_info = alloc_aligned_510(0x200u);
    g_vesa_mode_info = alloc_aligned_510(0x100u);
    dos_pointer = encode_runtime_segment_offset(g_vesa_controller_info);
    g_vesa_bios_registers.es = (uint16_t)(dos_pointer >> 16);
    g_vesa_bios_registers.edi = dos_pointer & 0xffffu;
    g_vesa_bios_registers.eax = 0x4f00u;
    guest_fn_8b8(0x10u, VESA_BIOS_REGISTERS);

    if ((g_vesa_bios_registers.eax & 0xff00u) != 0u)
        guest_callptr1_x(g_gui_error_hook, VESA_UNSUPPORTED_MESSAGE);

    modes = EF_U32(g_vesa_controller_info + 0x0eu);
    EF_U32(g_vesa_controller_info + 0x0eu) =
        (modes >> 16 << 4) + (modes & 0xffffu) + g_runtime_segment_base;
    physical_base = find_linear_mode_fc4e4();
    if (physical_base != 0u)
        g_vesa_linear_mapping = open_checked_cac(physical_base, 0x400000u);
    push_handler_9c3cf(RELEASE_VESA_BUFFERS);
}

/* 0xfc600, 155 bytes. Set a VESA mode, with the linear-framebuffer bit first if supported. */
uint32_t set_video_mode_fc600(uint32_t mode)
{
    if ((query_video_mode_fc478(mode) & 0xffu) == 0)
        return 0;
    if ((EF_U8(g_vesa_mode_info) & 0x80u) != 0) {
        EF_U32(0x00164634u) = 0x4f02u;
        EF_U32(0x00164628u) = mode | 0x4000u;
        guest_fn_8b8(0x10, 0x00164618u);
        if ((EF_U32(0x00164634u) & 0xffffu) == 0x4fu)
            return 1;
    }
    EF_U32(0x00164628u) = mode;
    EF_U32(0x00164634u) = 0x4f02u;
    guest_fn_8b8(0x10, 0x00164618u);
    EF_U8(g_vesa_mode_info) &= 0x7fu;
    return (EF_U32(0x00164634u) & 0xffffu) == 0x4fu;
}

/* 0xfc69c, 44 bytes. VESA function 4F05h: map BANK (EAX) into window A.
 * EBX/EDX preserved; the status in the register block is not checked. */
void set_vesa_bank_fc69c(uint32_t bank)
{
    EF_U32(0x0016462cu) = bank;     /* EDX */
    EF_U32(0x00164634u) = 0x4f05u;  /* EAX */
    EF_U32(0x00164628u) = 0u;       /* EBX: set window A */
    guest_fn_8b8(0x10, 0x00164618u);
}

/* 0xfc6c8, 92 bytes. Query the video driver and clamp the width field. */
void query_video_fc6c8(uint32_t value)
{
    ef_addr32 info;
    uint32_t width;

    EF_U32(0x00164630u) = value;
    EF_U32(0x00164634u) = 0x4f06u;
    EF_U32(0x00164628u) = 0;
    guest_fn_8b8(0x10, 0x00164618u);
    EF_U16(0x0016462au) = 0;
    info = g_vesa_mode_info;
    width = EF_U16(info + 0x12u);
    if ((int32_t)width < EF_S32(0x00164628u))
        width = EF_U32(0x00164628u);
    EF_U16(info + 0x10u) = (uint16_t)width;
}
