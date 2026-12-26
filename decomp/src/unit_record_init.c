/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x87a20, 821 bytes. Prepare a live round or a sight preview. The
 * third angle identifies the current view, but a round starts level
 * in roll. Without a target the seeker points along the launch axis. */
void init_round_record(ef_addr32 address, uint32_t x, uint32_t y, uint32_t z,
                       uint32_t pitch, uint32_t heading, uint32_t roll, uint32_t speed,
                       uint32_t kind, ef_addr32 target, ef_addr32 owner)
{
    ef_projectile *round = EF_PROJECTILE(address);
    uint8_t cls;
    int16_t page;
    int16_t k = (int16_t)kind;
    uint8_t flags;
    uint8_t link;

    round->type = (uint8_t)kind;
    round->owner = owner;
    cls = round->type;
    round->unknown_19 = 0;
    round->done = 0;
    round->smoke_active = 0;
    page = g_weapon_type_records[cls].page;
    round->page = page;
    if (g_preview_initializing == 0u && page == 0u)
        guest_callptr3_x(g_gui_error_hook, ef_guest_address(g_bad_missile_handle_text), cls,
                         (uint32_t)(int32_t)page);
    round->unknown_2a = 0;
    round->x = x;
    round->y = y;
    round->z = z;
    round->last_x = round->x;
    round->last_y = round->y;
    round->last_z = round->z;
    round->pitch = (int16_t)pitch;
    round->heading = (int16_t)heading;
    round->speed = speed;
    round->unknown_2c = 0x19;
    round->roll = 0;
    round->nearest_distance_sq = 0x7fffffffu;
    round->unknown_5f = 0;
    round->nearest_target = 0;
    round->next_stage = 0;
    round->range = g_weapon_type_records[round->type].range;
    round->stages = g_weapon_type_records[round->type].stages;
    g_alternate_ballistics = 0;
    if (g_override_weapon_stages != 0u) {
        round->stages = ef_guest_address(g_alternate_weapon_stages);
        g_alternate_ballistics = 1;
    }
    flags = round->flags;
    round->decoy = 0;
    flags &= ~(EF_ROUND_NO_SEND | EF_ROUND_NO_HITS);
    round->flags = flags;
    if (g_network_game != 0u && k == EF_ROUND_CANNON) {
        round->flags = flags | EF_ROUND_NO_SEND;
        if ((uint16_t)g_local_player != EF_UNIT(owner)->owner &&
            (g_network_host == 0u || (int16_t)EF_UNIT(owner)->owner != 0xff))
            round->flags |= EF_ROUND_NO_HITS;
    }
    refresh_record_selection(address);
    round->target = target;
    round->suppress_steering = 0;
    if (round->target == 0u) {
        round->suppress_steering = 1;
        g_projectile_aim_point[2] = z;
        g_projectile_aim_point[0] = x;
        g_projectile_aim_point[1] = y;
        advance_position_cef3c(ef_guest_address(g_projectile_aim_point),
                               address + offsetof(ef_projectile, pitch),
                               (uint32_t)g_simulation_tick_step * (round->speed * 1000u));
        g_projectile_aim_point[1] = 0;
        round->target = ef_guest_address(g_projectile_aim_point);
    }
    if (g_preview_initializing == 0u && g_flight_world_active != 0u) {
        run_page_text_9e508(round->page, 0u);
        select_page_9e3f8((uint32_t)(int32_t)round->page);
    }
    if ((uint16_t)pitch == (uint16_t)g_view_pitch && (uint16_t)heading == (uint16_t)g_view_heading &&
        (uint16_t)roll == (uint16_t)g_view_roll)
        round->selected_store = EF_UNIT(g_player_object)->selected_store;
    if (g_preview_initializing == 0u) {
        if (lookup_filtered_indexed_object((int16_t)g_watched_unit) == round->owner &&
            k != EF_ROUND_CHAFF && k != EF_ROUND_FLARE && k != EF_ROUND_CANNON &&
            g_override_weapon_stages == 0u)
            g_follow_target = address;
        link = g_weapon_type_records[k].target_class;
        if (link != 4u && link != 0u && k != EF_ROUND_CANNON)
            update_object_remove_link(target, address);
    }
    update_ui_record_from_template(round->page, address + offsetof(ef_projectile, smoke_id));
    if (g_preview_initializing == 0u &&
        lookup_filtered_indexed_object((int16_t)g_watched_unit) == round->owner &&
        (uint16_t)kind == EF_ROUND_CANNON) {
        if (g_gun_sound_state == 0u)
            play_gun_sound();
        g_gun_sound_state = 1;
    }
}
