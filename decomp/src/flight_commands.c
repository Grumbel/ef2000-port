/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Commands to flights, their wingmen and linked units. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x7ae4, 81 bytes. Forward a command for a unit; kind 10 uses 0xff in place of its byte. */
void send_unit_command_7ae4(int16_t unit_id, uint8_t a, uint8_t b, uint8_t kind)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    uint32_t extra;

    if (unit == 0)
        return;
    if ((uint32_t)kind == 0xa)
        extra = 0xff;
    else
        extra = EF_UNIT(unit)->apron;
    assign_roster_slot_740e4((int32_t)unit_id, a, b, kind, extra);
    transition_indexed_object_state((int32_t)unit_id, 0xb);
}

/* 0x8f9c, 69 bytes. Run 46254 for each of the seven word slots of a unit. */
void run_unit_slots_8f9c(int16_t unit_id)
{
    uint32_t i;

    for (i = 0; i < 7; i++)
        dispatch_unit_event_46254(0x899, EF_FLIGHT_GROUP(unit_id)->units[i], 0x4f, 0, 0, 0);
}

/* 0x2af78, 81 bytes. Sum the weights of the six linked units of an owner. */
uint32_t sum_owner_weights_2af78(int16_t owner, uint8_t filter)
{
    uint32_t total = 0;
    int16_t i;

    for (i = 0; i < 6; i++) {
        ef_flight_group *record = EF_FLIGHT_GROUP(owner);
        int16_t id = record->units[i];

        total += sum_slot_weights_755c8(id, filter);
    }
    return total;
}

/* Indexed by the command byte. Only modes 1..4 and 14 are looked up;
 * mode 14 sends command 0x0f. */
static const uint8_t strike_kind_by_mode[15] = {
    0, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0f
};

/* 0x2b1f4, 443 bytes. Apply a command (DL) to flight AX.
 * Modes 0, 10 and 12 only record the mode. Modes 1..4 and 14 send a fixed
 * command id (14 sends 0x0f) to the object named by the high word at +0x4e;
 * mode 4 also sets byte +0x48 to 3. Mode 5 does the same and then, when the
 * pointer at +0xb5 is set, turns that pair into a bearing (plus pi) stored
 * on the owner; a null pointer reports the missing-target message. Mode 6
 * returns immediately when the high word at +0xb7 is 0xff, and otherwise
 * marks +0xbb and stores the bearing of that index. Every other mode sends
 * the mode byte itself. The mode byte at +0x1a is written on every path
 * except that early return. */
#pragma aux order_flight_mode modify exact [eax edx gs]
/* 0x2b1f4. Put flight INDEX into MODE and order its units to act on it. A
 * strike first works out the heading from the target point, an attack on a
 * site that from the site; a strike without target is a fatal error. */
void order_flight_mode(int16_t index, int16_t mode_word)
{
    uint8_t mode = (uint8_t)mode_word;
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    int16_t peer;
    int32_t link;
    union { double value; uint32_t word[2]; } bits;
    uint8_t unpacked[0x18];

    end_intercept_on_mode_change(index, mode);
    flight = EF_FLIGHT_GROUP(index);
    if (mode > 14u) {
        peer = flight->units[0];
        command_leader_and_wingmen(peer, mode);
    } else if (mode == 1u || mode == 2u || mode == 3u || mode == 4u || mode == 14u) {
        peer = flight->units[0];
        command_leader_and_wingmen(peer, strike_kind_by_mode[mode]);
        if (mode == 4u) {
            flight = EF_FLIGHT_GROUP(index);
            flight->search_timer = 3;
        }
    } else if (mode == 5u) {
        peer = flight->units[0];
        command_leader_and_wingmen(peer, 5);
        flight = EF_FLIGHT_GROUP(index);
        link = (int32_t)flight->target_points;
        if (link == 0) {
            guest_fatal_arg(0x001824e4u, (uint32_t)(int32_t)index);
        } else {
            unpack_pair_2aa08(ef_guest_address(unpacked), ef_guest_address(link));
            bits.value = wrap_angle_b42f0(bearing_to_flight(ef_guest_address(unpacked), index)
                                          + 3.1415926536);
            set_flight_attack_heading(index, bits.word[0], bits.word[1]);
        }
    } else if (mode == 6u) {
        link = flight->target;
        if (link == 0xff)
            return;
        flight->target_kind = EF_TARGET_SITE;
        peer = flight->units[0];
        command_leader_and_wingmen(peer, 6);
        flight = EF_FLIGHT_GROUP(index);
        link = flight->target;
        bits.value = wrap_angle_b42f0(bearing_to_site(ef_guest_address(flight->position),
                                                                (int16_t)link));
        set_flight_attack_heading(index, bits.word[0], bits.word[1]);
    } else if (mode != 0u && mode != 10u && mode != 12u) {
        peer = flight->units[0];
        command_leader_and_wingmen(peer, mode);
    }
    flight = EF_FLIGHT_GROUP(index);
    flight->mode = mode;
}

