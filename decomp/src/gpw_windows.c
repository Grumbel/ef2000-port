/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Mission-planning (gpw) window callbacks from the GUI table at 0x12b4c8.
 * They use the plain Watcom register ABI; dialog and widget lookups abort
 * inside the callee when a name is missing. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x69f1c, 141 bytes, callback slot 0x12b680. Save the 20 three-byte
 * pair marks, clear the GUI word 0x41eeda and mark the plane window
 * redrawn. In connection mode 3 refresh the slot list first. When the
 * socket is ready, refresh again in mode 1 and request "txmiss";
 * otherwise set the pending latch to 100. Mode 3 finally shows the
 * "loading" widget of "loadingwin2" (0xa46cc keeps EDX, so 0xa78bc
 * receives the widget name loaded before the dialog lookup). EBX and
 * EDX are saved. EAX returns the connection-mode byte, or in mode 3
 * whatever the widget show leaves there, as the original does. The GUI
 * dispatch sites (0xa4bce, 0xa4d01, 0xa5af7, 0xa5c84, 0xa6166) discard
 * it. */
uint32_t gpwRedrawPlaneWindow(void)
{
    memcpy_dc832(ef_guest_address(g_saved_object_pair_marks),
                 ef_guest_address(g_object_pair_marks),
                 sizeof g_saved_object_pair_marks);
    clear_word_41eeda();
    g_plane_window_redrawn = 1u;
    if (g_frontend_connection_mode == 3u)
        refresh_slot_list_69d10();
    if (g_network_session_ready != 0u) {
        if (g_frontend_connection_mode == 1u)
            refresh_slot_list_69d10();
        set_pending_name_ac7a8(0x00186354u);            /* "txmiss" */
    } else {
        g_frontend_pending_latch = 100u;
    }
    if (g_frontend_connection_mode != 3u)
        return g_frontend_connection_mode;
    return show_widget_a7588_r(find_widget_checked_a78bc(
                                   find_named_or_abort_a46cc(0x0018635cu), /* "loadingwin2" */
                                   0x00186368u),                      /* "loading" */
                               0x00131102u);
}

/* 0x7cad4, 153 bytes, open callback of the current-mission dialog ROOT.
 * Enable the ground-effects widget for the current setting ("geffecty"
 * or "geffectn"), the difficulty widget ("high" for a non-zero level,
 * else "low") and the "defweapyes" and "revweapno" widgets. Unless the
 * option word is set while the socket is not ready, set bit 6 of the
 * "defweapno" and "revweapyes" widgets. EAX returns what the last callee
 * leaves there, as the original does. */
uint32_t onopenCurrentMission(ef_addr32 root)
{
    uint32_t result;

    enable_found_widget_a7318(root, g_ground_effects_enabled != 0u ? 0x00187f44u  /* "geffecty" */
                                                                 : 0x00187f50u); /* "geffectn" */
    enable_found_widget_a7318(root, g_detail_level != 0u ? 0x00187eecu  /* "high" */
                                                             : 0x00187ee8u); /* "low" */
    enable_found_widget_a7318(root, 0x00187f10u);          /* "defweapyes" */
    result = enable_found_widget_a7318(root, 0x00187f5cu); /* "revweapno" */
    if (g_mission_option_word == 0u || g_network_session_ready != 0u) {
        set_widget_bit6_r(find_widget_checked_a78bc(root, 0x00187f68u), 1u); /* "defweapno" */
        result = set_widget_bit6_r(find_widget_checked_a78bc(root, 0x00187f04u), 1u); /* "revweapyes" */
    }
    return result;
}

static ef_addr32 params_widget(ef_addr32 name)
{
    return find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00187e90u), name); /* "params" */
}

/* 0x7cb70, 199 bytes, click callback of the weapon-choice buttons on
 * the "params" dialog (WIDGET name text at +0x3f). With the option word
 * clear, or once the socket is ready, enable "revweapno" and
 * "defweapyes". Otherwise "defweapno" enables "revweapyes" and clears
 * "revweapno", and "revweapno" enables "defweapyes" and clears
 * "defweapno": the two choices exclude each other. */
