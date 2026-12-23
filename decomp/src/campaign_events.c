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

EF_STATIC_ASSERT(campaign_event_size, sizeof(campaign_record_event) == 54);
EF_STATIC_ASSERT(campaign_event_state_off, offsetof(campaign_record_event, state) == 12);
EF_STATIC_ASSERT(campaign_event_damage_off, offsetof(campaign_record_event, damage) == 14);
EF_STATIC_ASSERT(campaign_event_kind_off, offsetof(campaign_record_event, kind) == 16);
EF_STATIC_ASSERT(campaign_event_target_off, offsetof(campaign_record_event, target_id) == 26);
EF_STATIC_ASSERT(campaign_event_source_off, offsetof(campaign_record_event, source_id) == 52);

#ifdef __WATCOMC__
static int32_t store_campaign_score(double score);
#pragma aux store_campaign_score = "push eax" "fistp dword ptr [esp]" "pop eax"     parm [8087] value [eax] modify exact [eax]
#else
static int32_t store_campaign_score(double score)
{
    return (int32_t)score;
}
#endif

static void add_pilot_result(ef_campaign_pilot *pilot, int16_t kind)
{
    double share;
    double plane_share;
    double area_share;

    pilot->results = (int16_t)(pilot->results + 1);
    if (kind == 0)
        pilot->plane_results = (int16_t)(pilot->plane_results + 1);
    if (kind == 3)
        pilot->area_results = (int16_t)(pilot->area_results + 1);

    share = 1.0 / pilot->results;
    plane_share = pilot->plane_results * share;
    area_share = pilot->area_results * share;
    pilot->combined_score = (int16_t)store_campaign_score(truncate_9d72c(
        (pilot->combined_score + (area_share + plane_share) *
         g_campaign_record_blend * g_campaign_event_weight) * g_campaign_record_blend));
    pilot->plane_score = (int16_t)store_campaign_score(truncate_9d72c(
        (pilot->plane_score + plane_share * g_campaign_event_weight) *
        g_campaign_record_blend));
    pilot->results_band = (int16_t)(pilot->results / 10 + 1);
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
            ef_campaign_mobile *node = EF_MOBILE(address);

            if (node->status != EF_STATUS_RESERVED) {
                if (node->repair != 0) {
                    node->repair = 0;
                    node->status = EF_STATUS_OK;
                    node->health = 100;
                }
                if (node->number == event->source_id && node->kind == EF_MISSION_KIND_PLANE) {
                    if (node->pilot != 0)
                        add_pilot_result(
                            EF_PILOT(node->pilot), event->kind);
                } else if (node->number == event->target_id &&
                           (event->kind == 0 || event->kind == 1 || event->kind == 2)) {
                    node->health = (uint8_t)(node->health - event->damage);
                    if (event->state != EF_STATUS_UNKNOWN)
                        node->status = (uint8_t)event->state;
                    if (node->health < 75)
                        node->status = EF_STATUS_DEAD;
                    if (node->status == EF_STATUS_CRIPPLED)
                        node->repair = 1;
                }
            }
            address = node->next;
        }
    }
}
