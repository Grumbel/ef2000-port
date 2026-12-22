/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* In-flight keyboard handlers installed by initialize_key_bindings_1a580
 * and called through dispatch_pending_key_1a47c. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include <string.h>

#define EF_F64(address) (*(double *)ef_guest_memory_ptr((ef_addr32)(address)))

enum {
    CAMPAIGN_ENDED = 0x132ac2u,
    FLIGHT_FROZEN = 0x1a363au,
    REPLAY_ACTIVE = 0x127d42u,
    REPLAY_CAMERA = 0x127d43u,
    AID_OVERRIDE = 0x126516u,
    SELECTED_OBJECT = 0x1f71c8u, /* index in the high word */
    SCENE_CONTROL_CODE = 0x12db9eu,
    SCENE_TRANSITION_FLAGS = 0x122c53u,
    CAMERA_VIEW_MATRIX = 0x12dbecu,
    VIEW_TARGET_LOCK = 0x1a363bu,
    LEFT_ENGINE = 0x1a363fu,
    RIGHT_ENGINE = 0x1a3638u,
    AFTERBURNER_LO = 0x1a3100u,
    AFTERBURNER_HI = 0x1a3104u,
    PLAYER_AIRBORNE = 0x1a3634u,
    BRAKES = 0x1a362eu,
    CUSTOM_PLAYER_MODE = 0x125839u,
    SUMMARY_SENT = 0x122c5cu,
    SCENE_EVENT_PAN = 0x12
};

/* Most flight keys do nothing once the campaign has ended, while the
 * flight is frozen, during a replay or under an aid reference override. */
static int flight_keys_blocked(void)
{
    return EF_U8(CAMPAIGN_ENDED) != 0u || EF_U8(FLIGHT_FROZEN) != 0u ||
           EF_U8(REPLAY_ACTIVE) != 0u || EF_U16(AID_OVERRIDE) != 0u;
}

static void toggle_byte_when_free(ef_addr32 address);

static int16_t selected_object_index(void)
{
    return (int16_t)((int32_t)EF_U32(SELECTED_OBJECT) >> 16);
}

/* 0x175a0: unbound slot. */
void key_ignore_175a0(void)
{
}

/* 0x175a4: count presses of the debug counter key. */
void key_bump_counter_175a4(void)
{
    EF_U8(0x1a3628u) = (uint8_t)(EF_U8(0x1a3628u) + 1u);
}

/* 0x175ac: cycle the tactical highlight mode 0..11 while the map
 * overlay is up; otherwise reset it. */
void key_cycle_highlight_175ac(void)
{
    uint8_t mode = g_tactical_highlight_unresolved;

    if ((uint16_t)g_tactical_full_picture != 0u && (uint8_t)(mode + 1u) <= 11u)
        mode = (uint8_t)(mode + 1u);
    else
        mode = 0u;
    g_tactical_highlight_unresolved = mode;
}

/* 0x175d4: request a runtime slot refresh. */
void key_refresh_slots_175d4(void)
{
    if (!flight_keys_blocked())
        g_runtime_slot_generation = 1u;
}

static void pan_scene_view(uint16_t angle)
{
    if (flight_keys_blocked() || EF_U8(REPLAY_CAMERA) != 0u)
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    if (EF_U8(SCENE_CONTROL_CODE) == SCENE_EVENT_PAN)
        update_scene_angle_first(CAMERA_VIEW_MATRIX, angle);
    else
        record_scene_event(SCENE_EVENT_PAN);
}

/* 0x17604: pan the external view one step left. */
void key_pan_view_left_17604(void)
{
    pan_scene_view(0xe000u);
}

/* 0x17668: pan the external view one step right. */
void key_pan_view_right_17668(void)
{
    pan_scene_view(0x2000u);
}

/* 0x176cc: toggle the selected unit's marker while it is not destroyed. */
void key_toggle_unit_marker_176cc(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());

    if (object == 0u || flight_keys_blocked())
        return;
    if (EF_U8(object + 0x195u) < 100u)
        EF_U8(0x1a362cu) = (uint8_t)(1u - EF_U8(0x1a362cu));
}

/* 0x17724: switch the cockpit to mode 6. */
void key_cockpit_mode6_17724(void)
{
    if (!flight_keys_blocked())
        g_cockpit_mode = 6u;
}

/* 0x17c68, 90 bytes. The first digit opens the menu. Subsequent
 * digits select a row in the filtered list shown on the HUD. */
void handle_radio_digit(void)
{
    if (flight_keys_blocked() || g_watched_unit == 0xff)
        return;
    if (g_radio_menu_open)
        select_radio_command();
    else
        open_radio_menu();
}

static void radio_digit(uint8_t digit)
{
    if (flight_keys_blocked() || g_watched_unit == 0xff)
        return;
    g_radio_menu_cursor = digit;
    handle_radio_digit();
}

/* 0x1795c..0x17c18: keys 1..0 select rows 0..9. */
void key_digit0_1795c(void) { radio_digit(0u); }
void key_digit1_179a0(void) { radio_digit(1u); }
void key_digit2_179e0(void) { radio_digit(2u); }
void key_digit3_17a20(void) { radio_digit(3u); }
void key_digit4_17a74(void) { radio_digit(4u); }
void key_digit5_17ac8(void) { radio_digit(5u); }
void key_digit6_17b1c(void) { radio_digit(6u); }
void key_digit7_17b70(void) { radio_digit(7u); }
void key_digit8_17bc4(void) { radio_digit(8u); }
void key_digit9_17c18(void) { radio_digit(9u); }

/* Start an engine that is off; shut down one that runs, cancelling the
 * afterburner when the other engine is already off. */
static void toggle_engine(ef_addr32 engine, ef_addr32 other)
{
    if (flight_keys_blocked() || EF_U8(VIEW_TARGET_LOCK) != 0u)
        return;
    if (EF_U8(engine) == 0u) {
        claim_ui_slot_801e4(0x22, 1u, 1u);
        EF_U8(engine) = 1u;
        return;
    }
    if (((EF_U32(AFTERBURNER_HI) & 0x7fffffffu) != 0u || EF_U32(AFTERBURNER_LO) != 0u) &&
        EF_U8(other) == 0u) {
        EF_U32(AFTERBURNER_LO) = 0u;
        EF_U32(AFTERBURNER_HI) = 0u;
    }
    EF_U8(engine) = 0u;
}

/* 0x17cc4: toggle the left engine. */
void key_toggle_left_engine_17cc4(void)
{
    toggle_engine(LEFT_ENGINE, RIGHT_ENGINE);
}

/* 0x17d68: toggle the right engine. */
void key_toggle_right_engine_17d68(void)
{
    toggle_engine(RIGHT_ENGINE, LEFT_ENGINE);
}

/* 0x17e0c: toggle the wheel brakes while airborne. */
void key_toggle_brakes_17e0c(void)
{
    if (!flight_keys_blocked() && EF_U8(PLAYER_AIRBORNE) != 0u)
        EF_U8(BRAKES) = (uint8_t)(1u - EF_U8(BRAKES));
}

/* Tell the other players we left the flight (custom mode 1) while a
 * full-screen page runs. */
static void announce_summary(uint8_t away)
{
    if (EF_U8(CUSTOM_PLAYER_MODE) != 1u)
        return;
    EF_U8(SUMMARY_SENT) = away;
    send_owner_summary_56a4c();
    flush_pending_bytes_a3f30();
}

/* 0x17e4c: show the tactical map page. */
void key_tactical_map_17e4c(void)
{
    ui_initialize_releases();
    announce_summary(1u);
    run_options_page_66e30();
    (void)step_view_transition_913dc(0xffu, 3u);
    announce_summary(0u);
    if (EF_U8(SUMMARY_SENT) == 0u)
        ui_finalize_releases();
}

/* 0x17eb4: show the map page. */
void key_map_page_17eb4(void)
{
    ui_initialize_releases();
    announce_summary(1u);
    run_world_map_page();
    (void)step_view_transition_913dc(0xffu, 3u);
    announce_summary(0u);
    ui_finalize_releases();
}

enum {
    WEAPON_PANEL_MODE = 0x128168u,
    OWNER_TYPE_FIELD = 0x1d4u, /* type in the top byte */
    OWNER_TYPE_GUN = 0x13,
    OWNER_TYPE_AAM = 0x14
};

static int32_t owner_type(void)
{
    return (int32_t)EF_U32(g_preview_fallback_owner + OWNER_TYPE_FIELD) >> 24;
}

static void clear_aam_lock(void)
{
    if (owner_type() == OWNER_TYPE_AAM)
        EF_U8(g_preview_fallback_owner + 0x1d7u) = 0u;
}

static void select_next_weapon(uint32_t kind)
{
    set_secondary_object_byte((uint8_t)next_weapon_slot_85d00(kind));
}

