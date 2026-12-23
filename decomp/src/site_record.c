/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Instantiate a site record with its unit count lists and timetable. */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define TAG_BASE          0x0018eb8cu /* "unable to alloc base" */
#define TAG_MOB           0x0018eba4u /* "unable to alloc mob list" */
#define TAG_ONM           0x0018ebc0u /* "unable to alloc onm list" */
#define TAG_GBB           0x0018ebdcu /* "unable to alloc gbb list" */
#define TAG_GBUSED        0x0018ebf8u /* "unable to alloc gbused list" */
#define TAG_TMS           0x0018ec14u /* "unable to alloc tms list" */
#define START_HOUR        0x0013799eu /* byte: start day; int16 at +2: start hour */

static ef_addr32 alloc_cleared(int16_t size, ef_addr32 tag)
{
    return guest_fn_cc6c0_x((uint32_t)(int32_t)size, tag);
}

/* Count the units of the list SITE can use: matching type and position,
 * idle and on the site's side. Kinds 0/1 count in the mob list, kind 2 in
 * the gbb list, by the unit's type byte. */
static void count_site_units(ef_addr32 site, ef_addr32 unit, ef_addr32 groups)
{
    for (; unit != 0u && EF_BASE(site)->unit_count < 0x31u; unit = EF_MOBILE(unit)->next) {
        uint32_t kind;

        if ((uint16_t)code_pair_matches_bcec0(EF_MOBILE(unit)->kind, EF_BASE(site)->type) == 0u ||
            (uint16_t)records_share_position(site, unit) == 0u || (uint16_t)record_flag_clear_d(unit) == 0u ||
            EF_MOBILE(unit)->assigned != 0u ||
            (uint16_t)group_flag_positive_cc22c(EF_MOBILE(unit)->side, EF_BASE(site)->side, groups) == 0u)
            continue;
        kind = EF_MOBILE(unit)->kind;
        if (kind <= 1u) {
            EF_U8(EF_BASE(site)->units + EF_MOBILE(unit)->type)++;
            EF_BASE(site)->unit_count++;
        } else if (kind == 2u) {
            EF_U8(EF_BASE(site)->ground_units + EF_MOBILE(unit)->type)++;
            EF_BASE(site)->ground_count++;
        }
    }
}

/* Fill the timetable: SLOTS entries from the start hour, an hour per
 * SLOTS / 8 entries and 480 / SLOTS minutes apart (the minute wraps to 0 at
 * 60), so they span eight hours. */
static void fill_timetable(ef_addr32 site)
{
    int16_t slots = EF_BASE(site)->slot_count;
    int16_t minute = 0;
    int16_t i;

    for (i = 0; i < slots; i++) {
        ef_campaign_slot *slot = EF_BASE_SLOT(site, i);
        int32_t hour;

        slot->day = EF_U8(START_HOUR);
        hour = (int32_t)i / (slots / 8) + EF_S16(START_HOUR + 2u);
        if ((int16_t)hour >= 24)
            hour -= 24;
        slot->hour = (uint8_t)hour;
        slot->minute = (uint8_t)minute;
        minute = (int16_t)(minute + 0x1e0 / slots);
        if (minute >= 60)
            minute = 0;
        slot->action = EF_ACTION_NONE;
        slot->mission_type = EF_MISSION_NONE;
        slot->mission = 0;
        slot->flight = 0;
    }
}

/* 0xbcf44, 943 bytes. Allocate a site record from TEMPLATE: copy its side,
 * type, position and fields, allocate cleared mob/onm and gbb/gbused lists
 * sized by the type, count the usable units of UNITS (a list head pointer,
 * GROUPS for the side test) and the template's ready entries. Types 0x31
 * and 0x49 with ready entries get a timetable (0x31 limited to two). */
