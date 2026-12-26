/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The name of the network session. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x6b1c, 50 bytes. */
void update_flag_6b1c(void)
{
    uint8_t value;

    if (g_network_game == 0)
        return;
    value = g_linked_session;
    if (value != 0) {
        EF_U8(0x001971b4u) = 0;
        return;
    }
    if (g_network_host == 0)
        EF_U8(0x001971b4u) = value;
}

/* 0x7c4fc, 119 bytes. Build a path from a name, remember it and hand a copy to the loader. */
void set_session_text_7c4fc(ef_addr32 name, uint32_t target)
{
    uint8_t path[0x90];
    ef_addr32 buf = ef_guest_address(path);
    uint32_t length;
    ef_addr32 copy = EF_LOCALIZED(0x001301bau);

    build_default_path_9c980(buf);
    guest_fn_9ca57(buf, 0x00187ce4u);
    guest_fn_9ca57(buf, name);
    copy_string_9d749(0x001971b4u, buf);
    length = guest_callptr_eaxedx_ret_x(g_resource_size_hook, buf, 0u);
    if (length != 0) {
        copy = arena_take_e29e8(length + 1u);
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, buf, copy);
        EF_U8(copy + length) = 0;
    }
    guest_fn_e1e6c_3(target, copy, 0);
}

/* 0x6b50, 163 bytes. Copy the pending name into a fresh string slot according to the mode. */
void copy_pending_name_6b50(void)
{
    uint8_t mode = g_frontend_connection_mode;
    int32_t length;

    g_mission_message_text = 0;
    if (mode < 1)
        return;
    if (mode <= 2) {
        if (guest_string_length(0x001971b4u) == 0)
            return;
        length = (int16_t)guest_callptr_eax_ret_x(g_resource_size_hook, 0x001971b4u);
        if ((int16_t)length == 0)
            return;
        g_mission_message_text = lookup_id_b3f58((int16_t)take_pool_block_b3db0((uint32_t)(length + 1)));
        guest_callptr_eaxedx_x(g_resource_load_hook, 0x001971b4u, g_mission_message_text);
    } else if (mode == 3) {
        length = (int16_t)guest_fn_b3b90(0x00180380u);
        if ((int16_t)length == 0)
            return;
        g_mission_message_text = lookup_id_b3f58((int16_t)take_pool_block_b3db0((uint32_t)(length + 1)));
        guest_fn_b3c04(0x00180380u, g_mission_message_text);
    } else {
        return;
    }
    EF_U8(g_mission_message_text + (uint32_t)length) = 0;
}

/* 0x6bf4, 40 bytes. Clear three words and two bytes of command state. */
void clear_command_state_6bf4(void)
{
    EF_U16(0x00197244u) = 0;
    EF_U16(0x00197246u) = 0;
    EF_U16(0x00197248u) = 0;
    EF_U8(0x00197254u) = 0;
    EF_U8(0x00121e4fu) = 0;
}
