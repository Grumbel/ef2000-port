/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"


/* Member update record, 27 bytes. */
#define UPDATE_SIZE           0x1bu
#define UPDATE_KIND(u)        EF_U8((u) + 0x00u)
#define UPDATE_TAG(u)         EF_U16((u) + 0x01u)
#define UPDATE_GROUP(u)       EF_U16((u) + 0x03u)
#define UPDATE_MEMBER(u)      EF_S16((u) + 0x05u)
#define UPDATE_DATA           0x09u

enum { UPDATE_REMOVE = 0, UPDATE_SET = 1, UPDATE_DESTROY = 2 };

enum { MEMBER_LIVE = 0, MEMBER_REMOVED = 1, MEMBER_DESTROYED = 9 };

#define STR_PURGE_ALLOC       0x0018f328u  /* "Unable to alloc [%d] for groups in PurgeG..." */

static void remove_group(ef_addr32 group, ef_addr32 head, ef_addr32 tail)
{
    unlink_node_bc594(group, head, tail);
    free_object_array_b17d4(group);
}

static int is_finished_group(ef_addr32 group, ef_addr32 list, uint32_t extra)
{
    uint8_t type = EF_MISSION(group)->type;

    if (EF_MISSION(group)->kind == EF_MISSION_KIND_GROUND)
        return 1;
    if (type == EF_MISSION_AIR_DEFENSE || type == EF_MISSION_ANTI_PLAYER_AA
        || type == EF_MISSION_ANTI_PLAYER_SA || type == EF_MISSION_ANTI_PLAYER_SAS)
        return 1;
    return EF_MISSION(group)->kind == EF_MISSION_KIND_PLANE
        && (uint16_t)list_has_matching_entry_cb984(group, list, extra) != 0;
}

/* Apply the update records addressed to one member of a group. */
static void apply_updates(ef_addr32 group, int32_t index, ef_mission_flight *member,
                          ef_addr32 updates, int32_t update_count)
{
    ef_addr32 u = updates;
    int32_t k;
    uint32_t b;

    for (k = 0; k < update_count; k++, u += UPDATE_SIZE) {
        if (UPDATE_GROUP(u) != (uint16_t)EF_MISSION(group)->number || UPDATE_MEMBER(u) != index)
            continue;
        switch (UPDATE_KIND(u)) {
        case UPDATE_REMOVE:
            member->status = MEMBER_REMOVED;
            break;
        case UPDATE_SET:
            member->status = MEMBER_LIVE;
            for (b = 0; b < sizeof member->start; b++)
                ((uint8_t *)&member->start)[b] = EF_U8(u + UPDATE_DATA + b);
            member->last_waypoint = (int16_t)UPDATE_TAG(u);
            break;
        case UPDATE_DESTROY:
            member->status = MEMBER_DESTROYED;
            break;
        }
    }
}

/* Drop the non-live members of a group, or the whole group when none is live. */
static void compact_group(ef_addr32 group, ef_addr32 head, ef_addr32 tail)
{
    uint32_t count = EF_MISSION(group)->flight_count;
    uint32_t live = 0, j, size;
    ef_addr32 members, packed;
    ef_mission_flight *member, *dst;

    for (j = 0; j < count; j++)
        if (EF_MISSION_FLIGHT(group, j)->status == MEMBER_LIVE)
            live++;
    if (live == 0) {
        remove_group(group, head, tail);
        return;
    }
    if (live >= count)
        return;

    size = live * sizeof(ef_mission_flight);
    packed = guest_fn_cc6c0_z(size, STR_PURGE_ALLOC, size);
    fill_bytes_b3fb0(packed, 0, size);
    dst = EF_MISSION_FLIGHT_AT(packed);
    for (j = 0; j < EF_MISSION(group)->flight_count; j++) {
        member = EF_MISSION_FLIGHT(group, j);
        if (member->status == MEMBER_LIVE) {
            *dst++ = *member;
        } else {
            free_object_b1740(ef_guest_address(member));
        }
    }
    members = EF_MISSION(group)->flights;
    if (members != 0) {
        free_checked(members);
        EF_MISSION(group)->flights = 0;
    }
    EF_MISSION(group)->flights = packed;
    EF_MISSION(group)->flight_count = (uint8_t)live;
}

/* 0xcb9f4, 608 bytes (PurgeGroups). Walk the group list at *head: remove
 * finished groups (ground units, air defence and anti-player missions, or
 * plane groups 0xcb984 matches in list), and apply the member update records to the
 * others (0 marks a member removed, 1 revives it with new data, 2 marks
 * it destroyed). Then compact each group to its live members, removing
 * groups without one, and renumber the remaining groups. */
void purge_groups_cb9f4(ef_addr32 head, ef_addr32 tail, ef_addr32 list, uint32_t extra,
                        ef_addr32 updates, int32_t update_count)
{
    ef_addr32 group, next;
    int32_t j;
    uint16_t index;

    for (group = EF_U32(head); group != 0; group = next) {
        next = EF_MISSION(group)->next;
        if (is_finished_group(group, list, extra)) {
            remove_group(group, head, tail);
            continue;
        }
        for (j = 0; j < EF_MISSION(group)->flight_count; j++)
            apply_updates(group, j, EF_MISSION_FLIGHT(group, j),
                          updates, update_count);
    }

    for (group = EF_U32(head); group != 0; group = next) {
        next = EF_MISSION(group)->next;
        compact_group(group, head, tail);
    }

    index = 0;
    for (group = EF_U32(head); group != 0; group = EF_MISSION(group)->next)
        EF_MISSION(group)->number = (int16_t)index++;
}