ef_addr32 create_site_record_bcf44(ef_addr32 template_record, ef_addr32 units, ef_addr32 groups)
{
    ef_addr32 site = guest_fn_cc6c0_x((uint32_t)sizeof(ef_campaign_base), TAG_BASE);
    uint32_t k;

    EF_BASE(site)->side = EF_AREA(template_record)->side;
    EF_BASE(site)->type = EF_AREA(template_record)->type;
    EF_BASE(site)->name = EF_AREA(template_record)->name;
    EF_BASE(site)->supply = EF_AREA(template_record)->supply;
    EF_BASE(site)->supply_used = (int16_t)(EF_AREA(template_record)->supply / 2);
    EF_BASE(site)->active = EF_AREA(template_record)->active;
    for (k = 0; k < 18u; k++)
        EF_U8(ef_guest_address(&EF_BASE(site)->position) + k) = EF_U8(ef_guest_address(&EF_AREA(template_record)->position) + k);
    memset(&EF_BASE(site)->weight, 0, 8);
    EF_BASE(site)->reserved_2f = EF_AREA(template_record)->reserved_31;
    EF_BASE(site)->stance = 2;
    EF_BASE(site)->unit_types = map_code_bcd78(EF_BASE(site)->type);
    EF_BASE(site)->ground_types = return_esc_cc8e0();

    EF_BASE(site)->units = alloc_cleared(EF_BASE(site)->unit_types, TAG_MOB);
    EF_BASE(site)->units_used = alloc_cleared(EF_BASE(site)->unit_types, TAG_ONM);
    fill_bytes_b3fb0(EF_BASE(site)->units, 0, (uint32_t)(int32_t)EF_BASE(site)->unit_types);
    fill_bytes_b3fb0(EF_BASE(site)->units_used, 0, (uint32_t)(int32_t)EF_BASE(site)->unit_types);
    EF_BASE(site)->unit_count = 0;
    EF_BASE(site)->ground_units = alloc_cleared(EF_BASE(site)->ground_types, TAG_GBB);
    EF_BASE(site)->ground_units_used = alloc_cleared(EF_BASE(site)->ground_types, TAG_GBUSED);
    fill_bytes_b3fb0(EF_BASE(site)->ground_units, 0, (uint32_t)(int32_t)EF_BASE(site)->ground_types);
    fill_bytes_b3fb0(EF_BASE(site)->ground_units_used, 0, (uint32_t)(int32_t)EF_BASE(site)->ground_types);
    EF_BASE(site)->ground_count = 0;
    count_site_units(site, EF_U32(units), groups);

    EF_BASE(site)->slot_count = 0;
    EF_BASE(site)->slots = 0;
    EF_BASE(site)->runways = count_ready_entries_bcda0(template_record);
    if (EF_BASE(site)->type == EF_TARGET_AIRFIELD || EF_BASE(site)->type == EF_TARGET_PORT) {
        if (EF_BASE(site)->runways > 0) {
            int16_t per_slot;

            EF_BASE(site)->active = 1;
            if (EF_BASE(site)->runways > 2 && EF_BASE(site)->type == EF_TARGET_AIRFIELD)
                EF_BASE(site)->runways = 2;
            per_slot = (int16_t)((int32_t)map_code_bce98(EF_BASE(site)->type) / EF_BASE(site)->runways);
            EF_BASE(site)->slot_count = (int16_t)((60 / per_slot) << 3);
            EF_BASE(site)->slots = alloc_cleared((int16_t)(EF_BASE(site)->slot_count * (int32_t)sizeof(ef_campaign_slot)), TAG_TMS);
            fill_timetable(site);
        } else {
            EF_BASE(site)->active = 0;
            EF_BASE(site)->slot_count = 0;
        }
    }
    EF_BASE(site)->is_virtual = 0;
    return site;
}

#define VIRTUAL_SITES     0x00135424u /* nine saved 83-byte site records */
#define VIRTUAL_COUNT     9
#define TAG_VIRTUAL       0x001933b4u /* "Unable to alloc base in AddVirtPort" */
#define TAG_V_MOB         0x001933d8u
#define TAG_V_ONM         0x001933f4u
#define TAG_V_GBB         0x00193410u
#define TAG_V_GBUSED      0x0019342cu
#define FMT_UNKNOWN_CLASS 0x00193448u /* "CG Unknown mobile class [%hd] inbuildbasefromTA" */
#define TAG_V_TMS         0x00193478u /* "Unable to alloc [%hd] timeslots" */

/* Count the units of the list SITE can use (matching type and position,
 * idle); kinds other than 0..2 are reported through the error hook. */
