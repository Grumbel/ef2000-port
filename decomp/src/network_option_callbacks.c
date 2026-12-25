/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x336c0, 45 bytes. No argument is consumed by this callback. */
void gnNewFifo(void)
{
    clear_session_34ea4();
    shutdown_device_a3da0();
    if (g_comms_initialized == 0 || g_serial_fifo_toggle_guard != 0)
        g_serial_fifo_mode ^= 1u;
    write_settings_file_a2bdc();
    refresh_network_controls_33630();
}

/* 0x336f0, 47 bytes. The zero case branches to the shared RET at 33618.
 * The enable byte is sampled before shutdown, the option byte afterwards. */
void gnNewFifoLen(void)
{
    if (g_serial_fifo_mode == 0)
        return;
    clear_session_34ea4();
    shutdown_device_a3da0();
    g_serial_fifo_length_index = (uint8_t)((g_serial_fifo_length_index + 1u) & 3u);
    write_settings_file_a2bdc();
    refresh_network_controls_33630();
}

/* 0x3361c, 20 bytes before falling through to the shared refresh. */
void gnNewBaud(void)
{
    clear_session_34ea4();
    shutdown_device_a3da0();
    advance_counter_15f07d();
    write_settings_file_a2bdc();
    refresh_network_controls_33630();
}

/* 0x337c4, 37 bytes. Read the port only after shutting down the device. */
void gnNewType(void)
{
    shutdown_device_a3da0();
    g_network_driver_mode = next_enabled_index(g_network_driver_mode);
    clear_session_34ea4();
    write_settings_file_a2bdc();
    refresh_network_controls_33630();
}
