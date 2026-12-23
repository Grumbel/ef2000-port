/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The aerodynamic coefficients of the flight model. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define SIX 6.0

/* 0x10a220, 849 bytes. Derive the lift, drag and moment coefficients
 * from the planforms of the wing, tailplane and fin at the current Mach
 * number, then take the wing's area, span and chord as the reference
 * measures. Most helpers get 6.0 as a trailing, unused argument. */
void update_flight_coefficients_10a220(void)
{
    ef_addr32 wing = ef_guest_address(g_wing_planform);
    ef_addr32 tailplane = ef_guest_address(g_tailplane_planform);
    ef_addr32 fin = ef_guest_address(g_fin_planform);
    ef_addr32 wing_box = ef_guest_address(g_wing_box);
    ef_addr32 fin_box = ef_guest_address(g_fin_box);
    ef_addr32 tailplane_box = ef_guest_address(g_tailplane_box);
    ef_addr32 flap_stations = ef_guest_address(g_flap_stations);
    ef_addr32 elevator_stations = ef_guest_address(g_elevator_stations);
    ef_addr32 rudder_stations = ef_guest_address(g_rudder_stations);
    ef_addr32 flap_chord = ef_guest_address(&g_flap_chord_ratio);
    ef_addr32 elevator_chord = ef_guest_address(&g_elevator_chord_ratio);
    ef_addr32 rudder_chord = ef_guest_address(&g_rudder_chord_ratio);
    double mach = g_mach_number;

    g_induced_drag_factor = ratio_inverse_11bb80(wing, mach, SIX);
    g_pitch_per_pitch_rate = profile_diff_clamped_11b950(wing, tailplane, mach, SIX);
    g_lift_per_alpha = ratio_formula_11b134(wing, mach, SIX);
    g_lift_per_alpha_rate = profile_mix_11b3c8(wing, wing_box, mach, SIX);
    g_lift_per_flap = profile_term_11b5a8(wing_box, wing, flap_stations, flap_chord, mach, SIX);
    g_pitch_per_alpha = profile_sum_11b6bc(wing, tailplane);
    g_zero_alpha_pitch = level_below_11b694(wing, g_flap_zero_alpha_lift);
    g_pitch_per_elevator = profile_ratio_11b644(wing, tailplane_box, tailplane,
                                                elevator_stations, elevator_chord, mach, SIX);
    g_roll_per_roll_rate = falloff_scaled_11bc40(wing, wing_box, mach);
    g_roll_per_aileron = surface_coefficient_delta_11bdc0(wing, flap_chord, flap_stations, mach,
                                                          SIX);
    g_roll_per_sideslip = ratio_rotated_11baf8(wing, fin, fin_box, mach, SIX, g_angle_of_attack);
    g_roll_per_rudder = scaled_ratio_11bfc8(rudder_chord, mach, SIX);
    g_yaw_per_sideslip = ratio_offset_11bab4(wing, fin, mach, SIX);
    g_yaw_per_yaw_rate = ratio_combo_sum_11bf28(wing, fin, fin_box, mach, SIX, 0x00432c50u,
                                                g_lift_coefficient, g_zero_lift_drag);
    g_yaw_per_rudder = profile_ratio_11bf78(wing, fin_box, fin, rudder_chord, rudder_stations,
                                            mach, SIX);
    g_side_per_sideslip = ratio_sum_11ba7c(wing, fin, ef_guest_address(g_fuselage_measures),
                                           mach, SIX);
    g_side_per_rudder = profile_term_ratio_11b9ac(wing, fin_box, fin, rudder_chord,
                                                  rudder_stations, mach, SIX);
    g_wing_area = g_wing_planform[0];
    g_wing_span = g_wing_planform[1];
    g_wing_chord = g_wing_planform[2];
}