void gpwTurnXPlane(ef_addr32 widget)
{
    ef_addr32 name = widget + 0x3fu;

    if (g_mission_option_word == 0u || g_network_session_ready != 0u) {
        enable_widget_a72d8(params_widget(0x00187f5cu)); /* "revweapno" */
        enable_widget_a72d8(params_widget(0x00187f10u)); /* "defweapyes" */
        return;
    }
    if (guest_strcmp(name, 0x00187f68u) == 0) {      /* "defweapno" */
        enable_widget_a72d8(params_widget(0x00187f04u)); /* "revweapyes" */
        clear_widget_dirty(params_widget(0x00187f5cu));  /* "revweapno" */
    } else if (guest_strcmp(name, 0x00187f5cu) == 0) { /* "revweapno" */
        enable_widget_a72d8(params_widget(0x00187f10u)); /* "defweapyes" */
        clear_widget_dirty(params_widget(0x00187f68u));  /* "defweapno" */
    }
}

/* 0x7d138, 184 bytes, redraw callback of the enemy-view buttons; the
 * WIDGET name (+0x3f) is a decimal slot number. A slot without a unit
 * type shows the generic aircraft "efa_glob" with detail 3500. A typed
 * slot looks up the type's name and its scene word, which defaults to
 * 50. When the type has page text, page text 7 of the looked-up page is
 * run. The slots are then synchronized (simSyncSlots). The number is
 * parsed again before each table read, as in the original. */
void RedrawEnemyView(ef_addr32 widget)
{
    ef_addr32 name = widget + 0x3fu;
    const ef_unit_type_record *type;

    if (g_enemy_view_types[guest_convert_parser_integer(name)] == 0) {
        g_enemy_view_page = (int16_t)guest_lookup_value(0x00188028u); /* "efa_glob" */
        g_enemy_view_detail = 0x0dac;
    } else {
        type = &g_unit_type_records[g_enemy_view_types[guest_convert_parser_integer(name)]];
        g_enemy_view_page = (int16_t)guest_lookup_value(type->name);
        g_enemy_view_detail = scene_lookup_named_word(g_enemy_view_page);
        if (g_enemy_view_detail == 0)
            g_enemy_view_detail = 50;
    }
    type = &g_unit_type_records[g_enemy_view_types[guest_convert_parser_integer(name)]];
    if (type->has_page_text != 0u)
        run_page_text_9e508(g_enemy_view_page, 7u);
    simSyncSlots(widget);
}

/* Enemy-view model angles: three words, the yaw advances by 0x200 per frame. */
#define VIEW_ANGLE_YAW       0x0012b05au

/* 0x7d1f0, 263 bytes, enemy-view frame. Reset the view and place the
 * camera 2/3 of the detail distance from the model, raised by a fifth of
 * it, centred on the model's "CENTRE_GRAVITY" point when the page has one.
 * Then draw the page at its current angles and turn it a little further. */
void AcceptCustom(void)
{
    ef_addr32 centre = 0;
    int32_t key;
    int32_t lift;
    uint32_t centre_x;

    begin_render_queue();
    key = lookup_name_value_a1a40(0x0018806cu); /* "CENTRE_GRAVITY" */
    if (key != 0)
        centre = find_page_pair_a1a90(g_enemy_view_page, key);
    lift = -(int32_t)g_enemy_view_detail / 5;
    centre_x = centre != 0 ? (uint32_t)(int32_t)EF_S16(centre) << 16 : 0u;
    rotate_offset_c8d30(centre_x, (uint32_t)lift << 16, 0xfffb0000u, 0xea02u, 0u,
                        (uint32_t)(int32_t)truncate_9d72c((double)g_enemy_view_detail * (2.0 / 3.0)));
    set_view_angles(0u, 0u, 0xea02u);
    set_record_words(g_enemy_view_page, g_enemy_view_roll, EF_U16(VIEW_ANGLE_YAW),
                     g_enemy_view_pitch);
    render_page_9e0c4((uint32_t)(int32_t)g_enemy_view_page, 0u, (uint32_t)lift << 16, 0u);
    renderer_finish_queue_c4167();
    EF_U8(VIEW_ANGLE_YAW + 1u) += 2u;
}

