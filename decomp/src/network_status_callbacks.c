/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 349ec, 23 bytes: retain resolved widget and refresh network loop UI. */
void net_main_loop_349ec(ef_addr32 widget)
{
    g_network_loop_widget = find_widget_checked_a78bc(widget, 0x182e60u);
    refresh_list_widget_348e4();
}

/* 35128, 27 bytes: staged network-initialization transition. */
void net_open_initialise_35128(void)
{
    g_session_state_byte = 0xffu;
    close_device_a3e04();
    clear_session_34ea4();
    set_pending_name_ac7a8(0x182f24u);
}
