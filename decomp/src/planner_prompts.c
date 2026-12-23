/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Prompts and buttons of the mission planner. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd628, 99 bytes. Emit the pending message and, when idle, open the dialog and advance the page. */
void emit_and_advance_d628(void)
{
    g_runtime_input_byte_c = 0;
    ui_emit_selected_message();
    if ((uint16_t)g_target_window_open != 0)
        return;
    if ((int16_t)max_difference_50770() > g_dialog_active_index_count) {
        refresh_widget_507dc();
        return;
    }
    if (g_campaign_goal_one != 0 || g_campaign_goal_two != 0)
        return;
    guest_fn_a78bc_name(find_named_or_abort_a46cc(0x00180880u), 0x0018088cu);
    g_performance_value = (uint8_t)(g_performance_value + 0x0au);
    guest_fn_43020();
}

/* 0x4f388, 88 bytes. Bind two values into the named dialog's widgets, then emit its flag and close it. */
void bind_dialog_values_4f388(ef_addr32 first, ef_addr32 second)
{
    ef_addr32 dialog = find_named_or_abort_a46cc(0x00184e18u);
    ef_addr32 a = guest_select_dialog_widget(dialog, 0x00184e24u);
    ef_addr32 b = guest_select_dialog_widget(dialog, 0x00184e30u);

    guest_bind_dialog_widget(a, first);
    guest_bind_dialog_widget(b, second);
    guest_emit_dialog_flag(EF_U8(dialog + 0x10u));
    guest_destroy_named_dialog(dialog);
}

/* 0x50770, 106 bytes. Largest (second - first) byte difference over the list at 0x137988. */
int32_t max_difference_50770(void)
{
    ef_addr32 node;
    int16_t best = 0;

    for (node = g_campaign_targets.head; node != 0; node = EF_AREA(node)->next) {
        ef_addr32 entry;
        int16_t difference;

        if (EF_AREA(node)->type != EF_TARGET_AIRFIELD || EF_AREA(node)->active == 0)
            continue;
        if ((side_is_friendly(0, EF_AREA(node)->side, ef_guest_address(&g_campaign_sides)) & 0xffffu) == 0)
            continue;
        entry = guest_fn_bfcfc(ef_guest_address(&g_campaign_bases), node);
        difference = (int16_t)((int32_t)EF_U8(EF_U32(entry + 0x33u)) - (int32_t)EF_U8(EF_U32(entry + 0x37u)));
        if (best < difference)
            best = difference;
    }
    return best;
}

/* 0x507dc, 23 bytes. */
void refresh_widget_507dc(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(0x00184eccu);

    activate_widget_a4cb4(EF_U8(widget + 0x10u));
}