/* 0x17f38: step to the next air-to-air weapon and show the weapon page. */
void key_next_aam_17f38(void)
{
    int32_t type;

    if (lookup_filtered_indexed_object(selected_object_index()) == 0u || flight_keys_blocked())
        return;
    reset_menu_7eec4();
    clear_aam_lock();
    select_next_weapon(1u);
    EF_U8(WEAPON_PANEL_MODE) = 0u;
    if (((int32_t)EF_U32(0x1a5a82u) >> 16) == 1 && owner_type() == OWNER_TYPE_GUN)
        select_next_weapon(1u);
    type = owner_type();
    if (type == OWNER_TYPE_AAM) {
        g_key_bindings_ready = 0u;
        return;
    }
    if (type == OWNER_TYPE_GUN)
        (void)reset_ui_panel_selection();
    g_key_bindings_ready = 1u;
    g_cockpit_mode = 3u;
    EF_U8(WEAPON_PANEL_MODE) = 0u;
}

/* 0x18030: step through the air-to-air weapons until the gun is chosen. */
void key_select_gun_18030(void)
{
    if (lookup_filtered_indexed_object(selected_object_index()) == 0u || flight_keys_blocked())
        return;
    clear_aam_lock();
    while (owner_type() != OWNER_TYPE_GUN)
        select_next_weapon(1u);
    EF_U8(WEAPON_PANEL_MODE) = 0u;
    g_cockpit_mode = 3u;
    g_key_bindings_ready = 1u;
}

/* 0x180e8: switch the cockpit to mode 2. */
void key_cockpit_mode2_180e8(void)
{
    if (!flight_keys_blocked())
        g_cockpit_mode = 2u;
}

/* 0x181b4: step to the next air-to-ground weapon. */
void key_next_agm_181b4(void)
{
    int32_t type;

    if (flight_keys_blocked())
        return;
    g_preview_fallback_owner = lookup_filtered_indexed_object(selected_object_index());
    if (g_preview_fallback_owner == 0u)
        return;
    clear_aam_lock();
    select_next_weapon(2u);
    type = owner_type();
    if (type == OWNER_TYPE_AAM || type == OWNER_TYPE_GUN)
        EF_U8(WEAPON_PANEL_MODE) = 0u;
    g_cockpit_mode = 4u;
    g_key_bindings_ready = 1u;
}

static int throttle_keys_blocked(void)
{
    return flight_keys_blocked() || EF_U8(REPLAY_CAMERA) != 0u || EF_U8(VIEW_TARGET_LOCK) != 0u;
}

static int afterburner_off(void)
{
    return (EF_U32(AFTERBURNER_HI) & 0x7fffffffu) == 0u && EF_U32(AFTERBURNER_LO) == 0u;
}

static void set_afterburner(uint32_t high)
{
    EF_U32(AFTERBURNER_LO) = 0u;
    EF_U32(AFTERBURNER_HI) = high;
}

/* 0x18258: light the afterburner when an engine runs and the warning
 * level is positive. */
void key_afterburner_on_18258(void)
{
    if (throttle_keys_blocked() || !afterburner_off())
        return;
    if (0.0 >= g_warning_value)
        return;
    if (EF_U8(LEFT_ENGINE) != 0u || EF_U8(RIGHT_ENGINE) != 0u)
        set_afterburner(0x3ff00000u);
}

/* 0x182f0: cut the afterburner. */
void key_afterburner_off_182f0(void)
{
    if (!throttle_keys_blocked() && !afterburner_off())
        set_afterburner(0u);
}

/* 0x18358: toggle the afterburner between 0 and 1. */
void key_afterburner_toggle_18358(void)
{
    if (!throttle_keys_blocked())
        g_player_afterburner = 1.0 - g_player_afterburner;
}

/* 0x183a0: pressing Shift+Esc twice ejects (unless the unit forbids it). */
void key_eject_183a0(void)
{
    ef_addr32 object;

    if (EF_U8(CAMPAIGN_ENDED) != 0u || g_world_grid_mode != 0u || EF_U16(AID_OVERRIDE) != 0u)
        return;
    object = lookup_filtered_indexed_object(selected_object_index());
    if (object == 0u || (EF_U8(object + 0x24u) & 4u) != 0u)
        return;
    EF_U8(0x1264e0u) = (uint8_t)(EF_U8(0x1264e0u) + 1u);
    if (EF_U8(0x1264e0u) == 2u) {
        EF_U8(CAMPAIGN_ENDED) = 1u;
        eject_watched_pilot();
    }
}

/* 0x183fc: deploy the drag chute after touchdown at 20..150 knots. */
void key_drag_chute_183fc(void)
{
    int32_t speed;

    if (flight_keys_blocked() || EF_U8(0x1a362du) == 0u || EF_U8(0x1a363du) != 0u ||
        EF_U8(0x1a3631u) != 0u)
        return;
    speed = (int32_t)EF_U32(0x1a5be4u);
    if (speed < 20 || speed > 150 || !afterburner_off())
        return;
    EF_U8(0x1a3631u) = 1u;
}

/* 0x18480: toggle the autopilot hold when the system is fitted. */
void key_toggle_hold_18480(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());

    if (object == 0u || flight_keys_blocked())
        return;
    if (EF_U8(object + 0x195u) >= 100u || EF_U8(0x1a3629u) == 0u)
        return;
    if (EF_U8(VIEW_TARGET_LOCK) != 0u && g_cockpit_view_target_mode != 4u)
        return;
    EF_U8(0x1a3632u) = (uint8_t)(1u - EF_U8(0x1a3632u));
    claim_ui_slot_801e4(0x2d, 1u, 0u);
}

enum {
    STORE_SLOTS = 20,
    STORE_RECORD = 0x198u,      /* 3-byte records: kind at +3 of the dword */
    STORE_KIND = 0x19bu,
    STORE_COUNT = 0x19cu,
    STORES_RELEASING = 0x12d7a8u,
    CATEGORY_AIR_TO_AIR = 1,
    CATEGORY_GROUND_STORE = 2,
    CATEGORY_GUIDED = 3,
    CATEGORY_WINGMAN_STORE = 4,
    STORE_KIND_GUN = 1,
    STORE_KIND_PYLON = 0x22,
    STORE_KIND_TANK = 9
};

static int8_t store_kind(ef_addr32 object, int slot)
{
    return (int8_t)EF_U8(object + (ef_addr32)(slot * 3) + STORE_KIND);
}

static uint8_t store_category(int8_t kind)
{
    return g_grid_category_types[kind].allowed_kind;
}

/* A store slot that can be released: fitted, of CATEGORY, still loaded,
 * and neither the gun nor an empty pylon. */
static int releasable_store(ef_addr32 object, int slot, uint8_t category)
{
    int8_t kind = store_kind(object, slot);

    return kind != -1 && store_category(kind) == category &&
           EF_U16(object + (ef_addr32)(slot * 3) + STORE_COUNT) != 0u &&
           kind != STORE_KIND_GUN && kind != STORE_KIND_PYLON;
}

/* The cockpit page for the selected weapon: 3 for air-to-air, else 4. */
static uint8_t weapon_page_for_owner(ef_addr32 owner)
{
    int32_t slot = (int32_t)EF_U32(owner + OWNER_TYPE_FIELD) >> 24;
    int8_t kind = (int8_t)((int32_t)EF_U32(owner + (ef_addr32)(slot * 3) + STORE_RECORD) >> 24);

    return (uint8_t)((store_category(kind) != CATEGORY_AIR_TO_AIR) + 3);
}

/* 0x18920: clamp the selected unit's speed warning to the type limit
 * after stores changed. */
static void clamp_speed_warning_18920(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());
    double limit;

    if (object == 0u)
        return;
    limit = object_type_limit(object);
    if (EF_F64(object + 0x177u) > limit) {
        EF_F64(object + 0x177u) = limit;
        EF_U32(0x1a30a0u) = EF_U32(object + 0x177u);
        EF_U32(0x1a30a4u) = EF_U32(object + 0x17bu);
    }
}

/* 0x1857c: toggle the map grid overlay. */
void key_toggle_map_grid_1857c(void)
{
    EF_U8(0x12854au) = (uint8_t)(1u - EF_U8(0x12854au));
}

/* 0x1858c: decline the latest radio message. */
void key_decline_message_1858c(void)
{
    if (EF_U8(0x126655u) != 0u)
        decline_radio_message();
}

/* 0x1859c: accept the latest radio message. */
void key_accept_message_1859c(void)
{
    if (EF_U8(0x126655u) != 0u)
        accept_radio_message();
}

/* 0x185ac: toggle the map labels. */
void key_toggle_map_labels_185ac(void)
{
    EF_U8(0x128151u) = (uint8_t)(1u - EF_U8(0x128151u));
}

/* 0x185bc: cycle the tactical marker through its three codes. */
void key_cycle_marker_185bc(void)
{
    int16_t index = (int16_t)(EF_S16(0x128140u) + 1);

    if (index >= 3)
        index = 0;
    g_tactical_marker_code = EF_U8(0x128142u + (ef_addr32)(index * 2));
    EF_S16(0x128140u) = index;
}

/* 0x185e8: below 5120 feet, drop every loaded ground store; drop tanks
 * also report the release. */
