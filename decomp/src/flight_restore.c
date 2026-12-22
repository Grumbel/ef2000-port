/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Restoring the flight model from a saved aircraft state. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SAVED_RATES 0x004332d2u     /* 3 doubles */
#define SAVED_ACCEL_SCALE 0x004332eau
#define SAVED_ANGLES 0x004332f2u    /* 3 doubles */
#define SAVED_TRIMMED 0x0043330au
#define SAVED_MODEL 0x0043330bu
#define SAVED_FLAPS 0x004332d1u
#define SAVED_TRIM_SPEED 0x00433310u
#define GRAVITY 0x00190c2cu
#define HALF 0x00190c34u

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = EF_U32(src + 4u);
}

static void set_double(ef_addr32 dst, uint32_t high)
{
    EF_U32(dst) = 0u;
    EF_U32(dst + 4u) = high;
}

/* 0x000e740c, 698 bytes. Restore the flight model: select the model
 * (0x43330b; 3 and 4 have their own geometry setup, others use 0x10c1b0),
 * copy the saved body rates and attitude angles, refresh the mode, scale
 * the accelerations by the saved factor and, for a trimmed state, solve
 * the third rate from the weight and trim speed. The remaining rates and
 * the control and damping state are reset. */
void restore_flight_state_e740c(void)
{
    double weight;
    double speed;
    double inverse;
    double lift;
    double residual;
    double drag;
    double negated;

    EF_U8(0x004332c8u) = 0u;
    EF_U8(0x0043399eu) = EF_U8(SAVED_MODEL);
    if (EF_U8(SAVED_MODEL) == 3u)
        initialize_flight_model3_10a580();
    else if (EF_U8(SAVED_MODEL) == 4u)
        initialize_flight_model4_10b4e0();
    else
        initialize_default_flight_geometry_10c1b0();
    copy_double(0x00432320u, SAVED_RATES);
    copy_double(0x00432328u, SAVED_RATES + 8u);
    EF_U8(0x0043399du) = 0u;
    copy_double(0x00432330u, SAVED_RATES + 16u);
    copy_double(0x00432230u, SAVED_ANGLES);
    copy_double(0x00432298u, SAVED_ANGLES + 8u);
    copy_double(0x004321f8u, SAVED_ANGLES + 16u);
    update_mode_e9c00();
    EF_F64(0x004322a8u) = EF_F64(0x00464480u) * EF_F64(SAVED_ACCEL_SCALE);
    EF_F64(0x004322b0u) = EF_F64(0x00464498u) * EF_F64(SAVED_ACCEL_SCALE);
    g_approach_vertical_speed = EF_F64(0x004644b0u) * EF_F64(SAVED_ACCEL_SCALE);
    if (EF_U8(SAVED_TRIMMED) != 0u) {
        speed = EF_F64(SAVED_TRIM_SPEED);
        negated = -EF_F64(0x00433361u);
        weight = (EF_F64(0x00433048u) + EF_F64(0x00432f58u) + EF_F64(0x00432f50u)) * EF_F64(GRAVITY);
        inverse = 1.0 / (speed + negated);
        lift = weight * speed * inverse;
        drag = EF_F64(0x00433371u) - lift / EF_F64(0x004324d8u) * EF_F64(HALF);
        residual = EF_F64(0x00433320u) - (weight - lift) / EF_F64(0x004324d0u);
        g_approach_aircraft_position[2] = EF_F64(0x00432240u) - (drag + negated * ((residual - drag) * inverse));
        g_model_mode_flags[15] = 1u;
    }
    set_double(0x00432338u, 0u);
    set_double(0x00432340u, 0u);
    set_double(0x00432348u, 0u);
    if (g_control_height_limit_enabled != 0u)
        set_double(0x004327e0u, 0u);
    copy_double(0x004321b0u, 0x00432320u);
    set_double(0x004327f8u, 0u);
    set_double(0x00432990u, 0u);
    set_double(0x00432998u, 0u);
    set_double(0x00432948u, 0u);
    set_double(0x00432928u, 0u);
    set_double(0x00432970u, 0u);
    set_double(0x00432900u, 0u);
    set_double(0x004329f0u, 0u);
    set_double(0x00432838u, 0xbff00000u); /* -1.0 */
    set_double(0x00432888u, 0x3ff00000u); /* 1.0 */
    set_double(0x00432830u, 0x3ff00000u);
    set_double(0x00432c48u, 0u);
    set_double(0x00432820u, 0x3ff00000u);
    copy_double(0x004321b8u, 0x00432328u);
    g_sink_warning_active = 0u;
    copy_double(0x004321c0u, 0x00432330u);
    g_model_mode_flags[23] = EF_U8(SAVED_FLAPS);
    g_approach_control_enabled = 0u;
    g_approach_mode = 0u;
}
