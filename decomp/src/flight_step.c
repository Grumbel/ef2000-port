/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* One step of the flight model's air data: body velocities, angle of
 * attack and sideslip, airspeeds and Mach number. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define WIND 0x00432028u            /* vector */
#define VELOCITY 0x004322a8u        /* world vector */
#define AIR_BODY 0x004322c8u        /* air-relative body vector u, v, w */
#define BODY_VELOCITY 0x004322e8u   /* body vector */
#define ATTITUDE 0x00464480u        /* matrix */
#define BODY_RATES 0x00432330u      /* p, q, r */
#define RATE_TERMS 0x00432378u      /* used with q and r for the alpha rate */
#define CLIMB_RATE 0x00432270u
#define TRACK 0x00432208u
#define ALPHA 0x00432c28u
#define ALPHA_RATE 0x00432c90u
#define SIDESLIP 0x00432c48u
#define AIRSPEED_SQUARED 0x00432278u
#define AIRSPEED 0x00432200u
#define EQUIVALENT_AIRSPEED 0x00432210u
#define GROUND_SPEED 0x00432218u
#define HORIZONTAL_SPEED 0x00432238u
#define AIR_DENSITY 0x00432da0u
#define SPEED_OF_SOUND 0x00432d98u
#define MACH 0x00432ad8u
#define FLIGHT_TIME 0x00431fd0u
#define TIME_STEP 0x004330d0u
#define TOTAL_MASS 0x00433050u

#define KILO 0x00190b7cu            /* 0.001 */
#define MINUS_KILO 0x00190b84u      /* -0.001 */
#define TRACK_MIN_SPEED 0x00190b8cu /* 5.0 */
#define DENSITY_RATIO 0x00190b94u   /* 1 / 1.225 */
#define MACH_LIMIT 0x00190b9cu      /* 6.0 */

#define X 0u
#define Y 8u
#define Z 16u

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = EF_U32(src + 4u);
}

static void update_alpha(void)
{
    double u = EF_F64(AIR_BODY + X);
    double p = EF_F64(BODY_RATES + Z);
    double pitch_term;
    double yaw_term;
    double alpha;
    double c;
    double s;

    EF_F64(ALPHA) = guest_fn_dc1e9_st(EF_F64(AIR_BODY + Z), u);
    pitch_term = EF_F64(RATE_TERMS) - p * EF_F64(AIR_BODY + Z) +
                 EF_F64(BODY_RATES + Z + Y) * EF_F64(AIR_BODY + Y);
    yaw_term = EF_F64(RATE_TERMS + Z) - EF_F64(BODY_RATES + Y) * EF_F64(AIR_BODY + Y) +
               p * EF_F64(AIR_BODY + X);
    alpha = EF_F64(ALPHA);
    c = guest_fn_b45a2(alpha);
    s = guest_fn_b45ac(alpha);
    EF_F64(ALPHA_RATE) = (yaw_term * c - pitch_term * s) * (c / EF_F64(AIR_BODY + X));
    EF_F64(SIDESLIP) = guest_fn_dc1e9_st(EF_F64(AIR_BODY + Y), EF_F64(AIR_BODY + X));
}

/* 0x000e6990, 706 bytes. Load the inputs, transform the air-relative
 * and ground velocities into the body frame and derive the climb rate,
 * ground track, alpha and its rate, sideslip, airspeeds and Mach number;
 * then advance the clock and update the aero scales and stores. */
void update_air_data_e6990(void)
{
    uint32_t air[6];
    ef_addr32 relative = ef_guest_address(air);
    double sum;
    double horizontal;
    double mach;

    load_flight_inputs_e70fc();
    sub_vectors_doubles(relative, VELOCITY, WIND);
    matrix_transpose_mul_vector_b4508(AIR_BODY, relative, ATTITUDE);
    matrix_transpose_mul_vector_b4508(BODY_VELOCITY, VELOCITY, ATTITUDE);
    EF_F64(CLIMB_RATE) = -EF_F64(BODY_RATES) * EF_F64(KILO);
    if (0.0 > EF_F64(CLIMB_RATE)) {
        EF_U32(CLIMB_RATE) = 0u;
        EF_U32(CLIMB_RATE + 4u) = 0u;
    }
    if ((EF_F64(VELOCITY + X) > EF_F64(KILO) || !(EF_F64(VELOCITY + X) >= EF_F64(MINUS_KILO))) &&
        EF_F64(BODY_VELOCITY + X) > EF_F64(TRACK_MIN_SPEED))
        EF_F64(TRACK) = guest_fn_dc1e9_st(EF_F64(VELOCITY + Y), EF_F64(VELOCITY + X));
    g_approach_heading = EF_F64(0x00432230u);
    copy_double(0x00432228u, 0x00432298u);
    copy_double(0x00432290u, 0x004321f8u);
    EF_F64(TOTAL_MASS) = EF_F64(0x00433048u) + EF_F64(0x00432f58u) + EF_F64(0x00432f50u);
    if (!(1.0 >= guest_fn_b427c_x(EF_F64(AIR_BODY + X)))) {
        update_alpha();
    } else {
        EF_U32(ALPHA) = 0u;
        EF_U32(ALPHA + 4u) = 0u;
        EF_U32(ALPHA_RATE) = 0u;
        EF_U32(ALPHA_RATE + 4u) = 0u;
        EF_U32(SIDESLIP) = 0u;
        EF_U32(SIDESLIP + 4u) = 0u;
    }
    update_atmosphere_e6c54();
    sum = EF_F64(AIR_BODY + Y) * EF_F64(AIR_BODY + Y) + EF_F64(AIR_BODY + X) * EF_F64(AIR_BODY + X) +
          EF_F64(AIR_BODY + Z) * EF_F64(AIR_BODY + Z);
    EF_F64(AIRSPEED_SQUARED) = sum;
    EF_F64(AIRSPEED) = guest_fn_a4470(sum);
    EF_F64(EQUIVALENT_AIRSPEED) =
        guest_fn_a4470(EF_F64(AIR_DENSITY) * EF_F64(DENSITY_RATIO)) * EF_F64(AIRSPEED);
    horizontal = EF_F64(VELOCITY + Y) * EF_F64(VELOCITY + Y) + EF_F64(VELOCITY + X) * EF_F64(VELOCITY + X);
    EF_F64(GROUND_SPEED) = guest_fn_a4470(EF_F64(VELOCITY + Z) * EF_F64(VELOCITY + Z) + horizontal);
    EF_F64(HORIZONTAL_SPEED) = guest_fn_a4470(horizontal);
    mach = EF_F64(AIRSPEED) / EF_F64(SPEED_OF_SOUND);
    EF_F64(MACH) = mach;
    if (mach > EF_F64(MACH_LIMIT)) {
        EF_U32(MACH) = 0u;
        EF_U32(MACH + 4u) = 0x40180000u;
    }
    EF_F64(FLIGHT_TIME) = EF_F64(TIME_STEP) + EF_F64(FLIGHT_TIME);
    update_aero_scales_e6e58();
    update_stock_e6d78();
}
