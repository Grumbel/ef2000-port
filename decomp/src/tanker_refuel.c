/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Keeping a refuelling aircraft on its tanker's drogue. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define TICK_SECONDS 0x00186a89u
#define FUEL_PER_SECOND 0x00186a91u
#define LINK_RECORD_SIZE 25u
#define DROGUES 0x0012a6cdu       /* per tanker class, 3 doubles per drogue */
#define DROGUE_CLASS_SIZE 73u
#define PROBE_POSITIONS 0x001285f5u      /* per aircraft type, 3 doubles */
#define TYPE_SIZE 0xe5u

#define OBJ_POSITION 0x49u
#define OBJ_ANGLES 0x61u
#define OBJ_SPEED 0x91u
#define OBJ_MATRIX 0xa1u
#define OBJ_FUEL 0x177u
#define OBJ_TANKER 0x188u
#define OBJ_LINK_RECORD 0x187u
#define OBJ_DROGUE 0x18bu
#define OBJ_TYPE 0xe9u

/* 0x000725dc, 787 bytes. Hold aircraft OBJECT at the drogue of its tanker:
 * the drogue's place on the tanker's class minus the probe's place on the
 * aircraft, turned by the tanker's attitude, plus the tanker's position.
 * It flies with the tanker's attitude and speed and takes 50 kg of fuel a
 * second. For the player's aircraft the attitude is taken over into the
 * view. */
void refuel_from_tanker_725dc(int16_t object)
{
    ef_addr32 aircraft;
    ef_addr32 tanker;
    ef_addr32 drogue;
    ef_addr32 probe;
    const double *attitude;
    double offset[3];
    double position[3];
    unsigned i;

    aircraft = lookup_filtered_indexed_object(object);
    if (aircraft == 0u)
        return;
    tanker = lookup_filtered_indexed_object(EF_S16(aircraft + OBJ_TANKER));
    if (tanker == 0u)
        return;
    g_ai_frame_seconds = (double)(int32_t)g_simulation_tick_step * EF_F64(TICK_SECONDS);
    drogue = DROGUES +
           (uint32_t)EF_U8(g_object_link_record_base +
                           (uint32_t)EF_U8(tanker + OBJ_LINK_RECORD) * LINK_RECORD_SIZE) *
               DROGUE_CLASS_SIZE +
           (uint32_t)EF_U8(aircraft + OBJ_DROGUE) * 24u;
    probe = PROBE_POSITIONS + (uint32_t)EF_U8(aircraft + OBJ_TYPE) * TYPE_SIZE;
    for (i = 0; i < 3u; ++i)
        offset[i] = EF_F64(drogue + i * 8u) - EF_F64(probe + i * 8u);
    mul_object_matrix_vector(ef_guest_address(position), ef_guest_address(offset),
                             EF_S16(aircraft + OBJ_TANKER));
    for (i = 0; i < 3u; ++i)
        position[i] += EF_F64(tanker + OBJ_POSITION + i * 8u);
    place_object_6d38c(object, ef_guest_address(position), EF_F64(tanker + OBJ_ANGLES),
                   EF_F64(tanker + OBJ_ANGLES + 8u), EF_F64(tanker + OBJ_ANGLES + 16u),
                   EF_F64(tanker + OBJ_SPEED),
                   g_ai_frame_seconds * EF_F64(FUEL_PER_SECOND) + EF_F64(aircraft + OBJ_FUEL),
                   0u);
    if (object != g_watched_unit)
        return;
    unit_rotation_matrix_7215c(object);
    attitude = ef_guest_memory_ptr(aircraft + OBJ_MATRIX);
    g_player_attitude_00 = attitude[0];
    g_player_attitude_01 = attitude[1];
    g_player_attitude_02 = attitude[2];
    g_player_attitude_10 = attitude[3];
    g_player_attitude_11 = attitude[4];
    g_player_attitude_12 = attitude[5];
    g_player_attitude_20 = attitude[6];
    g_player_attitude_21 = attitude[7];
    g_player_attitude_22 = attitude[8];
    g_player_heading_angle = EF_F64(aircraft + OBJ_ANGLES);
    g_player_pitch_angle = EF_F64(aircraft + OBJ_ANGLES + 8u);
    g_player_roll_angle = EF_F64(aircraft + OBJ_ANGLES + 16u);
    publish_view_799d4();
}

/* 0x8d554, 70 bytes. */
void maybe_retarget_8d554(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);

    if (unit == 0 || EF_U8(unit + 0x16cu) != 0xe)
        return;
    if (EF_U16(unit + 0x18u) != (uint16_t)g_local_player && EF_S16(unit + 0x18u) != 0xff)
        return;
    refuel_from_tanker_725dc(unit_id);
}