void key_release_ground_stores_185e8(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());
    int slot;

    if (object == 0u || (int32_t)EF_U32(object + 4u) > -0x1400)
        return;
    EF_U16(STORES_RELEASING) = 1u;
    for (slot = 0; slot < STORE_SLOTS; ++slot) {
        int8_t kind = store_kind(object, slot);

        if (!releasable_store(object, slot, CATEGORY_GROUND_STORE))
            continue;
        set_secondary_object_byte((uint8_t)slot);
        update_player_weapon_86110();
        if (kind != STORE_KIND_TANK)
            continue;
        update_station_part_8f22c(selected_object_index(), (uint8_t)slot);
        if (g_world_grid_mode != 0u)
            send_object_state_packet(selected_object_index(), (uint8_t)slot);
        EF_U16(object + (ef_addr32)(slot * 3) + STORE_COUNT) = 0u;
    }
    EF_U16(STORES_RELEASING) = 0u;
    EF_U8(object + 0x1d7u) = first_nonignored_activity_slot(selected_object_index());
    g_cockpit_mode = weapon_page_for_owner(object);
    clamp_speed_warning_18920();
}

/* 0x1872c: release the wingman stores of every unit in the selected
 * unit's grid cell; the player's own stores fire normally. */
void key_release_cell_stores_1872c(void)
{
    ef_addr32 owner = lookup_filtered_indexed_object(selected_object_index());
    int8_t selected_slot;
    int slot, member;

    g_preview_fallback_owner = owner;
    if (owner == 0u)
        return;
    EF_U16(STORES_RELEASING) = 1u;
    selected_slot = (int8_t)EF_U8(owner + 0x1d7u);
    for (slot = 0; slot < STORE_SLOTS; ++slot) {
        for (member = 0; member < 7; ++member) {
            ef_addr32 cell = g_world_grid_base +
                (ef_addr32)((int32_t)EF_S16(g_preview_fallback_owner + 0x28u) * 0xca);
            int16_t unit = EF_S16(cell + (ef_addr32)(member * 2) + 0x50u);
            ef_addr32 object;

            if (unit == 0xff)
                continue;
            if (unit != g_watched_unit && object_uses_secondary_grid(unit) != 0u)
                continue;
            object = lookup_filtered_indexed_object(unit);
            if (object == 0u || !releasable_store(object, slot, CATEGORY_WINGMAN_STORE))
                continue;
            if (unit == g_watched_unit) {
                set_secondary_object_byte((uint8_t)slot);
                update_player_weapon_86110();
                continue;
            }
            update_station_part_8f22c(unit, (uint8_t)slot);
            if (g_world_grid_mode != 0u)
                send_object_state_packet(unit, (uint8_t)slot);
            EF_U16(object + (ef_addr32)(slot * 3) + STORE_COUNT) = 0u;
        }
    }
    EF_U16(STORES_RELEASING) = 0u;
    clamp_speed_warning_18920();
    set_secondary_object_byte((uint8_t)selected_slot);
    if (owner_type() == OWNER_TYPE_AAM) {
        g_key_bindings_ready = 0u;
        return;
    }
    g_cockpit_mode = weapon_page_for_owner(g_preview_fallback_owner);
    g_key_bindings_ready = 1u;
}

/* 0x57110: send the aid slow-clock state to the other players. */
void send_aid_clock_packet_57110(void)
{
    uint8_t packet[2];

    packet[0] = 0x38u;
    packet[1] = g_aid_slow_clock;
    append_packet_a3f74(ef_guest_address(packet), 2u);
}

/* 0x1897c: toggle the slow clock; a linked session without the map
 * overlay forces it off. */
void key_toggle_slow_clock_1897c(void)
{
    if (g_world_grid_mode != 0u && flight_keys_blocked())
        return;
    if ((uint16_t)g_tactical_full_picture == 0u && g_linked_session != 0u) {
        g_aid_slow_clock = 0u;
        return;
    }
    g_aid_slow_clock = (uint8_t)(1u - g_aid_slow_clock);
    if (g_world_grid_mode != 0u)
        send_aid_clock_packet_57110();
}

/* 0x189ec: save a screenshot under the first unused numbered name. */
void key_screenshot_189ec(void)
{
    char name[32];
    int32_t handle;

    for (;;) {
        guest_sprintf_a4342(ef_guest_address(name), 0x181824u, (int32_t)EF_S16(0x122c58u));
        handle = open_slot_a7900(ef_guest_address(name));
        if (handle == -1)
            break;
        close_handle_a7990((uint32_t)handle);
        EF_U16(0x122c58u) = (uint16_t)(EF_U16(0x122c58u) + 1u);
    }
    write_log_d1c54(ef_guest_address(name), 0x1f74e0u, 1);
}

enum {
    AID_GROUP_MODE = 0x196fe8u,
    TARGET_SELECTED = 0x1a823cu,   /* index in the high word: 0x1a823e */
    TARGET_INDEX = 0x1a823eu,
    TARGET_LOCKED = 0x1a8238u,
    TARGET_CHANGED = 0x1a8246u,
    SCENE_CAMERA_BOUNDS = 0x12dc10u,
    SCENE_CAMERA_ACTIVE = 0x2144a2u,
    COCKPIT_TEXT_PAGE = 0x123795u,
    SCENE_EVENT_ZOOM = 0x33,
    SCENE_EVENT_FLYBY = 0x34
};

/* 0x18b48: next aid group member, or arm the group interval timer. */
void key_aid_next_member_18b48(void)
{
    if (EF_U8(AID_GROUP_MODE) == 1u) {
        g_aid_group_interval = 0u;
        g_aid_group_timer_hold = 1u;
        EF_U8(0x196ff2u) = 2u;
        EF_U8(0x196fe9u) = 5u;
        return;
    }
    select_next_reference_record();
    update_position_bin();
    scan_nodes_near_unit_18a68();
    step_list_92ffc();
}

/* 0x18b90: previous aid group member, or arm the timer in mode 1. */
void key_aid_previous_member_18b90(void)
{
    if (EF_U8(AID_GROUP_MODE) == 1u) {
        EF_U8(0x196ff2u) = 1u;
        g_aid_group_interval = 0u;
        g_aid_group_timer_hold = 1u;
        EF_U8(0x196fe9u) = 5u;
        return;
    }
    view_previous_unit();
}

static int32_t object_distance_metric(ef_addr32 object)
{
    int32_t position[3];

    position[0] = (int32_t)EF_U32(object) >> 8;
    position[1] = (int32_t)EF_U32(object + 4u) >> 8;
    position[2] = (int32_t)EF_U32(object + 8u) >> 8;
    return position_delta_metric(ef_guest_address(position));
}

/* 0x18bc4: lock the nearest target: walk the whole target cycle once and
 * keep the closest visible one. */
void key_nearest_target_18bc4(void)
{
    uint16_t original, best_index = 0xffffu, first;
    int32_t best = 0;
    ef_addr32 object;

    if (flight_keys_blocked())
        return;
    original = EF_U16(TARGET_INDEX);
    EF_U8(TARGET_CHANGED) = 0u;
    select_next_target_65a88();
    if (EF_S16(TARGET_INDEX) != -1 &&
        (object = lookup_filtered_indexed_object(EF_S16(TARGET_INDEX))) != 0u) {
        best = object_distance_metric(object);
        best_index = EF_U16(TARGET_INDEX);
        first = best_index;
        do {
            select_next_target_65a88();
            if (EF_S16(TARGET_INDEX) == -1) {
                EF_U16(TARGET_INDEX) = original;
                EF_U8(TARGET_CHANGED) = 1u;
                return;
            }
            object = lookup_filtered_indexed_object(EF_S16(TARGET_INDEX));
            if (object != 0u && (EF_U8(object + 0x24u) & 2u) == 0u) {
                int32_t metric = object_distance_metric(object);

                if (metric < best) {
                    best_index = EF_U16(TARGET_INDEX);
                    best = metric;
                }
            }
        } while (first != EF_U16(TARGET_INDEX));
    }
    if ((int16_t)best_index == -1)
        best_index = original;
    EF_U16(TARGET_INDEX) = best_index;
    EF_U16(TARGET_LOCKED) = best_index;
    EF_U8(TARGET_CHANGED) = 1u;
}

/* 0x18d08: step to the next target. */
void key_next_target_18d08(void)
{
    if (flight_keys_blocked())
        return;
    EF_U8(TARGET_CHANGED) = 1u;
    refresh_for_mode_65a50();
    EF_U8(TARGET_CHANGED) = 1u;
}

/* 0x18d44: refresh the target list without marking a change first. */
void key_refresh_targets_18d44(void)
{
    if (flight_keys_blocked())
        return;
    EF_U8(TARGET_CHANGED) = 0u;
    refresh_for_mode_65a50();
    EF_U8(TARGET_CHANGED) = 1u;
}

/* 0x18d80: debug: run one attack tick for the selected unit. */
void key_attack_tick_18d80(void)
{
    if (!flight_keys_blocked())
        unit_attack_tick_29b14(selected_object_index());
}

