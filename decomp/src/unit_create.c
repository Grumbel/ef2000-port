/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Creating a unit of a unit type: slot allocation, record setup and the
 * type's member list (0x8c49c). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define MAX_MEMBERS          6

#define PLACE_FORMATION_A    7u
#define PLACE_FORMATION_B    0x0au
#define PLACE_AT_SLOT        0x0cu

#define ROLE_ENTRY           5u
#define ROLE_CLAIM           8u
#define ROLE_BIND            4u

#define NO_SLOT              0xffu
#define DEFAULT_NAME         0x0018a8d0u  /* 9 bytes */
#define CLASS_FLAGS(class)   EF_U8(0x001285a3u + (uint32_t)(class) * 0xe5u)
#define CLASS_PENDING        0x20u

#define UNIT_SLOT            0x16u  /* word */
#define UNIT_PAGE            0x20u  /* int16 */
#define UNIT_TYPE            0x28u  /* word */
#define UNIT_MEMBER_INDEX    0x2au  /* byte */
#define UNIT_NAME            0x2bu
#define UNIT_NAME_ENTRY      0x3fu
#define UNIT_PARTNER         0x43u  /* word: paired unit's slot, 0xff none */
#define UNIT_FLAG            0x45u  /* word */
#define UNIT_ORDER           0x47u  /* word */
#define UNIT_CLASS           0xe9u  /* byte */

/* Add SLOT to the first free member word of TYPE; returns its index. */
static uint8_t add_member(int16_t type, int16_t slot)
{
    uint8_t index;

    if ((uint16_t)EF_FLIGHT_GROUP(type)->units[0] == NO_SLOT) {
        EF_FLIGHT_GROUP(type)->units[0] = slot;
        return 0;
    }
    for (index = 1; index < MAX_MEMBERS && (uint16_t)EF_FLIGHT_GROUP(type)->units[index] != NO_SLOT; index++)
        ;
    EF_FLIGHT_GROUP(type)->units[index] = slot; /* a full type overruns into +0x5c */
    return index;
}

/* Pair UNIT with the first other member of TYPE that has no partner. */
static void pair_with_member(ef_addr32 unit, int16_t type)
{
    uint8_t index, partner = NO_SLOT;
    ef_addr32 other;

    EF_U16(unit + UNIT_PARTNER) = NO_SLOT;
    for (index = 0; index < MAX_MEMBERS; index++) {
        other = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(type)->units[index]);
        if (partner == NO_SLOT && other != 0u && other != unit && EF_S16(other + UNIT_PARTNER) == NO_SLOT) {
            EF_U16(unit + UNIT_PARTNER) = EF_U16(other + UNIT_SLOT);
            partner = index;
            EF_U16(other + UNIT_PARTNER) = EF_U16(unit + UNIT_SLOT);
        }
    }
}

static void place_unit(ef_addr32 unit, int16_t type)
{
    ef_flight_group *entry = EF_FLIGHT_GROUP(type);
    int16_t slot = EF_S16(unit + UNIT_SLOT);

    switch (entry->mode) {
    case PLACE_FORMATION_A:
    case PLACE_FORMATION_B:
        place_unit_in_formation_7ee8(slot, entry->base);
        break;
    case PLACE_AT_SLOT:
        place_unit_at_slot_7e44(slot, entry->base);
        break;
    default:
        guest_fn_6d38c_w((int32_t)slot, ef_guest_address(entry->position), EF_DOUBLE_WORDS(entry->heading),
                         0, 0, 0, 0, EF_DOUBLE_WORDS(entry->speed),
                         EF_DOUBLE_WORDS(entry->fuel), entry->mode);
        break;
    }
}

/* 0x8c49c, 1169 bytes. Allocate a unit slot (0x8c0f0; none: return) for
 * a unit of TYPE named NAME (the default name when 0) with FLAG and ORDER,
 * reset its record, add it to the type's members and pair it with the first
 * unpaired one, place it by the type's placement kind, reset its weapons,
 * links, speed and limits, count it in the type and bind it by the type's
 * role. In the campaign the record also gets its page, notifications and
 * UI template. UNUSED is the caller's stack argument the original ignores. */
