/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Write the combat result table ("Übersicht Zusammenstöße") to a text
 * stream. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define FMT_HEADER        EF_LOCALIZED(0x00131df8u) /* "Übersicht Zusammenstöße\n\n\n" */
#define FMT_MISSIONS      EF_LOCALIZED(0x00131e13u) /* "ZIELEINSÄTZE #%d : ABSCHUSSEINSÄTZE #%d" */
#define FMT_GROUPS        EF_LOCALIZED(0x00131e3bu) /* "ZIELGRUPPE #%d : ABSCHUSSGRUPPE #%d" */
#define FMT_UNITS         EF_LOCALIZED(0x00132850u) /* "ZIEL #%d : ANGREIFER #%d\n" */
#define FMT_CATEGORY      EF_LOCALIZED(0x00131e60u) /* "ZIELKATEGORIE %s \n" */
#define FMT_NAMES         EF_LOCALIZED(0x00131e85u) /* "Ziel: %s  Abschuß: %s\n" */
#define FMT_TIME          EF_LOCALIZED(0x00131e9cu) /* "KOLLISIONSZEIT: Tag %d   %d Uhr ..." */
#define FMT_WEAPON        EF_LOCALIZED(0x00131ec9u) /* "BENUTZTE WAFFE: %s\n" */
#define FMT_OUTCOME       EF_LOCALIZED(0x00131eddu) /* "ERGEBNIS %s\n\n" */
#define STR_NA            0x0018b130u /* "NA" */
#define STR_FLAK          EF_LOCALIZED(0x00131f26u) /* "Flak-Geschütze" */
#define STR_SAM           EF_LOCALIZED(0x00131f35u) /* "SAM-Raketenwerfer" */

#define NAMES_PLANE       0x00132dd0u /* string pointers indexed by unit type */
#define NAMES_SHIP        0x00133440u
#define NAMES_GROUND      0x001334f4u
#define NAMES_STATIC      0x0013315cu
#define NAMES_CATEGORY    0x001336c8u
#define NAMES_WEAPON      0x00133634u
#define NAMES_OUTCOME     0x00132d00u

static ef_addr32 table_entry(ef_addr32 table, int32_t index)
{
    return EF_U32(table + (uint32_t)(index * 4));
}

static int16_t group_type(int32_t group)
{
    return (int16_t)EF_MISSION_FLIGHT(list_nth(ef_guest_address(&g_campaign_groups), (uint32_t)group), 0)->type;
}

/* Type of a unit: the type byte of its node in UNIT_LIST, or that of its
 * mission's group when no node has the unit's number. */
static int16_t unit_type(int32_t unit, int32_t mission)
{
    ef_addr32 node = find_node_by_word_c1b8c((uint16_t)unit, ef_guest_address(&g_campaign_mobiles));

    if (node != 0u)
        return EF_MOBILE(node)->type;
    return group_type(mission);
}

static void copy_na(uint8_t *buffer)
{
    buffer[0] = EF_U8(STR_NA);
    buffer[1] = EF_U8(STR_NA + 1u);
    buffer[2] = EF_U8(STR_NA + 2u);
}

/* Name of a unit type in CATEGORY 0..2; returns 0 for other categories. */
static ef_addr32 unit_name(int32_t category, int16_t type)
{
    if (category == EF_RESULT_PLANE)
        return table_entry(NAMES_PLANE, type);
    if (category == EF_RESULT_SHIP)
        return table_entry(NAMES_SHIP, type);
    if (category == EF_RESULT_GROUND)
        return table_entry(NAMES_GROUND, type);
    return 0;
}

/* 0x9b2a4, 961 bytes. Write a header and, for every result other than 5
 * ("Kein Ergebnis"), the target and shooter missions, groups and units, the
 * target category, both names, the time, weapon and outcome. The target
 * name comes from its category's table (statics by the static object's
 * type) or is "NA" when the type is unknown; the shooter name, without a
 * shooter, is flak, SAM or "NA" by weapon. A name whose category selects
 * no table keeps the previous result's text, as with the original's stack
 * buffers. */
void write_combat_log(ef_addr32 stream)
{
    uint8_t target_name[0x34];
    uint8_t shooter_name[0x34];
    int16_t i;

    guest_fn_bc400(stream, FMT_HEADER);
    for (i = 0; (int32_t)i < (int32_t)g_combat_result_count; i++) {
        const ef_combat_result *result = EF_COMBAT_RESULT(i);
        int16_t target_type, shooter_type;
        int32_t category;
        ef_addr32 name;

        if (result->outcome == EF_STATUS_NO_RESULT)
            continue;
        guest_fn_bc400(stream, FMT_MISSIONS, result->target_mission, result->shooter_mission);
        guest_fn_bc400(stream, FMT_GROUPS,
                       result->target_mission == -1 ? -1 : result->target_flight,
                       result->shooter_flight);
        guest_fn_bc400(stream, FMT_UNITS, result->target_unit, result->shooter_unit);
        guest_fn_bc400(stream, FMT_CATEGORY, table_entry(NAMES_CATEGORY, result->target_kind));

        if (result->target_unit != -1)
            target_type = unit_type(result->target_unit, result->target_mission);
        else if (result->target_mission != -1)
            target_type = group_type(result->target_mission);
        else
            target_type = -1;
        if (result->shooter_unit != -1)
            shooter_type = unit_type(result->shooter_unit, result->shooter_mission);
        else
            shooter_type = -1;

        category = result->target_kind;
        if (category >= EF_RESULT_PLANE && category <= EF_RESULT_GROUND)
            copy_string_9d749(ef_guest_address(target_name), unit_name(category, target_type));
        else if (category == EF_RESULT_AREA)
            copy_string_9d749(ef_guest_address(target_name),
                              table_entry(NAMES_STATIC,
                                          EF_AREA(list_nth_word((uint16_t)result->target_area,
                                                                ef_guest_address(&g_campaign_targets)))->type));
        else if (target_type == -1)
            copy_na(target_name);

        if (shooter_type != -1) {
            category = result->shooter_kind;
            name = unit_name(category, shooter_type);
            if (category >= EF_RESULT_PLANE && category <= EF_RESULT_GROUND)
                copy_string_9d749(ef_guest_address(shooter_name), name);
        } else {
            uint32_t weapon = result->weapon;

            if (weapon == EF_WEAPON_CANNON && result->target_kind == EF_RESULT_PLANE)
                copy_string_9d749(ef_guest_address(shooter_name), STR_FLAK);
            else if (weapon >= EF_WEAPON_SA_6 && weapon <= EF_WEAPON_RAPIER)
                copy_string_9d749(ef_guest_address(shooter_name), STR_SAM);
            else
                copy_na(shooter_name);
        }

        guest_fn_bc400(stream, FMT_NAMES, ef_guest_address(target_name), ef_guest_address(shooter_name));
        guest_fn_bc400(stream, FMT_TIME, result->day, result->hour, result->minute);
        guest_fn_bc400(stream, FMT_WEAPON, table_entry(NAMES_WEAPON, result->weapon));
        guest_fn_bc400(stream, FMT_OUTCOME, table_entry(NAMES_OUTCOME, result->outcome));
    }
}