/* 0x18db4: debug: run one damage tick for the selected unit. */
void key_damage_tick_18db4(void)
{
    if (!flight_keys_blocked())
        unit_damage_tick_29dd0((uint32_t)(int32_t)selected_object_index());
}

/* 0x18de8: toggle the full-screen tactical display. */
void key_toggle_tactical_display_18de8(void)
{
    g_tactical_display_mode = (uint8_t)(1u - g_tactical_display_mode);
    switch_display_mode_d1e50(g_tactical_display_mode != 0u ? 2u : 1u);
    (void)step_view_transition_913dc(0xffu, 3u);
}

/* 0x18e1c: start the mission timer. */
void key_start_timer_18e1c(void)
{
    if (!flight_keys_blocked())
        set_timer_77c28();
}

/* 0x18e48: toggle the autothrottle: save throttle, afterburner and the
 * view target state, or restore them. */
void key_toggle_autothrottle_18e48(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());

    if (object == 0u || EF_U8(object + 0x18du) != 0u || flight_keys_blocked())
        return;
    if (g_cockpit_view_target_mode == 4u) {
        EF_U8(VIEW_TARGET_LOCK) = EF_U8(0x19844eu);
        g_cockpit_view_target_mode = EF_U8(0x19844au);
        g_player_throttle = EF_F64(0x198400u);
        g_player_afterburner = (double)EF_U8(0x198465u);
        return;
    }
    if (g_realism_option_7 == 0u)
        return;
    EF_F64(0x198400u) = g_player_throttle;
    EF_U16(0x19844eu) = EF_U8(VIEW_TARGET_LOCK);
    EF_U16(0x19844au) = g_cockpit_view_target_mode;
    g_cockpit_view_target_mode = 4u;
    EF_U8(VIEW_TARGET_LOCK) = 1u;
    EF_U8(0x198465u) = (uint8_t)(int32_t)truncate_9d72c(g_player_afterburner);
}

static void toggle_page_when_free(int16_t slot, int16_t page)
{
    if (!flight_keys_blocked())
        toggle_page_button(slot, page);
}

/* 0x18f48: toggle page button 12 unless the autothrottle is on. */
void key_page12_18f48(void)
{
    if (g_cockpit_view_target_mode != 4u)
        toggle_page_when_free(0xc, 2);
}

/* 0x18f8c, 0x18fc4, 0x19574, 0x195ac: page buttons. */
void key_page13_18f8c(void) { toggle_page_when_free(0xd, 2); }
void key_page4_18fc4(void) { toggle_page_when_free(4, 2); }
void key_page1_19574(void) { toggle_page_when_free(1, 2); }
void key_page1_off_195ac(void) { toggle_page_when_free(1, 0); }

/* 0x18ffc: move the autopilot to the next waypoint. */
void key_next_waypoint_18ffc(void)
{
    if (!flight_keys_blocked())
        refresh_player_row_target();
}

/* 0x19028: return the autopilot to the previous waypoint. */
void key_previous_waypoint_19028(void)
{
    if (!flight_keys_blocked())
        step_player_row_back();
}

/* 0x19054: toggle the scene overlay flag. */
void key_toggle_scene_overlay_19054(void)
{
    if (!flight_keys_blocked())
        EF_U8(0x12dc83u) = (uint8_t)(1u - EF_U8(0x12dc83u));
}

/* Switch the external camera to the free view if it is not there yet. */
static void enter_free_camera(void)
{
    if (EF_U8(SCENE_CONTROL_CODE) == SCENE_EVENT_PAN)
        return;
    record_scene_event(SCENE_EVENT_PAN);
    init_bounds_d0b68(SCENE_CAMERA_BOUNDS);
    EF_U16(SCENE_CAMERA_ACTIVE) = 1u;
}

static void reset_scroll_text_in_camera(void)
{
    uint8_t code = EF_U8(SCENE_CONTROL_CODE);

    if ((code == 0xc || code == SCENE_EVENT_PAN) && EF_U8(COCKPIT_TEXT_PAGE) == 3u)
        reset_cockpit_scroll_text();
}

/* Look in one camera direction; pressing the same direction again
 * returns to the default view. */
static void camera_direction(uint8_t bit, int reset_text_first)
{
    if (flight_keys_blocked())
        return;
    if (reset_text_first)
        reset_scroll_text_in_camera();
    if ((EF_U8(SCENE_TRANSITION_FLAGS) & bit) != 0u) {
        EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
        return;
    }
    if (!reset_text_first)
        reset_scroll_text_in_camera();
    enter_free_camera();
    EF_U8(SCENE_TRANSITION_FLAGS) = bit;
}

/* 0x1908c..0x193ac: keypad camera directions. */
void key_camera_dir1_1908c(void) { camera_direction(0x01u, 0); }
void key_camera_dir2_1912c(void) { camera_direction(0x02u, 0); }
void key_camera_dir4_191cc(void) { camera_direction(0x04u, 0); }
void key_camera_dir8_1926c(void) { camera_direction(0x08u, 1); }
void key_camera_dir10_1930c(void) { camera_direction(0x10u, 0); }
void key_camera_dir20_193ac(void) { camera_direction(0x20u, 0); }

/* 0x1944c: cycle the detail level 0 -> 1 -> 2 (-> high-detail handlers
 * when available) -> 0. */
void key_cycle_detail_1944c(void)
{
    uint8_t flags = (uint8_t)(g_campaign_render_flags & 0xbbu);
    uint8_t level = g_mission_difficulty;

    g_campaign_render_flags = flags;
    if (level == 0u) {
        g_mission_difficulty = 1u;
        g_campaign_render_flags = (uint8_t)(flags | 0x40u);
    } else if (level == 1u) {
        g_mission_difficulty = 2u;
    } else if (level == 2u && g_texture_atlas_bias == 0u && EF_U8(0x137204u) != 0u) {
        install_handlers_d1f10();
        g_texture_atlas_bias = 1u;
        return;
    } else {
        g_mission_difficulty = 0u;
        g_campaign_render_flags = (uint8_t)(g_campaign_render_flags | 0x44u);
    }
    install_handlers_d1f10();
    g_texture_atlas_bias = 0u;
}

/* 0x194f0: centre the free camera, or leave a camera direction. */
void key_camera_centre_194f0(void)
{
    if (flight_keys_blocked())
        return;
    enter_free_camera();
    if (EF_U8(SCENE_TRANSITION_FLAGS) != 0u) {
        EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
        return;
    }
    init_bounds_d0b68(SCENE_CAMERA_BOUNDS);
    EF_U16(SCENE_CAMERA_ACTIVE) = 1u;
}

/* Show a cockpit page in the free camera with the transition slot set. */
static void camera_page(int16_t slot_flag, int16_t page)
{
    enter_free_camera();
    if ((int8_t)EF_U8(SCENE_TRANSITION_FLAGS) != 2) {
        EF_U8(SCENE_TRANSITION_FLAGS) = 2u;
        set_runtime_slot_flag(slot_flag, 0u);
    }
    toggle_page_button(page, 1);
}

static uint8_t selected_store_category(ef_addr32 object)
{
    int32_t slot = (int32_t)EF_U32(object + OWNER_TYPE_FIELD) >> 24;

    return store_category((int8_t)((int32_t)EF_U32(object + (ef_addr32)(slot * 3) + STORE_RECORD) >> 24));
}

/* 0x195e0: weapon camera: follow a guided store when one is selected. */
void key_weapon_camera_195e0(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());

    if (flight_keys_blocked() || object == 0u)
        return;
    if (unit_has_slot_84a80(selected_object_index()) != 1u)
        return;
    if (selected_store_category(object) != CATEGORY_GUIDED)
        EF_U8(object + 0x1d7u) = (uint8_t)next_station_of_category(3);
    if (selected_store_category(object) != CATEGORY_GUIDED)
        return;
    camera_page(0x1c, 0xa);
}

/* 0x19734: target camera page. */
void key_target_camera_19734(void)
{
    if (!flight_keys_blocked())
        camera_page(0x1e, 0xc);
}

/* 0x197bc: wingman camera page. */
void key_wingman_camera_197bc(void)
{
    if (!flight_keys_blocked())
        camera_page(0x18, 6);
}

/* 0x19844: toggle the external view label. */
void key_toggle_view_label_19844(void) { toggle_byte_when_free(0x21454bu); }

/* 0x1987c: pause; in a linked session only an idle player can pause. */
void key_pause_1987c(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());

    if (EF_U8(0x1f9012u) == 0u) {
        EF_U8(SUMMARY_SENT) = (uint8_t)(1u - EF_U8(SUMMARY_SENT));
        if (g_world_grid_mode != 0u) {
            if (object == 0u ||
                (EF_U8(object + 0x24u) & 4u) != 0u || (EF_U8(object + 0x24u) & 8u) != 0u ||
                EF_U16(object + 0x22u) != 0u)
                EF_U8(SUMMARY_SENT) = 0u;
        }
    }
    if (EF_U8(SUMMARY_SENT) != 0u)
        ui_initialize_releases();
    else
        ui_finalize_releases();
}

