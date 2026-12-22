/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Loading the flight model from the saved flight record at 0x4330d9. */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Copy a double through the x87 like the original (fld/fstp quiets a
 * signalling NaN; an integer copy would not). */
static void fpu_copy(void *dst, const void *src);
#pragma aux fpu_copy = "fld qword ptr [eax]" "fstp qword ptr [edx]" \
    parm [edx] [eax] modify exact []
#ifdef EF_DECOMP_NATIVE
static void fpu_copy(void *dst, const void *src)
{
    memcpy(dst, src, 8);
}
#endif

/* fistp of an already truncated value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    fpu_copy(ef_guest_memory_ptr(dst), ef_guest_memory_ptr(src));
}

static void copy_dwords(ef_addr32 dst, ef_addr32 src, unsigned count)
{
    unsigned i;

    for (i = 0; i < count; ++i)
        EF_U32(dst + i * 4u) = EF_U32(src + i * 4u);
}

static uint8_t truncated_byte(ef_addr32 src)
{
    return (uint8_t)store_integer(truncate_9d72c(EF_F64(src)));
}

typedef struct {
    uint32_t dst;
    uint32_t src;
} copy_pair;

/* Attitude matrix (destination, saved). */
static const copy_pair attitude[] = {
    { 0x001a2f80u, 0x0043316bu }, { 0x001a2f90u, 0x00433183u },
    { 0x001a2f50u, 0x0043319bu }, { 0x001a2f78u, 0x00433173u },
    { 0x001a2ec8u, 0x0043318bu }, { 0x001a2f48u, 0x004331a3u },
    { 0x001a2f88u, 0x0043317bu }, { 0x001a2ed0u, 0x00433193u },
    { 0x001a2f70u, 0x004331abu },
};

#define STALL_SPEED 0x00187b54u
#define AIRSPEED 0x001a3078u
#define ON_GROUND 0x00126528u
#define PITCH 0x001a2fb0u
#define KEEP_ALTITUDE 0x00125846u
#define ENGINE_FIRE 0x001a363bu
#define FIRE_STAGE 0x001a363cu
#define FIRE_STAGE_OUT 4u

/* 0x0007957c, 1111 bytes. Load the flight model from the saved flight
 * record: rates, velocities, position, attitude, engines and switches.
 * Restoring above stall speed on the ground toggles the autopilot hint;
 * the altitude is kept when 0x125846 is 1; a saved engine fire that is
 * out clears the current one unless it is burning out (stage 4). Ends by
 * publishing the cockpit view. */
void load_saved_flight_7957c(void)
{
    double roll;
    double heading;
    unsigned i;

    copy_double(0x001a2f58u, 0x0043310bu);
    copy_dwords(0x001a2f60u, 0x00433113u, 2u);
    g_player_airborne = EF_U8(0x00433276u);
    copy_dwords(0x001a2f68u, 0x0043311bu, 2u);
    copy_dwords(0x001a2f30u, 0x00433123u, 6u);
    copy_dwords(0x001a30c8u, 0x00433133u, 2u);
    copy_dwords(0x001a30d8u, 0x004331cbu, 2u);
    copy_dwords(AIRSPEED, 0x004331c3u, 2u);
    if (EF_F64(AIRSPEED) > EF_F64(STALL_SPEED) && EF_U8(ON_GROUND) != 0u)
        toggle_hint_flag_18118();
    g_player_horizontal_speed = cos_b45a2(EF_F64(PITCH)) * EF_F64(0x004331c3u);
    copy_dwords(0x001a3020u, 0x004330dbu, 6u);
    copy_dwords(0x001a3038u, 0x00433233u, 2u);
    copy_dwords(0x001a3050u, 0x00433243u, 2u);
    copy_dwords(0x001a3000u, 0x0043324bu, 2u);
    copy_dwords(0x001a3060u, 0x00433253u, 2u);
    EF_U8(0x001a362bu) = truncated_byte(0x00433279u);
    copy_double(0x001a3088u, 0x0043325bu);
    copy_double(0x001a3090u, 0x00433263u);
    copy_dwords(0x001a3098u, 0x0043326bu, 2u);
    roll = EF_F64(0x00433153u);
    heading = EF_F64(0x00433163u);
    EF_F64(0x001a3070u) = roll;
    EF_F64(0x001a3080u) = roll;
    EF_F64(0x001a3058u) = heading;
    copy_dwords(0x001a2ef0u, 0x004331d3u, 2u);
    copy_double(PITCH, 0x0043315bu);
    g_saved_flight_angle_x = roll;
    g_saved_flight_angle_z = heading;
    copy_dwords(0x001a2f10u, 0x0043313bu, 6u);
    EF_F64(0x001a3010u) = EF_F64(PITCH);
    copy_dwords(0x001a3040u, 0x00433203u, 2u);
    if (EF_U8(KEEP_ALTITUDE) != 1u)
        copy_dwords(0x001a30a0u, 0x004331f3u, 2u);
    copy_double(0x001a3068u, 0x004331fbu);
    copy_dwords(0x001a30a8u, 0x004331ebu, 2u);
    EF_U8(0x001a3632u) = g_reset_flag_b;
    copy_double(0x001a30d0u, 0x0043320bu);
    copy_dwords(0x001a3100u, 0x0043328bu, 2u);
    EF_U8(0x001a3629u) = EF_U8(0x004330d9u);
    copy_double(0x001a2fc0u, 0x00433282u);
    EF_U8(0x001a3631u) = g_reset_flag_d;
    g_left_engine_running = truncated_byte(0x00433213u);
    EF_U8(0x001a3630u) = EF_U8(0x00433275u);
    g_right_engine_running = truncated_byte(0x0043321bu);
    EF_U8(0x001a363au) = EF_U8(0x004332c7u);
    g_cockpit_tracking_active = EF_U8(0x00433293u);
    EF_U8(0x001a3642u) = EF_U8(0x00433294u);
    if (EF_U8(0x00433295u) == 0u && EF_U8(ENGINE_FIRE) != 0u &&
        EF_U8(FIRE_STAGE) != FIRE_STAGE_OUT)
        EF_U8(ENGINE_FIRE) = 0u;
    copy_dwords(0x001a3108u, 0x0043329fu, 2u);
    for (i = 0; i < sizeof(attitude) / sizeof(attitude[0]); ++i)
        copy_dwords(attitude[i].dst, attitude[i].src, 2u);
    publish_view_799d4();
}
