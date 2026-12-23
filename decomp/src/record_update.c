/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x9a624, 213 bytes. Count the losses of all sides among the combat results,
 * by kind and by type, and add up the totals of each side. */
void count_combat_results(void)
{
    int16_t i;

    for (i = 0; i < (int32_t)g_combat_result_count; i++) {
        ef_combat_result *result = EF_COMBAT_RESULT(i);
        ef_addr32 address = ef_guest_address(result);
        uint32_t type;

        if (result->outcome != EF_STATUS_DEAD)
            continue;
        type = classify_combat_result(address);
        if (result->target_kind == EF_RESULT_PLANE)
            count_lost_plane(address, (uint32_t)(int32_t)(int16_t)type);
        else if (result->target_kind == EF_RESULT_SHIP || result->target_kind == EF_RESULT_GROUND)
            count_lost_surface_unit(address);
        else if (result->target_kind == EF_RESULT_AREA)
            count_destroyed_area((int16_t)type);
    }
    for (i = 0; i < 4; i++) {
        g_loss_totals[0] = (uint16_t)(g_loss_totals[0] + g_losses_by_kind[0][i]);
        g_loss_totals[1] = (uint16_t)(g_loss_totals[1] + g_losses_by_kind[1][i]);
        g_loss_totals[2] = (uint16_t)(g_loss_totals[2] + g_losses_by_kind[2][i]);
    }
    subtract_lost_units();
    record_tally_history();
}

#ifdef EF_DECOMP_NATIVE
#define g_dead_object_tally_dialog ((const char *)ef_guest_memory_ptr(0x0018b0e4u))
#else
extern const char g_dead_object_tally_dialog[11];
#endif

/* 0x98bec. Refresh the dead-object tallies displayed by the dialog. */
uint32_t open_directplay_settings_98bec(void)
{
    char value[8];
    char widget_name[4];
    ef_addr32 value_buffer = ef_guest_address(value);
    ef_addr32 widget_buffer = ef_guest_address(widget_name);
    ef_addr32 root;
    uint32_t row, category;

    clear_war_statistics();
    count_combat_results();
    root = find_named_or_abort_a46cc(ef_guest_address(g_dead_object_tally_dialog));
    for (row = 0u; row < 4u; ++row) {
        for (category = 0u; category < 3u; ++category) {
            ef_addr32 widget;

            signed_to_digits_cbd0f((int16_t)g_losses_by_kind[category][row],
                                   value_buffer, 10u);
            signed_to_digits_cbd0f((int32_t)(category * 4u + row + 1u),
                                   widget_buffer, 10u);
            widget = find_widget_checked_a78bc(root, widget_buffer);
            show_widget_a7588(widget, value_buffer);
        }
    }
    return row;
}
