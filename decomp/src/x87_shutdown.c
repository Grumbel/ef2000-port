/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

extern uint8_t g_x87_emulation_installed;
extern ef_addr32 g_x87_dpmi_host;
extern uint16_t g_x87_mode1_restore_selector;

void restore_x87_dpmi_host(ef_addr32 host);
void restore_x87_dos_status(uint32_t service);
#ifdef __WATCOMC__
#pragma aux restore_x87_dpmi_host = \
    "mov eax,0e02h" "xor ebx,ebx" "call dword ptr [ecx+30h]" \
    parm [ecx] modify exact [eax ebx ecx edx]
#pragma aux restore_x87_dos_status = \
    "call dos_int21_register_gate" parm [eax] modify exact [eax ebx ecx edx]
#endif

/* 0xedd49. Restore the x87 emulation state through the active extender. */
void uninstall_x87_emulation_edd49(uint32_t incoming)
{
    uint8_t mode;

    if (g_x87_emulation_installed != 1u)
        return;

    mode = g_dos_extender_mode;
    if (g_x87_extender_restore_enabled != 0u) {
        install_int35_eddfe();
    } else {
        switch (mode) {
        case 9:
            restore_x87_dpmi_host(g_x87_dpmi_host);
            break;
        case 0:
            restore_x87_dos_status((incoming & 0xffff0000u) | 0xf300u |
                                    (uint8_t)g_saved_x87_machine_status);
            break;
        case 1:
            disable_x87_emulator_10e7b5(0, g_x87_mode1_restore_selector);
            break;
        default:
            if (disable_x87_emulator_10e7b5((incoming & ~0xffu) | mode, 0) != 1u)
                restore_x87_emulator_eddc3();
            break;
        }
    }
    g_x87_emulation_installed = 0;
}

/* 0xa455b, 25 bytes. Run edd49 with the byte at 0x132a60 cleared, then restore the dword. */
void uninstall_x87_emulation_keeping_flag(uint32_t incoming)
{
    uint32_t saved = EF_U32(0x00132a60u);

    g_x87_extender_restore_enabled = 0;
    uninstall_x87_emulation_edd49(incoming);
    EF_U32(0x00132a60u) = saved;
}
