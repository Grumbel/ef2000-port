/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placing an object (aircraft) at a position and attitude. */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Copy a double through the x87 like the original. */
static void fpu_copy(void *dst, const void *src);
#pragma aux fpu_copy = "fld qword ptr [eax]" "fstp qword ptr [edx]" \
    parm [edx] [eax] modify exact []
#ifdef EF_DECOMP_NATIVE
static void fpu_copy(void *dst, const void *src)
{
    memcpy(dst, src, 8);
}
#endif

/* Nonzero when *A and *B compare equal or unordered (the x87 ZF test). */
static uint8_t equal_or_unordered(const double *a, const double *b);
#pragma aux equal_or_unordered = "fld qword ptr [eax]" "fcomp qword ptr [edx]" \
    "fnstsw ax" "sahf" "sete al" parm [eax] [edx] value [al] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static uint8_t equal_or_unordered(const double *a, const double *b)
{
    return (uint8_t)(!(*a < *b) && !(*a > *b));
}
#endif

#define VIEWED_OBJECT_ID 0x001f71ceu
#define TERRAIN_ENABLED 0x00125847u
#define REPLAY_RECORDING 0x00127da9u
#define LOCAL_SLOT 0x001a666bu
#define GROUND_CLEARANCE 0x00186594u
#define KEEP_ALTITUDE 0x0018659cu
#define MODEL_TABLE 0x00128579u  /* 0xe5 bytes per model, ground height */
#define MODEL_SIZE 0xe5u

#define OBJ_NETWORK_ID 0x16u
#define OBJ_OWNER 0x18u
#define OBJ_PAGE 0x20u
#define OBJ_FLAGS 0x24u
#define OBJ_FLAGS2 0x26u
#define OBJ_POSITION 0x49u
#define OBJ_ANGLES 0x61u
#define OBJ_ACCEL_SCALE 0x91u
#define OBJ_KIND 0x16cu
#define OBJ_ALTITUDE 0x177u
#define OBJ_GROUNDED 0x18du
#define OBJ_MODEL 0xe9u

#define FLAG_ON_GROUND 0x40u
#define FLAG2_PLACED 0x10u
#define KIND_DRONE 0x0eu
#define NO_OWNER 0xff

#define STATE_FLYING 0u
#define STATE_PARKED 7u
#define STATE_TAXI 0xau
#define STATE_HANGAR 0xbu
#define STATE_CARRIER 0xcu

#define PAGE_LANDED 0x28u
#define PAGE_AIRBORNE 0x29u

/* For the two-seat models with terrain on, show the landed or airborne
 * page text and tell the other players about a locally owned aircraft. */
static void announce(ef_addr32 object, uint32_t page, int landed)
{
    uint8_t model = EF_U8(object + OBJ_MODEL);

    if ((model != 0x20u && model != 0x21u) || EF_U8(TERRAIN_ENABLED) == 0u)
        return;
    run_page_text_9e508(EF_S16(object + OBJ_PAGE), page);
    if (EF_U8(REPLAY_RECORDING) == 0u)
        return;
    if (EF_U16(object + OBJ_OWNER) != (uint16_t)EF_U8(LOCAL_SLOT) &&
        EF_S16(object + OBJ_OWNER) != NO_OWNER)
        return;
    if (landed)
        send_object_code_3a(EF_S16(object + OBJ_NETWORK_ID));
    else
        send_object_code_39(EF_S16(object + OBJ_NETWORK_ID));
}

static void copy_double_words(ef_addr32 dst, const double *src)
{
    EF_U32(dst) = ((const uint32_t *)src)[0];
    EF_U32(dst + 4u) = ((const uint32_t *)src)[1];
}

/* 0x0006d38c, 879 bytes. Place OBJECT at POSITION (3 doubles, the
 * height may be adjusted in place) with the given attitude angles,
 * acceleration scale and altitude, and switch it to STATE: 0 keeps it
 * flying; 7, 10, 11 and 12 park it on the ground at the model's gear
 * height (12 also resets its limit); any other state puts it in the air
 * at most GROUND_CLEARANCE above the terrain. An ALTITUDE equal to the
 * 0x18659c marker keeps the old altitude. If the object is the viewed
 * one, the flight model starts from it. RET 0x2c. */