/* 0x2b3b0, 147 bytes. Order the units of a flight into mode KIND. Units on
 * the ground only obey modes 1 (cruise) and 7 (take off). */
void command_flight_units(int16_t owner, uint8_t kind)
{
    int16_t i;

    for (i = 0; i < 7; i++) {
        ef_flight_group *record = EF_FLIGHT_GROUP(owner);
        int16_t id = record->units[i];
        ef_addr32 unit = lookup_filtered_indexed_object((int32_t)id);

        if (unit == 0)
            continue;
        if (EF_UNIT(unit)->on_ground == 0 || kind == 1 || kind == 7)
            transition_indexed_object_state((int32_t)id, kind);
    }
}

/* 0x2b444, 194 bytes. Order a unit into mode KIND and let it pass the order
 * on to the others of its flight. Units on the ground only obey modes 1
 * (cruise) and 7 (take off). */
void command_leader_and_wingmen(int16_t unit_id, uint8_t kind)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    int16_t i;

    if (unit == 0)
        return;
    transition_indexed_object_state((int32_t)unit_id, kind);
    for (i = 0; i < 7; i++) {
        ef_flight_group *record = EF_FLIGHT_GROUP(EF_UNIT(unit)->flight);
        int16_t peer_id = record->units[i];
        ef_addr32 peer = lookup_filtered_indexed_object((int32_t)peer_id);

        if (peer == 0 || peer == unit)
            continue;
        if (EF_UNIT(peer)->on_ground == 0 || kind == 1 || kind == 7)
            report_unit_contact_474b8((int32_t)unit_id, (int32_t)peer_id, kind);
    }
}

/* 0x2b508, 79 bytes. Send a flight to the nearest cruising tanker of its
 * side; 0 when there is none. */
uint8_t send_flight_to_tanker(int16_t unit_id)
{
    ef_flight_group *unit = EF_FLIGHT_GROUP(unit_id);
    int16_t result = (int16_t)find_nearest_flight(ef_guest_address(unit->position), unit->side, 5, 1);

    if (result == 0xff)
        return 0;
    guest_fn_2b558(unit_id, result);
    return 1;
}

/* 0x2bb64, 108 bytes. Another flight of the mission group whose mission is
 * wild weasel, or 0xff. */
uint32_t find_wild_weasel_flight(int16_t unit_id)
{
    ef_addr32 table = g_mission_groups;
    int16_t i;

    for (i = 0; i < 8; i++) {
        int16_t other = (int16_t)EF_U16(table +
            (uint32_t)((int32_t)EF_FLIGHT_GROUP(unit_id)->mission_group * 0x11) +
            (uint32_t)((int32_t)i * 2) + 1u);

        if (other == 0xff || other == unit_id)
            continue;
        if (EF_FLIGHT_GROUP(other)->mission == EF_FLIGHT_MISSION_WILD_WEASEL)
            return (uint16_t)other;
    }
    return 0xff;
}

/* 0x2c17c, 165 bytes. Whether a unit of the flight targets a unit of the
 * enemy flight that this flight is to attack. */
uint8_t flight_attacks_its_target(int16_t owner)
{
    int16_t i = 0;

    for (;;) {
        ef_flight_group *record = EF_FLIGHT_GROUP(owner);
        ef_addr32 unit;
        ef_addr32 target;

        if (!((int32_t)i < (int32_t)record->count))
            return 0;
        unit = lookup_filtered_indexed_object((int32_t)record->units[i]);
        if (unit != 0) {
            target = lookup_filtered_indexed_object((int32_t)EF_UNIT(unit)->target);
            if (target != 0) {
                ef_flight_group *unit_owner = EF_FLIGHT_GROUP(EF_UNIT(unit)->flight);
                ef_flight_group *target_owner = EF_FLIGHT_GROUP(EF_UNIT(target)->flight);

                if ((uint16_t)unit_owner->side != (uint16_t)target_owner->side &&
                    (uint16_t)record->target == (uint16_t)EF_UNIT(target)->flight)
                    return 1;
            }
        }
        i++;
    }
}

/* 0x2c6dc, 127 bytes. Whether the fight of a flight is over. Patrols and
 * scrambled flights look for an enemy target, escorts also at the strike
 * flight, hunters of support aircraft at their own target. */
