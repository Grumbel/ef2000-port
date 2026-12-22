/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Snapshot of the player's flight state into the packed record at
 * 0x433840 (used by the replay and network code). */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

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

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    fpu_copy(ef_guest_memory_ptr(dst), ef_guest_memory_ptr(src));
}

#define PLAYER_OBJECT_ID 0x001f71cau
#define SNAPSHOT_FROZEN 0x00132ac2u
#define DAMAGE_LIMIT 100u
#define ENGINE_FIRE 0x001a363bu
#define SNAP_ENGINE_FIRE 0x004338e5u

/* (destination, source) pairs. */
typedef struct {
    uint32_t dst;
    uint32_t src;
} copy_pair;

/* Controls and engines: copied only while the snapshot is not frozen. */
static const copy_pair control_doubles[] = {
    { 0x00433857u, 0x001a2fe0u }, { 0x00433861u, 0x001a3100u },
    { 0x004338b1u, 0x001fcb18u }, { 0x004338b9u, 0x001fcb20u },
    { 0x004338c1u, 0x001fcb28u }, { 0x00433847u, 0x001a2fd0u },
    { 0x0043384fu, 0x001a2fa8u }, { 0x004338dcu, 0x001a3130u },
};
static const copy_pair control_bytes[] = {
    { 0x00433843u, 0x00126528u }, { 0x00433844u, 0x001a362fu },
    { 0x0043385fu, 0x001a363fu }, { 0x00433860u, 0x001a3638u },
    { 0x004338d9u, 0x001a3632u }, { 0x00433846u, 0x001a362eu },
    { 0x004338dau, 0x001a3631u }, { 0x004338dbu, 0x001a3637u },
    { 0x004338e4u, 0x001a3642u },
};
static const copy_pair control_dwords[] = {
    { 0x004338f7u, 0x001a30f8u }, { 0x004338fbu, 0x001a30fcu },
    { 0x004338ffu, 0x001a30e0u }, { 0x00433903u, 0x001a30e4u },
    { 0x00433907u, 0x001a30e8u }, { 0x0043390bu, 0x001a30ecu },
    { 0x0043390fu, 0x001a30f0u }, { 0x00433913u, 0x001a30f4u },
};

/* Accumulated forces and moments: copied, then cleared. */
static const copy_pair accumulators[] = {
    { 0x00433942u, 0x001a2ed8u }, { 0x0043394au, 0x001a2ee0u },
    { 0x00433952u, 0x001a2ee8u }, { 0x0043395au, 0x001a2ef8u },
    { 0x00433962u, 0x001a2f00u }, { 0x0043396au, 0x001a2f08u },
};

static const copy_pair state_dwords[] = {
    { 0x00433929u, 0x001a3120u }, { 0x0043392du, 0x001a3124u },
    { 0x00433869u, 0x001a30a0u }, { 0x0043386du, 0x001a30a4u },
    { 0x004338c9u, 0x00126534u }, { 0x004338cdu, 0x00126538u },
    { 0x00433889u, 0x001a2eb8u }, { 0x0043388du, 0x001a2ebcu },
    { 0x00433891u, 0x001a2ec0u }, { 0x00433895u, 0x001a2ec4u },
    { 0x00433879u, 0x001a30b0u }, { 0x0043387du, 0x001a30b4u },
    { 0x00433871u, 0x001a3018u }, { 0x00433875u, 0x001a301cu },
    { 0x0043393au, 0x001a2f28u }, { 0x0043393eu, 0x001a2f2cu },
};

#define COUNT(t) (sizeof(t) / sizeof((t)[0]))

/* 0x000791e0, 835 bytes. Record the flight state in the snapshot. The
 * controls and engines are skipped while 0x132ac2 freezes them; an
 * engine fire is not recorded once the aircraft's damage reaches 100. */
void record_flight_snapshot_791e0(void)
{
    ef_addr32 aircraft;
    unsigned i;

    aircraft = lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID));
    if (EF_U8(SNAPSHOT_FROZEN) == 0u) {
        for (i = 0; i < COUNT(control_doubles); ++i)
            copy_double(control_doubles[i].dst, control_doubles[i].src);
        for (i = 0; i < COUNT(control_bytes); ++i)
            EF_U8(control_bytes[i].dst) = EF_U8(control_bytes[i].src);
        if (aircraft != 0u && EF_U8(aircraft + 0x195u) >= DAMAGE_LIMIT)
            EF_U8(SNAP_ENGINE_FIRE) = 0u;
        else
            EF_U8(SNAP_ENGINE_FIRE) = EF_U8(ENGINE_FIRE);
        copy_double(0x004338e7u, 0x001a3138u);
        EF_U8(0x004338e6u) = g_cockpit_view_target_mode;
        copy_double(0x004338efu, 0x001a3108u);
        for (i = 0; i < COUNT(control_dwords); ++i)
            EF_U32(control_dwords[i].dst) = EF_U32(control_dwords[i].src);
    }
    copy_double(0x00433921u, 0x001a3118u);
    EF_U16(0x00433840u) = EF_U16(0x001a5a84u);
    g_reset_accumulator_c[0] = 0u;
    g_reset_accumulator_c[1] = 0u;
    EF_U8(0x00433918u) = 1u;
    EF_U8(0x00433917u) = 1u;
    EF_U8(0x00433939u) = 0u;
    copy_double(0x00433931u, 0x001a3128u);
    EF_U8(0x00433972u) = EF_U8(0x001a363au);
    copy_double(0x004338d1u, 0x0012653cu);
    EF_U8(0x00433973u) = g_base_contact_blocked;
    EF_U8(0x00433974u) = g_linked_session;
    copy_double(0x00433881u, 0x001a2eb0u);
    for (i = 0; i < COUNT(accumulators); ++i) {
        copy_double(accumulators[i].dst, accumulators[i].src);
        EF_U32(accumulators[i].src) = 0u;
        EF_U32(accumulators[i].src + 4u) = 0u;
    }
    for (i = 0; i < COUNT(state_dwords); ++i)
        EF_U32(state_dwords[i].dst) = EF_U32(state_dwords[i].src);
}
