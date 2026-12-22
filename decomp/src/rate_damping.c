/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Integrating the flight model's angular accelerations with damping. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <math.h>

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define TIME_STEP 0x004330d0u
#define LOAD_FACTOR 0x00432200u
#define FROZEN 0x0043399cu
#define DAMPED 0x0043397fu
#define LOCKED 0x0043397cu
#define RATE_LIMITED 0x0043398cu

static void zero_double(ef_addr32 a)
{
    EF_U32(a) = 0u;
    EF_U32(a + 4u) = 0u;
}

static void set_high(ef_addr32 a, uint32_t high)
{
    EF_U32(a) = 0u;
    EF_U32(a + 4u) = high;
}

/* Relax RATE towards TARGET by exp(factor * dt / 2) and clear its
 * acceleration, when unlocked, above load factor 10 and factor / limit
 * is below -1. */
static void relax_rate(double factor, double limit, ef_addr32 rate, ef_addr32 accel, ef_addr32 target)
{
    double e;

    if (EF_U8(LOCKED) != 0u || !(EF_F64(LOAD_FACTOR) > EF_F64(0x00195098u)))
        return;
    if (factor / limit >= EF_F64(0x001950a0u))
        return;
    e = guest_fn_dcb96_x(factor * EF_F64(TIME_STEP) * EF_F64(0x00195088u));
    zero_double(accel);
    EF_F64(rate) = (1.0 - e) * EF_F64(target) + e * EF_F64(rate);
}

/* 0x00109b20, 685 bytes. Advance the angular accelerations
 * 0x4322a8..0x4322b8 by their jerks below load factor 2000 (zero them when
 * frozen), then the rates 0x432338..0x432348 by their accelerations. With
 * damping enabled (0x43397f) the first two rates relax exponentially
 * towards 0x432890 and 0x432940 with factors from the dynamic pressure,
 * and a vanishing first rate is cleared. Locked and rate-limited flight
 * clamps the second rate to +-0.25. */
void integrate_angular_rates_109b20(void)
{
    double pressure;
    double step;
    double factor;

    if (EF_U8(FROZEN) != 0u) {
        zero_double(0x004322a8u);
        zero_double(0x004322b0u);
        zero_double(0x004322b8u);
    } else if (!(EF_F64(LOAD_FACTOR) >= EF_F64(0x00195080u))) {
        EF_F64(0x004322a8u) = EF_F64(0x00432360u) * EF_F64(TIME_STEP) + EF_F64(0x004322a8u);
        EF_F64(0x004322b0u) = EF_F64(0x00432368u) * EF_F64(TIME_STEP) + EF_F64(0x004322b0u);
        g_approach_vertical_speed = EF_F64(TIME_STEP) * EF_F64(0x00432370u) + g_approach_vertical_speed;
    }
    g_control_roll_rate = EF_F64(0x00432398u) * EF_F64(TIME_STEP) + g_control_roll_rate;
    g_control_pitch_rate = EF_F64(0x004323a0u) * EF_F64(TIME_STEP) + g_control_pitch_rate;
    g_control_yaw_rate = EF_F64(TIME_STEP) * EF_F64(0x004323a8u) + g_control_yaw_rate;
    if (EF_U8(DAMPED) != 0u) {
        pressure = g_control_dynamic_pressure * EF_F64(0x00195088u) * EF_F64(LOAD_FACTOR) * g_control_reference_area;
        step = EF_F64(TIME_STEP) * EF_F64(0x00195090u);
        factor = square_double_b3fd0(g_control_yaw_arm) * pressure / EF_F64(0x00432f30u) *
                 g_control_directional_derivative;
        relax_rate(factor, step, 0x00432338u, 0x00432398u, 0x00432890u);
        factor = square_double_b3fd0(g_control_pitch_arm) * pressure / EF_F64(0x00432ce0u) *
                 g_control_pitch_feedback;
        relax_rate(factor, step, 0x00432340u, 0x004323a0u, 0x00432940u);
        if (!(fabs(g_control_roll_rate) >= EF_F64(0x001950a8u)))
            zero_double(0x00432338u);
    }
    if (EF_U8(LOCKED) != 0u && EF_U8(RATE_LIMITED) != 0u) {
        if (g_control_pitch_rate > EF_F64(0x001950b0u))
            set_high(0x00432340u, 0x3fd00000u);
        if (!(g_control_pitch_rate >= EF_F64(0x001950b8u)))
            set_high(0x00432340u, 0xbfd00000u);
    }
}
