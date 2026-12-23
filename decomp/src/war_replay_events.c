/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED war_replay_event {
    int16_t x, y, sprite, hour, minute;
    uint16_t reserved;
} war_replay_event;

EF_STATIC_ASSERT(war_replay_event_size, sizeof(war_replay_event) == 12);

#ifndef EF_DECOMP_NATIVE
extern int16_t g_match_group_ids[];
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_match_group_object_slots[][8];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint16_t g_match_group_member_ids[][8];
#endif

enum {
    SIDE_POSITIVE,
    SIDE_NEGATIVE,
    SIDE_NEUTRAL,
    SIDE_UNRECOGNIZED
};

static int classify_event_side(uint8_t side, int check_neutral)
{
    ef_addr32 list = ef_guest_address(&g_campaign_sides);
    if ((uint16_t)side_is_friendly(0, side, list) != 0)
        return SIDE_POSITIVE;
    if ((uint16_t)side_is_hostile(0, side, list) != 0)
        return SIDE_NEGATIVE;
    if (!check_neutral || (uint16_t)side_is_neutral(0, side, list) != 0)
        return SIDE_NEUTRAL;
    return SIDE_UNRECOGNIZED;
}

static int16_t target_event_sprite(ef_addr32 target)
{
    static const struct {
        uint8_t kind;
        int16_t sprite[3];
    } sprites[] = {
        {EF_TARGET_EWR_SITE, {0x48, 0x47, 0x49}},
        {EF_TARGET_SUPPLY_DUMP, {0x62, 0x61, 0x63}},
        {EF_TARGET_CHOKE_POINT, {0x45, 0x44, 0x46}},
        {EF_TARGET_POLITICAL_INDUSTRIAL, {0x43, 0x41, 0x42}},
        {EF_TARGET_POL_TYPE, {0x4e, 0x4d, 0x4f}},
        {EF_TARGET_POWER_STATION, {0x4b, 0x4a, 0x4c}},
        {EF_TARGET_AIRFIELD, {0x1f, 0x1e, 0x20}},
        {EF_TARGET_PORT, {0x56, 0x55, 0x57}},
        {EF_TARGET_DAM, {0x59, 0x58, 0x5a}},
        {EF_TARGET_OIL_AND_SUPPLY_DUMP, {0x62, 0x61, 0x63}}
    };
    static const ef_addr32 errors[] = {0x180b78u, 0x180ba4u, 0x180bd0u};
    int side = classify_event_side(EF_AREA(target)->side, 1);
    uint8_t kind = EF_AREA(target)->type;
    uint32_t i;

    if (side == SIDE_UNRECOGNIZED)
        return -1;
    for (i = 0; i < sizeof(sprites) / sizeof(sprites[0]); ++i)
        if (sprites[i].kind == kind)
            return sprites[i].sprite[side];
    guest_callptr2_x(g_gui_error_hook, errors[side], kind);
    return -1;
}

static int16_t group_event_sprite(ef_addr32 group)
{
    /* Positive-side groups classify their first listed unit. The other
     * sides classify the group byte directly. Both paths read the list. */
    uint8_t first_unit = EF_MISSION_FLIGHT(group, 0)->type;
    int side = classify_event_side(EF_MISSION(group)->side, 0);
    uint8_t kind = side == SIDE_POSITIVE ? first_unit : EF_MISSION(group)->type;

    if (code_in_set_cc584(kind) || code_is_10_to_15(kind) ||
        code_is_18_to_1b_1d_1e(kind) || code_is_18_or_1c_to_1f(kind))
        return 0x2e - (side == SIDE_NEGATIVE) + (side == SIDE_NEUTRAL);
    if (code_is_20_or_21(kind))
        return 0x1c - (side == SIDE_NEGATIVE) + (side == SIDE_NEUTRAL);
    if (code_is_23_or_24(kind))
        return 0x2b - (side == SIDE_NEGATIVE) + (side == SIDE_NEUTRAL);
    if (side != SIDE_NEGATIVE && code_is_22(kind))
        return 0x30 + (side == SIDE_NEUTRAL);
    return -1;
}

