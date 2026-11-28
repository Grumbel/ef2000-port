/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Creating a unit of a unit type: slot allocation, record setup and the
 * type's member list (0x8c49c). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT_TYPES           EF_U32(0x0019bb58u)
#define UNIT_TYPE_SIZE       0xca
#define TYPE_CLASS           0x19u  /* byte */
#define TYPE_PLACEMENT       0x1au  /* byte */
#define TYPE_ROLE            0x1bu  /* byte */
#define TYPE_UNIT_COUNT      0x4fu  /* byte */
#define TYPE_MEMBERS         0x50u  /* 6 slot words, 0xff free */
#define TYPE_FORMATION       0x5fu  /* byte */
#define TYPE_POSITION        0x61u
#define TYPE_HEADING         0x81u  /* double */
#define TYPE_PLACE_B         0x79u  /* double */
#define TYPE_PLACE_C         0x99u  /* double */
#define MAX_MEMBERS          6

#define PLACE_FORMATION_A    7u
#define PLACE_FORMATION_B    0x0au
#define PLACE_AT_SLOT        0x0cu

#define ROLE_ENTRY           5u
#define ROLE_CLAIM           8u
#define ROLE_BIND            4u

#define NO_SLOT              0xffu
#define DEFAULT_NAME         0x0018a8d0u  /* 9 bytes */
#define CAMPAIGN_ACTIVE      EF_U8(0x00125847u)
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

static ef_addr32 unit_type(int16_t type)
{
    return UNIT_TYPES + (uint32_t)((int32_t)type * UNIT_TYPE_SIZE);
}

static ef_addr32 type_member(int16_t type, uint32_t index)
{
    return unit_type(type) + TYPE_MEMBERS + 2u * index;
}

/* Add SLOT to the first free member word of TYPE; returns its index. */
static uint8_t add_member(int16_t type, int16_t slot)
{
    uint8_t index;

    if (EF_U16(type_member(type, 0)) == NO_SLOT) {
        EF_U16(type_member(type, 0)) = (uint16_t)slot;
        return 0;
    }
    for (index = 1; index < MAX_MEMBERS && EF_U16(type_member(type, index)) != NO_SLOT; index++)
        ;
    EF_U16(type_member(type, index)) = (uint16_t)slot; /* a full type overruns into +0x5c */
    return index;
}

/* Pair UNIT with the first other member of TYPE that has no partner. */
static void pair_with_member(ef_addr32 unit, int16_t type)
{
    uint8_t index, partner = NO_SLOT;
    ef_addr32 other;

    EF_U16(unit + UNIT_PARTNER) = NO_SLOT;
    for (index = 0; index < MAX_MEMBERS; index++) {
        other = lookup_filtered_indexed_object(EF_S16(type_member(type, index)));
        if (partner == NO_SLOT && other != 0u && other != unit && EF_S16(other + UNIT_PARTNER) == NO_SLOT) {
            EF_U16(unit + UNIT_PARTNER) = EF_U16(other + UNIT_SLOT);
            partner = index;
            EF_U16(other + UNIT_PARTNER) = EF_U16(unit + UNIT_SLOT);
        }
    }
}

static void place_unit(ef_addr32 unit, int16_t type)
{
    ef_addr32 entry = unit_type(type);
    int16_t slot = EF_S16(unit + UNIT_SLOT);

    switch (EF_U8(entry + TYPE_PLACEMENT)) {
    case PLACE_FORMATION_A:
    case PLACE_FORMATION_B:
        place_unit_in_formation_7ee8(slot, EF_U8(entry + TYPE_FORMATION));
        break;
    case PLACE_AT_SLOT:
        place_unit_at_slot_7e44(slot, EF_U8(entry + TYPE_FORMATION));
        break;
    default:
        guest_fn_6d38c_w((int32_t)slot, entry + TYPE_POSITION, EF_U32(entry + TYPE_HEADING), EF_U32(entry + TYPE_HEADING + 4u),
                         0, 0, 0, 0, EF_U32(entry + TYPE_PLACE_B), EF_U32(entry + TYPE_PLACE_B + 4u),
                         EF_U32(entry + TYPE_PLACE_C), EF_U32(entry + TYPE_PLACE_C + 4u), EF_U8(entry + TYPE_PLACEMENT));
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
    EF_U8(unit + UNIT_CLASS) = EF_U8(unit_type(type) + TYPE_CLASS);
    EF_U16(unit + UNIT_FLAG) = flag;
    if (CAMPAIGN_ACTIVE != 0u) {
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
    EF_U8(unit + 0x16cu) = EF_U8(unit_type(type) + TYPE_PLACEMENT);
    place_unit(unit, type);
    init_weapon_slots_8ca24(unit, (uint32_t)(int32_t)type);
    if (CAMPAIGN_ACTIVE != 0u)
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

    EF_U8(unit_type(type) + TYPE_UNIT_COUNT)++;
    role = EF_U8(unit_type(type) + TYPE_ROLE);
    if (role == ROLE_ENTRY)
        bind_unit_entry_76b80((uint32_t)(int32_t)slot);
    if (EF_U8(unit_type(type) + TYPE_ROLE) == ROLE_CLAIM)
        claim_unit_slot_39e0c(slot);
    if (EF_U8(unit_type(type) + TYPE_ROLE) == ROLE_BIND)
        bind_object_slot_6e74((uint32_t)(int32_t)slot);
    reset_object_limit(slot);
    EF_U8(unit + 0x1d7u) = (uint8_t)first_nonignored_activity_slot(slot);

    if (CAMPAIGN_ACTIVE != 0u && EF_U8(unit + UNIT_CLASS) == 0u)
        clear_named_references_8ef38(unit);
    if (CLASS_FLAGS(EF_U8(unit + UNIT_CLASS)) != 0u)
        EF_U8(unit + 0x25u) = (uint8_t)((EF_U8(unit + 0x25u) & 0xafu) | CLASS_PENDING);
    else
        EF_U8(unit + 0x25u) &= (uint8_t)~CLASS_PENDING;
    EF_U16(unit + UNIT_ORDER) = order;
    if (CAMPAIGN_ACTIVE != 0u) {
        update_ui_record_from_template(EF_S16(unit + UNIT_PAGE), unit + 0x20du);
        EF_U32(unit + 0x230u) = select_slot_8c930(EF_S16(unit + UNIT_PAGE));
    }
}
