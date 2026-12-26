/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_PACKETS_H
#define EF_STRUCTS_PACKETS_H

#include "ef_types.h"

/* The packets of the network game. Each one starts with its number and has a
 * fixed length; several follow each other in one message of the network
 * driver. handle_net_packet_581b0 calls the receivers. Names of players are
 * the numbers of their machines (g_local_player); units, flights and nodes
 * have the same number on every machine. */
enum {
    EF_PACKET_UNIT_STATE = 0x0b,
    EF_PACKET_UNIT_REQUEST = 0x0c,
    EF_PACKET_UNIT_GRANT = 0x0d,
    EF_PACKET_MISSILE_STATE = 0x0e,
    EF_PACKET_EFFECT = 0x0f,
    EF_PACKET_MISSILE_GONE = 0x10,
    EF_PACKET_UNIT_DAMAGE = 0x11,
    EF_PACKET_SCORE = 0x12,
    EF_PACKET_FLIGHT_STATE = 0x14,
    EF_PACKET_UNIT_EVENT = 0x15,
    EF_PACKET_FLIGHT_REQUEST = 0x16,
    EF_PACKET_FLIGHT_GRANT = 0x17,
    EF_PACKET_SETUP = 0x18,
    EF_PACKET_SETUP_READY = 0x19,
    EF_PACKET_SETUP_DONE = 0x1a,
    EF_PACKET_SETTING_RECEIVED = 0x1b,
    EF_PACKET_SETTING = 0x1c,
    EF_PACKET_END_ROUND = 0x1d,
    EF_PACKET_PLAYER_READY = 0x1e,
    EF_PACKET_START_ROUND = 0x1f,
    EF_PACKET_SCENE_NODE = 0x21,
    EF_PACKET_TURRET = 0x22,
    EF_PACKET_UNIT_HIT = 0x23,
    EF_PACKET_UNIT_REFUSED = 0x24,
    EF_PACKET_GROUND_SITE = 0x25,
    EF_PACKET_PLAYER_NOT_READY = 0x26,
    EF_PACKET_NODE_DAMAGE = 0x27,
    EF_PACKET_NODE_HIT = 0x28,
    EF_PACKET_PROJECTILE = 0x29,
    EF_PACKET_PROJECTILE_ACK = 0x2a,
    EF_PACKET_UNIT_RESULT = 0x2b,
    EF_PACKET_KILL = 0x2c,
    EF_PACKET_FADING_EFFECT = 0x2d,
    EF_PACKET_UNIT_ACTION = 0x2e,
    EF_PACKET_PENDING_TEXT = 0x2f,
    EF_PACKET_PLAYER_LEFT = 0x30,
    EF_PACKET_TEXT = 0x31,
    EF_PACKET_STATION_EMPTY = 0x32,
    EF_PACKET_TEXT_RECEIVED = 0x33,
    EF_PACKET_MISSION_CLOCK = 0x34,
    EF_PACKET_SKIP_TIME = 0x35,
    EF_PACKET_QUERY_READY = 0x36,
    EF_PACKET_ANSWER_READY = 0x37,
    EF_PACKET_TIME_ACCELERATION = 0x38,
    EF_PACKET_TANKER_TEXT_29 = 0x39,
    EF_PACKET_TANKER_TEXT_28 = 0x3a,
    EF_PACKET_TANKER_CONTACT = 0x3b,
    EF_PACKET_TANKER_LEAVE = 0x3d,
    EF_PACKET_FLIGHT_ORDER = 0x3e,
    EF_PACKET_MAP_ENTRY = 0x3f,
    EF_PACKET_MAP_ENTRY_DAMAGE = 0x40,
    EF_PACKET_DECOY = 0x41,
    EF_PACKET_WAYPOINT = 0x42,
    EF_PACKET_GUN_FIRED = 0x4a,
    EF_PACKET_BOMB_DROPPED = 0x4b,
    EF_PACKET_MISSILE_FIRED = 0x4c,
    EF_PACKET_END_FLIGHT = 0x4d,
    EF_PACKET_END_FLIGHT_RECEIVED = 0x4e,
    EF_PACKET_UNIT_LEFT = 0x4f
};

