/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Handing the player control of an aircraft. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_S8(a) (*(int8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define NO_OBJECT 0xff
#define SLOT_TABLE 0x001a5c30u
#define SLOT_SIZE 27u
#define WEAPON_KINDS 0x0012bc94u
#define WEAPON_KIND_SIZE 0x91u
#define SCENE_TAKEOVER 0x12

#define OBJ_OWNER 0x18u
#define OBJ_FLAGS 0x24u
#define OBJ_GROUP 0x28u
#define OBJ_POSITION 0x49u
#define OBJ_ANGLES 0x61u
#define OBJ_ACCEL_SCALE 0x91u
#define OBJ_FUEL 0x177u
#define OBJ_TRIMMED 0x18du
#define OBJ_SLOT 0x1d7u
#define OBJ_STORES 0x19bu
#define OBJ_DEAD 0x08u
#define OBJ_GEAR_DOWN 0x40u

static const ef_flight_group *flight_of(ef_addr32 aircraft)
{
    return EF_FLIGHT_GROUP(EF_S16(aircraft + OBJ_GROUP));
}

/* The flight's leader is OBJECT and it belongs to another player. */
static int led_by_other_player(const ef_flight_group *flight, int16_t object)
{
    return object >= 0 && (uint16_t)flight->units[0] == (uint16_t)object &&
           flight->owner != g_local_player;
}

/* 0x0008f644, 747 bytes. Give the player control of OBJECT, or release
 * the current aircraft for NO_OBJECT (0xff). During a multiplayer
 * takeover an aircraft owned by another player is only requested over
 * the network. Otherwise the aircraft is claimed for the local slot and
 * the flight model starts from its position, attitude and stores. */
void take_control_8f644(int16_t object)
{
    ef_addr32 aircraft;
    ef_addr32 previous;
    ef_addr32 slot;
    uint8_t airborne_mode;
    int8_t store;

    if (object == NO_OBJECT) {
        previous = lookup_filtered_indexed_object(g_watched_unit);
        if (previous != 0u) {
            if ((EF_U8(previous + OBJ_FLAGS) & OBJ_DEAD) != 0u)
                EF_U16(previous + OBJ_OWNER) = NO_OBJECT;
            else
                EF_U16(previous + OBJ_OWNER) = 0u;
        }
        g_watched_unit = NO_OBJECT;
        g_active_group = NO_OBJECT;
        g_takeover_pending = 0u;
        g_player_object = lookup_filtered_indexed_object(NO_OBJECT);
        reset_working_state_e76c8();
        return;
    }
    aircraft = lookup_filtered_indexed_object(object);
    if (aircraft == 0u || (EF_U8(aircraft + OBJ_FLAGS) & OBJ_DEAD) != 0u)
        return;
    if (g_takeover_pending == 1) {
        if ((EF_S16(aircraft + OBJ_OWNER) != NO_OBJECT &&
             EF_U16(aircraft + OBJ_OWNER) != (uint16_t)g_local_player) ||
            led_by_other_player(flight_of(aircraft), object)) {
            send_grid_marker_packet(object, 1u);
            if (led_by_other_player(flight_of(aircraft), object))
                send_grid_marker_short_packet(EF_S16(aircraft + OBJ_GROUP));
            return;
        }
    }
    g_takeover_pending = 0u;
    previous = lookup_filtered_indexed_object(g_watched_unit);
    if (previous != 0u)
        EF_U16(previous + OBJ_OWNER) = NO_OBJECT;
    aircraft = lookup_filtered_indexed_object(object);
    g_active_group = EF_U16(aircraft + OBJ_GROUP);
    g_watched_group = EF_U16(aircraft + OBJ_GROUP);
    slot = SLOT_TABLE + (uint32_t)g_local_player * SLOT_SIZE;
    EF_U8(slot + 2u) = 1u;
    EF_U16(slot) = (uint16_t)object;
    g_landing_gear_down = (EF_U8(aircraft + OBJ_FLAGS) & OBJ_GEAR_DOWN) != 0u ? 1u : 0u;
    EF_U16(aircraft + OBJ_OWNER) = g_local_player;
    g_watched_unit = (uint16_t)object;
    airborne_mode = 1.0 > EF_F64(aircraft + OBJ_ACCEL_SCALE) ? 0u : 1u;
    reset_working_state_e76c8();
    start_flight_79d18(aircraft + OBJ_POSITION, EF_F64(aircraft + OBJ_ANGLES),
                       EF_F64(aircraft + OBJ_ANGLES + 8u), EF_F64(aircraft + OBJ_ANGLES + 16u),
                       EF_F64(aircraft + OBJ_ACCEL_SCALE), EF_F64(aircraft + OBJ_FUEL),
                       EF_U8(aircraft + OBJ_TRIMMED), airborne_mode, 0u);
    publish_entry_position_8f930();
    g_pending_view_entry_timer = 50u;
    g_pending_view_entry_count = 0u;
    if (g_weapons_armed != 0u)
        refresh_weapon_state_8cb60();
    g_fuel_remaining = EF_F64(aircraft + OBJ_FUEL);
    g_drag_chute_open = 0u;
    g_drag_chute_released = 0u;
    g_player_damage = 0.0;
    g_player_object = lookup_filtered_indexed_object(g_watched_unit);
    EF_U8(aircraft + OBJ_SLOT) = first_nonignored_activity_slot(object);
    store = EF_S8(aircraft + OBJ_STORES + (uint32_t)((int32_t)EF_S8(aircraft + OBJ_SLOT) * 3));
    g_cockpit_mode =
        (uint8_t)((EF_U8(WEAPON_KINDS + (uint32_t)((int32_t)store * WEAPON_KIND_SIZE)) != 1u ? 1u : 0u) + 3u);
    if (g_network_game != 0u)
        record_scene_event(SCENE_TAKEOVER);
}

/* 0x8f930, 181 bytes. Publish the current entry position of the player's unit through the 0x831a0 block. */
void publish_entry_position_8f930(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 block;
    ef_flight_group *owner;
    uint32_t offset;

    if (unit == 0) {
        ui_report_missing_record(0x0018a9e0u);
        return;
    }
    block = g_active_entry_block;
    EF_U8(block + 0x23u) = (uint8_t)(EF_U8(block + 0x23u) | 0x10u);
    owner = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
    offset = (uint32_t)owner->waypoint * 25u;
    EF_U32(block + 4u) = 0;
    EF_U32(block) = EF_U32(owner->waypoints + offset + 4u) << 8;
    owner = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
    offset = (uint32_t)owner->waypoint * 25u;
    EF_U32(block + 8u) = EF_U32(owner->waypoints + offset) << 8;
}
