/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Whether a target group has been knocked out. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/campaign_nodes.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define WRECKED 25u       /* health at or below counts as destroyed */
#define INTACT 100u
#define LOST_SHARE 0x0018eb84u      /* 0.4 */
#define AIRFIELD_SHARE 0x0018eb7cu  /* 0.65 */
#define SHIPS_SHARE 0x0018eb74u     /* 0.5 */

static int is_member_unit(const ef_mission_target *member)
{
    uint8_t type = member->kind;

    return member->value != 0u && type != EF_TARGET_DEFENCE_SITE && type != EF_TARGET_RESERVED_SITE;
}

static double share(int32_t part, int32_t whole)
{
    return (double)(int16_t)part / (double)(int16_t)whole;
}

static uint32_t generic_knocked_out(ef_addr32 group)
{
    int32_t units = 0;
    int32_t wrecked = 0;
    int16_t i;

    for (i = 0; i < EF_AREA(group)->part_count; ++i) {
        const ef_mission_target *member = EF_AREA_PART(group, i);
        if (is_member_unit(member)) {
            if (member->health <= WRECKED)
                ++wrecked;
            ++units;
        }
    }
    if ((int16_t)units == 0)
        return 1u;
    return share(wrecked, units) > EF_F64(LOST_SHARE) ? 1u : 0u;
}

/* Airfields: any intact runway (types 0x35/0x37) keeps it open; else
 * enough of the facilities (0x32..0x34, 0x36) must be wrecked. */
static uint32_t airfield_knocked_out(ef_addr32 group)
{
    int32_t facilities = 0;
    int32_t wrecked = 0;
    int32_t runways = 0;
    int16_t i;

    for (i = 0; i < EF_AREA(group)->part_count; ++i) {
        const ef_mission_target *member = EF_AREA_PART(group, i);
        uint8_t type = member->kind;
        if ((type == EF_TARGET_RUNWAY || type == EF_TARGET_CONTROL_TOWER) && member->health >= INTACT) {
            ++runways;
        } else if (type == EF_TARGET_APRON || type == EF_TARGET_HAS2 || type == EF_TARGET_HANGAR4 || type == EF_TARGET_HANGAR8) {
            if (member->health <= WRECKED)
                ++wrecked;
            ++facilities;
        }
    }
    if ((int16_t)facilities == 0)
        return 1u;
    if ((int16_t)runways != 0)
        return 0u;
    if (share(wrecked, facilities) < EF_F64(AIRFIELD_SHARE))
        return 0u;
    return 1u;
}

/* Naval groups: any intact capital ship (0x4b/0x4d) keeps it alive;
 * else half of all members must be wrecked. */
static uint32_t ships_knocked_out(ef_addr32 group)
{
    int32_t members = 0;
    int32_t wrecked = 0;
    int32_t capital = 0;
    int16_t i;

    for (i = 0; i < EF_AREA(group)->part_count; ++i) {
        const ef_mission_target *member = EF_AREA_PART(group, i);
        uint8_t type = member->kind;
        if ((type == EF_TARGET_QUAY || type == EF_TARGET_DOCKSIDE_CRANE) && member->health >= INTACT)
            ++capital;
        else if (is_member_unit(member) && member->health <= WRECKED)
            ++wrecked;
        ++members;
    }
    if ((int16_t)capital != 0)
        return 0u;
    /* An empty group divides 0/0; the x87 compare is unordered and the original reports it intact. */
    if (!(share(wrecked, members) >= EF_F64(SHIPS_SHARE)))
        return 0u;
    return 1u;
}

/* 0x000bc7ec, 711 bytes. 1 when the target group GROUP is knocked out:
 * no units are left or the wrecked share exceeds 40% (airfields and
 * naval groups have their own rules); 0 for group kinds that cannot be. */
uint32_t group_knocked_out_bc7ec(ef_addr32 group)
{
    switch (EF_AREA(group)->type) {
    case EF_TARGET_EWR_SITE:
    case EF_TARGET_C4_TYPE:
    case EF_TARGET_SUPPLY_DUMP:
    case EF_TARGET_CHOKE_POINT:
    case EF_TARGET_POLITICAL_INDUSTRIAL:
    case EF_TARGET_POL_TYPE:
    case EF_TARGET_POWER_STATION:
    case EF_TARGET_AIR_DEFENSE:
    case EF_TARGET_DAM:
    case EF_TARGET_OIL_AND_SUPPLY_DUMP:
        return generic_knocked_out(group);
    case EF_TARGET_AIRFIELD:
        return airfield_knocked_out(group);
    case EF_TARGET_PORT:
        return ships_knocked_out(group);
    default:
        return 0u;
    }
}
