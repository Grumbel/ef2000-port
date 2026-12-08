/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Setting up the flight model for a new flight. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_OBJECT_ID 0x001f71cau
#define START_POSITION 0x001a3020u  /* 3 doubles */
#define START_ALTITUDE 0x001a30a0u
#define START_ANGLES_X 0x001a2fa0u
#define START_ANGLES_Y 0x001a2fb0u
#define START_ANGLES_Z 0x001a2fd8u
#define THROTTLE 0x001a2fe0u
#define AFTERBURNER 0x001a3100u
#define SAVED_RATES 0x004332d2u     /* 3 doubles */
#define SAVED_ACCEL_SCALE 0x004332eau
#define SAVED_ANGLES 0x004332f2u    /* 3 doubles */
#define SAVED_TRIMMED 0x0043330au
#define SAVED_MODEL 0x0043330bu
#define SAVED_FLAPS 0x004332d1u
#define RESTORE_STATE 0x004332c8u
#define ON_GROUND 0x00126528u
#define REPLAY 0x00127da8u
#define GEAR_DOWN 0x001a362du
#define AIRBRAKE 0x001a363du
#define WHEEL_BRAKE 0x001a3632u
#define ENGINE_LEFT 0x001a363fu
#define ENGINE_RIGHT 0x001a3638u
#define FORCES 0x001a2ed8u          /* 3 doubles */
#define MOMENTS 0x001a2ef8u         /* 3 doubles */

#define MODEL_DEFAULT 2u
#define MODEL_TWO_SEAT 3u

static void copy_double(ef_addr32 dst, const double *src)
{
    EF_U32(dst) = ((const uint32_t *)src)[0];
    EF_U32(dst + 4u) = ((const uint32_t *)src)[1];
}

static void clear_doubles(ef_addr32 dst, unsigned count)
{
    unsigned i;

    for (i = 0; i < count * 2u; ++i)
        EF_U32(dst + i * 4u) = 0u;
}

/* Switches copied into the saved state (source, saved byte). */
static const uint32_t saved_switches[][2] = {
    { 0x001a3641u, 0x004332c9u }, { 0x001a363eu, 0x004332cau },
    { 0x001a3643u, 0x004332cbu }, { 0x001a3633u, 0x004332cdu },
    { 0x001a3636u, 0x004332ceu }, { 0x001a3640u, 0x004332cfu },
    { 0x001a3635u, 0x004332d0u },
};

/* 0x00079d18, 719 bytes. Start a flight at POSITION (3 doubles) with
 * the given attitude angles, acceleration scale and altitude, and
 * record it as the saved state to be restored by the flight model.
 * MODE 1 (forced during replays) starts with the engines running at
 * 85% throttle unless KEEP_ENGINES (60% when TRIMMED); MODE 0 starts
 * with the engines off. The player's aircraft supplies the model,
 * altitude, gear, wheel brake and ground flags. */
void start_flight_79d18(ef_addr32 position, double angle_x, double angle_y, double angle_z,
                        double accel_scale, double altitude, uint32_t trimmed, uint32_t mode,
                        uint32_t keep_engines)
{
    ef_addr32 aircraft;
    uint8_t kind;
    unsigned i;

    EF_U32(START_POSITION) = EF_U32(position);
    EF_U32(START_POSITION + 4u) = EF_U32(position + 4u);
    EF_U32(START_POSITION + 8u) = EF_U32(position + 8u);
    EF_U32(START_POSITION + 12u) = EF_U32(position + 12u);
    EF_F64(START_POSITION + 16u) = EF_F64(position + 16u);
    copy_double(START_ALTITUDE, &altitude);
    copy_double(START_ANGLES_X, &angle_x);
    copy_double(START_ANGLES_Y, &angle_y);
    copy_double(START_ANGLES_Z, &angle_z);
    EF_U8(SAVED_TRIMMED) = (uint8_t)trimmed;
    copy_double(SAVED_ANGLES, &angle_x);
    copy_double(SAVED_ANGLES + 8u, &angle_y);
    copy_double(SAVED_ANGLES + 16u, &angle_z);
    EF_F64(SAVED_RATES) = EF_F64(START_POSITION);
    EF_F64(SAVED_RATES + 8u) = EF_F64(START_POSITION + 8u);
    EF_F64(SAVED_RATES + 16u) = EF_F64(START_POSITION + 16u);
    copy_double(SAVED_ACCEL_SCALE, &accel_scale);
    EF_U8(ON_GROUND) = (uint8_t)trimmed != 0u ? 1u : 0u;
    for (i = 0; i < sizeof(saved_switches) / sizeof(saved_switches[0]); ++i)
        EF_U8(saved_switches[i][1]) = EF_U8(saved_switches[i][0]);
    if (EF_U8(REPLAY) != 0u)
        mode = 1u;
    if ((uint8_t)mode == 1u) {
        if ((uint8_t)keep_engines == 0u) {
            EF_U8(ENGINE_LEFT) = 1u;
            EF_U8(ENGINE_RIGHT) = 1u;
            EF_U32(THROTTLE) = 0x33333333u; /* 0.85 */
            EF_U32(THROTTLE + 4u) = 0x3feb3333u;
        }
        if ((uint8_t)trimmed != 0u) {
            EF_U32(THROTTLE) = 0x33333333u; /* 0.6 */
            EF_U32(THROTTLE + 4u) = 0x3fe33333u;
        }
    }
    if ((uint8_t)mode == 0u) {
        EF_U8(ENGINE_LEFT) = 0u;
        EF_U8(ENGINE_RIGHT) = 0u;
        clear_doubles(THROTTLE, 1u);
    }
    clear_doubles(AFTERBURNER, 1u);
    EF_U8(RESTORE_STATE) = 1u;
    EF_U8(SAVED_MODEL) = MODEL_DEFAULT;
    aircraft = lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID));
    if (aircraft != 0u) {
        kind = EF_U8(aircraft + 0xe9u);
        if (kind == 0u)
            EF_U8(SAVED_MODEL) = MODEL_DEFAULT;
        else if (kind == 0x20u || kind == 0x22u || kind == 0x23u)
            EF_U8(SAVED_MODEL) = MODEL_TWO_SEAT;
        EF_F64(START_ALTITUDE) = EF_F64(aircraft + 0x177u);
        if ((EF_U8(aircraft + 0x25u) & 0x20u) != 0u) {
            EF_U8(GEAR_DOWN) = 1u;
            EF_U8(AIRBRAKE) = 0u;
        } else {
            EF_U8(GEAR_DOWN) = 0u;
        }
        EF_U8(WHEEL_BRAKE) = (EF_U8(aircraft + 0x25u) & 1u) != 0u ? 1u : 0u;
        EF_U8(ON_GROUND) = (EF_U8(aircraft + 0x24u) & 0x40u) != 0u ? 1u : 0u;
    }
    publish_view_799d4();
    clear_doubles(FORCES, 3u);
    clear_doubles(MOMENTS, 3u);
    EF_U8(SAVED_FLAPS) = EF_U8(GEAR_DOWN);
}
