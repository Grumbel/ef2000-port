/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

/* e0bcc, 114 bytes: reset an active hardware device only when status bit
 * 7 is set, then optionally reopen the second device. The port and timer
 * operations remain explicit host callbacks. */
void audio_maybe_restart_device_e0bcc(void)
{
    uint32_t base;
    uint8_t value;
    if (EF_U8(0x13578cu) == 0u)
        return;
    base = EF_U32(0x15eed0u);
    if (!(audio_port_read_e0bcc(base + 6u) & 0x80u))
        return;
    value = audio_port_read_e0bcc(base + 4u);
    audio_port_write_e0bcc(base + 4u, (uint8_t)(value & ~1u));
    audio_wait_e0bcc(0x46u);
    value = audio_port_read_e0bcc(base + 4u);
    audio_port_write_e0bcc(base + 4u, (uint8_t)(value | 1u));
    if (audio_port_read_e0bcc(base + 6u) & 0x80u) {
        audio_open_e0bcc(0x1905fcu);
        audio_wait_e0bcc(0x46u);
        audio_device_e0bcc(0x15f57du);
    }
}
