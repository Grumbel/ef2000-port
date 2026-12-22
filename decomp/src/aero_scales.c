/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Per-frame aerodynamic scale factors of the flight model. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = EF_U32(src + 4u);
}

/* 0x000e6e58, 674 bytes. Update the flight model's derived factors.
 * The ramp 0x432bd8 is zero below the threshold 0x432bb8, the full value
 * 0x432bb0 at or above 0x432bc0 and follows a half sine between them; it
 * is added to 0x432bd0 into 0x432c60. Mode 2 (0x43399e) forces the
 * geometry rebuild (0x109ec0, 0x10a220). Without the flag 0x43397f the
 * factors are copied from their fixed defaults; otherwise they are
 * computed from the dynamic pressure terms 0x432da0/0x432da8, the load
 * factor 0x432200 and the reference values at 0x433040..0x43306c. */
void update_aero_scales_e6e58(void)
{
    double q;
    double t;

    g_model_aero_seed[90] = 0u;
    g_model_aero_seed[91] = 0u;
    if (g_control_sink_angle_limit > EF_F64(0x00432bb8u)) {
        copy_double(0x00432bd8u, 0x00432bb0u);
        if (g_control_sink_angle_limit < EF_F64(0x00432bc0u))
            EF_F64(0x00432bd8u) =
                (1.0 + sin_b45ac(((g_control_sink_angle_limit - EF_F64(0x00432bb8u)) * EF_F64(0x00190becu) /
                                        (EF_F64(0x00432bc0u) - EF_F64(0x00432bb8u)) +
                                        EF_F64(0x00190bf4u)) *
                                       EF_F64(0x00190bfcu))) *
                EF_F64(0x00432bb0u);
    }
    EF_F64(0x00432c60u) = EF_F64(0x00432bd0u) + EF_F64(0x00432bd8u);
    if (EF_U8(0x0043399eu) == 2u)
        g_model_mode_flags[29] = 1u;
    if (g_model_mode_flags[29] != 0u) {
        derive_geometry_records_109ec0();
        update_flight_coefficients_10a220();
    }
    if (g_control_dynamic_mode == 0u) {
        copy_double(0x00432be8u, 0x00432ba8u);
        copy_double(0x00432cb0u, 0x00432c68u);
        copy_double(0x00432b78u, 0x00432b80u);
        copy_double(0x00432b20u, 0x00432a40u);
        copy_double(0x00432b40u, 0x00432ac0u);
        return;
    }
    q = g_control_dynamic_pressure * EF_F64(0x00190c0cu) * (1.0 + g_control_speed) * g_control_reference_area;
    g_model_aero_seed[94] = 0u;
    g_model_aero_seed[95] = 0u;
    q = square_double_b3fd0(g_control_pitch_arm) * q;
    g_control_pitch_feedback = -pow_b3fec(10.0, 12.0) / q;
    if (g_control_height_limit_enabled != 0u)
        copy_double(0x00432b78u, 0x00432b80u);
    g_control_measured_lift = g_control_target_lift;
    EF_F64(0x00432390u) =
        (EF_F64(0x00432c88u) * g_control_lift_gain_scale + EF_F64(0x00432c20u) -
         (g_control_lift_gain_scale * g_control_lift_gain + g_control_lift_offset)) /
        g_control_target_lift;
    t = (1.0 + g_control_speed) * g_control_dynamic_pressure * g_control_reference_area;
    g_control_directional_derivative =
        EF_F64(0x00432f30u) * EF_F64(0x00190c14u) / (square_double_b3fd0(g_control_yaw_arm) * t);
    t = square_double_b3fd0(1.0 + g_control_speed) * g_control_dynamic_pressure;
    g_control_lateral_base = EF_F64(0x00432da8u) * EF_F64(0x00190c1cu) / t;
    g_control_lateral_derivative =
        EF_F64(0x00432da8u) * EF_F64(0x00190c24u) / ((1.0 + g_control_speed) * g_control_dynamic_pressure);
}