/* A packet that is only its number: 0x1a, 0x1d, 0x1f, 0x35, 0x36, 0x4d. */
typedef struct EF_PACKED ef_packet_plain {
    uint8_t opcode;
} ef_packet_plain;
EF_STATIC_ASSERT(ef_packet_plain_size, sizeof(ef_packet_plain) == 0x01);

/* 0x19, 0x1b, 0x1c, 0x1e, 0x26, 0x37 and 0x38: a machine (a player), or for
 * 0x1c and 0x38 the new setting. */
typedef struct EF_PACKED ef_packet_player {
    uint8_t opcode;
    uint8_t value;                    /* +0x01 */
} ef_packet_player;
EF_STATIC_ASSERT(ef_packet_player_size, sizeof(ef_packet_player) == 0x02);

/* 0x2e, 0x39, 0x3a and 0x4a to 0x4c: a unit or an index. 0x30, 0x33 and
 * 0x4e: a player. */
typedef struct EF_PACKED ef_packet_unit {
    uint8_t opcode;
    int16_t index;                    /* +0x01 */
} ef_packet_unit;
EF_STATIC_ASSERT(ef_packet_unit_size, sizeof(ef_packet_unit) == 0x03);

/* 0x0b. The state of a unit, sent by the machine that flies it. */
typedef struct EF_PACKED ef_packet_unit_state {
    uint8_t opcode;
    int32_t x;                        /* +0x01 */
    int32_t y;                        /* +0x05 */
    int32_t z;                        /* +0x09 */
    uint16_t pitch;                   /* +0x0d */
    uint16_t heading;                 /* +0x0f */
    uint16_t roll;                    /* +0x11 */
    int32_t speed;                    /* +0x13 */
    uint8_t flags;                    /* +0x17 */
    uint8_t parts_and_player;         /* +0x18, bit 0: a player flies it */
    uint8_t state;                    /* +0x19 */
    uint8_t hose_slot;                /* +0x1a, the low three bits */
    int16_t unit;                     /* +0x1b */
    int16_t target;                   /* +0x1d */
    int8_t tracking;                  /* +0x1f, 127 is 1.0 */
    int16_t threat;                   /* +0x20 */
    int8_t threat_tracking;           /* +0x22 */
    uint8_t mode;                     /* +0x23 */
    int16_t fuel;                     /* +0x24 */
    int16_t missile;                  /* +0x26, missile that flies at it, or -1 */
    int16_t tanker;                   /* +0x28 */
} ef_packet_unit_state;
EF_STATIC_ASSERT(ef_packet_unit_state_size, sizeof(ef_packet_unit_state) == 0x2a);

/* 0x0c. A player wants to fly the unit. */
typedef struct EF_PACKED ef_packet_unit_request {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    uint8_t player;                   /* +0x03 */
    uint8_t granted;                  /* +0x04, not 0: not refused by the owner */
} ef_packet_unit_request;
EF_STATIC_ASSERT(ef_packet_unit_request_size, sizeof(ef_packet_unit_request) == 0x05);

/* 0x0d. The answer: PLAYER runs the unit from now on. 0x24 refuses it. */
typedef struct EF_PACKED ef_packet_unit_grant {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    uint8_t player;                   /* +0x03 */
} ef_packet_unit_grant;
EF_STATIC_ASSERT(ef_packet_unit_grant_size, sizeof(ef_packet_unit_grant) == 0x04);

/* 0x0e. A missile in flight. */
typedef struct EF_PACKED ef_packet_missile_state {
    uint8_t opcode;
    int32_t x;                        /* +0x01 */
    int32_t y;                        /* +0x05 */
    int32_t z;                        /* +0x09 */
    uint16_t pitch;                   /* +0x0d */
    uint16_t heading;                 /* +0x0f */
    uint16_t roll;                    /* +0x11 */
    uint8_t player;                   /* +0x13, whose machine flies it */
    uint16_t number;                  /* +0x14, on that machine */
    int16_t target;                   /* +0x16, unit */
    uint8_t weapon;                   /* +0x18 */
    uint32_t speed;                   /* +0x19 */
    uint8_t smoke_active;               /* +0x1d */
} ef_packet_missile_state;
EF_STATIC_ASSERT(ef_packet_missile_state_size, sizeof(ef_packet_missile_state) == 0x1e);

