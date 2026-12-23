/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Applying the recorded events to the campaign. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED campaign_record_event {
    uint8_t reserved_00[12];
    int16_t state;
    uint8_t damage;
    uint8_t reserved_0f;
    int16_t kind;
    uint8_t reserved_12[8];
    uint16_t target_id;
    uint8_t reserved_1c[24];
    uint16_t source_id;
} campaign_record_event;

typedef struct EF_PACKED campaign_event_node {
    uint8_t reserved_00[4];
    ef_addr32 next;
    uint8_t reserved_08[3];
    uint8_t group;
    uint8_t reserved_0c;
    uint8_t state;
    uint8_t reserved_0e[5];
    uint16_t id;
    uint8_t health;
    uint8_t reset_pending;
    uint8_t reserved_17[54];
    ef_addr32 statistics;
} campaign_event_node;

typedef struct EF_PACKED campaign_event_statistics {
    uint8_t reserved_00[10];
    int16_t events;
    int16_t ground_events;
    int16_t group_events;
    int16_t ground_score;
    int16_t combined_score;
    int16_t event_count_band;
} campaign_event_statistics;

EF_STATIC_ASSERT(campaign_event_size, sizeof(campaign_record_event) == 54);
EF_STATIC_ASSERT(campaign_event_state_off, offsetof(campaign_record_event, state) == 12);
EF_STATIC_ASSERT(campaign_event_damage_off, offsetof(campaign_record_event, damage) == 14);
EF_STATIC_ASSERT(campaign_event_kind_off, offsetof(campaign_record_event, kind) == 16);
EF_STATIC_ASSERT(campaign_event_target_off, offsetof(campaign_record_event, target_id) == 26);
EF_STATIC_ASSERT(campaign_event_source_off, offsetof(campaign_record_event, source_id) == 52);
EF_STATIC_ASSERT(campaign_event_node_next_off, offsetof(campaign_event_node, next) == 4);
EF_STATIC_ASSERT(campaign_event_node_group_off, offsetof(campaign_event_node, group) == 11);
EF_STATIC_ASSERT(campaign_event_node_state_off, offsetof(campaign_event_node, state) == 13);
EF_STATIC_ASSERT(campaign_event_node_id_off, offsetof(campaign_event_node, id) == 19);
EF_STATIC_ASSERT(campaign_event_node_health_off, offsetof(campaign_event_node, health) == 21);
EF_STATIC_ASSERT(campaign_event_node_reset_off, offsetof(campaign_event_node, reset_pending) == 22);
EF_STATIC_ASSERT(campaign_event_node_stats_off, offsetof(campaign_event_node, statistics) == 77);
EF_STATIC_ASSERT(campaign_event_stats_count_off, offsetof(campaign_event_statistics, events) == 10);
EF_STATIC_ASSERT(campaign_event_stats_ground_off, offsetof(campaign_event_statistics, ground_events) == 12);
EF_STATIC_ASSERT(campaign_event_stats_group_off, offsetof(campaign_event_statistics, group_events) == 14);
EF_STATIC_ASSERT(campaign_event_stats_ground_score_off, offsetof(campaign_event_statistics, ground_score) == 16);
EF_STATIC_ASSERT(campaign_event_stats_combined_score_off, offsetof(campaign_event_statistics, combined_score) == 18);
EF_STATIC_ASSERT(campaign_event_stats_band_off, offsetof(campaign_event_statistics, event_count_band) == 20);

#ifdef __WATCOMC__
static int32_t store_campaign_score(double score);
#pragma aux store_campaign_score = "push eax" "fistp dword ptr [esp]" "pop eax"     parm [8087] value [eax] modify exact [eax]
#else
static int32_t store_campaign_score(double score)
{
    return (int32_t)score;
}
#endif

static void update_campaign_event_statistics(campaign_event_statistics *stats, int16_t kind)
{
    double share;
    double ground_share;
    double group_share;

    stats->events = (int16_t)(stats->events + 1);
    if (kind == 0)
        stats->ground_events = (int16_t)(stats->ground_events + 1);
    if (kind == 3)
        stats->group_events = (int16_t)(stats->group_events + 1);

    share = 1.0 / stats->events;
    ground_share = stats->ground_events * share;
    group_share = stats->group_events * share;
    stats->combined_score = (int16_t)store_campaign_score(truncate_9d72c(
        (stats->combined_score + (group_share + ground_share) *
         g_campaign_record_blend * g_campaign_event_weight) * g_campaign_record_blend));
    stats->ground_score = (int16_t)store_campaign_score(truncate_9d72c(
        (stats->ground_score + ground_share * g_campaign_event_weight) *
        g_campaign_record_blend));
    stats->event_count_band = (int16_t)(stats->events / 10 + 1);
}

/* 0xcafc8, 443 bytes. Apply each event in order to the live campaign nodes. */
void apply_campaign_record_events_cafc8(ef_addr32 list, ef_addr32 events, int32_t count)
{
    const campaign_record_event *table = ef_guest_memory_ptr(events);
    int16_t index;

    for (index = 0; index < count; ++index) {
        const campaign_record_event *event = &table[index];
        ef_addr32 address;

        for (address = EF_U32(list); address != 0;) {
            campaign_event_node *node = ef_guest_memory_ptr(address);

            if (node->state != 7) {
                if (node->reset_pending != 0) {
                    node->reset_pending = 0;
                    node->state = 0;
                    node->health = 100;
                }
                if (node->id == event->source_id && node->group == 0) {
                    if (node->statistics != 0)
                        update_campaign_event_statistics(
                            ef_guest_memory_ptr(node->statistics), event->kind);
                } else if (node->id == event->target_id &&
                           (event->kind == 0 || event->kind == 1 || event->kind == 2)) {
                    node->health = (uint8_t)(node->health - event->damage);
                    if (event->state != 6)
                        node->state = (uint8_t)event->state;
                    if (node->health < 75)
                        node->state = 1;
                    if (node->state == 2)
                        node->reset_pending = 1;
                }
            }
            address = node->next;
        }
    }
}
