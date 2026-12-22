/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_structs/widget_links.h"

/* 0x33ee8, 208 bytes. EAX=widget; first four characters only are checked.
 * Preserve full-width parser comparisons before truncating the socket word. */
void change_network_socket_33ee8(ef_addr32 widget)
{
    ef_addr32 text = EF_U32(widget + offsetof(ef_widget_link, text));
    uint32_t offset;
    uint32_t parsed;
    uint8_t valid = 1;
    uint8_t character;
    uint8_t classification;

    for (offset = 0; offset < 4u; ++offset) {
        character = EF_U8(text + offset);
        if (character == 0)
            break;
        classification = EF_U8(0x00195af0u + (uint8_t)(character + 1u));
        if ((classification & 0x12u) == 0)
            valid = 0;
    }
    text = EF_U32(widget + offsetof(ef_widget_link, text));
    if (EF_U8(text) == 0)
        valid = 0;
    if (valid != 0 &&
        (uint8_t)guest_fn_df26f_x(EF_U32(widget + offsetof(ef_widget_link, text)),
                                0x00182d90u, ef_guest_address(&parsed)) == 1u &&
        parsed != 0u && parsed != 0xffffu && parsed != g_network_socket_number) {
        clear_session_34ea4();
        shutdown_device_a3da0();
        g_network_socket_number = (uint16_t)parsed;
        write_settings_file_a2bdc();
    }
    guest_fn_33630();
}