/* 0x0f. A sound or an explosion at a place. */
typedef struct EF_PACKED ef_packet_effect {
    uint8_t opcode;
    uint32_t position[3];             /* +0x01 */
    uint8_t player;                   /* +0x0d */
    uint8_t unused_0e;                /* +0x0e */
    int16_t kind;                     /* +0x0f */
} ef_packet_effect;
EF_STATIC_ASSERT(ef_packet_effect_size, sizeof(ef_packet_effect) == 0x11);

/* 0x10. A missile has ended. */
typedef struct EF_PACKED ef_packet_missile_gone {
    uint8_t opcode;
    uint8_t unused_01[12];            /* +0x01 */
    uint8_t player;                   /* +0x0d */
    int16_t number;                   /* +0x0e */
} ef_packet_missile_gone;
EF_STATIC_ASSERT(ef_packet_missile_gone_size, sizeof(ef_packet_missile_gone) == 0x10);

/* 0x11. The damage of a unit. */
typedef struct EF_PACKED ef_packet_unit_damage {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    uint8_t damage[12];               /* +0x03, ef_unit.damage */
    uint8_t flags;                    /* +0x0f */
    uint16_t percent;                 /* +0x10 */
    uint16_t shooter;                 /* +0x12 */
} ef_packet_unit_damage;
EF_STATIC_ASSERT(ef_packet_unit_damage_size, sizeof(ef_packet_unit_damage) == 0x14);

/* 0x12. The name and the points of a player. */
typedef struct EF_PACKED ef_packet_score {
    uint8_t opcode;
    int16_t player;                   /* +0x01 */
    int16_t unit;                     /* +0x03 */
    char name[17];                    /* +0x05 */
    uint16_t kills;                   /* +0x16 */
    uint16_t losses;                  /* +0x18 */
    uint16_t bonus;                   /* +0x1a */
    uint8_t paused;                   /* +0x1c */
    uint8_t unused_1d;                /* +0x1d */
    uint8_t finished;                 /* +0x1e */
} ef_packet_score;
EF_STATIC_ASSERT(ef_packet_score_size, sizeof(ef_packet_score) == 0x1f);

/* 0x14. The state of a flight. Positions are in map units of 8 feet. */
typedef struct EF_PACKED ef_packet_flight_state {
    uint8_t opcode;
    int16_t flight;                   /* +0x01 */
    int32_t position_y;               /* +0x03 */
    int32_t position_z;               /* +0x07 */
    int32_t position_x;               /* +0x0b */
    uint8_t mode;                     /* +0x0f */
    int16_t units[7];                 /* +0x10, the sender leaves the last one out */
    uint8_t base;                     /* +0x1e */
    uint8_t runway;                   /* +0x1f */
    int16_t intercept_target;         /* +0x20 */
    uint8_t intercept_kind;           /* +0x22 */
    int16_t target;                   /* +0x23 */
    uint8_t target_kind;              /* +0x25 */
    uint8_t active;                   /* +0x26 */
    uint8_t waypoint;                 /* +0x27 */
    uint8_t formation;                /* +0x28 */
    int32_t intercept_position[3];    /* +0x29 */
    int16_t attack_heading;           /* +0x35, 0x8000 is pi */
    uint8_t attack_weapon;            /* +0x37 */
    uint8_t heading;                  /* +0x38, degrees */
} ef_packet_flight_state;
EF_STATIC_ASSERT(ef_packet_flight_state_size, sizeof(ef_packet_flight_state) == 0x39);

/* 0x15. An event between two units (dispatch_unit_event_46254). */
typedef struct EF_PACKED ef_packet_unit_event {
    uint8_t opcode;
    int16_t source;                   /* +0x01 */
    int16_t target;                   /* +0x03 */
    uint8_t kind;                     /* +0x05 */
    uint32_t value;                   /* +0x06 */
    uint32_t extra_a;                 /* +0x0a */
    uint32_t extra_b;                 /* +0x0e */
} ef_packet_unit_event;
EF_STATIC_ASSERT(ef_packet_unit_event_size, sizeof(ef_packet_unit_event) == 0x12);