/* 0x198f4: skip time to the next waypoint when it is safe. */
void key_skip_time_198f4(void)
{
    if (flight_keys_blocked() || g_message_filter != 0u || selected_object_index() == 0xff ||
        EF_U8(0x1f9012u) != 0u || EF_U8(0x19bc02u) != 0u)
        return;
    if (g_linked_session != 0u) {
        configure_navigation_record(0x12f3d3u);
        return;
    }
    if (EF_U8(0x122c5du) != 0u)
        return;
    if (g_world_grid_marker != 0u && g_world_grid_mode != 0u) {
        send_time_skip_request();
        return;
    }
    if ((double)(int32_t)EF_U32(0x12b06cu) * EF_F64(0x181840u) >= g_warning_value) {
        configure_navigation_record(0x12f3ecu);
        return;
    }
    if (skip_time_7e8c0((int32_t)EF_U32(0x12b06cu)) == 0u && g_world_grid_mode != 0u)
        announce_ready_57030();
}

/* 0x199e0: zoom the external camera. */
void key_camera_zoom_199e0(void)
{
    if (!flight_keys_blocked())
        record_scene_event(SCENE_EVENT_ZOOM);
}

/* 0x19a10: fly-by camera. */
void key_flyby_camera_19a10(void)
{
    if (flight_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    g_scene_update_latch = 0x14;
    g_scene_transition_ticks = 0x14;
    g_scene_event_armed = 1;
    record_scene_event(SCENE_EVENT_FLYBY);
}

static void toggle_byte_when_free(ef_addr32 address)
{
    if (!flight_keys_blocked())
        EF_U8(address) = (uint8_t)(1u - EF_U8(address));
}

/* 0x19bb8, 0x1a168, 0x1a1a0: plain toggles. */
void key_toggle_197257_19bb8(void) { toggle_byte_when_free(0x197257u); }
void key_toggle_197256_1a168(void) { toggle_byte_when_free(0x197256u); }
void key_toggle_1a6d1d_1a1a0(void) { toggle_byte_when_free(0x1a6d1du); }

/* Open the map message prompt for a channel. */
static void open_map_message(ef_addr32 text, uint32_t channel)
{
    open_tactical_text_entry(0x1a65e6u, text, 0x56dc8u, 0xau, 0x3cu, channel);
}

/* 0x19bf0: map message to everyone. */
void key_map_message_all_19bf0(void)
{
    if (g_world_grid_mode != 0u && g_world_grid_marker < 8u)
        open_map_message(0x122c60u, 0u);
}

/* 0x19c2c: map message to the team in a linked team game. */
void key_map_message_team_19c2c(void)
{
    if (g_world_grid_mode != 0u && g_linked_session != 0u && g_kots_lock != 1u &&
        g_world_grid_marker < 8u)
        open_map_message(0x122c64u, 1u);
}

/* 0x19c7c: toggle the map overlay word. */
void key_toggle_map_overlay_19c7c(void)
{
    if (!flight_keys_blocked())
        EF_U16(0x1a6636u) = EF_U16(0x1a6636u) == 0u;
}

static void toggle_page_off(int16_t page)
{
    if (!flight_keys_blocked())
        toggle_page_button(page, 0);
}

/* 0x19cb4: page 10 when the cockpit layout is 1 or 2, else page 9. */
void key_layout_page_19cb4(void)
{
    uint8_t layout = g_radar_scan_mode;

    toggle_page_off(layout == 1u || layout == 2u ? 0xa : 9);
}

/* 0x19d00, 0x19d34, 0x19e44, 0x19e78: fixed page buttons. */
void key_page2_off_19d00(void) { toggle_page_off(2); }
void key_page3_off_19d34(void) { toggle_page_off(3); }
void key_page2_19e44(void) { toggle_page_when_free(2, 2); }
void key_page3_19e78(void) { toggle_page_when_free(3, 2); }

/* 0x19d68: rotate pages 14 -> 15 -> 16 -> 14. */
void key_rotate_pages_19d68(void)
{
    int16_t page;

    if (flight_keys_blocked())
        return;
    if (read_runtime_slot_flag(0xe, 0) != 0u)
        page = 0xf;
    else if (read_runtime_slot_flag(0xf, 0) != 0u)
        page = 0x10;
    else if (read_runtime_slot_flag(0x10, 0) != 0u)
        page = 0xe;
    else
        return;
    toggle_page_button(page, 0);
}

/* 0x19de0: switch from page 9 to 10, else to 9. */
void key_swap_pages_19de0(void)
{
    int16_t page;

    if (flight_keys_blocked())
        return;
    if (read_runtime_slot_flag(9, 0) != 0u || read_runtime_slot_flag(0xa, 0) != 0u)
        page = 0xa;
    else
        page = 9;
    toggle_page_button(page, 0);
}

enum {
    SCENE_EVENT_FOLLOW = 0x36,
    SCENE_EVENT_CHASE = 0x29
};

/* 0x19eb0 (F2): external camera following the selected object. */
void key_follow_camera_19eb0(void)
{
    if (flight_keys_blocked())
        return;
    EF_U8(0x1282c4u) = 1u;
    g_scene_follow_source = ef_guest_address(&g_tactical_selected_object);
    if (EF_U8(REPLAY_CAMERA) != 0u)
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    (void)step_view_transition_913dc(0xffu, 4u);
    init_follow_angles_9211c();
    record_scene_event(SCENE_EVENT_FOLLOW);
}

/* 0x19f48: chase camera looking backwards. */
void key_chase_camera_19f48(void)
{
    if (flight_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    (void)step_view_transition_913dc(0xffu, 4u);
    record_scene_event(SCENE_EVENT_CHASE);
    init_bounds_d0b68(SCENE_CAMERA_BOUNDS);
    update_scene_angle_first(0x12dbecu, 0x8000u);
    EF_U16(SCENE_CAMERA_ACTIVE) = 1u;
}

/* 0x19fb8: toggle the control mode; reset the menu when it turns off. */
void key_toggle_control_mode_19fb8(void)
{
    if (set_control_mode_a((uint8_t)(1u - get_flag_7eebc())) == 0u)
        reset_menu_80120();
}

/* 0x19fd8: cycle the sound mode off -> effects -> effects and music. */
void key_cycle_sound_19fd8(void)
{
    switch (g_sound_slot_mode) {
    case 0:
        g_sound_slot_mode = 1u;
        break;
    case 1:
        g_sound_slot_mode = 2u;
        reset_mode_98280();
        break;
    case 2:
        g_sound_slot_mode = 0u;
        reset_sound_state_984b4();
        break;
    default:
        break;
    }
    if (g_sound_slot_mode > g_ui_status_flag_c)
        g_sound_slot_mode = 0u;
}

/* 0x1a02c, 0x1a034, 0x1a03c: music keys. */
void key_music_1a02c(void) { play_next_cd_track(); }
void key_music_1a034(void) { play_previous_cd_track(); }
void key_music_1a03c(void) { refresh_cd_track_starts(); }

/* 0x1a044: training: rearm the selected aircraft. */
void key_rearm_1a044(void)
{
    if (flight_keys_blocked() || (uint16_t)g_tactical_full_picture == 0u || g_linked_session != 0u ||
        lookup_filtered_indexed_object(selected_object_index()) == 0u)
        return;
    refresh_weapon_state_8cb60();
    reset_object_limit(selected_object_index());
}

/* 0x1a0a0: training: toggle invulnerability. */
void key_toggle_invulnerable_1a0a0(void)
{
    if ((uint16_t)g_tactical_full_picture != 0u)
        toggle_byte_when_free(0x1a364au);
}

/* 0x1a0e4: training: toggle the attitude freeze. */
void key_attitude_freeze_1a0e4(void)
{
    if ((uint16_t)g_tactical_full_picture != 0u && g_linked_session == 0u)
        toggle_attitude_freeze();
}

/* 0x1a0fc: replay the mission's radio message. */
void key_repeat_message_1a0fc(void)
{
    if (flight_keys_blocked() || guest_strcmp(0x125828u, 0x181860u) == 0 ||
        EF_U32(0x197228u) == 0u)
        return;
    push_event_1f878(0x12f969u);
    push_event_1f878(EF_U32(0x197228u));
    if ((EF_U8(SCENE_TRANSITION_FLAGS) & 4u) == 0u)
        key_camera_dir4_191cc();
}

/* 0x1a1d8, 0x1a1e4, 0x1a1f0: camera scene events. */
void key_scene_event30_1a1d8(void) { record_scene_event(0x30); }
void key_scene_event46_1a1e4(void) { record_scene_event(0x46); }
void key_scene_event47_1a1f0(void) { record_scene_event(0x47); }

#define EF_F32(address) (*(float *)ef_guest_memory_ptr((ef_addr32)(address)))

enum {
    GAMMA_RED = 0x122c6cu,
    GAMMA_GREEN = 0x122c70u,
    GAMMA_BLUE = 0x122c74u
};

static uint32_t float_bits(float value)
{
    uint32_t bits;

    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static void apply_gamma(void)
{
    build_curve_tables_d6340(float_bits(EF_F32(GAMMA_RED)),
                             float_bits(EF_F32(GAMMA_GREEN)), float_bits(EF_F32(GAMMA_BLUE)));
    apply_palette_d663c(0x1f74e0u);
}

/* 0x1a1fc: brighten the palette, capped at 0.9. */
void key_brighter_1a1fc(void)
{
    static const ef_addr32 channel[3] = { GAMMA_RED, GAMMA_GREEN, GAMMA_BLUE };
    double step = EF_F64(0x18186bu), limit = EF_F64(0x181873u);
    int i;

    for (i = 0; i < 3; i++)
        EF_F32(channel[i]) = (float)(EF_F32(channel[i]) + step);
    for (i = 0; i < 3; i++)
        if (EF_F32(channel[i]) > limit)
            EF_U32(channel[i]) = 0x3f666666u;
    apply_gamma();
}

/* 0x1a2b8: darken the palette, floored at 0.1. */
void key_darker_1a2b8(void)
{
    static const ef_addr32 channel[3] = { GAMMA_RED, GAMMA_GREEN, GAMMA_BLUE };
    double step = EF_F64(0x18187bu), limit = EF_F64(0x181883u);
    int i;

    for (i = 0; i < 3; i++)
        EF_F32(channel[i]) = (float)(EF_F32(channel[i]) + step);
    for (i = 0; i < 3; i++)
        if (EF_F32(channel[i]) < limit)
            EF_U32(channel[i]) = 0x3dcccccdu;
    apply_gamma();
}

enum {
    VIEW_CHANGED = 0x19e5e3u,
    VIEW_EXTERNAL = 0x21454au,
    VIEW_SUBJECT = 0x19e54du,
    VIEW_SUBJECT_MODE = 0x19e555u,
    VIEW_SUBJECT_TRACK = 0x19e556u,
    VIEW_WEAPON_IN_FLIGHT = 0x20f15cu,
    VIEW_ORBIT_STEP = 0x122c94u,
    VIEW_COCKPIT_CHOICE = 0x122c98u,
    VIEW_WINGMAN_CHOICE = 0x122c9au,
    VIEW_FOLLOW_SELECTED = 0x1282c4u,
    DROP_CAMERA_POSITION = 0x21443cu,
    DROP_CAMERA_HEADING = 0x2144a0u
};

static int camera_keys_blocked(void)
{
    return flight_keys_blocked() || EF_U8(REPLAY_CAMERA) != 0u;
}

/* Track the selected aircraft in the external view. */
static void view_selected_object(uint8_t mode)
{
    EF_U8(VIEW_EXTERNAL) = 1u;
    g_key_view_track_selected[0] = 1u;
    EF_U8(VIEW_SUBJECT_MODE) = mode;
    EF_U32(VIEW_SUBJECT) = lookup_filtered_indexed_object(selected_object_index());
}

/* 0x1ac80: weapon view: follow the store in flight, else the aircraft. */
void key_weapon_view_1ac80(void)
{
    uint8_t code;

    if (camera_keys_blocked())
        return;
    code = EF_U8(SCENE_CONTROL_CODE);
    if (code != 5u && code != 6u)
        EF_U8(VIEW_CHANGED) = 1u;
    if (EF_U32(VIEW_WEAPON_IN_FLIGHT) == 0u) {
        EF_U8(SCENE_CONTROL_CODE) = 5u;
        view_selected_object(1u);
        (void)select_key_view_f8_32b90();
        return;
    }
    EF_U8(VIEW_EXTERNAL) = 1u;
    EF_U8(SCENE_CONTROL_CODE) = 6u;
    g_key_view_track_selected[0] = 1u;
    EF_U32(VIEW_SUBJECT) = EF_U32(VIEW_WEAPON_IN_FLIGHT);
    EF_U8(VIEW_SUBJECT_MODE) = 5u;
    EF_U8(VIEW_SUBJECT_TRACK) = 1u;
    g_aid_camera_object = lookup_filtered_indexed_object(selected_object_index());
    (void)call_32c04_182af8();
}

/* 0x1ad78: step through the five orbit views around the aircraft. */
void key_orbit_view_1ad78(void)
{
    uint8_t code;

    if (camera_keys_blocked())
        return;
    if (EF_U8(SCENE_CONTROL_CODE) <= 4u)
        EF_U32(VIEW_ORBIT_STEP)++;
    else
        EF_U8(VIEW_CHANGED) = 1u;
    view_selected_object(1u);
    if ((int32_t)EF_U32(VIEW_ORBIT_STEP) > 4)
        EF_U32(VIEW_ORBIT_STEP) = 0u;
    code = EF_U8(VIEW_ORBIT_STEP);
    EF_U8(SCENE_CONTROL_CODE) = code;
    switch (code) {
    case 0: (void)call_32c04_182ad8(); break;
    case 1: (void)call_32c04_182ae8(); break;
    case 2: (void)call_32c04_182adc(); break;
    case 3: (void)call_32c04_182ae0(); break;
    case 4: (void)call_32c04_182ae4(); break;
    default: break;
    }
}

/* 0x1ae6c: tracking view on the selected aircraft. */
void key_tracking_view_1ae6c(void)
{
    if (camera_keys_blocked())
        return;
    if (EF_U8(SCENE_CONTROL_CODE) != 8u)
        EF_U8(VIEW_CHANGED) = 1u;
    g_key_view_stepped_in_scene_8 = 1u;
    view_selected_object(1u);
    EF_U8(SCENE_CONTROL_CODE) = 8u;
    select_shift_f6_view();
}

/* 0x1aef4: cockpit view; pressed again it swaps between the forward
 * cockpit (0x0c) and the free head (0x12). */
void key_cockpit_view_1aef4(void)
{
    uint16_t choice;

    if (camera_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    choice = EF_U16(VIEW_COCKPIT_CHOICE);
    if ((uint8_t)choice == EF_U8(SCENE_CONTROL_CODE)) {
        if (choice == 0xcu)
            EF_U16(VIEW_COCKPIT_CHOICE) = 0x12u;
        else if (choice == 0x12u)
            EF_U16(VIEW_COCKPIT_CHOICE) = 0xcu;
    }
    choice = EF_U16(VIEW_COCKPIT_CHOICE);
    if (choice == 0xcu) {
        g_pending_view_entry_timer = 0x32u;
        g_pending_view_entry_count = 0u;
        record_scene_event(0xc);
        EF_U16(VIEW_COCKPIT_CHOICE) = 0xcu;
    } else if (choice == 0x12u) {
        record_scene_event(SCENE_EVENT_PAN);
        init_bounds_d0b68(SCENE_CAMERA_BOUNDS);
        EF_U16(SCENE_CAMERA_ACTIVE) = 1u;
        EF_U16(VIEW_COCKPIT_CHOICE) = 0x12u;
    }
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    (void)step_view_transition_913dc(0u, 4u);
}

/* 0x1b004: look-back view from the cockpit. */
void key_look_back_1b004(void)
{
    if (camera_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    record_scene_event(0x35);
    init_bounds_d0b68(SCENE_CAMERA_BOUNDS);
    update_scene_angle_second(SCENE_CAMERA_BOUNDS, 0x1000u);
    EF_U16(SCENE_CAMERA_ACTIVE) = 1u;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    (void)step_view_transition_913dc(0u, 4u);
}

static void arm_scene_event(uint16_t ticks, int32_t event)
{
    g_scene_update_latch = ticks;
    g_scene_transition_ticks = ticks;
    g_scene_event_armed = 1;
    record_scene_event(event);
}

/* 0x1b088: wingman views 0x2b -> 0x3b -> 0x2c -> 0x2b, when the flight
 * has at least two aircraft. */
void key_wingman_view_1b088(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());
    int16_t unit;
    uint16_t choice;

    if (flight_keys_blocked() || object == 0u)
        return;
    unit = g_active_grid_index;
    if (unit == 0xff || EF_U8(g_world_grid_base + (ef_addr32)(unit * 0xca) + 0x4fu) < 2u)
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    choice = EF_U16(VIEW_WINGMAN_CHOICE);
    if ((uint8_t)choice == EF_U8(SCENE_CONTROL_CODE)) {
        if (choice == 0x2bu)
            EF_U16(VIEW_WINGMAN_CHOICE) = 0x3bu;
        else if (choice == 0x2cu)
            EF_U16(VIEW_WINGMAN_CHOICE) = 0x2bu;
        else if (choice == 0x3bu)
            EF_U16(VIEW_WINGMAN_CHOICE) = 0x2cu;
    }
    choice = EF_U16(VIEW_WINGMAN_CHOICE);
    if (choice == 0x2bu) {
        arm_scene_event(0x14u, 0x2b);
    } else if (choice == 0x2cu) {
        uint16_t ticks = (uint16_t)scene_lookup_named_word((int32_t)EF_S16(object + 0x20u));

        arm_scene_event(ticks != 0u ? ticks : 0x14u, 0x2c);
    } else if (choice == 0x3bu) {
        arm_scene_event(0x14u, 0x3b);
    }
}

/* A random camera offset of -2048, 0 or 2048. */
static int16_t random_camera_offset(void)
{
    return (int16_t)((((int32_t)(uint16_t)half_word_9c960() % 3) - 1) << 11);
}

/* 0x1b22c: drop a fixed camera ahead of the aircraft (or of the tracked
 * object) and watch it pass. */
void key_drop_camera_1b22c(void)
{
    int16_t offset_x, offset_y, offset_z;
    ef_addr32 target = 0u;

    if (camera_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    offset_x = random_camera_offset();
    offset_y = random_camera_offset();
    offset_z = random_camera_offset();
    if (EF_U16(0x19843cu) == 0u) {
        double lead = EF_F64(0x1818b5u);
        double velocity_scale = (double)EF_F32(0x1818bdu);

        if (g_tactical_airspeed < EF_F64(0x1818adu))
            return;
        EF_S32(DROP_CAMERA_POSITION) = (int32_t)truncate_9d72c(
            EF_F64(0x1a2f38u) * lead + g_player_eye_y * velocity_scale + offset_x);
        EF_S32(DROP_CAMERA_POSITION + 4u) = (int32_t)truncate_9d72c(
            EF_F64(0x1a2f40u) * lead + g_player_eye_z * velocity_scale + offset_y);
        EF_S32(DROP_CAMERA_POSITION + 8u) = (int32_t)truncate_9d72c(
            velocity_scale * g_player_eye_x + lead * EF_F64(0x1a2f30u) + offset_z);
        record_scene_event(0x22);
        g_key_view_stepped_in_scene_8 = 1u;
        return;
    }
    if (g_tactical_selected_object != 0u)
        target = lookup_filtered_indexed_object(EF_S16(g_tactical_selected_object + 0x16u));
    else if (g_view_target_unit != 0xff)
        target = lookup_filtered_indexed_object(g_view_target_unit);
    if (target == 0u || EF_F64(target + 0x91u) < EF_F64(0x1818adu))
        return;
    EF_U16(DROP_CAMERA_HEADING) = EF_U16(target + 0x16u);
    EF_S32(DROP_CAMERA_POSITION) = (int32_t)EF_U32(target) + offset_x;
    EF_S32(DROP_CAMERA_POSITION + 4u) = (int32_t)EF_U32(target + 4u) + offset_y;
    EF_S32(DROP_CAMERA_POSITION + 8u) = (int32_t)EF_U32(target + 8u) + offset_z;
    {
        uint16_t angles[3];
        int32_t distance = (int32_t)EF_U32(target + 0x12u) / 2048;

        angles[0] = (uint16_t)(EF_U16(target + 0xcu) + 0x80u);
        angles[1] = EF_U16(target + 0xeu);
        angles[2] = (uint16_t)offset_y;
        advance_position_cef3c(DROP_CAMERA_POSITION, ef_guest_address(angles), (uint32_t)distance);
        advance_position_cef3c(DROP_CAMERA_POSITION, ef_guest_address(angles), (uint32_t)distance);
    }
    EF_U8(VIEW_FOLLOW_SELECTED) = 1u;
    g_key_view_stepped_in_scene_8 = 1u;
    record_scene_event(0x23);
}

/* 0x1b480: follow the tactical selection. */
void key_follow_selection_1b480(void)
{
    g_scene_follow_source = ef_guest_address(&g_tactical_selected_object);
    EF_U8(VIEW_FOLLOW_SELECTED) = 1u;
    target_view_1b6b0();
}

/* 0x1b49c: start the scene transition without following the selection
 * (falls into 0x1b4a4). */
void key_scene_transition_1b49c(void)
{
    EF_U8(VIEW_FOLLOW_SELECTED) = 0u;
    start_selected_scene_transition();
}

enum {
    VIEW_TARGET_CHOICE = 0x122c9eu,
    VIEW_TARGET_PADLOCK = 0x122c4eu,
    VIEW_TARGET_GROUND = 0x122c4cu,
    VIEW_FLIGHT_CHOICE = 0x122ca0u,
    VIEW_WEAPON_CHOICE = 0x122ca2u,
    VIEW_WEAPON_LAUNCHED = 0x20f154u,
    TRACKED_TARGET = 0x1a8236u,   /* s16 index, 0xff for none */
    CAMERA_COMBINED_MATRIX = 0x214404u
};

static ef_addr32 tactical_focus(void)
{
    return g_tactical_selected_object != 0u ? g_tactical_selected_object : g_tactical_cursor_lock;
}

/* Camera hold time for an object's named type, 0x14 when it has none. */
static uint16_t named_camera_ticks(ef_addr32 object)
{
    return (uint16_t)scene_lookup_named_word((int32_t)EF_S16(object + 0x20u));
}

/* 0x1b6b0: target view. In training it shows the range view; otherwise
 * the selected store decides: missiles padlock the tactical selection,
 * bombs look straight down, anything else cycles target views. */
void target_view_1b6b0(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(selected_object_index());
    int16_t store = 0;
    int16_t target;
    uint16_t choice;

    if (camera_keys_blocked() || object == 0u)
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    if (EF_U16(0x19843cu) != 0u) {
        arm_scene_event(0x14u, 0x31);
        return;
    }
    {
        int32_t slot = (int32_t)EF_U32(object + OWNER_TYPE_FIELD) >> 24;

        if (slot != OWNER_TYPE_AAM)
            store = (int8_t)EF_U8(object + (ef_addr32)(slot * 3) + 0x19bu);
    }
    if (store >= 6 && store <= 8) {
        if (g_tactical_selected_object == 0u && g_tactical_cursor_lock == 0u)
            return;
        if (EF_U8(VIEW_TARGET_CHOICE) == EF_U8(SCENE_CONTROL_CODE) &&
            EF_U8(SCENE_CONTROL_CODE) == 0x2du) {
            EF_U8(SCENE_CONTROL_CODE) = 0x48u;
            EF_U16(VIEW_TARGET_CHOICE) = 0x48u;
            record_scene_event(0x48);
        } else {
            EF_U8(SCENE_CONTROL_CODE) = 0x2du;
            EF_U16(VIEW_TARGET_CHOICE) = 0x2du;
            record_scene_event(0x2d);
            g_scene_update_latch = named_camera_ticks(tactical_focus());
        }
        EF_U16(VIEW_TARGET_PADLOCK) = 1u;
        EF_U16(VIEW_TARGET_GROUND) = 0u;
        if (store == 6)
            g_scene_update_latch = 0x50u;
        return;
    }
    if (store >= 9 && store <= 15) {
        EF_U16(VIEW_TARGET_PADLOCK) = 1u;
        EF_U16(VIEW_TARGET_GROUND) = 1u;
        EF_U8(SCENE_CONTROL_CODE) = 0x2du;
        EF_U16(VIEW_TARGET_CHOICE) = 0x2du;
        g_scene_update_latch = 0xb4u;
        return;
    }

    EF_U16(VIEW_TARGET_PADLOCK) = 0u;
    EF_U16(VIEW_TARGET_GROUND) = 0u;
    target = EF_S16(TRACKED_TARGET);
    if (target == 0xff) {
        if (g_tactical_selected_object == 0u && g_tactical_cursor_lock == 0u)
            return;
        if (g_tactical_selected_object != 0u &&
            EF_U32(g_tactical_selected_object + 4u) == 0x80000000u)
            return;
        if (g_tactical_cursor_lock != 0u && EF_U32(g_tactical_cursor_lock + 4u) == 0x80000000u)
            return;
    }
    choice = EF_U16(VIEW_TARGET_CHOICE);
    if ((uint8_t)choice == EF_U8(SCENE_CONTROL_CODE)) {
        if (choice == 0x19u) {
            ef_addr32 tracked = 0u;

            EF_U16(VIEW_TARGET_CHOICE) = 0x2du;
            if (target != 0xff)
                tracked = lookup_filtered_indexed_object(target);
            if (tracked != 0u && EF_U16(tracked + 0x146u) != 0xffu &&
                lookup_filtered_indexed_object(EF_S16(tracked + 0x146u)) != 0u)
                EF_U16(VIEW_TARGET_CHOICE) = 0x2eu;
        } else if (choice == 0x2du) {
            EF_U16(VIEW_TARGET_CHOICE) = target != 0xff ? 0x48u : 0x19u;
        } else if (choice == 0x2eu) {
            EF_U16(VIEW_TARGET_CHOICE) = 0x2du;
        } else if (choice == 0x48u) {
            EF_U16(VIEW_TARGET_CHOICE) = 0x19u;
        }
    }
    switch (EF_U16(VIEW_TARGET_CHOICE)) {
    case 0x19: {
        uint16_t ticks = named_camera_ticks(object);

        g_scene_update_latch = ticks != 0u ? ticks : 0x14u;
        g_scene_transition_ticks = g_scene_update_latch;
        g_scene_event_armed = 2;
        record_scene_event(0x19);
        break;
    }
    case 0x2d:
        EF_U16(SCENE_CAMERA_ACTIVE) = 1u;
        init_bounds_d0b68(SCENE_CAMERA_BOUNDS);
        if (target != 0xff) {
            g_scene_update_latch = 0x14u;
            update_scene_angle_first(SCENE_CAMERA_BOUNDS, 0x500u);
            update_scene_angle_second(SCENE_CAMERA_BOUNDS, 0x500u);
        } else {
            g_scene_update_latch = 0x12cu;
            update_scene_angle_first(SCENE_CAMERA_BOUNDS, 0x500u);
            update_scene_angle_second(SCENE_CAMERA_BOUNDS, 0x2000u);
        }
        (void)copy_record9_d0858(CAMERA_VIEW_MATRIX, SCENE_CAMERA_BOUNDS);
        g_scene_transition_ticks = g_scene_update_latch;
        g_scene_event_armed = 2;
        record_scene_event(0x2d);
        break;
    case 0x2e:
        g_scene_update_latch = 0x14u;
        g_scene_transition_ticks = 0x14u;
        g_scene_event_armed = 2;
        record_scene_event(0x2e);
        break;
    case 0x48:
        arm_scene_event(0x14u, 0x48);
        break;
    default:
        break;
    }
}

/* 0x1bb8c: external view of the selected aircraft. */
void key_external_view_1bb8c(void)
{
    if (camera_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    EF_U8(VIEW_FOLLOW_SELECTED) = 1u;
    (void)step_view_transition_913dc(0xffu, 4u);
    init_follow_angles_9211c();
    record_scene_event(0x14);
    g_scene_follow_source = ef_guest_address(&g_tactical_selected_object);
}

/* 0x1bbf8: flight views: the next flight member, its leader's target
 * (0x16) or its own target (0x17). */
void key_flight_view_1bbf8(void)
{
    int16_t selected = selected_object_index();
    ef_addr32 unit_record, member, member_target, other;
    int16_t unit;
    uint16_t choice;

    if (lookup_filtered_indexed_object(selected) == 0u)
        return;
    unit = g_active_grid_index;
    if (unit == 0xff)
        return;
    unit_record = g_world_grid_base + (ef_addr32)(unit * 0xca);
    if (EF_U8(0x12dc34u) >= EF_U8(unit_record + 0x4fu))
        step_list_92ffc();
    unit_record = g_world_grid_base + (ef_addr32)(g_active_grid_index * 0xca);
    if ((int32_t)EF_U16(unit_record + 0x50u + 2u * EF_U8(0x12dc34u)) == (int32_t)selected_object_index())
        step_list_92ffc();
    unit_record = g_world_grid_base + (ef_addr32)(g_active_grid_index * 0xca);
    member = lookup_filtered_indexed_object(EF_S16(unit_record + 0x50u + 2u * EF_U8(0x12dc34u)));
    if (member == 0u || (EF_U8(member + 0x24u) & 8u) != 0u)
        return;
    member_target = lookup_filtered_indexed_object(EF_S16(member + 0x158u));
    other = lookup_filtered_indexed_object(EF_S16(member + 0x146u));
    choice = EF_U16(VIEW_FLIGHT_CHOICE);
    if ((uint8_t)choice == EF_U8(SCENE_CONTROL_CODE)) {
        if (choice == 0x15u) {
            if (other != 0u && (int32_t)EF_U16(member + 0x146u) != (int32_t)selected_object_index())
                EF_U16(VIEW_FLIGHT_CHOICE) = 0x16u;
            else if (member_target != 0u)
                EF_U16(VIEW_FLIGHT_CHOICE) = 0x17u;
        } else if (choice == 0x16u) {
            EF_U16(VIEW_FLIGHT_CHOICE) = member_target != 0u ? 0x17u : 0x15u;
        } else if (choice == 0x17u) {
            EF_U16(VIEW_FLIGHT_CHOICE) = 0x15u;
        }
    }
    EF_U8(VIEW_FOLLOW_SELECTED) = 1u;
    if (camera_keys_blocked())
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    (void)step_view_transition_913dc(0xffu, 4u);
    choice = EF_U16(VIEW_FLIGHT_CHOICE);
    if (choice == 0x15u || choice == 0x16u || choice == 0x17u)
        record_scene_event(choice);
    g_scene_follow_source = ef_guest_address(&g_tactical_selected_object);
}

/* 0x1bdf4: view of the last launched weapon. */
void key_launched_weapon_view_1bdf4(void)
{
    g_scene_follow_source = ef_guest_address(&g_tactical_selected_object);
    EF_U8(VIEW_FOLLOW_SELECTED) = 1u;
    if (camera_keys_blocked() || EF_U32(VIEW_WEAPON_LAUNCHED) == 0u)
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    record_scene_event(0x18);
    (void)step_view_transition_913dc(0xffu, 4u);
    init_follow_angles_9211c();
}

/* 0x1be6c: weapon in flight views 0x0f -> 0x10 -> 0x43 -> 0x44 -> 0x0f. */
void key_weapon_flight_view_1be6c(void)
{
    uint16_t choice;

    if (camera_keys_blocked() || EF_U32(VIEW_WEAPON_IN_FLIGHT) == 0u)
        return;
    EF_U8(SCENE_TRANSITION_FLAGS) = 0u;
    choice = EF_U16(VIEW_WEAPON_CHOICE);
    if ((uint8_t)choice == EF_U8(SCENE_CONTROL_CODE)) {
        if (choice == 0xfu)
            EF_U16(VIEW_WEAPON_CHOICE) = 0x10u;
        else if (choice == 0x10u)
            EF_U16(VIEW_WEAPON_CHOICE) = 0x43u;
        else if (choice == 0x43u)
            EF_U16(VIEW_WEAPON_CHOICE) = 0x44u;
        else if (choice == 0x44u)
            EF_U16(VIEW_WEAPON_CHOICE) = 0xfu;
    }
    switch (EF_U16(VIEW_WEAPON_CHOICE)) {
    case 0xf:
        g_scene_event_armed = 1;
        record_scene_event(0xf);
        break;
    case 0x10:
        record_scene_event(0x10);
        break;
    case 0x43:
        init_bounds_d0b68(CAMERA_VIEW_MATRIX);
        init_bounds_d0b68(CAMERA_COMBINED_MATRIX);
        update_scene_angle_first(CAMERA_VIEW_MATRIX, 0x500u);
        update_scene_angle_second(CAMERA_VIEW_MATRIX, 0x500u);
        g_scene_transition_ticks = 0x14u;
        g_scene_update_latch = 0x14u;
        record_scene_event(0x43);
        break;
    case 0x44:
        arm_scene_event(0x14u, 0x44);
        break;
    default:
        break;
    }
}

/* 0x1c570: restart the mission clock scale after the timing steps ran. */
void key_rescale_clock_1c570(void)
{
    ef_addr32 object;

    if ((uint16_t)run_steps_d6694() == 0u)
        return;
    object = lookup_filtered_indexed_object(selected_object_index());
    if (object == 0u || (EF_U8(object + 0x24u) & 0x10u) != 0u)
        return;
    if ((uint32_t)g_stick_centre_x == 0u)
        g_stick_centre_x = g_gameport_cursor_calibration.x_center;
    g_gameport_cursor_calibration.x_center = EF_U16(0x15ba30u);
    g_gameport_cursor_calibration.y_center = EF_U16(0x15ba48u);
    g_rudder_axis_centre = EF_U16(0x15ba60u);
    EF_S32(0x122dc4u) = (int32_t)g_gameport_axes[0].average * 100 / g_stick_centre_x;
    capture_rudder_center();
    save_joystick_factor();
}

/* 0x1a028: unbound key. */
void key_none_1a028(void)
{
}

/* 0x3e54: step the aid group view to the next of its six modes. */
void key_aid_group_mode_3e54(void)
{
    if (EF_U8(AID_GROUP_MODE) == 0u)
        return;
    g_aid_group_timer_hold = 0u;
    EF_U8(0x196fe9u) = (uint8_t)(EF_U8(0x196fe9u) + 1u);
    if (EF_U8(0x196fe9u) == 6u)
        EF_U8(0x196fe9u) = 0u;
    EF_U16(0x196feau) = 0x64u;
}

/* 0x4010: hold or release the aid group timer. */
void key_aid_group_hold_4010(void)
{
    if (EF_U8(AID_GROUP_MODE) == 0u)
        return;
    if (g_aid_group_timer_hold == 1u) {
        g_aid_group_timer_hold = 0u;
        g_aid_group_interval = 0u;
        return;
    }
    g_aid_group_timer_hold = 1u;
}

/* 0x47efc: all five rejection branches jump to the close routine. */
void key_radio_menu_47efc(void)
{
    if (g_radio_menu_open || flight_keys_blocked())
        reset_pointer_126688();
    else
        open_radio_menu();
}
