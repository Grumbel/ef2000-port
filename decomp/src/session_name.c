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
    ef_addr32 copy = 0x001301bau;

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
