/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Publishing the cockpit view for the renderer. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

/* fistp of an already truncated value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

#define GROUP_SIZE 0xcau
#define NO_GROUP 0xff
#define MATRIX_SCALE 0x00187b5cu
#define POSITION_SCALE 0x00187b64u
#define ANGLE_SCALE 0x00187b6cu
#define POSITION 0x001a3020u     /* 3 doubles */
#define FIXED_MATRIX 0x001a5bc0u /* 9 dwords */
#define VIEW_MATRIX 0x00433f08u  /* 9 dwords */
#define VIEW_ANGLES 0x00127d3cu  /* 3 words */

/* The attitude matrix, row by row, as kept by the flight model. */
static const uint32_t attitude[9] = {
    0x001a2ec8u, 0x001a2ed0u, 0x001a2f90u,
    0x001a2f48u, 0x001a2f70u, 0x001a2f50u,
    0x001a2f78u, 0x001a2f88u, 0x001a2f80u,
};

static int32_t fixed(double value)
{
    return (int16_t)store_integer(truncate_9d72c(value));
}

/* 0x000799d4, 835 bytes. Convert the attitude matrix to fixed point for
 * the renderer and place the eye at the aircraft position, shifted by
 * the cockpit offset of the viewed group's model (forward/up in the
 * aircraft's frame); also publish the scaled attitude angles. */
void publish_view_799d4(void)
{
    double offset[2];
    double scale;
    double position_scale;
    double angle_scale;
    ef_addr32 group;
    uint8_t model;
    unsigned i;

    offset[0] = 0.0;
    offset[1] = 0.0;
    if (g_active_group != NO_GROUP) {
        group = g_group_table + (uint32_t)((int32_t)g_active_group * GROUP_SIZE);
        model = EF_U8(group + 0x19u);
        if (model == 0u) {
            ((uint32_t *)&offset[0])[0] = 0xcc81e6d8u; /* 3.4834 */
            ((uint32_t *)&offset[0])[1] = 0x400bde0fu;
            ((uint32_t *)&offset[1])[0] = 0xcf59e9c0u; /* -1.0683 */
            ((uint32_t *)&offset[1])[1] = 0xbff1178eu;
        } else if (model == 0x20u) {
            offset[1] = -3.0;
        }
    }
    scale = EF_F64(MATRIX_SCALE);
    for (i = 0; i < 9u; ++i)
        EF_S32(FIXED_MATRIX + i * 4u) = fixed(EF_F64(attitude[i]) * scale);
    position_scale = EF_F64(POSITION_SCALE);
    g_player_eye_x = (float)((EF_F64(attitude[8]) * offset[0] + g_grid_reference_position[0] +
                             EF_F64(attitude[7]) * offset[1]) * position_scale);
    g_player_eye_y = (float)((EF_F64(attitude[2]) * offset[0] + EF_F64(POSITION + 8u) +
                             EF_F64(attitude[1]) * offset[1]) * position_scale);
    g_player_eye_z = (float)((EF_F64(attitude[5]) * offset[0] + EF_F64(POSITION + 16u) +
                             EF_F64(attitude[4]) * offset[1]) * position_scale);
    for (i = 0; i < 9u; ++i)
        EF_U32(VIEW_MATRIX + i * 4u) = EF_U32(FIXED_MATRIX + i * 4u);
    g_player_x = store_integer(truncate_9d72c(g_player_eye_y));
    g_player_height = store_integer(truncate_9d72c(g_player_eye_z));
    g_player_y = store_integer(truncate_9d72c(g_player_eye_x));
    angle_scale = EF_F64(ANGLE_SCALE);
    g_view_pitch = (uint16_t)store_integer(truncate_9d72c(-g_saved_flight_angle_y * scale * angle_scale));
    EF_U16(VIEW_ANGLES + 2u) = (uint16_t)store_integer(truncate_9d72c(g_saved_flight_angle_x * scale * angle_scale));
    EF_U16(VIEW_ANGLES + 4u) = (uint16_t)store_integer(truncate_9d72c(-g_saved_flight_angle_z * scale * angle_scale));
}