/* 0xb5d0, 204 bytes, redraw callback for the dialog named NAME. While a
 * target group is selected (index word 0x1976a0 not -1, window word
 * 0x19769a set, group list non-empty) and NAME is "targview", walk to
 * the selected group; when its record has a member entry at the selected
 * member index (124-byte members, dword +0x51), activate and refresh the
 * "targetwin" and "targetzoom" dialogs. */
void gpwRedrawTargetWindow(ef_addr32 name)
{
    ef_addr32 node;
    ef_addr32 dialog;
    uint32_t i = 0;

    if (g_target_group_index == -1 || g_target_window_open == 0 || g_campaign_groups.head == 0u)
        return;
    if (guest_strcmp(name, 0x0018083cu) != 0)                  /* "targview" */
        return;
    node = g_campaign_groups.head;
    while (node != 0u && (int16_t)i < g_target_group_index) {
        node = EF_MISSION(node)->next;
        ++i;
    }
    if (node == 0u)
        return;
    if (EF_MISSION_FLIGHT(node, g_target_member_index)->targets == 0u)
        return;
    dialog = find_named_or_abort_a46cc(0x001805f0u);           /* "targetwin" */
    activate_widget_a4cb4(EF_U8(dialog + 0x10u));
    refresh_flagged_object_a4b08(dialog);
    dialog = find_named_or_abort_a46cc(0x001805fcu);           /* "targetzoom" */
    activate_widget_a4cb4(EF_U8(dialog + 0x10u));
    refresh_flagged_object_a4b08(dialog);
}

/* 0xa5d8, 292 bytes, accept callback of the numbered campaign target
 * buttons (WIDGET name at +0x3f). The map markers' positions are first
 * restored from the 12-byte save table at 0x197500. The chosen target's
 * group and member become the selection (also mirrored to 0x125835),
 * the network value is refreshed from the group's adjacency list when
 * the frontend network is active, the target views are rebuilt, the
 * marker positions saved again and "missionoverview" redrawn. */
void gpwCampAccepted(ef_addr32 widget)
{
    const ef_campaign_target_choice *choice;
    int32_t i;

    for (i = 0; i < EF_MISSION_FLIGHT_AT(g_current_map_record)->waypoint_count; ++i) {
        EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), i)->x = g_saved_marker_positions[i].x;
        EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), i)->y = g_saved_marker_positions[i].y;
    }
    choice = &g_campaign_target_choices[guest_convert_parser_integer(widget + 0x3fu) - 1];
    g_target_member_index = choice->member;
    g_target_group_index = choice->group;
    g_player_mission_flight = (uint8_t)g_target_member_index;
    g_player_mission_group = choice->group;
    g_player_mission_target = 0u;
    if (g_campaign_step_state != 0u) {
        g_selected_flight =
            (int16_t)EF_U16(g_mission_groups + (uint32_t)((int32_t)g_target_group_index * 17) + 1u +
                            (uint32_t)((int32_t)g_target_member_index * 2));
        show_flight_info_421c0();
    }
    ui_emit_selected_message();
    fill_mission_overview_9820();
    fill_mission_brief_9ea0();
    for (i = 0; i < EF_MISSION_FLIGHT_AT(g_current_map_record)->waypoint_count; ++i) {
        g_saved_marker_positions[i].x = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), i)->x;
        g_saved_marker_positions[i].y = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), i)->y;
    }
    redraw_item_a5ef8(EF_U8(find_named_or_abort_a46cc(0x00180584u) + 0x10u)); /* "missionoverview" */
}

/* Draw the image named by NAME (0 = none) into BUFFER and show it in
 * DIALOG at WIDTH x HEIGHT. */
static void show_weapon_image(ef_addr32 dialog, ef_addr32 name, ef_addr32 buffer,
                              uint16_t width, uint16_t height)
{
    if (name == 0u)
        return;
    draw_iff_to_buffer_c36b4(name, 0u, 0u, width, height, buffer);
    set_widget_params_a5b1c(dialog, buffer, width, height, width);
}

