/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint8_t g_dos_extender_mode;
extern uint8_t g_x87_delivery_mode;
extern uint8_t g_x87_irq_number;
extern uint16_t g_saved_x87_vector_selector;
extern uint32_t g_saved_x87_vector_offset;
extern uint32_t g_saved_x87_real_vector;

enum { legacy_vector = 0x50 };

uint32_t x32_read_vector_service(uint32_t service, uint32_t vector);
uint64_t x32_read_protected_vector(uint32_t vector);
void x32_install_vector(uint32_t vector, ef_addr32 offset);
void x32_restore_vector_pair(uint32_t vector, uint32_t real, uint32_t offset,
                             uint32_t selector);
void x32_copy_legacy_interrupt_gate(uint32_t destination);

#ifdef __WATCOMC__
#pragma aux x32_read_vector_service = \
    "call dos_int21_register_gate" \
    "mov eax,ebx" \
    parm [eax] [ecx] value [eax] modify exact [eax ebx ecx edx]
#pragma aux x32_read_protected_vector = \
    "mov eax,2502h" \
    "call dos_int21_register_gate" \
    "mov eax,ebx" \
    "mov edx,es" \
    parm [ecx] value [edx eax] modify exact [eax ebx ecx edx]
#pragma aux x32_install_vector = \
    "push ds" \
    "push cs" \
    "pop ds" \
    "mov eax,2506h" \
    "call dos_int21_register_gate" \
    "pop ds" \
    parm [ecx] [edx] modify exact [eax ebx ecx edx]
#pragma aux x32_restore_vector_pair = \
    "push ds" \
    "mov ds,ax" \
    "mov eax,2507h" \
    "call dos_int21_register_gate" \
    "pop ds" \
    parm [ecx] [ebx] [edx] [eax] modify exact [eax ebx ecx edx]

uint32_t x32_read_pic_bases(void);
#pragma aux x32_read_pic_bases = \
    "mov eax,250ch" \
    "call dos_int21_register_gate" \
    value [eax] modify exact [eax ebx ecx edx]

/* Legacy X-32 exposes the IDT through selector 0x60. */
#pragma aux x32_copy_legacy_interrupt_gate = \
    "sub esp,8" \
    "sidt [esp]" \
    "mov ax,60h" \
    "mov es,ax" \
    "mov ebx,[esp+2]" \
    "add esp,8" \
    "mov eax,es:[ebx+280h]" \
    "mov edx,es:[ebx+284h]" \
    "mov es:[ebx+ecx*8],eax" \
    "mov es:[ebx+ecx*8+4],edx" \
    parm [ecx] modify exact [eax ebx ecx edx]
#else
uint32_t x32_read_pic_bases(void);
#endif

/* 0x120ad0. Install the x87 vector using the current X-32 extender mode. */
void install_extender_x87_vector(void)
{
    ef_addr32 handler = g_x87_delivery_mode == 0x20u ? 0x120815u : 0x120822u;
    uint32_t legacy_real = 0;
    uint64_t legacy_protected = 0;
    uint64_t previous;
    uint8_t vector;

    if (g_dos_extender_mode < 3u) {
        legacy_real = x32_read_vector_service(0x2503u, legacy_vector);
        legacy_protected = x32_read_protected_vector(legacy_vector);
        x32_install_vector(legacy_vector, handler);
    }

    vector = (uint8_t)((x32_read_pic_bases() >> 8) + g_x87_irq_number - 8u);
    previous = x32_read_protected_vector(vector);
    g_saved_x87_vector_offset = (uint32_t)previous;
    g_saved_x87_vector_selector = (uint16_t)(previous >> 32);
    g_saved_x87_real_vector = x32_read_vector_service(0x2503u, vector);

    if (g_dos_extender_mode < 3u) {
        x32_copy_legacy_interrupt_gate(vector);
        x32_restore_vector_pair(legacy_vector, legacy_real, (uint32_t)legacy_protected,
                                 (uint16_t)(legacy_protected >> 32));
    } else {
        x32_install_vector(vector, handler);
    }
}
