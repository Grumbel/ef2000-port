/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Integrating the flight model's body rates into the attitude angles. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define TIME_STEP 0x004330d0u
#define HALF 0x0018f8ecu
#define RATE_FLOOR 0x0018f8f4u
#define PAUSED 0x00420a80u
#define FROZEN 0x0043399cu
#define ATTITUDE_MODE 0x0043399du

/* 0x000d6090, 679 bytes. Advance the body rates 0x432320..0x432330 by
 * their accelerations (rate * dt - jerk * dt^2 / 2) unless paused or
 * frozen, clamping the last one at -100000. Then subtract the damping
 * terms from the rates and convert them into angle rates: in mode 1
 * (0x43399d) for the angles 0x4321f0/0x432288/0x432220, otherwise for the
 * Euler angles 0x4321f8/0x432298/0x432230 (skipped when frozen), and
 * finish with the mode update 0xe9c00. */
void integrate_attitude_d6090(void)
{
    double rate[3];
    double s;
    double c;
    double u;
    double t;
    double sec;

    if (EF_U8(PAUSED) == 0u && EF_U8(FROZEN) == 0u) {
        g_approach_aircraft_position[0] = EF_F64(0x004322a8u) * EF_F64(TIME_STEP) -
                              EF_F64(0x00432360u) * EF_F64(TIME_STEP) * EF_F64(TIME_STEP) * EF_F64(HALF) +
                              g_approach_aircraft_position[0];
        g_approach_aircraft_position[1] = EF_F64(0x004322b0u) * EF_F64(TIME_STEP) -
                              EF_F64(0x00432368u) * EF_F64(TIME_STEP) * EF_F64(TIME_STEP) * EF_F64(HALF) +
                              g_approach_aircraft_position[1];
        g_approach_aircraft_position[2] = g_approach_vertical_speed * EF_F64(TIME_STEP) -
                              EF_F64(0x00432370u) * EF_F64(TIME_STEP) * EF_F64(TIME_STEP) * EF_F64(HALF) +
                              g_approach_aircraft_position[2];
        if (!(g_approach_aircraft_position[2] >= EF_F64(RATE_FLOOR))) {
            g_model_motion_seed[106] = 0u;
            g_model_motion_seed[107] = 0xc0f86a00u;
        }
    }
    rate[0] = g_control_roll_rate - EF_F64(0x00432398u) * EF_F64(TIME_STEP) * EF_F64(HALF);
    rate[1] = g_control_pitch_rate - EF_F64(0x004323a0u) * EF_F64(TIME_STEP) * EF_F64(HALF);
    rate[2] = g_control_yaw_rate - EF_F64(0x004323a8u) * EF_F64(TIME_STEP) * EF_F64(HALF);
    if (EF_U8(ATTITUDE_MODE) == 1u) {
        c = guest_fn_b45a2(EF_F64(0x004321f0u));
        s = guest_fn_b45ac(EF_F64(0x004321f0u));
        u = rate[1] * c + rate[0] * s;
        EF_F64(0x00432190u) = u / guest_fn_b45ac(EF_F64(0x00432288u));
        EF_F64(0x004321a0u) = rate[0] * c - rate[1] * s;
        t = rate[2] - u / guest_fn_b45fa(EF_F64(0x00432288u));
        EF_F64(0x004321e0u) = t;
        EF_F64(0x004321f0u) = t * EF_F64(TIME_STEP) + EF_F64(0x004321f0u);
        EF_F64(0x00432288u) = EF_F64(0x004321a0u) * EF_F64(TIME_STEP) + EF_F64(0x00432288u);
        EF_F64(0x00432220u) = EF_F64(TIME_STEP) * EF_F64(0x00432190u) + EF_F64(0x00432220u);
    } else {
        s = guest_fn_b45ac(g_control_roll_angle);
        c = guest_fn_b45a2(g_control_roll_angle);
        sec = 1.0 / guest_fn_b45a2(g_control_pitch_angle);
        EF_F64(0x00432280u) = rate[1] * s * sec + rate[2] * c * sec;
        EF_F64(0x00432250u) = rate[1] * c - rate[2] * s;
        t = guest_fn_b45fa(g_control_pitch_angle);
        EF_F64(0x004322a0u) = rate[0] + rate[1] * s * t + rate[2] * c * t;
        if (EF_U8(FROZEN) == 0u) {
            EF_F64(0x00432230u) = EF_F64(0x00432280u) * EF_F64(TIME_STEP) + EF_F64(0x00432230u);
            g_control_pitch_angle = EF_F64(0x00432250u) * EF_F64(TIME_STEP) + g_control_pitch_angle;
            g_control_roll_angle = EF_F64(TIME_STEP) * EF_F64(0x004322a0u) + g_control_roll_angle;
        }
    }
    update_mode_e9c00();
}
