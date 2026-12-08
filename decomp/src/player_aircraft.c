/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Handing the player control of an aircraft. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_S8(a) (*(int8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define NO_OBJECT 0xff
#define PLAYER_OBJECT_ID 0x001f71cau
#define PLAYER_OBJECT 0x001f71c4u
#define PLAYER_GROUP 0x001f71ccu
#define VIEW_GROUP 0x0019bb5eu
#define TAKEOVER_STATE 0x00198444u
#define LOCAL_SLOT 0x001a666bu
#define GROUP_TABLE 0x0019bb58u
#define GROUP_SIZE 0xcau
#define SLOT_TABLE 0x001a5c30u
#define SLOT_SIZE 27u
#define ON_GROUND 0x00126528u
#define ENTRY_TIMER 0x00122c7cu
#define ENTRY_COUNT 0x00122c7au
#define WEAPONS_ARMED 0x001a3645u
#define START_ALTITUDE 0x001a30a0u
#define CANOPY 0x001a3631u
#define AIRBRAKE 0x001a363du
#define ROLL_DEMAND 0x001a3110u
#define WEAPON_KINDS 0x0012bc94u
#define WEAPON_KIND_SIZE 0x91u
#define HUD_MODE 0x0012814cu
#define REPLAY_RECORDING 0x00127da9u
#define SCENE_TAKEOVER 0x12

#define OBJ_OWNER 0x18u
#define OBJ_FLAGS 0x24u
#define OBJ_GROUP 0x28u
#define OBJ_POSITION 0x49u
#define OBJ_ANGLES 0x61u
#define OBJ_ACCEL_SCALE 0x91u
#define OBJ_ALTITUDE 0x177u
#define OBJ_TRIMMED 0x18du
#define OBJ_SLOT 0x1d7u
#define OBJ_STORES 0x19bu
#define OBJ_DEAD 0x08u
#define OBJ_GROUNDED 0x40u

static ef_addr32 group_record(ef_addr32 aircraft)
{
    return EF_U32(GROUP_TABLE) + (uint32_t)((int32_t)EF_S16(aircraft + OBJ_GROUP) * GROUP_SIZE);
}

/* The group's leader is OBJECT and it belongs to another player. */
static int led_by_other_player(ef_addr32 group, int16_t object)
{
    return object >= 0 && EF_U16(group + 0x50u) == (uint16_t)object &&
           EF_U8(group) != EF_U8(LOCAL_SLOT);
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
        previous = lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID));
        if (previous != 0u) {
            if ((EF_U8(previous + OBJ_FLAGS) & OBJ_DEAD) != 0u)
                EF_U16(previous + OBJ_OWNER) = NO_OBJECT;
            else
                EF_U16(previous + OBJ_OWNER) = 0u;
        }
        EF_U16(PLAYER_OBJECT_ID) = NO_OBJECT;
        EF_U16(VIEW_GROUP) = NO_OBJECT;
        EF_U16(TAKEOVER_STATE) = 0u;
        EF_U32(PLAYER_OBJECT) = lookup_filtered_indexed_object(NO_OBJECT);
        reset_working_state_e76c8();
        return;
    }
    aircraft = lookup_filtered_indexed_object(object);
    if (aircraft == 0u || (EF_U8(aircraft + OBJ_FLAGS) & OBJ_DEAD) != 0u)
        return;
    if (EF_S16(TAKEOVER_STATE) == 1) {
        if ((EF_S16(aircraft + OBJ_OWNER) != NO_OBJECT &&
             EF_U16(aircraft + OBJ_OWNER) != (uint16_t)EF_U8(LOCAL_SLOT)) ||
            led_by_other_player(group_record(aircraft), object)) {
            send_grid_marker_packet(object, 1u);
            if (led_by_other_player(group_record(aircraft), object))
                send_grid_marker_short_packet(EF_S16(aircraft + OBJ_GROUP));
            return;
        }
    }
    EF_U16(TAKEOVER_STATE) = 0u;
    previous = lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID));
    if (previous != 0u)
        EF_U16(previous + OBJ_OWNER) = NO_OBJECT;
    aircraft = lookup_filtered_indexed_object(object);
    EF_U16(VIEW_GROUP) = EF_U16(aircraft + OBJ_GROUP);
    EF_U16(PLAYER_GROUP) = EF_U16(aircraft + OBJ_GROUP);
    slot = SLOT_TABLE + (uint32_t)EF_U8(LOCAL_SLOT) * SLOT_SIZE;
    EF_U8(slot + 2u) = 1u;
    EF_U16(slot) = (uint16_t)object;
    EF_U8(ON_GROUND) = (EF_U8(aircraft + OBJ_FLAGS) & OBJ_GROUNDED) != 0u ? 1u : 0u;
    EF_U16(aircraft + OBJ_OWNER) = EF_U8(LOCAL_SLOT);
    EF_U16(PLAYER_OBJECT_ID) = (uint16_t)object;
    airborne_mode = 1.0 > EF_F64(aircraft + OBJ_ACCEL_SCALE) ? 0u : 1u;
    reset_working_state_e76c8();
    start_flight_79d18(aircraft + OBJ_POSITION, EF_F64(aircraft + OBJ_ANGLES),
                       EF_F64(aircraft + OBJ_ANGLES + 8u), EF_F64(aircraft + OBJ_ANGLES + 16u),
                       EF_F64(aircraft + OBJ_ACCEL_SCALE), EF_F64(aircraft + OBJ_ALTITUDE),
                       EF_U8(aircraft + OBJ_TRIMMED), airborne_mode, 0u);
    publish_entry_position_8f930();
    EF_U16(ENTRY_TIMER) = 50u;
    EF_U16(ENTRY_COUNT) = 0u;
    if (EF_U8(WEAPONS_ARMED) != 0u)
        refresh_weapon_state_8cb60();
    EF_F64(START_ALTITUDE) = EF_F64(aircraft + OBJ_ALTITUDE);
    EF_U8(CANOPY) = 0u;
    EF_U8(AIRBRAKE) = 0u;
    EF_U32(ROLL_DEMAND) = 0u;
    EF_U32(ROLL_DEMAND + 4u) = 0u;
    EF_U32(PLAYER_OBJECT) = lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID));
    EF_U8(aircraft + OBJ_SLOT) = first_nonignored_activity_slot(object);
    store = EF_S8(aircraft + OBJ_STORES + (uint32_t)((int32_t)EF_S8(aircraft + OBJ_SLOT) * 3));
    EF_U8(HUD_MODE) =
        (uint8_t)((EF_U8(WEAPON_KINDS + (uint32_t)((int32_t)store * WEAPON_KIND_SIZE)) != 1u ? 1u : 0u) + 3u);
    if (EF_U8(REPLAY_RECORDING) != 0u)
        record_scene_event(SCENE_TAKEOVER);
}
