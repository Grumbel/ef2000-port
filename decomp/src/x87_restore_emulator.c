/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern ef_addr32 g_saved_x87_emulation_offset;
extern uint16_t g_saved_x87_emulation_selector;
extern uint16_t g_saved_x87_machine_status;
extern uint8_t g_dos_extender_mode;

void restore_x87_emulator_vector(ef_addr32 offset, uint32_t selector);
uint32_t read_x87_machine_control(void);
void write_x87_machine_control(uint32_t control);
#ifdef __WATCOMC__
#pragma aux restore_x87_emulator_vector = \
    "push ds" \
    "mov ds,ax" \
    "mov eax,2504h" \
    "mov ecx,7" \
    "call dos_int21_register_gate" \
    "pop ds" \
    parm [edx] [eax] modify exact [eax ebx ecx edx]
#pragma aux read_x87_machine_control = "mov eax,cr0" value [eax] modify exact [eax]
#pragma aux write_x87_machine_control = "mov cr0,eax" parm [eax] modify exact []
#endif

/* 0xeddc3. Restore the emulation vector and the saved x87 machine bits. */
void restore_x87_emulator_eddc3(void)
{
    restore_x87_emulator_vector(g_saved_x87_emulation_offset,
                                g_saved_x87_emulation_selector);
    if ((int8_t)g_dos_extender_mode >= 3)
        install_int35_eddfe();
    else
        write_x87_machine_control((read_x87_machine_control() & ~6u) |
                                  g_saved_x87_machine_status);
}

extern uint8_t g_x87_multiplex_installed;
extern uint8_t g_x87_context_installed;

uint32_t exchange_emulator_es(uint32_t selector);
uint32_t emulator_code_selector(void);
uint32_t call_emulator_multiplex(uint32_t service, uint32_t selector);
void clear_x87_context_emulation(uint32_t offset);
void sync_x87_machine_control(uint32_t service);
#ifdef __WATCOMC__
#pragma aux exchange_emulator_es = \
    "mov edx,es" "mov es,ax" "mov eax,edx" \
    parm [eax] value [eax] modify exact [eax edx]
#pragma aux emulator_code_selector = "mov eax,cs" value [eax] modify exact [eax]
#pragma aux call_emulator_multiplex = \
    "xor ebx,ebx" "xor ecx,ecx" "call dos_int2f_register_gate" \
    parm [eax] [edx] value [eax] modify exact [eax ebx ecx edx]
#pragma aux clear_x87_context_emulation = \
    "mov dl,es:[eax+40h]" \
    "mov byte ptr es:[eax+3eh],0" \
    "and dl,0fbh" \
    "mov es:[eax+40h],dl" \
    parm [eax] modify exact [edx]
#pragma aux sync_x87_machine_control = \
    "call dos_int21_register_gate" parm [eax] modify exact [eax ebx ecx edx]
#endif

/* 0x10e7b5. Disable the installed emulator using its multiplex service or
 * its segmented context. The return indicates the multiplex path. */
uint8_t disable_x87_emulator_10e7b5(uint32_t offset, uint32_t selector)
{
    uint32_t saved_es = exchange_emulator_es(selector);
    uint8_t multiplex = g_x87_multiplex_installed;

    if (multiplex != 0u) {
        uint32_t result = call_emulator_multiplex(0xfa21u, emulator_code_selector());

        call_emulator_multiplex((result & 0xffff0000u) | 0xfa1fu, 0);
        multiplex = 1u;
    } else if (g_x87_context_installed != 0u) {
        uint32_t control;

        clear_x87_context_emulation(offset);
        control = read_x87_machine_control() & ~4u;
        write_x87_machine_control(control);
        sync_x87_machine_control((control & 0xffff00ffu) | 0x3000u);
    }
    exchange_emulator_es(saved_es);
    return multiplex;
}