/* 0x69bdc, 305 bytes, redraw callback of the weapon list; WIDGET's name
 * (+0x3f) names the weapon. Title the "currentweapon" dialog with it,
 * select the weapon record (0x699f4), and when one is found draw its
 * small (320x200) and large (640x400) pictures into the "currentweapon"
 * and "bigcurrweapon" dialogs. The weapon's page words are assigned and
 * word 0x1282d8 set to 1. */
void gpwRedrawCurrentWeaponWindow(ef_addr32 widget)
{
    ef_addr32 name = widget + 0x3fu;
    ef_addr32 title = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00186328u), /* "currentweapon" */
                                                0x0018630cu);                         /* "title" */

    ef_addr32 dialog;

    g_current_weapon = (int16_t)find_named_record_699f4(name);
    if (title != 0u)
        show_widget_a7588(title, name);
    dialog = find_named_or_abort_a46cc(0x00186328u);                        /* "currentweapon" */
    if (g_current_weapon != 0)
        show_weapon_image(dialog, g_weapon_records[g_current_weapon].small_image,
                          0x001e74a0u, 0x140u, 0xc8u);
    dialog = find_named_or_abort_a46cc(0x00186338u);                        /* "bigcurrweapon" */
    if (g_current_weapon != 0)
        show_weapon_image(dialog, g_weapon_records[g_current_weapon].large_image,
                          0x001a8ca0u, 0x280u, 0x190u);
    assign_page_words_68e84((uint32_t)(int32_t)g_current_weapon);
    g_weapon_page_flag = 1;
}

/* 0x43020, 386 bytes, close callback of the pilot selection. Unless the
 * frontend network is already active: close "menu", restore the map
 * marker positions saved at 0x197500 (byte index, as in the original),
 * reallocate the active record pool, mark the network active, open
 * "test" and "flightinfo", place the flight window (x + 8, 24 to the
 * left once it is past 23), reset the slots, world state and DOS
 * buffers, refresh the adjacency value and its views, close
 * "timeadjust" and, when the performance display is enabled, lower the
 * performance figure by 10 (to 0 below 10) and show it as "<n>%". */
void gpwClosePilots(void)
{
    char text[0x34];
    uint8_t i;
    uint8_t performance;
    ef_addr32 widget;

    if (g_campaign_step_state != 0u)
        return;
    apply_a4b80_a4db0(0x00184558u);                         /* "menu" */
    for (i = 0; (int16_t)i < EF_MISSION_FLIGHT_AT(g_current_map_record)->waypoint_count; ++i) {
        EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), i)->x = g_saved_marker_positions[i].x;
        EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), i)->y = g_saved_marker_positions[i].y;
    }
    clear_word_41eeda();
    release_pointer_b1a10(0x001379bcu);
    g_combat_results = alloc_campaign_combat_results(ef_guest_address(&g_campaign_mobiles),
        ef_guest_address(&g_combat_result_limit));
    g_campaign_step_state = 1u;
    apply_a4cb4_a4d90(0x00184550u);                         /* "test" */
    apply_a4cb4_a4d90(0x001844a4u);                         /* "flightinfo" */
    g_flight_window_x = (int16_t)(g_campaign_hour + 8);
    g_flight_window_y = g_campaign_minute;
    if (g_flight_window_x > 0x17)
        g_flight_window_x = (int16_t)(g_flight_window_x - 0x18);
    clear_slots_41f24();
    reset_world_state_410d0();
    dos_commit_f44();
    g_selected_flight =
        (int16_t)EF_U16(g_mission_groups + (uint32_t)((int32_t)g_target_group_index * 17) + 1u +
                        (uint32_t)((int32_t)g_target_member_index * 2));
    show_flight_info_421c0();
    apply_a4b80_a4db0(0x0018457cu);                         /* "timeadjust" */
    set_word_41eeda();
    if (g_performance_display == 0u)
        return;
    performance = g_performance_value;
    g_performance_value = (uint8_t)(performance < 10u ? 0u : performance - 10u);
    widget = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00184588u), /* "performance" */
                                       0x00184588u);
    guest_sprintf_a4342(ef_guest_address(text), 0x00184594u, (uint32_t)g_performance_value); /* "%d%%" */
    show_widget_a7588(widget, ef_guest_address(text));
}

