/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Keeping a parked aircraft on its carrier's deck. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_OBJECT_ID 0x001f71cau
#define DECK_CLOCK 0x00127d92u
#define DECK_CLOCK_SCALE 0x00186a89u
#define DECK_HEAVE 0x001f7188u
#define DECK_HEAVE_SCALE 0x00186a91u
#define CARRIER_CLASSES 0x001f8918u  /* 25-byte records, byte 0 = class */
#define CARRIER_CLASS_SIZE 25u
#define DECK_SPOTS 0x0012a6cdu       /* 73 bytes per class, 3 doubles per spot */
#define DECK_SPOT_SIZE 73u
#define MODEL_TABLE 0x001285f5u      /* 0xe5 bytes per model */
#define MODEL_SIZE 0xe5u

#define OBJ_POSITION 0x49u
#define OBJ_ANGLES 0x61u
#define OBJ_ACCEL_SCALE 0x91u
#define OBJ_MATRIX 0xa1u
#define OBJ_ALTITUDE 0x177u
#define OBJ_CARRIER 0x188u
#define OBJ_CARRIER_SLOT 0x187u
#define OBJ_SPOT 0x18bu
#define OBJ_MODEL 0xe9u

/* Flight-model matrix slots for the object's matrix, in object order. */
static const uint32_t flight_matrix[9] = {
    0x001a2f80u, 0x001a2f78u, 0x001a2f88u,
    0x001a2f90u, 0x001a2ec8u, 0x001a2ed0u,
    0x001a2f50u, 0x001a2f48u, 0x001a2f70u,
};

static void copy_double_words(ef_addr32 dst, ef_addr32 src)
{
    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = EF_U32(src + 4u);
}

/* 0x000725dc, 787 bytes. Put aircraft OBJECT back on its deck spot: the
 * spot offset of the carrier's class minus the aircraft model's gear
 * offset, rotated by the carrier's attitude, plus the carrier position;
 * the altitude follows the deck heave. For the player's aircraft the
 * flight model takes over the new attitude and the view is refreshed. */
void park_on_carrier_725dc(int16_t object)
{
    ef_addr32 aircraft;
    ef_addr32 carrier;
    ef_addr32 spot;
    ef_addr32 model;
    double offset[3];
    double position[3];
    unsigned i;

    aircraft = lookup_filtered_indexed_object(object);
    if (aircraft == 0u)
        return;
    carrier = lookup_filtered_indexed_object(EF_S16(aircraft + OBJ_CARRIER));
    if (carrier == 0u)
        return;
    EF_F64(DECK_HEAVE) = (double)(int32_t)EF_U16(DECK_CLOCK) * EF_F64(DECK_CLOCK_SCALE);
    spot = DECK_SPOTS +
           (uint32_t)EF_U8(EF_U32(CARRIER_CLASSES) +
                           (uint32_t)EF_U8(carrier + OBJ_CARRIER_SLOT) * CARRIER_CLASS_SIZE) *
               DECK_SPOT_SIZE +
           (uint32_t)EF_U8(aircraft + OBJ_SPOT) * 24u;
    model = MODEL_TABLE + (uint32_t)EF_U8(aircraft + OBJ_MODEL) * MODEL_SIZE;
    for (i = 0; i < 3u; ++i)
        offset[i] = EF_F64(spot + i * 8u) - EF_F64(model + i * 8u);
    mul_object_matrix_vector((ef_addr32)(uintptr_t)position, (ef_addr32)(uintptr_t)offset,
                             EF_S16(aircraft + OBJ_CARRIER));
    for (i = 0; i < 3u; ++i)
        position[i] += EF_F64(carrier + OBJ_POSITION + i * 8u);
    guest_fn_6d38c(object, (ef_addr32)(uintptr_t)position, EF_F64(carrier + OBJ_ANGLES),
                   EF_F64(carrier + OBJ_ANGLES + 8u), EF_F64(carrier + OBJ_ANGLES + 16u),
                   EF_F64(carrier + OBJ_ACCEL_SCALE),
                   EF_F64(DECK_HEAVE) * EF_F64(DECK_HEAVE_SCALE) + EF_F64(aircraft + OBJ_ALTITUDE),
                   0u);
    if (object != EF_S16(PLAYER_OBJECT_ID))
        return;
    unit_rotation_matrix_7215c(object);
    for (i = 0; i < 9u; ++i)
        copy_double_words(flight_matrix[i], aircraft + OBJ_MATRIX + i * 8u);
    copy_double_words(0x001a2fb0u, aircraft + OBJ_ANGLES + 8u);
    copy_double_words(0x001a2fa0u, aircraft + OBJ_ANGLES);
    copy_double_words(0x001a2fd8u, aircraft + OBJ_ANGLES + 16u);
    publish_view_799d4();
}