static int16_t installation_event_sprite(ef_addr32 group)
{
    static const int16_t sprites[3][2] = {
        {0x28, 0x5c}, {0x27, 0x5b}, {0x29, 0x5d}
    };
    int side = classify_event_side(EF_MISSION(group)->side, 0);
    uint8_t kind = EF_MISSION(group)->kind;
    return (kind == 1 || kind == 2) ? sprites[side][kind - 1] : -1;
}

static ef_addr32 event_node_at(ef_addr32 node, int16_t index, int stop_at_end)
{
    int16_t i;
    for (i = 0; i < index && (!stop_at_end || node != 0); ++i)
        node = EF_U32(node + 4u);
    return node;
}

static void append_replay_event(const ef_combat_result *result, int16_t sprite)
{
    war_replay_event *events = (war_replay_event *)ef_guest_memory_ptr(g_war_events);
    war_replay_event *event = &events[g_war_event_count];
    if (sprite >= 0)
        event->sprite = sprite;
    event->x = result->x;
    event->y = (int16_t)(400 - result->y);
    event->hour = result->hour;
    event->minute = result->minute;
    ++g_war_event_count;
}

static void count_debrief_event(const ef_combat_result *result)
{
    int16_t group;
    for (group = 0; group < g_match_group_count; ++group) {
        uint8_t *completed;
        int16_t i;
        if (g_debrief_roles[group] == 3 && result->target_kind == EF_RESULT_PLANE &&
            result->weapon >= EF_WEAPON_AIM_9S && result->weapon <= EF_WEAPON_S225)
            completed = g_debrief_role35_completed;
        else if (g_debrief_roles[group] == 1 && result->target_kind == EF_RESULT_GROUND &&
                 result->weapon == EF_WEAPON_ALARM)
            completed = g_debrief_role1_completed;
        else if (g_debrief_roles[group] == 11 && result->target_kind == EF_RESULT_SHIP &&
                 result->weapon == EF_WEAPON_SEA_EAGLE)
            completed = g_debrief_role11_completed;
        else
            continue;

        for (i = 0; i < (int16_t)g_match_group_sizes[group]; ++i)
            if (g_match_group_member_ids[group][i] == (uint16_t)result->shooter_unit)
                ++completed[i];
    }
}

/* 0xd68c: Construct the debrief map's ordered event sprites and tallies. */
void build_war_replay_events(void)
{
    uint16_t player_member;
    int16_t i;

    g_war_hour = g_war_track[1].hour;
    g_war_minute = g_war_track[1].minute;
    player_member = EF_U16(lookup_filtered_indexed_object(
        g_match_group_object_slots[(int16_t)g_debrief_player_group][0]) + 0x47u);
    g_war_events = c_malloc(g_combat_result_count * sizeof(war_replay_event));
    g_war_event_count = 0;
    if (g_runtime_input_byte_c == 0)
        return;

    for (i = 0; i < (int32_t)g_combat_result_count; ++i) {
        const ef_combat_result *result = EF_COMBAT_RESULT(i);
        if ((uint16_t)result->shooter_mission == g_runtime_input_word_a && result->outcome == EF_STATUS_DEAD)
            count_debrief_event(result);

        if ((uint16_t)result->target_mission == g_runtime_input_word_a &&
            result->target_flight == g_match_group_ids[(int16_t)g_debrief_player_group] &&
            result->outcome == EF_STATUS_DEAD) {
            append_replay_event(result,
                (uint16_t)result->target_unit == player_member && g_campaign_ended ? 14 : 13);
        }
        if ((uint16_t)result->shooter_mission != g_runtime_input_word_a ||
            result->shooter_flight != g_match_group_ids[(int16_t)g_debrief_player_group])
            continue;

        if (result->target_kind == EF_RESULT_AREA) {
            ef_addr32 node = event_node_at(g_campaign_targets.head, result->target_area, 0);
            append_replay_event(result, target_event_sprite(node));
        }
        if (result->target_kind == EF_RESULT_PLANE && result->outcome == EF_STATUS_DEAD) {
            ef_addr32 node = event_node_at(g_campaign_groups.head, result->target_mission, 1);
            append_replay_event(result, group_event_sprite(node));
        }
        if (result->target_kind == EF_RESULT_GROUND && result->outcome == EF_STATUS_DEAD) {
            ef_addr32 node = event_node_at(g_campaign_groups.head, result->target_mission, 1);
            append_replay_event(result, installation_event_sprite(node));
        }
    }
}