/* Layer-toggle checkbox of the "mapmodeswin" dialog: bit 0 of the
 * widget's +0x1d flags. */
static int16_t map_layer_checked(ef_addr32 dialog, ef_addr32 name)
{
    return (int16_t)((EF_U8(find_widget_checked_a78bc(dialog, name) + 0x1du) & 1u) != 0u);
}

/* 0xa6fc, 371 bytes (tracker name gpwFlyMission), callback of the map
 * mode selection; WIDGET's name (+0x3f) is the chosen mode. "geographical",
 * "political" and "strategic" select map mode 0/1/2 and its background
 * picture; any other name keeps the mode. Then the nine layer flags
 * are read back from the "mapmodeswin" checkboxes and the selection
 * message is emitted. */
void gpwFlyMission(ef_addr32 widget)
{
    ef_addr32 name = widget + 0x3fu;
    ef_addr32 dialog;

    if (guest_strcmp(name, 0x00180730u) == 0) {          /* "geographical" */
        show_preview_picture_41314(0x00180740u);            /* "map03.lbm" */
        g_map_mode = 0;
    } else if (guest_strcmp(name, 0x0018074cu) == 0) {   /* "political" */
        show_preview_picture_41314(0x00180758u);            /* "map04.lbm" */
        g_map_mode = 1;
    } else if (guest_strcmp(name, 0x00180764u) == 0) {   /* "strategic" */
        show_preview_picture_41314(0x00180770u);            /* "norjstr.lbm" */
        g_map_mode = 2;
    }
    dialog = find_named_or_abort_a46cc(0x0018077cu);         /* "mapmodeswin" */
    g_map_show_nato = map_layer_checked(dialog, 0x00180788u);
    g_map_show_russian = map_layer_checked(dialog, 0x00180790u);
    g_map_show_neutral = map_layer_checked(dialog, 0x00180798u);
    g_map_show_airdef = map_layer_checked(dialog, 0x001807a0u);
    g_map_show_airsup = map_layer_checked(dialog, 0x001807a8u);
    g_map_show_navy = map_layer_checked(dialog, 0x001807b0u);
    g_map_show_comms = map_layer_checked(dialog, 0x001807b8u);
    g_map_show_supply = map_layer_checked(dialog, 0x001807c0u);
    g_map_show_polit = map_layer_checked(dialog, 0x001807c8u);
    ui_emit_selected_message();
}

/* Step the selected adjacency unit by DELTA, skipping the 0xff
 * sentinel and wrapping around the unit count (16-bit arithmetic). */
static void step_selected_unit(int16_t delta)
{
    int16_t count = g_flight_count;
    int16_t unit = (int16_t)(g_selected_flight + delta);

    if (unit == 0xff)
        unit = (int16_t)(unit + (delta > 0 ? 1 : -1));
    if (delta > 0 && unit >= count)
        unit = (int16_t)(delta == 1 ? 0 : unit - count);
    else if (delta < 0 && unit < 0)
        unit = (int16_t)(delta == -1 ? count - 1 : unit + count);
    g_selected_flight = unit;
}

/* 0x431a4, 597 bytes, button callback of the flight-info window; the
 * widget's one-letter name (+0x3f) picks the action:
 *   a  clear the selection and page, close "flightinfo"
 *   b/c  show page 0x13474a / 0x134d8a
 *   d  set the info mode byte
 *   e  toggle the info toggle byte
 *   f/g/h/i  (network active only) select the next/previous unit or
 *            step by +10/-10, then refresh the views and emit the
 *            selection message. */
