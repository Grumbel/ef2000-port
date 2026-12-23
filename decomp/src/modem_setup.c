/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Starting the serial port and the modem. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe0870, 111 bytes. Store the chosen rate, line and FIFO settings in the
 * record of the current serial port. */
void store_serial_settings(void)
{
    ef_addr32 channel = EF_U32(0x0015f69cu + (uint32_t)g_serial_port_index * 4u);
    EF_U8(channel + 0xau) = g_serial_parity_index;
    EF_U8(channel + 9u) = EF_U8(0x0015f07cu);
    EF_U8(channel + 4u) = 0;
    EF_U8(channel + 0xbu) = EF_U8(0x0015f07eu) != 0;
    if (g_serial_fifo_mode != 0)
        EF_U8(channel + 4u) = (uint8_t)(((g_serial_fifo_length_index & 3u) << 6) | 1u);
    g_serial_fifo_size = EF_U8(0x000df2a8u + (uint32_t)g_serial_fifo_length_index);
}

/* 0xe1194, 101 bytes. Program the port and initialize the modem: send "AT",
 * then the init string at 0x15f5bd, and return whether the modem answers
 * "AT"; when it does not, restart it once and try again. */
uint8_t initialize_modem(void)
{
    store_serial_settings();
    guest_fn_e06ac();
    guest_fn_e1110(1);
    discard_serial_input();
    guest_fn_e10a0(0x00190638u);
    guest_fn_e115c(2);
    guest_fn_e0b88(0x0015f5bdu);
    if (guest_fn_e0b88(0x0019063cu) != 0)
        return 1;
    restart_modem_if_carrier_e0bcc();
    guest_fn_e0b88(0x0015f5bdu);
    return guest_fn_e0b88(0x0019063cu) != 0;
}

/* 0xe1260, 87 bytes. Is the modem reply one of the failures (ERROR, NO
 * CARRIER, BUSY, NO DIALTONE, NO ANSWER)? */
uint8_t modem_reply_is_failure(void)
{
    static const uint32_t devices[6] = {0x190640u, 0x190648u, 0x190654u, 0x19065cu, 0x190668u, 0x190674u};
    uint32_t i;
    for (i = 0; i < 6; ++i) {
        if ((uint8_t)guest_fn_e0b10(devices[i]) != 0)
            return 1;
    }
    return 0;
}
