/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xfe61f, 213 bytes: the protected-mode IRQ 1 handler that 0xcd4d4
 * installs (and locks with its data at 0x41f833). It is not in the function
 * inventory: it ends in IRET and has no call ABI, so only the native
 * build runs it, once per keyboard interrupt.
 *
 *   0x41f710  128-byte map from an E0-prefixed key to its own key number
 *   0x41f790  128-byte key state, 0xff while the key is held
 *   0x41f810  20-byte queue of new key presses, count at word 0x41f830
 *   0x41f832  prefix countdown: 1 after E0, 2 after E1
 *   0x41f833  last key pressed
 *
 * Scancode 0x54 (SysRq) breaks into the X-32 debugger when one is loaded
 * (dword 0x120cc6) by redirecting the interrupted EIP; without one the
 * original executes INT 3. Neither applies to the native build, so the
 * byte is dropped. Every other byte is read while the controller still
 * reports output data (port 0x64 bit 0), then the PIC gets its EOI. */
void keyboard_irq_fe61f(void)
{
    do {
        uint32_t scan = guest_inp_x(0x60u) & 0xffu;
        uint32_t key = scan & 0x7fu;
        uint8_t down = (scan & 0x80u) ? 0u : 0xffu;

        if (scan == 0x54u)
            continue;
        if (--g_key_prefix_countdown == 0u) {
            key = EF_U8(0x0041f710u + key);
        } else {
            g_key_prefix_countdown = 0u;
            if (scan == 0xe1u) {
                g_key_prefix_countdown = 2u;
                continue;
            }
            if (scan == 0xe0u) {
                g_key_prefix_countdown = 1u;
                continue;
            }
            if (scan == 0xfau)
                continue;
        }
        if (EF_U8(0x0041f790u + key) == 0u && down) {
            uint16_t count = g_key_queue_count;
            g_key_scancode = (uint8_t)key;
            if (count != 0x14u) {
                EF_U8(0x0041f810u + count) = (uint8_t)key;
                g_key_queue_count = (uint16_t)(count + 1u);
            }
        }
        EF_U8(0x0041f790u + key) = down;
    } while (guest_inp_x(0x64u) & 1u);
    guest_outp_x(0x20u, 0x20u);
}