void gpwOnOpenTargetWindow(ef_addr32 widget)
{
    ef_addr32 name = widget + 0x3fu;
    int16_t delta;

    if (guest_strcmp(name, 0x0018459cu) == 0) {          /* "a" */
        g_flightinfo_page = 0u;
        g_flightinfo_mode = 0u;
        g_selected_flight = -1;
        find_named_or_abort_a46cc(0x001844a4u);             /* "flightinfo" */
        return;
    }
    if (guest_strcmp(name, 0x001845a0u) == 0) {          /* "b" */
        g_flightinfo_page = ef_guest_address(g_campaign_grid_template);
        return;
    }
    if (guest_strcmp(name, 0x001845a4u) == 0) {          /* "c" */
        g_flightinfo_page = ef_guest_address(g_campaign_territory);
        return;
    }
    if (guest_strcmp(name, 0x001845a8u) == 0) {          /* "d" */
        g_flightinfo_mode = 1u;
        return;
    }
    if (guest_strcmp(name, 0x001845acu) == 0) {          /* "e" */
        g_flightinfo_toggle = (uint8_t)(g_flightinfo_toggle == 0u);
        return;
    }
    if (guest_strcmp(name, 0x001845b0u) == 0)            /* "f" */
        delta = 1;
    else if (guest_strcmp(name, 0x001845b4u) == 0)       /* "g" */
        delta = -1;
    else if (guest_strcmp(name, 0x001845b8u) == 0)       /* "h" */
        delta = 10;
    else if (guest_strcmp(name, 0x001845bcu) == 0)       /* "i" */
        delta = -10;
    else
        return;
    if (g_campaign_step_state == 0u)
        return;
    step_selected_unit(delta);
    show_flight_info_421c0();
    ui_emit_selected_message();
}

/* 0x426a4, 477 bytes, update callback of the campaign map; clears bits
 * 1-2 of WIDGET +0xc4. With groups present: rebuild the view stages
 * (unless byte 0x121e8c is set) and the cell grid, then either draw
 * every group member (in flight-info mode; side 1 in colour 1, others
 * 9) or find the selected one. The selection is the selected unit's
 * group and row slot (a slot past 7 reports "Failed to find expected
 * group!!") or, with no unit, the selected target group and member. A
 * missing group or member ends the update; otherwise that member
 * becomes the current map record and is drawn, except for a target
 * selection while the network is active. In network mode the per-row
 * and per-unit updates (unit 0xff skipped) run before the map nodes are
 * rebuilt. */
void gpwUpdateMap(ef_addr32 widget)
{
    ef_addr32 node;
    ef_addr32 member;
    int16_t group;
    int16_t slot;
    int16_t i;

    EF_U8(widget + 0xc4u) &= 0xf9u;
    if (g_campaign_groups.head != 0u) {
        if (g_runtime_input_byte_c == 0u)
            draw_map_layers(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_targets),
                ef_guest_address(&g_campaign_groups));
        node = g_campaign_groups.head;
        draw_cell_grid_42568();
        if (g_flightinfo_mode != 0u) {
            for (; node != 0u; node = EF_MISSION(node)->next) {
                for (i = 0; i < EF_MISSION(node)->flight_count; ++i)
                    draw_segment_records_418c4(ef_guest_address(EF_MISSION_FLIGHT(node, i)),
                                               EF_MISSION(node)->side == 1u ? 1 : 9);
            }
        } else {
            if (g_selected_flight > -1) {
                ef_flight_group *unit = EF_FLIGHT_GROUP(g_selected_flight);

                group = unit->mission_group;
                slot = flight_number_in_mission_group((uint16_t)g_selected_flight, group);
                /* ORIGINAL: EDX (the slot) is not reloaded after the message call. */
                if (slot > 7)
                    guest_callptr1_x(g_gui_error_hook, 0x001844f0u); /* "Failed to find expected group!!" */
            } else {
                group = g_target_group_index;
                slot = g_target_member_index;
            }
            for (i = 0; node != 0u && i < group; ++i)
                node = EF_MISSION(node)->next;
            if (node == 0u || slot >= EF_MISSION(node)->flight_count)
                return;
            member = ef_guest_address(EF_MISSION_FLIGHT(node, slot));
            g_current_map_record = member;
            if (g_selected_flight > -1 || g_campaign_step_state == 0u)
                draw_segment_records_418c4(member, 9);
        }
    }
    if (g_campaign_groups.head != 0u && g_campaign_step_state != 0u) {
        for (i = 0; i < g_ground_site_count; ++i)
            draw_map_site(i);
        for (i = 0; i < g_flight_count;) {
            draw_map_unit_41998(i);
            ++i;
            if (i == 0xff)
                ++i;
        }
        draw_map_event_markers_42004();
    }
    guest_fn_4c120_x(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_groups));
    draw_map_nodes_4c3bc(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_targets));
}