static void count_virtual_site_units(ef_addr32 site, ef_addr32 unit)
{
    for (; unit != 0u; unit = EF_MOBILE(unit)->next) {
        uint32_t kind;

        if ((uint16_t)code_pair_matches_bcec0(EF_MOBILE(unit)->kind, EF_BASE(site)->type) == 0u ||
            (uint16_t)records_share_position(site, unit) == 0u || (uint16_t)record_flag_clear_d(unit) == 0u ||
            EF_MOBILE(unit)->assigned != 0u)
            continue;
        kind = EF_MOBILE(unit)->kind;
        if (kind <= 1u) {
            EF_U8(EF_BASE(site)->units + EF_MOBILE(unit)->type)++;
            EF_BASE(site)->unit_count++;
        } else if (kind == 2u) {
            EF_U8(EF_BASE(site)->ground_units + EF_MOBILE(unit)->type)++;
            EF_BASE(site)->ground_count++;
        } else {
            guest_callptr2_x(g_gui_error_hook, FMT_UNKNOWN_CLASS, kind);
        }
    }
}

/* 0xf90ac, 921 bytes. Build the nine virtual port sites numbered FIRST..
 * FIRST+8 from VIRTUAL_SITES: each is allocated and cleared, takes the
 * saved fields, gets fresh mob/onm and gbb/gbused lists of the saved sizes
 * counted from UNITS and a timetable of the saved slot count, is marked virtual (+0x52) and inserted at the head of
 * HEAD/TAIL. Returns FIRST + 9. */
int16_t add_virtual_ports_f90ac(ef_addr32 head, ef_addr32 tail, ef_addr32 units, int16_t first)
{
    int16_t number;

    for (number = first; (int32_t)number < (int32_t)first + VIRTUAL_COUNT; number++) {
        ef_addr32 saved = VIRTUAL_SITES + (uint32_t)(((int32_t)number - first) * (int32_t)sizeof(ef_campaign_base));
        ef_addr32 site = guest_fn_cc6c0_x((uint32_t)sizeof(ef_campaign_base), TAG_VIRTUAL);
        uint32_t k;

        fill_bytes_b3fb0(site, 0, (uint32_t)sizeof(ef_campaign_base));
        EF_BASE(site)->number = (int16_t)number;
        EF_BASE(site)->side = EF_BASE(saved)->side;
        EF_BASE(site)->type = EF_BASE(saved)->type;
        EF_BASE(site)->name = EF_BASE(saved)->name;
        for (k = 0; k < 18u; k++)
            EF_U8(ef_guest_address(&EF_BASE(site)->position) + k) = EF_U8(ef_guest_address(&EF_BASE(saved)->position) + k);
        EF_BASE(site)->supply = EF_BASE(saved)->supply;
        memcpy(&EF_BASE(site)->weight, &EF_BASE(saved)->weight, 8);
        EF_BASE(site)->reserved_2f = EF_BASE(saved)->reserved_2f;
        EF_BASE(site)->unit_types = EF_BASE(saved)->unit_types;
        EF_BASE(site)->units = alloc_cleared(EF_BASE(site)->unit_types, TAG_V_MOB);
        EF_BASE(site)->units_used = alloc_cleared(EF_BASE(site)->unit_types, TAG_V_ONM);
        fill_bytes_b3fb0(EF_BASE(site)->units, 0, (uint32_t)(int32_t)EF_BASE(site)->unit_types);
        fill_bytes_b3fb0(EF_BASE(site)->units_used, 0, (uint32_t)(int32_t)EF_BASE(site)->unit_types);
        EF_BASE(site)->unit_count = 0;
        EF_BASE(site)->ground_types = EF_BASE(saved)->ground_types;
        EF_BASE(site)->ground_units = alloc_cleared(EF_BASE(site)->ground_types, TAG_V_GBB);
        EF_BASE(site)->ground_units_used = alloc_cleared(EF_BASE(site)->ground_types, TAG_V_GBUSED);
        fill_bytes_b3fb0(EF_BASE(site)->ground_units, 0, (uint32_t)(int32_t)EF_BASE(site)->ground_types);
        fill_bytes_b3fb0(EF_BASE(site)->ground_units_used, 0, (uint32_t)(int32_t)EF_BASE(site)->ground_types);
        EF_BASE(site)->ground_count = 0;
        count_virtual_site_units(site, EF_U32(units));

        saved = VIRTUAL_SITES + (uint32_t)(((int32_t)number - first) * (int32_t)sizeof(ef_campaign_base));
        EF_BASE(site)->runways = EF_BASE(saved)->runways;
        EF_BASE(site)->slot_count = EF_BASE(saved)->slot_count;
        EF_BASE(site)->slots = guest_fn_cc6c0_z((uint32_t)((int32_t)EF_BASE(site)->slot_count * (int32_t)sizeof(ef_campaign_slot)),
                                                         TAG_V_TMS, (uint32_t)(int32_t)EF_BASE(site)->slot_count);
        fill_timetable(site);

        saved = VIRTUAL_SITES + (uint32_t)(((int32_t)number - first) * (int32_t)sizeof(ef_campaign_base));
        EF_BASE(site)->stance = EF_BASE(saved)->stance;
        EF_BASE(site)->active = EF_BASE(saved)->active;
        EF_BASE(site)->is_virtual = 1;
        list_insert_head(site, head, tail);
    }
    return (int16_t)(first + VIRTUAL_COUNT);
}

