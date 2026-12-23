/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Finding the campaign nodes that match keys and kinds. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb0554, 69 bytes. Whether the list NAVIGATION holds routes from the base
 * BASE to the grid cell of the base OTHER. */
uint32_t list_has_match_b0554(ef_addr32 base, ef_addr32 other, ef_addr32 navigation)
{
    uint32_t cell = guest_fn_ca9fc(EF_BASE(other)->position.x, EF_BASE(other)->position.y);
    ef_addr32 node = EF_U32(navigation);

    while (node != 0) {
        const ef_mission_position *from = &EF_NAVIGATION(node)->position;

        if (from->x == EF_BASE(base)->position.x && from->y == EF_BASE(base)->position.y
            && (int16_t)cell == EF_NAVIGATION(node)->grid_cell)
            return 1;
        node = EF_NAVIGATION(node)->next;
    }
    return 0;
}

/* 0xb4c20, 91 bytes. Find a kind-0x31 child (following the first link) that passes the check. */
ef_addr32 find_child_b4c20(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->previous;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && ((uint16_t)side_is_hostile(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->previous;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb4c7c, 93 bytes. Find a kind-0x31 sibling (following the second link) that passes the check. */
ef_addr32 find_sibling_b4c7c(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->next;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && ((uint16_t)side_is_hostile(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->next;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb4cdc, 91 bytes. As find_child_b4c20 with the 0xcc22c check. */
ef_addr32 find_child_b4cdc(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->previous;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && (guest_fn_cc22c(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->previous;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb4d38, 93 bytes. As find_sibling_b4c7c with the 0xcc22c check. */
ef_addr32 find_sibling_b4d38(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_BASE(parent)->number == EF_BASE(key)->number) {
            for (;;) {
                ef_addr32 child = EF_BASE(parent)->next;

                if (child == 0)
                    return 0;
                if (EF_BASE(child)->type == EF_TARGET_AIRFIELD
                    && (guest_fn_cc22c(kind, EF_BASE(child)->side, context) & 0xffffu) != 0)
                    return child;
                parent = EF_BASE(parent)->next;
            }
        }
        parent = EF_BASE(parent)->next;
    }
    return 0;
}

/* 0xb55f8, 69 bytes. The routes of KIND from the base FROM to the base TO in
 * the list NAVIGATION, or 0. */
ef_addr32 find_node_b55f8(ef_addr32 navigation, ef_addr32 from, ef_addr32 to, uint8_t kind)
{
    ef_addr32 node = EF_U32(navigation);

    while (node != 0) {
        const ef_mission_position *position = &EF_NAVIGATION(node)->position;

        if (position->x == EF_BASE(from)->position.x && position->y == EF_BASE(from)->position.y
            && position->offset_x == (int16_t)EF_BASE(to)->position.x
            && position->offset_y == (int16_t)EF_BASE(to)->position.y
            && EF_NAVIGATION(node)->kind == kind)
            return node;
        node = EF_NAVIGATION(node)->next;
    }
    return 0;
}

/* 0xbd8c8, 100 bytes. True when the list's index-th node matching the criteria exists. */
uint32_t nth_match_exists_bd8c8(uint8_t kind, int16_t index, uint8_t sub, ef_addr32 target, ef_addr32 stack_list)
{
    ef_addr32 node = EF_U32(stack_list);
    uint16_t seen = 0;

    while (node != 0) {
        if (EF_MOBILE(node)->type == kind && EF_MOBILE(node)->status == EF_STATUS_OK && EF_MOBILE(node)->assigned == 0
            && EF_MOBILE(node)->side == sub && EF_MOBILE(node)->position.x == EF_U32(target + 0x11u)
            && EF_MOBILE(node)->position.y == EF_U32(target + 0x15u))
            seen++;
        if (seen == (uint16_t)index)
            return 1;
        node = EF_MOBILE(node)->next;
    }
    return 0;
}

/* 0xbe438, 69 bytes. Find the kind-2 node of the list whose target matches the two keys and is valid. */
ef_addr32 find_target_be438(uint32_t key_a, uint32_t key_b, ef_addr32 list)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, 0);

        if (key_a == flight->start.x && key_b == flight->start.y && EF_MISSION(node)->kind == EF_MISSION_KIND_GROUND
            && (is_kind_bcbc0(flight->type) & 0xffffu) != 0)
            return node;
        node = EF_MISSION(node)->next;
    }
    return 0;
}

/* 0xcc468, 74 bytes. Whether SIDE has an enemy. */
uint32_t side_has_enemy(uint8_t side, ef_addr32 sides)
{
    ef_addr32 node = EF_U32(sides);

    while (node != 0) {
        if (EF_SIDE(node)->side == side) {
            int16_t i;

            for (i = 0; i < EF_SIDE(node)->count; i++) {
                if (EF_S8(EF_SIDE(node)->relations + (uint32_t)(int32_t)i) < 0)
                    return 1;
            }
            return 0;
        }
        node = EF_SIDE(node)->next;
    }
    return 0;
}

/* 0xcc164, 36 bytes. Make OTHER an enemy of the side at INDEX of the list
 * SIDES for the longest time. */
void make_side_hostile(uint8_t index, uint8_t other, ef_addr32 sides)
{
    ef_addr32 side = list_nth(sides, index);

    EF_U8(EF_SIDE(side)->relations + other) = (uint8_t)EF_RELATION_ENEMY;
    EF_U8(EF_SIDE(side)->relation_timers + other) = 0x7f;
}

/* 0xcc188, 36 bytes. As 0xcc164, but make OTHER a friend. */
void make_side_friendly(uint8_t index, uint8_t other, ef_addr32 sides)
{
    ef_addr32 side = list_nth(sides, index);

    EF_U8(EF_SIDE(side)->relations + other) = EF_RELATION_FRIEND;
    EF_U8(EF_SIDE(side)->relation_timers + other) = 0x7f;
}

/* The next three functions read the relation of SIDE to the side OTHER (low
 * byte) from the list SIDES. Disputed areas and those of no side have no
 * relation. */
static ef_campaign_side *find_side(ef_addr32 sides, uint8_t side)
{
    ef_addr32 address = EF_U32(sides);

    while (address != 0) {
        ef_campaign_side *record = EF_SIDE(address);
        if (record->side == side)
            return record;
        address = record->next;
    }
    return 0;
}

/* 0xcc1ac, 61 bytes. Is OTHER an enemy to SIDE? */
uint32_t side_is_hostile(uint8_t side, uint32_t other, ef_addr32 sides)
{
    const ef_campaign_side *record = find_side(sides, side);

    other &= 0xffu;
    if (record == 0 || other == EF_SIDE_NONE || other == EF_SIDE_DISPUTED)
        return 0;
    return (int8_t)EF_U8(record->relations + other) < 0;
}

/* 0xcc1ec, 61 bytes. Is OTHER neutral to SIDE? */
uint32_t side_is_neutral(uint8_t side, uint32_t other, ef_addr32 sides)
{
    const ef_campaign_side *record = find_side(sides, side);

    other &= 0xffu;
    if (record == 0 || other == EF_SIDE_NONE || other == EF_SIDE_DISPUTED)
        return 0;
    return EF_U8(record->relations + other) == 0;
}

/* 0xcc22c, 61 bytes. Is OTHER a friend to SIDE? */
uint32_t side_is_friendly(uint8_t side, uint32_t other, ef_addr32 sides)
{
    const ef_campaign_side *record = find_side(sides, side);

    other &= 0xffu;
    if (record == 0 || other == EF_SIDE_NONE || other == EF_SIDE_DISPUTED)
        return 0;
    return (int8_t)EF_U8(record->relations + other) > 0;
}

/* 0xcc26c, 25 bytes. The record of SIDE in the list SIDES, or 0. */
ef_addr32 find_campaign_side(uint8_t side, ef_addr32 sides)
{
    ef_addr32 node = EF_U32(sides);

    while (node != 0) {
        if (EF_SIDE(node)->side == side)
            return node;
        node = EF_SIDE(node)->next;
    }
    return 0;
}
