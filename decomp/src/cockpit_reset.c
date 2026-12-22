/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resetting the viewpoint and flight state when a flight starts. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

#define VIEW_X 0x001a5becu          /* fixed point, 2048 units per cell */
#define VIEW_Y 0x001a5bf0u
#define VIEW_Z 0x001a5be8u
#define VIEW_MATRIX 0x001a5bc0u     /* 3x3 fixed point, 0x7fff = 1 */
#define EYE_X 0x001a5c00u
#define EYE_Y 0x001a5bb8u
#define EYE_Z 0x001a5bbcu
#define VIEW_ANGLES 0x00127d3cu     /* three u16 angles */
#define OBJECT_TABLE 0x0019bb58u
#define VIEWED_OBJECT 0x0019bb5cu   /* high word: object index, 0xff none */
#define OBJECT_SIZE 0xcau
#define ONE_FIXED 0x7fffu
#define CELL 2048
#define HALF_CELL 0x400

static const uint32_t unit_attitude[] = {
    0x001a2f80u, 0x001a2ec8u, 0x001a2f70u,
};
static const uint32_t zero_attitude[] = {
    0x001a2f78u, 0x001a2f88u, 0x001a2f90u, 0x001a2ed0u, 0x001a2f50u, 0x001a2f48u,
};
static const uint32_t zero_doubles[] = {
    0x001a2ed8u, 0x001a2ee0u, 0x001a2ee8u, 0x001a2ef8u, 0x001a2f00u, 0x001a2f08u,
    0x001a2eb0u, 0x001a2eb8u, 0x001a2ec0u, 0x001a30b0u, 0x001a3018u, 0x0012653cu,
    0x00126534u, 0x001a3118u, 0x001a3120u, 0x001a3128u,
};
static const uint32_t cleared_flags[] = {
    0x001a363du, 0x001a3631u, 0x001a362cu, 0x001a3632u, 0x001a362eu, 0x001a363bu,
};

static int32_t center_in_cell(int32_t value)
{
    return value / CELL * CELL + HALF_CELL;
}

static void set_double(uint32_t address, uint32_t high)
{
    EF_U32(address) = 0u;
    EF_U32(address + 4u) = high;
}

/* 0x00052f38, 781 bytes. Center the viewpoint in its map cell, reset the
 * view matrix and attitude to level, apply the stored view angles,
 * publish the eye position, reset the flight model, copy the viewed
 * object's angles (or the first object's) and clear the flight
 * accumulators and flags. */
void reset_cockpit_view_52f38(void)
{
    ef_addr32 object;
    int16_t viewed;
    uint32_t i;

    EF_U8(0x001a363au) = 0u;
    EF_S32(VIEW_X) = center_in_cell(EF_S32(VIEW_X));
    EF_S32(VIEW_Z) = center_in_cell(EF_S32(VIEW_Z));
    latch_tick_counter();
    for (i = 0u; i < 9u; ++i)
        EF_U32(VIEW_MATRIX + i * 4u) = (i % 4u) == 0u ? ONE_FIXED : 0u;
    for (i = 0u; i < sizeof unit_attitude / sizeof unit_attitude[0]; ++i)
        set_double(unit_attitude[i], 0x3ff00000u);
    for (i = 0u; i < sizeof zero_attitude / sizeof zero_attitude[0]; ++i)
        set_double(zero_attitude[i], 0u);
    update_scene_angle_second(VIEW_MATRIX, EF_U16(VIEW_ANGLES));
    update_scene_angle_first(VIEW_MATRIX, EF_U16(VIEW_ANGLES + 2u));
    update_scene_angle_third(VIEW_MATRIX, EF_U16(VIEW_ANGLES + 4u));
    EF_F32(EYE_X) = (float)EF_S32(VIEW_X);
    EF_U32(0x00127d70u) = 0u;
    EF_U32(0x00127d78u) = 0u;
    g_player_speed = 0u;
    EF_F32(EYE_Y) = (float)EF_S32(VIEW_Y);
    EF_U32(0x00127d74u) = 0u;
    EF_F32(EYE_Z) = (float)EF_S32(VIEW_Z);
    reset_flight_model_e78b4();
    viewed = (int16_t)(EF_S32(VIEWED_OBJECT) >> 16);
    object = EF_U32(OBJECT_TABLE);
    if (viewed != 0xff)
        object += (int32_t)viewed * OBJECT_SIZE;
    EF_U32(0x001a3034u) = 0u;
    EF_U32(0x001a3030u) = 0u;
    for (i = 0u; i < 16u; i += 4u)
        EF_U32(0x001a3020u + i) = EF_U32(object + 0x61u + i);
    clear_runtime_transient_counters();
    publish_view_799d4();
    EF_U8(0x001a362du) = 1u;
    for (i = 0u; i < sizeof zero_doubles / sizeof zero_doubles[0]; ++i)
        set_double(zero_doubles[i], 0u);
    for (i = 0u; i < sizeof cleared_flags / sizeof cleared_flags[0]; ++i)
        EF_U8(cleared_flags[i]) = 0u;
}
