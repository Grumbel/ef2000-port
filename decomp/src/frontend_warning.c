/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x4b1a4,75 bytes. No inputs; EAX scratch, six preserved registers,
 * plain RET. Original registry cgWarningOkClick. */
void mpMissPlanTask(void)
{
    int16_t difference;

    if (g_campaign_step_state != 0u) {
        bind_dialog_values_4f388(EF_LOCALIZED(0x00132202u), EF_LOCALIZED(0x00132223u));
        return;
    }
    difference = (int16_t)max_difference_50770();
    if (difference < g_dialog_active_index_count) {
        bind_dialog_values_4f388(EF_LOCALIZED(0x001321b7u), EF_LOCALIZED(0x001321d8u));
        return;
    }
    close_all_gui_windows();
    set_pending_name_ac7a8(0x001849bcu);
}

/* 0x50638,15 bytes. No inputs; six preserved registers, EAX widget
 * pointer result from terminal a4db0, plain RET. Registry mpDrawFuelBar. */
ef_addr32 mpNoQuit(void)
{
    use_whole_screen_view();
    return close_named_gui_window(0x00184ec4u);
}