void place_object_6d38c(int16_t object, ef_addr32 position, double angle_x, double angle_y,
                        double angle_z, double accel_scale, double altitude, uint32_t state)
{
    ef_addr32 aircraft;
    uint8_t keep_engines;
    uint8_t running;
    uint8_t mode;
    double terrain;
    double ceiling;

    keep_engines = 0u;
    aircraft = lookup_filtered_indexed_object(object);
    if (aircraft == 0u)
        return;
    copy_double_words(aircraft + OBJ_ACCEL_SCALE, &accel_scale);
    if (EF_U8(aircraft + OBJ_KIND) == KIND_DRONE)
        keep_engines = 1u;
    mode = (uint8_t)state;
    if (mode == STATE_FLYING) {
        running = 1u;
        announce(aircraft, PAGE_AIRBORNE, 0);
    } else {
        transition_indexed_object_state(object, mode);
        if (mode == STATE_PARKED || mode == STATE_HANGAR || mode == STATE_CARRIER ||
            mode == STATE_TAXI) {
            EF_U32(position + 16u) =
                EF_U32(MODEL_TABLE + (uint32_t)EF_U8(aircraft + OBJ_MODEL) * MODEL_SIZE);
            EF_U32(position + 20u) =
                EF_U32(MODEL_TABLE + (uint32_t)EF_U8(aircraft + OBJ_MODEL) * MODEL_SIZE + 4u);
            EF_U8(aircraft + OBJ_GROUNDED) = 1u;
            EF_U8(aircraft + OBJ_FLAGS) |= FLAG_ON_GROUND;
            EF_U32(aircraft + OBJ_ACCEL_SCALE) = 0u;
            EF_U32(aircraft + OBJ_ACCEL_SCALE + 4u) = 0u;
            running = mode == STATE_TAXI ? 1u : 0u;
            if (mode == STATE_CARRIER)
                reset_object_limit(object);
            announce(aircraft, PAGE_LANDED, 1);
        } else {
            EF_U8(aircraft + OBJ_FLAGS) &= (uint8_t)~FLAG_ON_GROUND;
            EF_U8(aircraft + OBJ_GROUNDED) = 0u;
            running = 1u;
            if (EF_U8(TERRAIN_ENABLED) != 0u)
                terrain = lookup_scaled_cell_7b040(position);
            else
                terrain = 0.0;
            ceiling = terrain + EF_F64(GROUND_CLEARANCE);
            if (EF_F64(position + 16u) > ceiling)
                EF_F64(position + 16u) = ceiling;
            announce(aircraft, PAGE_AIRBORNE, 0);
        }
        EF_U8(aircraft + OBJ_FLAGS2) |= FLAG2_PLACED;
    }
    if (!equal_or_unordered(&altitude, (const double *)ef_guest_memory_ptr(KEEP_ALTITUDE)))
        copy_double_words(aircraft + OBJ_ALTITUDE, &altitude);
    lower_object_limit(aircraft);
    fpu_copy(ef_guest_memory_ptr(aircraft + OBJ_POSITION), ef_guest_memory_ptr(position));
    EF_U32(aircraft + OBJ_POSITION + 8u) = EF_U32(position + 8u);
    EF_U32(aircraft + OBJ_POSITION + 12u) = EF_U32(position + 12u);
    copy_double_words(aircraft + OBJ_ANGLES, &angle_x);
    copy_double_words(aircraft + OBJ_ANGLES + 8u, &angle_y);
    copy_double_words(aircraft + OBJ_ANGLES + 16u, &angle_z);
    fpu_copy(ef_guest_memory_ptr(aircraft + OBJ_POSITION + 16u), ef_guest_memory_ptr(position + 16u));
    unit_rotation_matrix_7215c(object);
    store_fixed_point_state_73d50(object);
    if (object != EF_S16(VIEWED_OBJECT_ID))
        return;
    start_flight_79d18(position, angle_x, angle_y, angle_z, EF_F64(aircraft + OBJ_ACCEL_SCALE),
                       EF_F64(aircraft + OBJ_ALTITUDE), EF_U8(aircraft + OBJ_GROUNDED), running,
                       keep_engines);
}
