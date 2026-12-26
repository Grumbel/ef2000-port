/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_PROJECTILES_H
#define EF_STRUCTS_PROJECTILES_H

#include "ef_types.h"

/* The preview callback can update the loop's completion byte in CL. */
typedef uint8_t ef_preview_step(ef_addr32 record, uint32_t finished);
#if defined(__WATCOMC__)
#pragma aux ef_preview_step parm [eax] [ecx] value [cl] modify [eax ebx ecx edx]
#endif
#if UINTPTR_MAX == UINT32_MAX
typedef ef_preview_step *ef_preview_step_address;
#define EF_PREVIEW_CALLBACK(address) (address)
#else
typedef ef_addr32 ef_preview_step_address;
#define EF_PREVIEW_CALLBACK(address) ((ef_preview_step *)(uintptr_t)(address))
#endif

/* The weapon numbers here index g_weapon_type_records. They differ
 * from the loadout numbers in weapon_names.h. */
enum {
    EF_ROUND_CANNON = 1,
    EF_ROUND_FLARE = 31,
    EF_ROUND_CHAFF = 32
};

enum {
    EF_ROUND_NO_SEND = 1,
    EF_ROUND_NO_HITS = 2,
    EF_ROUND_NO_SLOT = 0x1234
};

/* Each weapon has a sequence of timed flight routines. */
typedef struct EF_PACKED ef_projectile_stage {
    int16_t ticks;                   /* +0x00 */
    ef_preview_step_address step;    /* +0x02 */
} ef_projectile_stage;
EF_STATIC_ASSERT(ef_projectile_stage_ticks_off, offsetof(ef_projectile_stage, ticks) == 0x00);
EF_STATIC_ASSERT(ef_projectile_stage_step_off, offsetof(ef_projectile_stage, step) == 0x02);
EF_STATIC_ASSERT(ef_projectile_stage_size, sizeof(ef_projectile_stage) == 6);

/* A round in flight, including flares, chaff and the sight's preview.
 * Slots 0 and 1 are the end and head of the active list. Free slots
 * use only next. A remote round keeps the sender's number as well as
 * its own pool slot. */