uint8_t flight_not_engaged(int16_t owner)
{
    uint8_t type = EF_FLIGHT_GROUP(owner)->mission;

    if (type == EF_FLIGHT_MISSION_PATROL || type == EF_FLIGHT_MISSION_SCRAMBLE) {
        if (flight_targets_enemy((int32_t)owner) & 0xffu)
            return 0;
    } else if (type == EF_FLIGHT_MISSION_ESCORT) {
        int16_t mapped = (int16_t)find_strike_flight((int32_t)owner);

        if (flight_is_engaged((int32_t)mapped) & 0xffu)
            return 0;
        if (flight_is_engaged((int32_t)owner) & 0xffu)
            return 0;
    } else if (type == EF_FLIGHT_MISSION_HUNT_SUPPORT) {
        if (flight_attacks_its_target((int32_t)owner) & 0xffu)
            return 0;
    } else {
        if (flight_is_engaged((int32_t)owner) & 0xffu)
            return 0;
    }
    return 1;
}

/* 0x2d894, 54 bytes. Store the attack heading (a double, passed as two
 * dwords) of a flight and refresh it. */
void set_flight_attack_heading(int16_t owner, uint32_t stack_first, uint32_t stack_second)
{
    ef_flight_group *record;
    union { double value; uint32_t word[2]; } heading;

    if ((int32_t)owner == 0xff)
        return;
    record = EF_FLIGHT_GROUP(owner);
    heading.word[0] = stack_first;
    heading.word[1] = stack_second;
    record->attack_heading = heading.value;
    choose_attack_weapon((int32_t)owner);
}

/* 0x38674, 97 bytes. Number of units a ground site has left. */
int32_t count_live_site_units(int16_t index)
{
    const int16_t *units;
    uint32_t count = 0;
    uint32_t i;

    if (index >= g_ground_site_count)
        return 0;
    units = EF_GROUND_SITE(index)->units;
    for (i = 0; i < EF_SITE_UNITS; i++, units++) {
        int16_t id = *units;
        ef_addr32 object;

        if (id == 0)
            continue;
        object = guest_lookup_object_8ffe8(id);
        if (object != 0 && (EF_SCENE_NODE(object)->flags & EF_SCENE_NODE_GONE) == 0)
            count++;
    }
    return (int16_t)count;
}

/* Shared tail of the two link-copy helpers: copy a unit's target link when the teams differ. */
static void copy_link_if_enemy(ef_addr32 source, ef_addr32 dest, ef_addr32 linked)
{

    if (linked == 0)
        return;
    if ((uint16_t)EF_FLIGHT_GROUP(EF_UNIT(linked)->flight)->side ==
        (uint16_t)EF_FLIGHT_GROUP(EF_UNIT(source)->flight)->side)
        return;
    EF_UNIT(dest)->target = (uint16_t)EF_UNIT(source)->target;
}

/* 0x48798, 175 bytes. Set the target mode and share the link with an enemy-owned linked unit. */
void share_link_48798(int16_t first, int16_t second, uint8_t mode)
{
    ef_addr32 source = lookup_filtered_indexed_object((int32_t)first);
    ef_addr32 dest = lookup_filtered_indexed_object((int32_t)second);
    ef_addr32 linked = lookup_filtered_indexed_object((int32_t)EF_UNIT(source)->target);

    if (mode == 1)
        set_indexed_object_mode(second, 4);
    if (mode == 0)
        set_indexed_object_mode(second, 5);
    if (linked == 0)
        return;
    if ((EF_UNIT(linked)->flags & EF_UNIT_DYING) != 0 || (EF_UNIT(linked)->flags & EF_UNIT_FREE) != 0)
        return;
    copy_link_if_enemy(source, dest, linked);
}

/* 0x48848, 175 bytes. Like 0x48798 with modes 6 and 7; the flag test comes first. */
void share_link_48848(int16_t first, int16_t second, uint8_t mode)
{
    ef_addr32 source = lookup_filtered_indexed_object((int32_t)first);
    ef_addr32 dest = lookup_filtered_indexed_object((int32_t)second);
    ef_addr32 linked = lookup_filtered_indexed_object((int32_t)EF_UNIT(source)->target);

    if (mode == 1)
        set_indexed_object_mode(second, 6);
    if (mode == 0)
        set_indexed_object_mode(second, 7);
    if (linked == 0)
        return;
    if ((EF_UNIT(linked)->flags & EF_UNIT_DYING) != 0 || (EF_UNIT(linked)->flags & EF_UNIT_FREE) != 0)
        return;
    copy_link_if_enemy(source, dest, linked);
}

/* 0x488f8, 99 bytes. Set the formation of a flight and send the matching
 * request. */
void set_flight_formation(int16_t unit, uint8_t mode)
{
    ef_flight_group *record;
    uint32_t code;
    if (g_active_group == 0xff)
        return;
    record = EF_FLIGHT_GROUP(unit);
    record->formation = mode;
    if (mode == 0)
        code = 0x0b;
    else if (mode == 1)
        code = 0x0c;
    else if (mode == 2)
        code = 0x0d;
    else
        return;
    draw_object_entries_46168(record->units[0], code, 0, 0, 0);
}
