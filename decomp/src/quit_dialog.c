/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

/* 0x84ad4, 24 bytes. Registry QuitEF2000No: the confirmation's "No"
 * button closes its parent window (the widget's +0x51 parent, ID byte
 * +0x10) and resets the view. EAX widget; no register is saved. */
void close_quit_dialog_84ad4(ef_addr32 widget)
{
    close_widget_a4b80(EF_U8(EF_U32(widget + 0x51u) + 0x10u));
    use_whole_screen_view();
}