typedef struct EF_PACKED ef_projectile {
    int32_t x;                       /* +0x00, 24.8 fixed point */
    int32_t y;                       /* +0x04, height, up is negative */
    int32_t z;                       /* +0x08 */
    int16_t pitch;                   /* +0x0c */
    int16_t heading;                 /* +0x0e */
    int16_t roll;                    /* +0x10 */
    ef_addr32 stages;                /* +0x12, array of ef_projectile_stage */
    int16_t next_stage;              /* +0x16 */
    uint8_t type;                    /* +0x18 */
    uint8_t unknown_19;              /* +0x19 */
    int32_t last_x;                  /* +0x1a, previous frame */
    int32_t last_y;                  /* +0x1e */
    int32_t last_z;                  /* +0x22 */
    uint32_t speed;                  /* +0x26 */
    uint16_t unknown_2a;             /* +0x2a */
    uint16_t unknown_2c;             /* +0x2c */
    int16_t page;                    /* +0x2e */
    ef_addr32 target;                /* +0x30, unit, scene node, decoy or aim point */
    ef_addr32 next;                  /* +0x34 */
    ef_addr32 prev;                  /* +0x38 */
    ef_preview_step_address step;    /* +0x3c */
    int16_t ticks_left;              /* +0x40 */
    uint8_t done;                    /* +0x42 */
    int32_t range;                   /* +0x43 */
    int16_t slot_a;                  /* +0x47 */
    int16_t slot_b;                  /* +0x49 */
    ef_addr32 owner;                 /* +0x4b, object that fired it */
    int8_t selected_store;           /* +0x4f */
    uint8_t player;                  /* +0x50 */
    uint16_t number;                 /* +0x51, on the firing player's machine */
    uint8_t unknown_53;              /* +0x53 */
    uint16_t pool_slot;              /* +0x54 */
    int16_t target_index;            /* +0x56, unit or 0xff */
    uint8_t smoke_active;            /* +0x58 */
    uint8_t decoy;                   /* +0x59, set when diverted to chaff or a flare */
    uint8_t suppress_steering;       /* +0x5a */
    ef_addr32 nearest_target;        /* +0x5b */
    ef_addr32 unknown_5f;            /* +0x5f */
    int32_t nearest_distance_sq;     /* +0x63 */
    uint8_t flags;                   /* +0x67, EF_ROUND_NO_SEND, EF_ROUND_NO_HITS */
    uint16_t smoke_id;               /* +0x68, start of the smoke trail record */
    int32_t smoke_x;                 /* +0x6a */
    int32_t smoke_y;                 /* +0x6e */
    int32_t smoke_z;                 /* +0x72 */
    uint16_t unknown_76;             /* +0x76 */
    int16_t smoke_pitch;             /* +0x78 */
    int16_t smoke_heading;           /* +0x7a */
    int16_t smoke_roll;              /* +0x7c */
    uint8_t unknown_7e[13];          /* +0x7e */
    uint16_t last_tick;              /* +0x8b */
    uint16_t ticks_since_packet;     /* +0x8d */
} ef_projectile;
EF_STATIC_ASSERT(ef_projectile_x_off, offsetof(ef_projectile, x) == 0x00);
EF_STATIC_ASSERT(ef_projectile_y_off, offsetof(ef_projectile, y) == 0x04);
EF_STATIC_ASSERT(ef_projectile_z_off, offsetof(ef_projectile, z) == 0x08);
EF_STATIC_ASSERT(ef_projectile_pitch_off, offsetof(ef_projectile, pitch) == 0x0c);
EF_STATIC_ASSERT(ef_projectile_heading_off, offsetof(ef_projectile, heading) == 0x0e);
EF_STATIC_ASSERT(ef_projectile_roll_off, offsetof(ef_projectile, roll) == 0x10);
EF_STATIC_ASSERT(ef_projectile_stages_off, offsetof(ef_projectile, stages) == 0x12);
EF_STATIC_ASSERT(ef_projectile_next_stage_off, offsetof(ef_projectile, next_stage) == 0x16);
EF_STATIC_ASSERT(ef_projectile_type_off, offsetof(ef_projectile, type) == 0x18);
EF_STATIC_ASSERT(ef_projectile_unknown_19_off, offsetof(ef_projectile, unknown_19) == 0x19);
EF_STATIC_ASSERT(ef_projectile_last_x_off, offsetof(ef_projectile, last_x) == 0x1a);
EF_STATIC_ASSERT(ef_projectile_last_y_off, offsetof(ef_projectile, last_y) == 0x1e);
EF_STATIC_ASSERT(ef_projectile_last_z_off, offsetof(ef_projectile, last_z) == 0x22);
EF_STATIC_ASSERT(ef_projectile_speed_off, offsetof(ef_projectile, speed) == 0x26);
EF_STATIC_ASSERT(ef_projectile_unknown_2a_off, offsetof(ef_projectile, unknown_2a) == 0x2a);
EF_STATIC_ASSERT(ef_projectile_unknown_2c_off, offsetof(ef_projectile, unknown_2c) == 0x2c);
EF_STATIC_ASSERT(ef_projectile_page_off, offsetof(ef_projectile, page) == 0x2e);
EF_STATIC_ASSERT(ef_projectile_target_off, offsetof(ef_projectile, target) == 0x30);
EF_STATIC_ASSERT(ef_projectile_next_off, offsetof(ef_projectile, next) == 0x34);
EF_STATIC_ASSERT(ef_projectile_prev_off, offsetof(ef_projectile, prev) == 0x38);
EF_STATIC_ASSERT(ef_projectile_step_off, offsetof(ef_projectile, step) == 0x3c);
EF_STATIC_ASSERT(ef_projectile_ticks_left_off, offsetof(ef_projectile, ticks_left) == 0x40);
EF_STATIC_ASSERT(ef_projectile_done_off, offsetof(ef_projectile, done) == 0x42);
EF_STATIC_ASSERT(ef_projectile_range_off, offsetof(ef_projectile, range) == 0x43);
EF_STATIC_ASSERT(ef_projectile_slot_a_off, offsetof(ef_projectile, slot_a) == 0x47);
EF_STATIC_ASSERT(ef_projectile_slot_b_off, offsetof(ef_projectile, slot_b) == 0x49);
EF_STATIC_ASSERT(ef_projectile_owner_off, offsetof(ef_projectile, owner) == 0x4b);
EF_STATIC_ASSERT(ef_projectile_selected_store_off, offsetof(ef_projectile, selected_store) == 0x4f);
EF_STATIC_ASSERT(ef_projectile_player_off, offsetof(ef_projectile, player) == 0x50);
EF_STATIC_ASSERT(ef_projectile_number_off, offsetof(ef_projectile, number) == 0x51);
EF_STATIC_ASSERT(ef_projectile_unknown_53_off, offsetof(ef_projectile, unknown_53) == 0x53);
EF_STATIC_ASSERT(ef_projectile_pool_slot_off, offsetof(ef_projectile, pool_slot) == 0x54);
EF_STATIC_ASSERT(ef_projectile_target_index_off, offsetof(ef_projectile, target_index) == 0x56);
EF_STATIC_ASSERT(ef_projectile_smoke_active_off, offsetof(ef_projectile, smoke_active) == 0x58);
EF_STATIC_ASSERT(ef_projectile_decoy_off, offsetof(ef_projectile, decoy) == 0x59);
EF_STATIC_ASSERT(ef_projectile_suppress_steering_off, offsetof(ef_projectile, suppress_steering) == 0x5a);
EF_STATIC_ASSERT(ef_projectile_nearest_target_off, offsetof(ef_projectile, nearest_target) == 0x5b);
EF_STATIC_ASSERT(ef_projectile_unknown_5f_off, offsetof(ef_projectile, unknown_5f) == 0x5f);
EF_STATIC_ASSERT(ef_projectile_nearest_distance_sq_off, offsetof(ef_projectile, nearest_distance_sq) == 0x63);
EF_STATIC_ASSERT(ef_projectile_flags_off, offsetof(ef_projectile, flags) == 0x67);
EF_STATIC_ASSERT(ef_projectile_smoke_id_off, offsetof(ef_projectile, smoke_id) == 0x68);
EF_STATIC_ASSERT(ef_projectile_smoke_x_off, offsetof(ef_projectile, smoke_x) == 0x6a);
EF_STATIC_ASSERT(ef_projectile_smoke_y_off, offsetof(ef_projectile, smoke_y) == 0x6e);
EF_STATIC_ASSERT(ef_projectile_smoke_z_off, offsetof(ef_projectile, smoke_z) == 0x72);
EF_STATIC_ASSERT(ef_projectile_unknown_76_off, offsetof(ef_projectile, unknown_76) == 0x76);
EF_STATIC_ASSERT(ef_projectile_smoke_pitch_off, offsetof(ef_projectile, smoke_pitch) == 0x78);
EF_STATIC_ASSERT(ef_projectile_smoke_heading_off, offsetof(ef_projectile, smoke_heading) == 0x7a);
EF_STATIC_ASSERT(ef_projectile_smoke_roll_off, offsetof(ef_projectile, smoke_roll) == 0x7c);
EF_STATIC_ASSERT(ef_projectile_unknown_7e_off, offsetof(ef_projectile, unknown_7e) == 0x7e);
EF_STATIC_ASSERT(ef_projectile_last_tick_off, offsetof(ef_projectile, last_tick) == 0x8b);
EF_STATIC_ASSERT(ef_projectile_ticks_since_packet_off, offsetof(ef_projectile, ticks_since_packet) == 0x8d);
EF_STATIC_ASSERT(ef_projectile_size, sizeof(ef_projectile) == 0x8f);

#define EF_PROJECTILE(address) ((ef_projectile *)ef_guest_memory_ptr(address))

#endif
