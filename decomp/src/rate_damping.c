/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Integrating the flight model's angular accelerations with damping. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <math.h>

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))


/* Relax RATE towards TARGET by exp(factor * dt / 2) and clear its
 * acceleration, when airborne, faster than 10 and with factor / limit
 * below -1. */
static void relax_rate(double factor, double limit, double *rate, double *accel, const double *target)
{
    double e;

    if (g_model_on_ground != 0u || !(g_airspeed > 10.0))
        return;
    if (factor / limit >= -1.0)
        return;
    e = guest_fn_dcb96_x(factor * g_flight_control_time_step * 0.5);
    *accel = 0.0;
    *rate = (1.0 - e) * *target + e * *rate;
}

/* 0x00109b20, 685 bytes. Advance the velocity by its acceleration below
 * airspeed 2000 (stop when frozen), then the body rates by theirs. With
 * fly-by-wire the roll and pitch rates relax exponentially towards the
 * demanded ones, and a vanishing roll rate is cleared. On the ground with
 * the gear down the pitch rate stays within +-0.25. */
void integrate_velocity_and_rates_109b20(void)
{
    double pressure;
    double step;
    double factor;

    if (g_flight_model_frozen != 0u) {
        g_flight_velocity[0] = 0.0;
        g_flight_velocity[1] = 0.0;
        g_flight_velocity[2] = 0.0;
    } else if (!(g_airspeed >= 2000.0)) {
        g_flight_velocity[0] = g_world_acceleration[0] * g_flight_control_time_step + g_flight_velocity[0];
        g_flight_velocity[1] = g_world_acceleration[1] * g_flight_control_time_step + g_flight_velocity[1];
        g_flight_velocity[2] = g_flight_control_time_step * g_world_acceleration[2] + g_flight_velocity[2];
    }
    g_roll_rate = g_roll_acceleration * g_flight_control_time_step + g_roll_rate;
    g_pitch_rate = g_pitch_acceleration * g_flight_control_time_step + g_pitch_rate;
    g_yaw_rate = g_flight_control_time_step * g_yaw_acceleration + g_yaw_rate;
    if (g_fly_by_wire != 0u) {
        pressure = g_air_density * 0.5 * g_airspeed * g_wing_area;
        step = g_flight_control_time_step * 2.0;
        factor = square_double_b3fd0(g_wing_span) * pressure / g_roll_inertia *
                 g_fbw_roll_per_roll_rate;
        relax_rate(factor, step, &g_roll_rate, &g_roll_acceleration, &g_roll_rate_demand);
        factor = square_double_b3fd0(g_wing_chord) * pressure / g_pitch_inertia *
                 g_fbw_pitch_per_pitch_rate;
        relax_rate(factor, step, &g_pitch_rate, &g_pitch_acceleration, &g_pitch_rate_demand);
        if (!(fabs(g_roll_rate) >= 1e-20))
            g_roll_rate = 0.0;
    }
    if (g_model_on_ground != 0u && g_model_gear_down != 0u) {
        if (g_pitch_rate > 0.25)
            g_pitch_rate = 0.25;
        if (!(g_pitch_rate >= -0.25))
            g_pitch_rate = -0.25;
    }
}
