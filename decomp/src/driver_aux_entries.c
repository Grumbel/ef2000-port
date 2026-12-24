/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe0bcc. Drop and reassert DTR when the modem reports a carrier.
 * If the carrier survives the reset, enter command mode and reopen the connection. */
void restart_modem_if_carrier_e0bcc(void)
{
    uint32_t control_port;
    uint8_t control;

    if (g_comms_initialized == 0u || (guest_inp_x(g_serial_io_base + 6u) & 0x80u) == 0u)
        return;

    control_port = g_serial_io_base + 4u;
    control = (uint8_t)guest_inp_x(control_port);
    guest_outp_x(control_port, control & 0xfeu);

    wait_ticks_e1110(0x46u);

    control_port = g_serial_io_base + 4u;
    control = (uint8_t)guest_inp_x(control_port);
    guest_outp_x(control_port, control | 1u);

    if ((guest_inp_x(g_serial_io_base + 6u) & 0x80u) != 0u) {
        send_serial_text_e10a0(ef_guest_address(g_modem_escape_command));
        wait_ticks_e1110(0x46u);
        open_device_e0b88(ef_guest_address(g_modem_number));
    }
}