/* 0x16: PLAYER asks for a flight; 0x17: the machine gives it away. */
typedef struct EF_PACKED ef_packet_flight_player {
    uint8_t opcode;
    int16_t flight;                   /* +0x01 */
    uint8_t player;                   /* +0x03 */
} ef_packet_flight_player;
EF_STATIC_ASSERT(ef_packet_flight_player_size, sizeof(ef_packet_flight_player) == 0x04);

/* 0x21. The position of a ground unit. */
typedef struct EF_PACKED ef_packet_scene_node {
    uint8_t opcode;
    int16_t node;                     /* +0x01 */
    int32_t position[3];              /* +0x03 */
    int16_t pitch;                    /* +0x0f */
    uint16_t heading;                 /* +0x11 */
    int16_t roll;                     /* +0x13 */
    int32_t speed;                    /* +0x15 */
} ef_packet_scene_node;
EF_STATIC_ASSERT(ef_packet_scene_node_size, sizeof(ef_packet_scene_node) == 0x19);

/* 0x22. A turret of a ground unit. */
typedef struct EF_PACKED ef_packet_turret {
    uint8_t opcode;
    int16_t node;                     /* +0x01 */
    int16_t turret;                   /* +0x03 */
    int16_t aim;                      /* +0x05 */
    int16_t heading;                  /* +0x07 */
    uint8_t fired;                    /* +0x09 */
    int16_t target;                   /* +0x0a */
} ef_packet_turret;
EF_STATIC_ASSERT(ef_packet_turret_size, sizeof(ef_packet_turret) == 0x0c);

/* 0x23. A weapon hit a unit that another machine flies. */
typedef struct EF_PACKED ef_packet_unit_hit {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    uint8_t weapon;                   /* +0x03 */
    uint8_t player;                   /* +0x04 */
    uint16_t shooter;                 /* +0x05 */
    int16_t x;                        /* +0x07 */
    int16_t z;                        /* +0x09 */
    int16_t residual_x;               /* +0x0b */
    int16_t residual_y;               /* +0x0d */
    uint8_t on_mapped_object;         /* +0x0f */
} ef_packet_unit_hit;
EF_STATIC_ASSERT(ef_packet_unit_hit_size, sizeof(ef_packet_unit_hit) == 0x10);

/* 0x24. The owner keeps the unit that PLAYER wants. */
typedef struct EF_PACKED ef_packet_unit_refused {
    uint8_t opcode;
    uint16_t unit;                    /* +0x01 */
    uint8_t player;                   /* +0x03 */
} ef_packet_unit_refused;
EF_STATIC_ASSERT(ef_packet_unit_refused_size, sizeof(ef_packet_unit_refused) == 0x04);

/* 0x25. The position of a ground site. */
typedef struct EF_PACKED ef_packet_ground_site {
    uint8_t opcode;
    int16_t site;                     /* +0x01 */
    int32_t position_y;               /* +0x03 */
    int32_t position_height;          /* +0x07 */
    int32_t position_x;               /* +0x0b */
    uint8_t active;                   /* +0x0f */
} ef_packet_ground_site;
EF_STATIC_ASSERT(ef_packet_ground_site_size, sizeof(ef_packet_ground_site) == 0x10);

/* 0x27. The damage of a ground unit. */
typedef struct EF_PACKED ef_packet_node_damage {
    uint8_t opcode;
    int16_t node;                     /* +0x01 */
    uint8_t unused_03[3];             /* +0x03 */
    int16_t percent;                  /* +0x06 */
    int16_t state;                    /* +0x08, 1: destroyed */
    int16_t shooter;                  /* +0x0a */
    uint16_t weapon;                  /* +0x0c */
} ef_packet_node_damage;
EF_STATIC_ASSERT(ef_packet_node_damage_size, sizeof(ef_packet_node_damage) == 0x0e);