/* 0xa5bc, 28 bytes. Find a named widget and hand it to 0xc868. */
void run_named_widget_a5bc(void)
{
    guest_fn_c868_w(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00180728u), 0x00180580u));
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0xa870, 237 bytes. Zoom the map widget one 0.2 step around the cursor:
 * in while widget flag 0x10 at +0xa7 is set and the scale is below 4.0, out
 * while flag 0x10 at +0xa8 is set and the scale is above 1.0. The zoom level
 * (scale - 1) / 2 + 1 is published as a word, or as a float in the mission
 * planner. */
void open_hiscores_a870(ef_addr32 map)
{
    int16_t x = g_gui_cursor_x;
    int16_t y = g_gui_cursor_y;
    double level;

    if ((EF_U8(map + 0xa7u) & 0x10u) != 0) {
        if (EF_F64(map + 0x9fu) < 4.0) {
            set_record_scale_a56b0(map, EF_F64(map + 0x9fu) + 0.2);
            set_record_offsets_a5508(map, x, y);
        }
    } else if ((EF_U8(map + 0xa8u) & 0x10u) != 0) {
        if (1.0 < EF_F64(map + 0x9fu)) {
            set_record_scale_a56b0(map, EF_F64(map + 0x9fu) - 0.2);
            set_record_offsets_a5508(map, x, y);
        }
    }

    level = (EF_F64(map + 0x9fu) - 1.0) * 0.5 + 1.0;
    if (g_planner_mode == 0)
        EF_U16(0x0019769eu) = (uint16_t)(int32_t)truncate_9d72c(level);
    else
        *(float *)ef_guest_memory_ptr(0x001a53dfu) = (float)level;
}

/* 0x42a98, 108 bytes. Find the checked widget "root/0x184510", format the
 * map-mode text (position high words, 0) into a stack buffer and show it
 * unless the formatted buffer starts with a non-zero byte at the widget's
 * index (0x3d). */
void gpw_map_mode_selected_42a98(ef_addr32 root)
{
    char buf[0x34];
    ef_addr32 widget = find_widget_checked_a78bc(root, 0x00184510u);

    if (widget != 0u) {
        buf[EF_U16(widget + 0x3du)] = 0;
        guest_sprintf_a4342(ef_guest_address(buf), 0x0018451cu,
                            (int32_t)g_campaign_day + 1,
                            g_campaign_hour,
                            g_campaign_minute, 0);
        if (buf[EF_U16(widget + 0x3du)] == 0) {
            show_widget_a7588(widget, ef_guest_address(buf));
        }
    }
}

/* 0x42f7c, 163 bytes. Point the page widgets at the current selection. */
void bind_page_widgets_42f7c(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(0x00184558u);
    ef_addr32 child;
    uint32_t childName = 0;

    EF_U32(widget + 0x95u) = g_ui_reset_state;
    child = find_widget_checked_a78bc(widget, 0x00184560u);
    EF_U32(child + 0x9au) = g_ui_reset_state;
    redraw_item_a5ef8(EF_U8(widget + 0x10u));
    if (g_campaign_goal_one != 0) {
        widget = find_named_or_abort_a46cc(0x00184540u);
        childName = 0x00184568u;
    } else if (g_campaign_goal_two != 0) {
        widget = find_named_or_abort_a46cc(0x00184548u);
        childName = 0x00184570u;
    }
    if (childName != 0) {
        EF_U32(widget + 0x95u) = g_ui_reset_state;
        child = find_widget_checked_a78bc(widget, childName);
        EF_U32(child + 0x9au) = g_ui_reset_state;
        redraw_item_a5ef8(EF_U8(widget + 0x10u));
    }
}
