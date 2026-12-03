/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint32_t g_x32_dos_registers[6];
extern uint16_t g_x32_dos_segments[6];

void dos_interrupt_with_segments(ef_addr32 registers, ef_addr32 segments);
#ifdef __WATCOMC__
/* FS retains the caller's data selector while DOS uses the requested DS/ES. */
#pragma aux dos_interrupt_with_segments = \
    "push ds" \
    "push es" \
    "push fs" \
    "push gs" \
    "pushad" \
    "push edx" \
    "mov ebp,eax" \
    "push ds" \
    "pop fs" \
    "push dword ptr [edx+6]" \
    "push dword ptr [edx]" \
    "mov ebx,ds:[ebp+4]" \
    "mov ecx,ds:[ebp+8]" \
    "mov edx,ds:[ebp+12]" \
    "mov esi,ds:[ebp+16]" \
    "mov edi,ds:[ebp+20]" \
    "mov eax,ds:[ebp]" \
    "pop es" \
    "pop ds" \
    "push fs" \
    "push ebp" \
    "call dos_int21_register_gate" \
    "pop ebp" \
    "pop fs" \
    "mov fs:[ebp],eax" \
    "mov fs:[ebp+4],ebx" \
    "mov fs:[ebp+8],ecx" \
    "mov fs:[ebp+12],edx" \
    "mov fs:[ebp+16],esi" \
    "mov fs:[ebp+20],edi" \
    "pop eax" \
    "mov fs:[eax],es" \
    "mov fs:[eax+6],ds" \
    "popad" \
    "pop gs" \
    "pop fs" \
    "pop es" \
    "pop ds" \
    parm [eax] [edx] modify exact []
#endif

/* 0x348. Query an X-32 protected-mode vector through the shared DOS blocks. */
uint64_t dos_call_2502_348(uint32_t vector)
{
    uint32_t selector;

    g_x32_dos_registers[0] = 0x2502u;
    g_x32_dos_registers[2] = vector;
    dos_interrupt_with_segments((ef_addr32)(uintptr_t)g_x32_dos_registers,
                                (ef_addr32)(uintptr_t)g_x32_dos_segments);
    /* The original replaces only the low word of EDX after loading the block address. */
    selector = ((uint32_t)(uintptr_t)g_x32_dos_registers & 0xffff0000u) |
               g_x32_dos_segments[0];
    return ((uint64_t)selector << 32) | g_x32_dos_registers[1];
}

#ifdef __WATCOMC__
extern uint8_t g_dos_extender_mode;
extern ef_addr32 g_int23_cleanup;
extern ef_addr32 g_saved_int1b_offset;
extern uint16_t g_saved_int1b_selector;
extern ef_addr32 g_saved_protected_int1b_offset;
extern uint16_t g_saved_protected_int1b_selector;

static void restore_x32_real_vector(uint32_t vector, uint32_t packed_handler);
static void restore_x32_protected_vector(uint32_t vector, ef_addr32 offset,
                                        uint32_t selector);
static void restore_dpmi_vector(uint32_t service, uint32_t vector,
                                uint32_t selector, ef_addr32 offset);
static void restore_dos_vector(uint32_t vector, ef_addr32 offset, uint32_t selector);
#pragma aux restore_dos_vector = \
    "push ds" "mov ds,cx" "mov ah,25h" "call dos_int21_register_gate" "pop ds" \
    parm [eax] [edx] [ecx] modify exact [eax ebx ecx edx]
#pragma aux restore_x32_real_vector = \
    "mov ax,2505h" "call dos_int21_register_gate" \
    parm [ecx] [ebx] modify exact [eax ebx ecx edx]
#pragma aux restore_x32_protected_vector = \
    "push ds" "mov ds,ax" "mov ax,2504h" "call dos_int21_register_gate" "pop ds" \
    parm [ecx] [edx] [eax] modify exact [eax ebx ecx edx]
#pragma aux restore_dpmi_vector = \
    "call dpmi_int31_register_gate" \
    parm [eax] [ebx] [ecx] [edx] modify exact [eax ebx ecx edx]

enum int1b_cleanup_entry {
    RESTORE_INT23_ONLY = 0x11ce30,
    RESTORE_INT23_THEN_INT1B = 0x11cfdf,
    RESTORE_INT1B_ONLY = 0x11cfe4,
    RESTORE_NO_VECTORS = 0xeb259
};

/* 0x11cfe4. Restore the saved Ctrl-Break vectors and unlink their cleanup. */
void restore_int1b_11cfe4(void)
{
    uint8_t mode;

    if (g_saved_int1b_offset == 0u && g_saved_int1b_selector == 0u)
        return;

    if (g_int23_cleanup == RESTORE_INT23_THEN_INT1B)
        g_int23_cleanup = RESTORE_INT23_ONLY;
    else if (g_int23_cleanup == RESTORE_INT1B_ONLY)
        g_int23_cleanup = RESTORE_NO_VECTORS;

    mode = g_dos_extender_mode;
    if (mode >= 2u && mode <= 8u) {
        restore_x32_real_vector(0x1bu, (g_saved_int1b_offset << 16) | g_saved_int1b_selector);
        restore_x32_protected_vector(0x1bu, g_saved_protected_int1b_offset,
                                      g_saved_protected_int1b_selector);
    } else if (dpmi_present_11cda5() == 1u) {
        restore_dpmi_vector(0x0201u, 0x1bu, g_saved_int1b_selector, g_saved_int1b_offset);
        restore_dpmi_vector(0x0205u, 0x1bu,
                            g_saved_protected_int1b_selector, g_saved_protected_int1b_offset);
    } else {
        restore_dos_vector(0x1bu, g_saved_int1b_offset, g_saved_int1b_selector);
    }
    g_saved_int1b_selector = 0u;
    g_saved_int1b_offset = 0u;
}
#endif