/* 0x28. A weapon hit a ground unit that another machine runs. */
typedef struct EF_PACKED ef_packet_node_hit {
    uint8_t opcode;
    int16_t node;                     /* +0x01 */
    uint16_t code;                    /* +0x03 */
    uint16_t shooter;                 /* +0x05 */
    int16_t x;                        /* +0x07 */
    int16_t z;                        /* +0x09 */
    int16_t residual_x;               /* +0x0b */
    int16_t residual_y;               /* +0x0d */
    uint8_t on_mapped_object;         /* +0x0f */
    int16_t weapon;                   /* +0x10 */
} ef_packet_node_hit;
EF_STATIC_ASSERT(ef_packet_node_hit_size, sizeof(ef_packet_node_hit) == 0x12);

/* 0x29. A projectile of another player hit the ground. */
typedef struct EF_PACKED ef_packet_projectile {
    uint8_t opcode;
    int32_t new_position[3];          /* +0x01 */
    int32_t old_position[3];          /* +0x0d */
    int16_t plane;                    /* +0x19 */
    int16_t heading;                  /* +0x1b */
    int16_t progress;                 /* +0x1d */
    int16_t turn;                     /* +0x1f */
    uint32_t cell_y;                  /* +0x21 */
    int16_t player;                   /* +0x25, the only one it is for, or -1 */
    uint32_t id;                      /* +0x27, the sender in the low four bits */
} ef_packet_projectile;
EF_STATIC_ASSERT(ef_packet_projectile_size, sizeof(ef_packet_projectile) == 0x2b);

/* 0x2a. The answer to 0x29. */
typedef struct EF_PACKED ef_packet_projectile_ack {
    uint8_t opcode;
    uint32_t id;                      /* +0x01 */
    uint8_t player;                   /* +0x05 */
} ef_packet_projectile_ack;
EF_STATIC_ASSERT(ef_packet_projectile_ack_size, sizeof(ef_packet_projectile_ack) == 0x06);

/* 0x2b. What a hit did to a unit. */
typedef struct EF_PACKED ef_packet_unit_result {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    int16_t percent;                  /* +0x03 */
    int16_t state;                    /* +0x05, 1: destroyed */
    int16_t shooter;                  /* +0x07 */
    uint8_t weapon;                   /* +0x09 */
} ef_packet_unit_result;
EF_STATIC_ASSERT(ef_packet_unit_result_size, sizeof(ef_packet_unit_result) == 0x0a);

/* 0x2c. For the score. Without a flag the first player shot down the second.
 * */
typedef struct EF_PACKED ef_packet_kill {
    uint8_t opcode;
    uint8_t player;                   /* +0x01 */
    int8_t victim;                    /* +0x02, or -1 */
    uint8_t crashed;                  /* +0x03 */
    uint8_t target_destroyed;         /* +0x04 */
    uint8_t base_reached;             /* +0x05 */
} ef_packet_kill;
EF_STATIC_ASSERT(ef_packet_kill_size, sizeof(ef_packet_kill) == 0x06);

/* 0x2f. A text, kept at 0x1971b4 when there is none yet. */
typedef struct EF_PACKED ef_packet_pending_text {
    uint8_t opcode;
    char text[100];                   /* +0x01 */
} ef_packet_pending_text;
EF_STATIC_ASSERT(ef_packet_pending_text_size, sizeof(ef_packet_pending_text) == 0x65);

/* 0x31. A message that a player has typed. */
typedef struct EF_PACKED ef_packet_text {
    uint8_t opcode;
    uint8_t player;                   /* +0x01 */
    char text[120];                   /* +0x02 */
    uint8_t own_side_only;            /* +0x7a */
} ef_packet_text;
EF_STATIC_ASSERT(ef_packet_text_size, sizeof(ef_packet_text) == 0x7b);

/* 0x32. A store of a unit is used up. */
typedef struct EF_PACKED ef_packet_station_empty {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    uint8_t store;                    /* +0x03 */
} ef_packet_station_empty;
EF_STATIC_ASSERT(ef_packet_station_empty_size, sizeof(ef_packet_station_empty) == 0x04);

/* 0x34. The time of the mission. */
typedef struct EF_PACKED ef_packet_mission_clock {
    uint8_t opcode;
    uint16_t hour;                    /* +0x01 */
    uint16_t minute;                  /* +0x03 */
    uint16_t second;                  /* +0x05 */
} ef_packet_mission_clock;
EF_STATIC_ASSERT(ef_packet_mission_clock_size, sizeof(ef_packet_mission_clock) == 0x07);

