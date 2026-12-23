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
#define FIXED_MATRIX 0x001a5bc0u /* 9 dwords */
#define VIEW_MATRIX 0x00433f08u  /* 9 dwords */
#define VIEW_ANGLES 0x00127d3cu  /* 3 words */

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
            offset[0] = 3.483428571428572;
            offset[1] = -1.068251428571429;
        } else if (model == 0x20u) {
            offset[1] = -3.0;
        }
    }
    scale = EF_F64(MATRIX_SCALE);
    EF_S32(FIXED_MATRIX) = fixed(g_player_attitude_11 * scale);
    EF_S32(FIXED_MATRIX + 4u) = fixed(g_player_attitude_12 * scale);
    EF_S32(FIXED_MATRIX + 8u) = fixed(g_player_attitude_10 * scale);
    EF_S32(FIXED_MATRIX + 12u) = fixed(g_player_attitude_21 * scale);
    EF_S32(FIXED_MATRIX + 16u) = fixed(g_player_attitude_22 * scale);
    EF_S32(FIXED_MATRIX + 20u) = fixed(g_player_attitude_20 * scale);
    EF_S32(FIXED_MATRIX + 24u) = fixed(g_player_attitude_01 * scale);
    EF_S32(FIXED_MATRIX + 28u) = fixed(g_player_attitude_02 * scale);
    EF_S32(FIXED_MATRIX + 32u) = fixed(g_player_attitude_00 * scale);
    position_scale = EF_F64(POSITION_SCALE);
    g_player_eye_x = (float)((g_player_attitude_00 * offset[0] + g_player_position[0] +
                             g_player_attitude_02 * offset[1]) * position_scale);
    g_player_eye_y = (float)((g_player_attitude_10 * offset[0] + g_player_position[1] +
                             g_player_attitude_12 * offset[1]) * position_scale);
    g_player_eye_z = (float)((g_player_attitude_20 * offset[0] + g_player_position[2] +
                             g_player_attitude_22 * offset[1]) * position_scale);
    for (i = 0; i < 9u; ++i)
        EF_U32(VIEW_MATRIX + i * 4u) = EF_U32(FIXED_MATRIX + i * 4u);
    g_player_x = store_integer(truncate_9d72c(g_player_eye_y));
    g_player_height = store_integer(truncate_9d72c(g_player_eye_z));
    g_player_y = store_integer(truncate_9d72c(g_player_eye_x));
    angle_scale = EF_F64(ANGLE_SCALE);
    g_view_pitch = (uint16_t)store_integer(truncate_9d72c(-g_player_pitch_angle * scale * angle_scale));
    EF_U16(VIEW_ANGLES + 2u) = (uint16_t)store_integer(truncate_9d72c(g_player_heading_angle * scale * angle_scale));
    EF_U16(VIEW_ANGLES + 4u) = (uint16_t)store_integer(truncate_9d72c(-g_player_roll_angle * scale * angle_scale));
}
