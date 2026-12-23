/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Per-frame aerodynamic scale factors of the flight model. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x000e6e58, 674 bytes. Update the coefficients that change with the
 * speed. The wave drag is zero below its first Mach number, full from its
 * second one and follows a half sine between them. Model 2, or changed
 * geometry, recomputes the planforms and coefficients. Without the
 * fly-by-wire control its target coefficients are the aircraft's own;
 * otherwise they are chosen for the present speed and air density. */
void update_aero_coefficients_e6e58(void)
{
    double q;
    double t;

    g_wave_drag = 0.0;
    if (g_mach_number > g_wave_drag_start_mach) {
        g_wave_drag = g_wave_drag_max;
        if (g_mach_number < g_wave_drag_full_mach)
            g_wave_drag =
                (1.0 + sin_b45ac(((g_mach_number - g_wave_drag_start_mach) * 3.0 /
                                        (g_wave_drag_full_mach - g_wave_drag_start_mach) +
                                        (-1.0)) *
                                       1.5707963268)) *
                g_wave_drag_max;
    }
    g_zero_lift_drag = g_subsonic_drag + g_wave_drag;
    if (g_flight_model_kind == 2u)
        g_model_geometry_changed = 1u;
    if (g_model_geometry_changed != 0u) {
        derive_geometry_records_109ec0();
        update_flight_coefficients_10a220();
    }
    if (g_fly_by_wire == 0u) {
        g_fbw_pitch_per_alpha = g_pitch_per_alpha;
        g_fbw_lift_per_alpha = g_lift_per_alpha;
        g_fbw_pitch_per_pitch_rate = g_pitch_per_pitch_rate;
        g_fbw_yaw_per_sideslip = g_yaw_per_sideslip;
        g_fbw_yaw_per_yaw_rate = g_yaw_per_yaw_rate;
        return;
    }
    q = g_air_density * 0.5 * (1.0 + g_airspeed) * g_wing_area;
    g_fbw_pitch_per_alpha = 0.0;
    q = square_double_b3fd0(g_wing_chord) * q;
    g_fbw_pitch_per_pitch_rate = -pow_b3fec(10.0, 12.0) / q;
    if (g_model_on_ground != 0u)
        g_fbw_pitch_per_pitch_rate = g_pitch_per_pitch_rate;
    g_fbw_lift_per_alpha = g_lift_per_alpha;
    g_stall_alpha =
        (g_lift_max_per_flap * g_full_flap_angle + g_clean_lift_coefficient_max -
         (g_full_flap_angle * g_lift_per_flap + g_zero_alpha_lift)) /
        g_lift_per_alpha;
    t = (1.0 + g_airspeed) * g_air_density * g_wing_area;
    g_fbw_roll_per_roll_rate =
        g_roll_inertia * -1280.0 / (square_double_b3fd0(g_wing_span) * t);
    t = square_double_b3fd0(1.0 + g_airspeed) * g_air_density;
    g_fbw_yaw_per_sideslip = g_sea_level_density * 5000.0 / t;
    g_fbw_yaw_per_yaw_rate =
        g_sea_level_density * -1000.0 / ((1.0 + g_airspeed) * g_air_density);
}