void create_unit_8c49c(int16_t type, ef_addr32 name, uint8_t flag, uint32_t unused, uint16_t order)
{
    ef_addr32 unit, key;
    int16_t slot;
    uint8_t role;

    (void)unused;
    slot = (int16_t)allocate_unit_slot_8c0f0(0);
    if (slot == -1)
        return;
    unit = indexed_object_direct_slot(slot);
    EF_U16(unit + UNIT_SLOT) = (uint16_t)slot;
    EF_U16(unit + 0x1au) = 0;
    EF_U8(unit + 0x24u) &= 0xe3u;
    EF_U8(unit + 0x26u) &= 0x9fu;
    if (name != 0u) {
        copy_string_9d749(unit + UNIT_NAME, name);
        key = name;
    } else {
        EF_U32(unit + UNIT_NAME) = EF_U32(DEFAULT_NAME);
        EF_U32(unit + UNIT_NAME + 4u) = EF_U32(DEFAULT_NAME + 4u);
        EF_U8(unit + UNIT_NAME + 8u) = EF_U8(DEFAULT_NAME + 8u);
        key = DEFAULT_NAME;
    }
    EF_U32(unit + UNIT_NAME_ENTRY) = find_named_entry_81354(key);
    EF_U8(unit + UNIT_CLASS) = EF_FLIGHT_GROUP(type)->aircraft;
    EF_U16(unit + UNIT_FLAG) = flag;
    if (g_flight_world_active != 0u) {
        EF_U16(unit + UNIT_PAGE) = (uint16_t)lookup_record_value(EF_U8(unit + UNIT_CLASS));
        select_page_9e3f8((uint32_t)(int32_t)EF_S16(unit + UNIT_PAGE));
        if (EF_U8(unit + UNIT_CLASS) == 0x20u)
            count_pending_77748();
    }
    EF_U16(unit + UNIT_TYPE) = (uint16_t)type;
    EF_U8(unit + 0x16du) = 2;
    EF_U8(unit + 0x16eu) = 0;
    EF_U8(unit + UNIT_MEMBER_INDEX) = add_member(type, slot);
    pair_with_member(unit, type);

    EF_U32(unit + 0x61u) = 0;
    EF_U32(unit + 0x65u) = 0;
    EF_U32(unit + 0x69u) = 0;
    EF_U32(unit + 0x6du) = 0;
    EF_U32(unit + 0x71u) = 0;
    EF_U32(unit + 0x75u) = 0;
    EF_U8(unit + 0x16cu) = EF_FLIGHT_GROUP(type)->mode;
    place_unit(unit, type);
    init_weapon_slots_8ca24(unit, (uint32_t)(int32_t)type);
    if (g_flight_world_active != 0u)
        notify_record_action_8c988(unit);

    EF_U16(unit + 0x146u) = NO_SLOT;
    EF_U16(unit + 0x158u) = NO_SLOT;
    EF_U32(unit + 0x15au) = 0;
    EF_U32(unit + 0x15eu) = 0;
    EF_U16(unit + 0x16au) = NO_SLOT;
    EF_U32(unit + 0x1cu) = 0;
    EF_U32(unit + 0x148u) = 0;
    EF_U32(unit + 0x14cu) = 0;
    EF_U32(unit + 0x150u) = 0;
    EF_U32(unit + 0x154u) = 0;
    reset_unit_links_8ccec(slot);
    set_unit_speed_8cc40(slot);

    EF_FLIGHT_GROUP(type)->count++;
    role = EF_FLIGHT_GROUP(type)->mission;
    if (role == ROLE_ENTRY)
        bind_unit_entry_76b80((uint32_t)(int32_t)slot);
    if (EF_FLIGHT_GROUP(type)->mission == ROLE_CLAIM)
        claim_unit_slot_39e0c(slot);
    if (EF_FLIGHT_GROUP(type)->mission == ROLE_BIND)
        bind_object_slot_6e74((uint32_t)(int32_t)slot);
    reset_object_limit(slot);
    EF_U8(unit + 0x1d7u) = (uint8_t)first_nonignored_activity_slot(slot);

    if (g_flight_world_active != 0u && EF_U8(unit + UNIT_CLASS) == 0u)
        clear_named_references_8ef38(unit);
    if (CLASS_FLAGS(EF_U8(unit + UNIT_CLASS)) != 0u)
        EF_U8(unit + 0x25u) = (uint8_t)((EF_U8(unit + 0x25u) & 0xafu) | CLASS_PENDING);
    else
        EF_U8(unit + 0x25u) &= (uint8_t)~CLASS_PENDING;
    EF_U16(unit + UNIT_ORDER) = order;
    if (g_flight_world_active != 0u) {
        update_ui_record_from_template(EF_S16(unit + UNIT_PAGE), unit + 0x20du);
        EF_U32(unit + 0x230u) = select_slot_8c930(EF_S16(unit + UNIT_PAGE));
    }
}

/* 0x8c930, 52 bytes. Select the page slot for a page id, or 0 when the page table lacks it. */
uint32_t select_slot_8c930(int16_t page_id)
{
    uint32_t table = guest_fn_a1a40_key(0x0018a8dcu);
    uint32_t entry;

    if (table == 0)
        return 0;
    entry = find_page_pair_a1a90(page_id, (int32_t)table);
    if (entry == 0)
        return 0;
    return select_page_slot_a0de0(page_id, (int16_t)EF_U16(entry));
}