/* 0xf8600. Forward the site-pair mission arguments and return the next ID. */
int16_t request_site_pair_missions(int16_t next_id, ef_addr32 site_list,
                                 uint32_t weights, ef_addr32 head,
                                 ef_addr32 tail, ef_addr32 ships,
                                 uint32_t claim_context, ef_addr32 group)
{
    return create_site_pair_missions_f9448(next_id, site_list, weights, head,
                                           tail, ships, claim_context, group);
}

/* 0xf9448. Create a mission for each eligible pair of different sites,
 * passing the latest mission number to each subsequent pair. */
int16_t create_site_pair_missions_f9448(int16_t next_id, ef_addr32 site_list,
                                        uint32_t weights, ef_addr32 head,
                                        ef_addr32 tail, ef_addr32 ships,
                                        uint32_t claim_context, ef_addr32 group)
{
    ef_addr32 owner;
    ef_addr32 site;

    for (owner = EF_U32(site_list); owner != 0; owner = EF_BASE(owner)->next) {
        if (EF_BASE(owner)->type != EF_TARGET_PORT || EF_BASE(owner)->active == 0 ||
            EF_BASE(owner)->unit_count == 0)
            continue;

        for (site = EF_U32(site_list); site != 0; site = EF_BASE(site)->next) {
            ef_addr32 slots;

            if ((uint16_t)group_flag_positive_cc22c(EF_BASE(owner)->side,
                                                   EF_BASE(site)->side, group) == 0 ||
                EF_BASE(site)->type != EF_TARGET_PORT || EF_BASE(site)->active == 0 ||
                EF_BASE(site)->supply_used == 0 || site == owner)
                continue;

            slots = create_route_slots_fc1e8(EF_BASE(owner)->side, 0x0e);
            if (slots == 0)
                continue;

            if ((uint16_t)validate_entry_slots_f8b14(slots, owner, site,
                                                     (uint32_t)(int32_t)next_id,
                                                     ships, group, claim_context) != 0) {
                next_id = (int16_t)create_mission_f8e44(slots, 0, owner, site, 0,
                                                       (uint32_t)(int32_t)next_id,
                                                       head, tail, claim_context,
                                                       ships, site_list, weights, 0, group);
            }
            free_entry_array_b1700(slots);
        }
    }
    return next_id;
}

/* 0xf8da8, 106 bytes. Fill a 0x72-byte record from two source records and an optional third: bytes from src1 (+8, +3, +9), 18 bytes from src2 + 0x11, and for type-2 records the owner's byte (+0xa), word (+0x10) and the stack argument; without an owner mark them unset. */
void fill_record_f8da8(ef_addr32 dst, ef_addr32 src1, ef_addr32 src2, ef_addr32 owner, uint32_t extra)
{
    uint32_t i;
    EF_U8(dst) = EF_U8(src1 + 8u);
    EF_U8(dst + 1u) = EF_U8(src1 + 3u);
    EF_U8(dst + 3u) = 0u;
    EF_U8(dst + 2u) = EF_U8(src1 + 9u);
    for (i = 0; i < 18u; i++)
        EF_U8(dst + 8u + i) = EF_U8(ef_guest_address(&EF_BASE(src2)->position) + i);
    EF_U32(dst + 0x69u) = 0u;
    if (owner == 0u) {
        EF_U8(dst + 0x6du) = 0u;
        EF_U16(dst + 0x6eu) = 0xffffu;
        EF_U16(dst + 0x70u) = 0xffffu;
        return;
    }
    if (EF_U8(dst + 2u) == 2u) {
        EF_U8(dst + 0x6du) = EF_MISSION(owner)->type;
        EF_U16(dst + 0x6eu) = (uint16_t)EF_MISSION(owner)->number;
        EF_U16(dst + 0x70u) = (uint16_t)extra;
    }
}
