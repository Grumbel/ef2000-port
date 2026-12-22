/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Menu setup, view refresh and widget callback helpers (70..130 bytes). */

/* 0x5f634, 98 bytes. Reset the page state and rebuild the menu. */
void reset_menu_page_5f634(void)
{
    uint32_t index;

    guest_fn_5e658_w();
    index = (uint32_t)(EF_S32(0x0012813eu) >> 16);
    g_tactical_target = 0;
    g_tactical_marker_code = EF_U8(index * 2u + 0x00128142u);
    g_tactical_tracked = 0;
    layout_menu_ring_5e4c4(0, 0, 0x1e, 0x41, 0u, 3);
    g_cockpit_mode = 3;
    g_info_cockpit_mode = 0;
    g_cockpit_tracking_active = 0;
    guest_fn_5ea64_w();
    guest_fn_86920_w();
}

/* 0x6e390, 77 bytes. Apply the standard step when the request is accepted. */
uint8_t apply_step_6e390(uint8_t a, uint8_t b)
{
    double k;

    if (guest_fn_6e320_w(a, b) == 0)
        return 0;
    k = (EF_U8(g_current_object + 0x16cu) == 0xf) ? 0.05 : 0.2;
    update_chase_camera_6e3e0(0.2, k);
    return 1;
}

/* 0x81110, 74 bytes. Select the page handler or fall back to the default screens. */
void select_page_handler_81110(void)
{
    EF_U32(0x0015bac8u) = 0x001327d8u;
    if (guest_fn_d6e58_w() != 0) {
        g_mode_input_enabled_a = 0;
        g_mode_input_enabled_b = 0;
        guest_fn_82e40_w();
        return;
    }
    guest_fn_7fe8c_w();
    if (g_mode_output_b == 0) {
        guest_fn_810d0_w(1);
        guest_fn_810f4_w(0);
    }
}

/* 0x83b50, 73 bytes. Advance the page counter by 3 or 1 depending on a flag bit. */
void advance_page_counter_83b50(void)
{
    uint8_t before = g_view_page_counter;
    uint16_t step = ((EF_U16(0x001fcbe2u) & 1) == 1) ? 3 : 1;

    g_saved_view_page_counter = before;
    EF_U16(0x001fcbe0u) = step;
    g_view_page_counter = (uint8_t)(before + step);
    set_view_shift_dc334(step, step);
}

/* 0x84544, 93 bytes. Refresh the view, re-centre if the cursor left it, and redraw the panel. */
uint8_t refresh_panel_84544(void)
{
    center_view_842b4();
    update_ui_composite();
    if (((uint16_t)g_cursor_screen_shift_x != 0 || (uint16_t)g_cursor_screen_shift_y != 0)
        && shift_cursor_ray_834e8(EF_S32(0x001fcc3cu) >> 16, EF_S32(0x001fcc3eu) >> 16) != 0) {
        center_view_842b4();
        update_ui_composite();
    }
    guest_fn_dc832_w(0x001fcbb0u, 0x001fcc2cu, 0xc);
    return 0;
}

/* 0x84c84, 120 bytes. Play the queued message strings, then wait for a key. */
void play_queued_messages_84c84(void)
{
    guest_fn_ac7c0_w();
    guest_fn_ac0e0_w();
    if (EF_U16(0x001fcc54u) == 0) {
        guest_fn_ac408_w(0x00189b5cu);
    } else {
        for (;;) {
            uint16_t n = (uint16_t)(EF_U16(0x001fcc54u) - 1);
            EF_U16(0x001fcc54u) = n;
            if (n == 0xffff)
                break;
            guest_fn_ac408_w(EF_U32(EF_U32(0x001fcc50u)));
            EF_U32(0x001fcc50u) += 4;
        }
    }
    do {
        EF_U32(0x0012b4c8u) = guest_fn_ac5f8_w(1);
    } while (EF_U32(0x0012b4c8u) == 0);
    guest_fn_ac7c0_w();
}

/* 0xa3280, 72 bytes. Request a status string for an index and restore the frame delta. */
void request_status_string_a3280(uint16_t index)
{
    uint16_t saved;

    EF_U16(0x00137160u) = index;
    saved = g_comms_initial_clock_dx;
    copy_string_9d749(0x00137162u, EF_U32(0x001368bcu + (uint32_t)index * 4u));
    update_frame_delta_a4138();
    g_comms_initial_clock_dx = saved;
    issue_request_a3e50(0x00137158u, 0x1b, 2);
}

/* 0xa334c, 86 bytes. Request the details of an entry when its table flag is set. */
void request_entry_details_a334c(uint16_t index)
{
    uint16_t id = EF_U16(EF_U32(0x0013587cu + ((uint32_t)index << 5)));

    if ((EF_U8(EF_U32(0x001368bcu + (uint32_t)id * 4u) + 0x1cu) & 1) == 1) {
        EF_U16(0x00137174u) = id;
        copy_blocks_e9a24(0x21, EF_U32(0x001368bcu + (uint32_t)id * 4u), 0x00137176u);
        issue_request_a3e50(0x00137174u, 0x23, 4);
    }
}

/* 0xa5abc, 95 bytes. Run and clear the pending callbacks of every registered widget. */
void run_pending_callbacks_a5abc(void)
{
    uint32_t i;

    for (i = 1; i <= g_ui_state_word_41eed8; i++) {
        ef_addr32 widget = EF_U32(0x0041edfcu + i * 4u);

        if (EF_U8(widget + 0x3bu) & 0x80) {
            if ((EF_U8(widget + 0x3bu) & 4) && EF_U32(widget + 0xb9u) != 0)
                guest_callptr_eax_x(EF_U32(widget + 0xb9u), widget);
            widget = EF_U32(0x0041edfcu + i * 4u);
            EF_U8(widget + 0x3bu) = (uint8_t)(EF_U8(widget + 0x3bu) & 0x7f);
        }
    }
}

/* 0xa9490, 82 bytes. Step a list cursor n rows forward and latch the result. */
void step_list_cursor_a9490(ef_addr32 list, int16_t n)
{
    ef_addr32 node = EF_U32(list);
    int16_t count;
    int16_t i;

    if (g_parser_state_1371ff != 0)
        EF_U16(list + 0x12u) = (uint16_t)(n + 1);
    count = (int16_t)(n * (int16_t)EF_U16(list + 6u));
    if (count > 0) {
        i = 0;
        do {
            i++;
            node = EF_U32(node + 1u);
        } while (i < count);
    }
    g_script_pending_branch = node;
    if (EF_U8(list + 0xcu) != 0) {
        EF_U32(0x004191d4u) = EF_U32(g_script_current_instruction + 1u);
        EF_U8(0x0041955fu) = 2;
    }
}