/* 0x3b. A unit reached a hose of a tanker. */
typedef struct EF_PACKED ef_packet_tanker_contact {
    uint8_t opcode;
    int16_t tanker;                   /* +0x01 */
    int16_t unit;                     /* +0x03 */
    uint8_t hose;                     /* +0x05 */
} ef_packet_tanker_contact;
EF_STATIC_ASSERT(ef_packet_tanker_contact_size, sizeof(ef_packet_tanker_contact) == 0x06);

/* 0x3d. A place at the tanker is free again. */
typedef struct EF_PACKED ef_packet_tanker_leave {
    uint8_t opcode;
    int16_t tanker;                   /* +0x01 */
    uint8_t slot;                     /* +0x03 */
} ef_packet_tanker_leave;
EF_STATIC_ASSERT(ef_packet_tanker_leave_size, sizeof(ef_packet_tanker_leave) == 0x04);

/* 0x3e. The unit of PLAYER takes over the orders of its flight. */
typedef struct EF_PACKED ef_packet_flight_order {
    uint8_t opcode;
    uint8_t player;                   /* +0x01 */
    int16_t unit;                     /* +0x02 */
    uint8_t value;                    /* +0x04, ef_flight_group.unknown_c9 */
} ef_packet_flight_order;
EF_STATIC_ASSERT(ef_packet_flight_order_size, sizeof(ef_packet_flight_order) == 0x05);

/* 0x3f. An ef_map_entry. */
typedef struct EF_PACKED ef_packet_map_entry {
    uint8_t opcode;
    int32_t position[3];              /* +0x01 */
    int16_t words[3];                 /* +0x0d */
    uint8_t flag_0;                   /* +0x13 */
    uint8_t flag_1;                   /* +0x14 */
    int16_t entry;                    /* +0x15 */
    int16_t id;                       /* +0x17 */
    uint16_t player;                  /* +0x19 */
    uint8_t placed;                   /* +0x1b */
} ef_packet_map_entry;
EF_STATIC_ASSERT(ef_packet_map_entry_size, sizeof(ef_packet_map_entry) == 0x1c);

/* 0x40. Damage to an ef_map_entry. */
typedef struct EF_PACKED ef_packet_map_entry_damage {
    uint8_t opcode;
    int16_t entry;                    /* +0x01 */
    int16_t damage;                   /* +0x03 */
} ef_packet_map_entry_damage;
EF_STATIC_ASSERT(ef_packet_map_entry_damage_size, sizeof(ef_packet_map_entry_damage) == 0x05);

/* 0x41. A unit dropped chaff (code 2) or a flare (1). */
typedef struct EF_PACKED ef_packet_decoy {
    uint8_t opcode;
    int16_t unit;                     /* +0x01 */
    int16_t value;                    /* +0x03 */
    uint8_t code;                     /* +0x05 */
    int16_t number;                   /* +0x06, of the missile it is meant for */
    uint8_t player;                   /* +0x08 */
} ef_packet_decoy;
EF_STATIC_ASSERT(ef_packet_decoy_size, sizeof(ef_packet_decoy) == 0x09);

/* 0x42. The leader of a flight chose another waypoint. */
typedef struct EF_PACKED ef_packet_waypoint {
    uint8_t opcode;
    int16_t flight;                   /* +0x01 */
    int16_t waypoint;                 /* +0x03 */
    uint8_t next;                     /* +0x05, it is the next one */
} ef_packet_waypoint;
EF_STATIC_ASSERT(ef_packet_waypoint_size, sizeof(ef_packet_waypoint) == 0x06);

/* 0x4f. A unit has left its flight. */
typedef struct EF_PACKED ef_packet_unit_left {
    uint8_t opcode;
    int16_t flight;                   /* +0x01 */
    int16_t unit;                     /* +0x03 */
} ef_packet_unit_left;
EF_STATIC_ASSERT(ef_packet_unit_left_size, sizeof(ef_packet_unit_left) == 0x05);

#define EF_PACKET(name, address) ((ef_packet_##name *)ef_guest_memory_ptr(address))

#define EF_SEND_PACKET(packet) \
    emit_command_packet((const uint8_t *)&(packet), sizeof(packet))

#endif
