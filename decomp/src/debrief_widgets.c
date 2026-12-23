/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Pages and widgets of the debriefing. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xc594, 155 bytes. Close out the current trace: unless byte 0x126576 or either word 0x137998/0x13799a is set, dump the pending record (0xb3084 with text 0x18086c and the records at 0x137988, 0x137970, 0x137980 plus six signed high words), then reset the view tables, clear bytes 0x121e8c, 0x126576 and 0x126577 and set the pending name 0x18099c. */
void finish_trace_c594(void)
{
    if (g_campaign_step_state == 0u && g_campaign_goal_one == 0u && g_campaign_goal_two == 0u) {
        guest_fn_b3084_x(0x0018086cu, ef_guest_address(&g_campaign_targets),
            ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_sides),
            ef_guest_address(g_campaign_territory),
                         (uint32_t)g_campaign_day, (uint32_t)g_campaign_hour,
                         (uint32_t)g_campaign_minute, (uint32_t)g_campaign_orientation_kind,
                         (uint32_t)g_campaign_orientation_spread, (uint32_t)g_campaign_orientation_heading);
    }
    free_campaign_lists();
    g_runtime_input_byte_c = 0u;
    g_campaign_step_state = 0u;
    g_flightinfo_toggle = 0u;
    set_pending_name_ac7a8(0x0018099cu);
}

/* 0xc768, 207 bytes. Lay out the four numbered slot widgets of the dialog 0x180728 for the selection INDEX (EAX, signed word): the widget 0x1809a8 and the widgets named "1".."4" are first moved to (0x32, 0x14); then, starting at the slot number stored in word 0x1a53b0[INDEX], the widgets "n+1" up to "4" are moved to (0, 0); the widget 0x180580 is enabled (0xa72d8) and, when the signed word 0x1a53c0 is below 2, the widget 0x1809a8 is moved to (0, 0) as well. */
void layout_slot_widgets_c768(uint32_t index)
{
    char name[12];
    uint32_t nm = (uint32_t)(uintptr_t)name;
    uint32_t root = find_named_or_abort_a46cc(0x00180728u);
    int16_t n;
    move_widget_a74bc(find_widget_checked_a78bc(root, 0x001809a8u), 0x32, 0x14);
    for (n = 0; n < 4; n++) {
        (void)signed_to_digits_cbd0f((int32_t)n + 1, nm, 10u);
        move_widget_a74bc(find_widget_checked_a78bc(root, nm), 0x32, 0x14);
    }
    n = (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int32_t)(int16_t)index * 2u);
    while (n < 4) {
        (void)signed_to_digits_cbd0f((int32_t)n + 1, nm, 10u);
        move_widget_a74bc(find_widget_checked_a78bc(root, nm), 0, 0);
        n++;
    }
    enable_widget_a72d8(find_widget_checked_a78bc(root, 0x00180580u));
    if ((int16_t)g_match_group_count < 2)
        move_widget_a74bc(find_widget_checked_a78bc(root, 0x001809a8u), 0, 0);
}

/* 0xc868, 127 bytes. Rebuild the current page: clear the word tables (0x92f0), lay out the slots up to the count in word 0x121e98 (0xc768), draw the page entries (0xc8e8), total the first count words of the table at 0x1a53b0 into word 0x121e9c and redraw the child 0x180580 of the dialog 0x180728 (0xcccc). */
void rebuild_page_c868(void)
{
    int16_t n;
    int16_t i;
    uint32_t total = 0u;
    uint32_t w;
    clear_word_tables_92f0();
    layout_slot_widgets_c768((uint32_t)(int32_t)(int16_t)g_debrief_group);
    draw_page_entries_c8e8();
    n = (int16_t)g_debrief_group;
    for (i = 0; n > 0 && i < n; i++)
        total += EF_U16(0x001a53b0u + (uint32_t)(uint16_t)i * 2u);
    g_debrief_first_slot = (uint16_t)total;
    g_debrief_group = (uint16_t)n;
    w = find_named_or_abort_a46cc(0x00180728u);
    guest_fn_cccc_x(find_widget_checked_a78bc(w, 0x00180580u));
}

/* 0xd550, 216 bytes. Refresh the two status widgets (0x180850, 0x180728) while word 0x1f71d2 is set and byte 0x126576 is clear: refresh the first (0xa4b08); for the second, when byte 0x125839 is 1 set its button value to mode 0xa1 and show the entry text 0x1a62f0 + 17 * index (index = high half of dword 0x121e98, up to byte 0x12583a - 1, else the text 0x13111b) in its child 0x180aec, otherwise set its button to mode 0x83; then activate (0xa4cb4) with its byte +0x10 and refresh it. */
void refresh_status_widgets_d550(void)
{
    uint32_t w1;
    uint32_t w;
    uint32_t child;
    int32_t idx;
    if (g_player_has_flown == 0u || g_campaign_step_state != 0u)
        return;
    w1 = find_named_or_abort_a46cc(0x00180850u);
    refresh_flagged_object_a4b08(w1);
    w = find_named_or_abort_a46cc(0x00180728u);
    if (g_custom_player_mode == 1u) {
        resize_widget_a520c(w, (int32_t)EF_U32(w + 0x43u) >> 16, 0xa1u, 0u);
        idx = (int16_t)g_debrief_player_slot;
        child = find_widget_checked_a78bc(w, 0x00180aecu);
        if (idx <= (int32_t)g_network_player_count - 1)
            show_widget_a7588(child, 0x001a62f0u + (uint32_t)(idx * 17));
        else
            show_widget_a7588(child, 0x0013111bu);
    } else {
        resize_widget_a520c(w, (int32_t)EF_U32(w + 0x43u) >> 16, 0x83u, 0u);
    }
    activate_widget_a4cb4(EF_U8(w + 0x10u));
    refresh_flagged_object_a4b08(w);
}

/* Original 0xbc38: fill the named dialog with the strings and numbers of the
 * 67-byte record `idx` of the table at 0x197668. */
void fill_record_dialog_bc38(ef_addr32 name, uint8_t idx)
{
	uint8_t buf[0x20];
	ef_addr32 dlg, buffer, child, rec;
	uint32_t off = (uint32_t)idx * 67u;

	buffer = lookup_id_b3f58((int32_t)(int16_t)take_pool_block_b3db0(0xe10u));
	draw_iff_to_buffer_c36b4(0x001808a4u, 0u, 0u, 0x3cu, 0x3cu, buffer);
	dlg = find_named_or_abort_a46cc(name);
	child = find_widget_checked_a78bc(dlg, 0x001808b0u);
	set_record_links_ca1c8(child, buffer, 0x3cu, 0x3cu, 0x3cu, 1u, 1u);
	child = find_widget_checked_a78bc(dlg, 0x001808b8u);
	rec = g_pilot_records + off;
	copy_string_9d749(ef_guest_address(buf), rec);
	guest_fn_9ca57(ef_guest_address(buf), 0x001808c0u);
	guest_fn_9ca57(ef_guest_address(buf), g_pilot_records + off + 0xcu);
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808c4u);
	show_widget_a7588(child, g_pilot_records + off + 0x18u);
	child = find_widget_checked_a78bc(dlg, 0x001808d0u);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(g_pilot_records + off + 0x3du));
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808d8u);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(g_pilot_records + off + 0x35u));
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808e4u);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(g_pilot_records + off + 0x37u));
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808ecu);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(g_pilot_records + off + 0x39u));
	show_widget_a7588(child, ef_guest_address(buf));
}
