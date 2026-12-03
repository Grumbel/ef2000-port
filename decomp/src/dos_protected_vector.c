/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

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
extern ef_addr32 g_break_vector_cleanup;

typedef struct EF_PACKED dos_saved_vector {
    ef_addr32 offset;
    uint16_t selector;
} dos_saved_vector;

EF_STATIC_ASSERT(dos_saved_vector_selector, offsetof(dos_saved_vector, selector) == 4);
EF_STATIC_ASSERT(dos_saved_vector_size, sizeof(dos_saved_vector) == 6);

enum break_vector_slot { CTRL_C_VECTOR, CTRL_BREAK_VECTOR };

extern dos_saved_vector g_saved_dos_break_vectors[2];
extern dos_saved_vector g_saved_protected_break_vectors[2];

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

enum break_cleanup_entry {
    RESTORE_INT23_ONLY = 0x11ce30,
    RESTORE_INT23_THEN_INT1B = 0x11cfdf,
    RESTORE_INT1B_ONLY = 0x11cfe4,
    RESTORE_NO_VECTORS = 0xeb259
};

/* 0x11cfe4. Restore the saved Ctrl-Break vectors and unlink their cleanup. */
void restore_int1b_11cfe4(void)
{
    const dos_saved_vector *protected_vector = &g_saved_protected_break_vectors[CTRL_BREAK_VECTOR];
    dos_saved_vector *dos_vector = &g_saved_dos_break_vectors[CTRL_BREAK_VECTOR];
    uint8_t mode;

    if (dos_vector->offset == 0u && dos_vector->selector == 0u)
        return;

    if (g_break_vector_cleanup == RESTORE_INT23_THEN_INT1B)
        g_break_vector_cleanup = RESTORE_INT23_ONLY;
    else if (g_break_vector_cleanup == RESTORE_INT1B_ONLY)
        g_break_vector_cleanup = RESTORE_NO_VECTORS;

    mode = g_dos_extender_mode;
    if (mode >= 2u && mode <= 8u) {
        restore_x32_real_vector(0x1bu, (dos_vector->offset << 16) | dos_vector->selector);
        restore_x32_protected_vector(0x1bu, protected_vector->offset,
                                      protected_vector->selector);
    } else if (dpmi_present_11cda5() == 1u) {
        restore_dpmi_vector(0x0201u, 0x1bu, dos_vector->selector, dos_vector->offset);
        restore_dpmi_vector(0x0205u, 0x1bu,
                            protected_vector->selector, protected_vector->offset);
    } else {
        restore_dos_vector(0x1bu, dos_vector->offset, dos_vector->selector);
    }
    dos_vector->selector = 0u;
    dos_vector->offset = 0u;
}

static uint32_t query_x32_real_vector(uint32_t vector);
static uint64_t query_dpmi_break_vector(uint32_t service, uint32_t vector);
static void install_x32_break_vector(uint32_t vector, ef_addr32 handler);
static uint32_t break_handler_code_selector(void);
#pragma aux query_x32_real_vector = \
    "mov ax,2503h" "call dos_int21_register_gate" "mov eax,ebx" \
    parm [ecx] value [eax] modify exact [eax ebx ecx edx]
#pragma aux query_dpmi_break_vector = \
    "call dpmi_int31_register_gate" "mov eax,edx" "movzx edx,cx" \
    parm [eax] [ebx] value [edx eax] modify exact [eax ebx ecx edx]
#pragma aux install_x32_break_vector = \
    "push ds" "push cs" "pop ds" "mov ax,2506h" "call dos_int21_register_gate" "pop ds" \
    parm [ecx] [edx] modify exact [eax ebx ecx edx]
#pragma aux break_handler_code_selector = "xor eax,eax" "mov ax,cs" \
    value [eax] modify exact [eax]

static void install_break_vector(enum break_vector_slot slot, uint32_t vector,
                                 ef_addr32 handler, ef_addr32 install_single,
                                 ef_addr32 other_cleanup)
{
    dos_saved_vector *dos_vector = &g_saved_dos_break_vectors[slot];
    dos_saved_vector *protected_vector = &g_saved_protected_break_vectors[slot];
    uint32_t mode;
    uint64_t saved;

    if (dos_vector->offset != 0u || dos_vector->selector != 0u)
        return;

    mode = g_dos_extender_mode;
    if (mode >= 2u && mode <= 8u) {
        uint32_t real = query_x32_real_vector(vector);
        dos_vector->selector = (uint16_t)real;
        dos_vector->offset = real >> 16;
        saved = dos_int21_vector_bridge(vector);
        protected_vector->selector = (uint16_t)(saved >> 32);
        protected_vector->offset = (ef_addr32)saved;
        install_x32_break_vector(vector, handler);
    } else if (dpmi_present_11cda5() == 1u) {
        saved = query_dpmi_break_vector(0x0200u, vector);
        dos_vector->selector = (uint16_t)(saved >> 32);
        dos_vector->offset = (ef_addr32)saved;
        saved = query_dpmi_break_vector(0x0204u, vector);
        protected_vector->selector = (uint16_t)(saved >> 32);
        protected_vector->offset = (ef_addr32)saved;
        restore_dpmi_vector(0x0205u, vector, break_handler_code_selector(), handler);
    } else {
        saved = dos_int21_vector_bridge(vector);
        dos_vector->offset = (ef_addr32)saved;
        dos_vector->selector = (uint16_t)(saved >> 32);
        restore_dos_vector(vector, handler, break_handler_code_selector());
    }

    if (g_break_vector_cleanup == RESTORE_NO_VECTORS)
        g_break_vector_cleanup = install_single;
    else if (g_break_vector_cleanup == other_cleanup)
        g_break_vector_cleanup = RESTORE_INT23_THEN_INT1B;
}

/* 0x11d01c. Install the Ctrl-C handler and chain its cleanup. */
void install_int23_11d01c(void)
{
    install_break_vector(CTRL_C_VECTOR, 0x23u, 0x11cc9bu,
                         RESTORE_INT23_ONLY, RESTORE_INT1B_ONLY);
}

/* 0x11d135. Install the Ctrl-Break handler and chain its cleanup. */
void install_int1b_11d135(void)
{
    install_break_vector(CTRL_BREAK_VECTOR, 0x1bu, 0x11cd2eu,
                         RESTORE_INT1B_ONLY, RESTORE_INT23_ONLY);
}
#endif
