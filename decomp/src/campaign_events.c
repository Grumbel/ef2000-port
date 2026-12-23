/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Applying the combat results to the campaign. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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
    if (kind == EF_RESULT_PLANE)
        pilot->plane_results = (int16_t)(pilot->plane_results + 1);
    if (kind == EF_RESULT_AREA)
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

/* 0xcafc8, 443 bytes. Apply the COUNT combat results at RESULTS to the units of
 * LIST: the shooter's pilot gets the result, the target the damage. */
void apply_combat_results(ef_addr32 list, ef_addr32 results, int32_t count)
{
    int16_t index;

    for (index = 0; index < count; ++index) {
        const ef_combat_result *result = EF_RESULT_AT(results, index);
        ef_addr32 address;

        for (address = EF_U32(list); address != 0;) {
            ef_campaign_mobile *node = EF_MOBILE(address);

            if (node->status != EF_STATUS_RESERVED) {
                if (node->repair != 0) {
                    node->repair = 0;
                    node->status = EF_STATUS_OK;
                    node->health = 100;
                }
                if (node->number == (uint16_t)result->shooter_unit && node->kind == EF_MISSION_KIND_PLANE) {
                    if (node->pilot != 0)
                        add_pilot_result(EF_PILOT(node->pilot), result->target_kind);
                } else if (node->number == (uint16_t)result->target_unit &&
                           (result->target_kind == EF_RESULT_PLANE || result->target_kind == EF_RESULT_SHIP ||
                            result->target_kind == EF_RESULT_GROUND)) {
                    node->health = (uint8_t)(node->health - result->damage);
                    if (result->outcome != EF_STATUS_UNKNOWN)
                        node->status = (uint8_t)result->outcome;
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
