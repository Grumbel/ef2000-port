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
