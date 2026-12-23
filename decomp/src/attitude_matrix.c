/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The attitude matrix of the flight model. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe9c00, 214 bytes. Toggle the mode byte 0x43399d (hysteresis on a distance): in mode 1 run the first constraint solver 0xe9e7c on 0x464480 (six dwords from 0x4321f0, 0x4321f4, 0x432288, 0x43228c, 0x432220, 0x432224) and 0xe9f84 and clear the mode when |double at 0x432298| drops below the double 0x191494; otherwise run 0xe9cd8 (0x432230, 0x432234, 0x432298, 0x43229c, 0x4321f8, 0x4321fc) and 0xe9dcc and set the mode when |double at 0x432298| exceeds the double 0x19148c. */
void update_attitude_matrix_e9c00(void)
{
    double d;
    double limit;
    if (g_flight_attitude_mode == 1u) {
        guest_fn_e9e7c_x(ef_guest_address(g_attitude_matrix), g_model_motion_seed[26], g_model_motion_seed[27], g_model_motion_seed[64],
                         g_model_motion_seed[65], g_model_motion_seed[38], g_model_motion_seed[39]);
        derive_euler_angles_e9f84();
        d = g_pitch_angle;
        limit = 0.5235987756;
        if (abs_double_b427c(d) < limit)
            g_flight_attitude_mode = 0u;
    } else {
        guest_fn_e9cd8_x(ef_guest_address(g_attitude_matrix), g_model_motion_seed[42], g_model_motion_seed[43], g_model_motion_seed[68],
                         g_model_motion_seed[69], g_model_motion_seed[28], g_model_motion_seed[29]);
        derive_steep_angles_e9dcc();
        d = g_pitch_angle;
        limit = 1.0471975512;
        if (abs_double_b427c(d) > limit)
            g_flight_attitude_mode = 1u;
    }
}

/* 0xe9cd8, 243 bytes. Build the 3x3 rotation matrix of three angles A1, A2, A3 (stack doubles, ret 0x18) into the nine doubles at OUT (EAX), row major: with ci = cos(Ai), si = sin(Ai) the entries are c1*c2, c1*s2*s3 - s1*c3, c1*s2*c3 + s1*s3, s1*c2, s1*s2*s3 + c1*c3, s1*s2*c3 - c1*s3, -s2, s3*c2, c2*c3. */
void build_rotation_matrix_e9cd8(ef_addr32 out, double a1, double a2, double a3)
{
    double c1 = cos_b45a2(a1);
    double s1 = sin_b45ac(a1);
    double c2 = cos_b45a2(a2);
    double s2 = sin_b45ac(a2);
    double c3 = cos_b45a2(a3);
    double s3 = sin_b45ac(a3);
    double m[9];
    m[0] = c1 * c2;
    m[1] = (c1 * s2) * s3 - s1 * c3;
    m[2] = (c1 * s2) * c3 + s1 * s3;
    m[3] = s1 * c2;
    m[4] = (s1 * s2) * s3 + c1 * c3;
    m[5] = (s1 * s2) * c3 - c1 * s3;
    m[6] = -s2;
    m[7] = s3 * c2;
    m[8] = c2 * c3;
    memcpy(ef_guest_memory_ptr(out), m, sizeof m);
}

/* 0xe9dcc, 175 bytes. Derive the three steep attitude angles from the attitude matrix, its last element clamped to [-1, 1] in place. */
void derive_steep_angles_e9dcc(void)
{
    double a, b, c, d, v, lo;
    double r;
    a = g_attitude_matrix[0][2];
    b = g_attitude_matrix[1][2];
    r = atan2_b4620(a, -b);
    c = g_attitude_matrix[2][0];
    d = g_attitude_matrix[2][1];
    g_steep_precession_angle = r;
    r = atan2_b4620(c, d);
    g_steep_spin_angle = r;
    v = g_attitude_matrix[2][2];
    if (!(1.0 >= v)) {
        v = 1.0;
        g_attitude_matrix[2][2] = v;
    }
    v = g_attitude_matrix[2][2];
    lo = -1.0;
    if (!(v >= lo)) {
        g_attitude_matrix[2][2] = -1.0;
    }
    v = g_attitude_matrix[2][2];
    r = acos_neg_e7df4(v);
    g_steep_tilt_angle = r;
}

/* 0xe9f84, 177 bytes. Derive roll, heading and pitch from the attitude matrix, the sine of the pitch clamped to [-1, 1] in place. */
void derive_euler_angles_e9f84(void)
{
    double a, b, c, d, v, lo, r;
    a = g_attitude_matrix[2][1];
    b = g_attitude_matrix[2][2];
    r = atan2_b4620(a, b);
    g_roll_angle = r;
    c = g_attitude_matrix[1][0];
    d = g_attitude_matrix[0][0];
    r = atan2_b4620(c, d);
    g_heading_angle = r;
    v = g_attitude_matrix[2][0];
    if (!(1.0 >= v)) {
        g_attitude_matrix[2][0] = 1.0;
    }
    v = g_attitude_matrix[2][0];
    lo = -1.0;
    if (!(v >= lo)) {
        g_attitude_matrix[2][0] = -1.0;
    }
    v = g_attitude_matrix[2][0];
    r = asin_deb1a(-v);
    g_pitch_angle = r;
}

#ifdef EF_DECOMP_NATIVE
/* Callers pass the three angles of 0xe9cd8 as six stack dwords. */
void guest_fn_e9cd8_x(ef_addr32 obj, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5)
{
    uint64_t bits[3];
    double angle[3];

    bits[0] = (uint64_t)s1 << 32 | s0;
    bits[1] = (uint64_t)s3 << 32 | s2;
    bits[2] = (uint64_t)s5 << 32 | s4;
    memcpy(angle, bits, sizeof angle);
    build_rotation_matrix_e9cd8(obj, angle[0], angle[1], angle[2]);
}
#endif

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0xea038, 99 bytes. out = M * vec with the attitude matrix. */
void body_to_world_ea038(ef_addr32 out, ef_addr32 vec)
{
    uint32_t i;

    for (i = 0; i < 3; i++) {
        ef_addr32 row = ef_guest_address(g_attitude_matrix[i]);

        EF_F64(out + i * 8u) = EF_F64(row + 8u) * EF_F64(vec + 8u) + EF_F64(row) * EF_F64(vec) +
                               EF_F64(row + 16u) * EF_F64(vec + 16u);
    }
}
