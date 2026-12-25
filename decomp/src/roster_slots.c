/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Slots of the units at an airbase. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x7b38, 134 bytes. True when the unit's slot entry matches its type and refers to it (or to anyone). */
uint8_t slot_matches_unit_7b38(uint8_t group, uint8_t slot, int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    ef_addr32 entry;
    int16_t target;

    if (unit == 0)
        return 0;
    entry = EF_U32(g_route_roster + (uint32_t)group * 34u + 0x1eu) + (uint32_t)slot * 25u;
    if (EF_U8(entry + 0xcu) != EF_U8(0x00128568u + (uint32_t)EF_UNIT(unit)->aircraft * 0xe5u))
        return 0;
    target = (int16_t)EF_U16(entry + 0xdu);
    if (target == 0xff)
        return 1;
    return (uint16_t)unit_id == EF_U16(entry + 0xdu);
}

/* 0x7dec, 85 bytes. */
uint32_t apply_slot_7dec(int16_t unit_id, uint8_t table, uint8_t index)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    ef_addr32 entry;

    if (unit == 0)
        return 0;
    entry = g_route_roster + (uint32_t)table * 34u;
    return point_in_oriented_box_7d20(unit + 0x49u, EF_U32(entry + 0x16u) + (uint32_t)index * 56u);
}

/* 0x7e44, 164 bytes. Place unit UNIT_ID of table TABLE at its roster slot
 * (0x7bc0, 0xff for none): the slot point from 0x7ca8 becomes the x/z position
 * and the slot's wrapped heading (double at +4 of the 25-byte entries at
 * table +0x1e) the heading passed to 0x6d38c, with zero rates, -1.0 and
 * mode 0xc. */
void place_unit_at_slot_7e44(int16_t unit_id, uint8_t table)
{
    double pos[3]; /* x and z from 0x7ca8; 0x6d38c fills in the height */
    ef_addr32 entry;
    uint8_t slot;

    if (lookup_filtered_indexed_object(unit_id) == 0)
        return;
    slot = (uint8_t)pick_roster_slot_7bc0((uint32_t)(int32_t)unit_id, table);
    if (slot == 0xff)
        return;
    scaled_entry_point_7ca8(ef_guest_address(pos), table, slot);
    entry = EF_U32(g_route_roster + (uint32_t)table * 34u + 0x1eu) + (uint32_t)slot * 25u;
    place_object_6d38c(unit_id, ef_guest_address(pos),
                   wrap_angle_b42f0(*(double *)ef_guest_memory_ptr(entry + 4u)), 0.0, 0.0, 0.0, -1.0, 0xc);
}

/* 0x7ee8, 524 bytes. Place unit UNIT_ID in its formation cell of table
 * TABLE: the last of the table's 56-byte cells whose word +0x20 equals the
 * unit's cell word +0x28 (cell 0 in a linked session, none: nothing). The
 * position is the table origin (0x6/0xa through 0xb4230) plus the cell
 * offset (+0x8/+0xc) times the scale at 0x1803f8, plus the unit type's
 * formation offset (the 16-byte double pair at 0x197270 + 16 * type, its
 * first value lengthened by 3/8 of the negated cell depth +0x10), rotated
 * by the cell heading (0x81ec). 0x6d38c then places it with mode 0xa. */
void place_unit_in_formation_7ee8(int16_t unit_id, uint8_t table)
{
    double pos[3]; /* x and z here; 0x6d38c fills in the height */
    double heading, scale, c, s, along;
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    ef_addr32 entry, cells, offset;
    int32_t depth;
    uint8_t slot = 0xff;
    uint8_t i;

    if (unit == 0)
        return;
    entry = g_route_roster + (uint32_t)table * 34u;
    for (i = 0; i < EF_U8(entry + 0x13u); i++)
        if (EF_U16(EF_U32(entry + 0x16u) + (uint32_t)i * 0x38u + 0x20u) == (uint16_t)EF_UNIT(unit)->flight)
            slot = i;
    if (g_linked_session != 0)
        slot = 0;
    if (slot == 0xff)
        return;

    heading = sub_entry_value_81ec(table, slot);
    entry = g_route_roster + (uint32_t)table * 34u;
    pos[0] = word_to_scaled_b4230(EF_S32(entry + 0xau) >> 16);
    pos[1] = word_to_scaled_b4230(EF_S32(entry + 6u) >> 16);
    cells = EF_U32(entry + 0x16u) + (uint32_t)slot * 0x38u;
    scale = 2.4384;
    pos[0] = (double)EF_S32(cells + 0xcu) * scale + pos[0];
    pos[1] = (double)EF_S32(cells + 8u) * scale + pos[1];

    depth = -EF_S32(cells + 0x10u) / 2 * 3 / 4;
    offset = 0x00197270u + (uint32_t)EF_UNIT(unit)->member * 16u;
    along = (double)depth + *(double *)ef_guest_memory_ptr(offset);
    c = cos_b45a2(heading);
    s = sin_b45ac(heading);
    pos[0] = along * c + -s * *(double *)ef_guest_memory_ptr(offset + 8u) + pos[0];
    pos[1] = along * s + c * *(double *)ef_guest_memory_ptr(offset + 8u) + pos[1];
    place_object_6d38c(unit_id, ef_guest_address(pos), heading, 0.0, 0.0, 0.0, -1.0, 0xa);
}

/* 0x825c, 92 bytes. Find the first free slot of table al (0xfe if all are used, 0xff if none usable). */
uint8_t find_free_slot_825c(uint8_t table)
{
    ef_addr32 entry = g_route_roster + (uint32_t)table * 34u;
    uint32_t used = 0;
    uint32_t count = EF_U8(entry + 0x13u);
    uint32_t i;
    uint32_t offset = 0;

    for (i = 0; (int32_t)i < (int32_t)count; i++, offset += 0x38u) {
        ef_addr32 slot = EF_U32(entry + 0x16u) + offset;

        if (EF_U8(slot + 0x27u) != 0) {
            used++;
            continue;
        }
        if (EF_S16(slot + 0x20u) == 0xff)
            return (uint8_t)i;
    }
    if (used == count)
        return 0xfe;
    return 0xff;
}

/* 0x8654, 242 bytes. Advance a unit's activity slot, nudging the object it refers to. */
void step_activity_slot_8654(uint8_t group, uint8_t slot)
{
    ef_addr32 entry = EF_U32(g_route_roster + (uint32_t)group * 0x22u + 0x16u) + (uint32_t)slot * 0x38u;
    ef_flight_group *rec = EF_FLIGHT_GROUP(EF_S32(entry + 0x1eu) >> 16);

    if (rec->active == 0) {
        uint8_t kind = rec->mode;
        if (kind != EF_MODE_WAIT_TO_LAND && kind != EF_MODE_LAND)
            EF_U16(entry + 0x20u) = 0xff;
        return;
    }
    {
        ef_addr32 obj = lookup_filtered_indexed_object(rec->units[EF_U8(entry + 0x22u)]);
        if (obj != 0 && EF_UNIT(obj)->on_ground == 0 && EF_UNIT(obj)->mode != EF_MODE_LAND)
            transition_indexed_object_state(EF_UNIT(obj)->id, 9);
    }
    entry = EF_U32(g_route_roster + (uint32_t)group * 0x22u + 0x16u) + (uint32_t)slot * 0x38u;
    EF_U8(entry + 0x22u) = (uint8_t)(EF_U8(entry + 0x22u) + 1);
    if (EF_U8(entry + 0x22u) > 6)
        EF_U8(entry + 0x22u) = 0;
}

/* Table slot (0x38 bytes, table entries 0x22 bytes at [0x1972e0]) fields. */
#define TSLOT_UNIT    0x20u /* int16 unit id, 0xff = free */
#define TSLOT_MEMBER  0x22u /* byte, member index 0..6 */
#define TSLOT_MODE    0x25u
#define TSLOT_PHASE   0x26u

static ef_addr32 table_slot(uint8_t table, uint8_t index)
{
    return EF_U32(g_route_roster + (uint32_t)table * 34u + 0x16u) + (uint32_t)index * 56u;
}

/* 0x8cc4, 648 bytes. Advance slot INDEX of table TABLE: mode-1 slots use
   0x8654. Otherwise the unit's current member gets the phase-1 order
   (event 0x4d with its heading when idle) or the phase-2 order (event
   0x4f, once per object); members advance cyclically and the slot frees
   itself when its unit has gone inactive or lost its grid link. */
void step_table_slot_8cc4(uint8_t table, uint8_t index)
{
    ef_addr32 slot = table_slot(table, index);
    int32_t unit_id = EF_S16(slot + TSLOT_UNIT);
    ef_flight_group *unit;
    int32_t member;
    ef_addr32 object;

    if (unit_id == 0xff)
        return;
    if (EF_U8(slot + TSLOT_MODE) == 1) {
        step_activity_slot_8654(table, index);
        return;
    }
    unit = EF_FLIGHT_GROUP(unit_id);
    if (unit->active == 0) {
        if (unit->mode != EF_MODE_TAXI && unit->mode != EF_MODE_TAKE_OFF)
            EF_U16(slot + TSLOT_UNIT) = 0xff;
        return;
    }
    member = unit->units[EF_U8(slot + TSLOT_MEMBER)];
    object = lookup_filtered_indexed_object((int16_t)member);
    slot = table_slot(table, index);

    switch (EF_U8(slot + TSLOT_PHASE)) {
    case 1:
        if (object != 0 && EF_UNIT(object)->mode == EF_MODE_IN_HANGAR) {
            int16_t heading = (int16_t)sub_entry_heading_8424(table, index);

            dispatch_unit_event_46254(0x899, member, 0x4d, (uint32_t)(int32_t)heading, index, 0);
        } else if (object == 0 || EF_UNIT(object)->taxi_counter != 0) {
            EF_U8(slot + TSLOT_MEMBER)++;
        }
        slot = table_slot(table, index);
        if (flight_has_unit_in_mode(EF_S16(slot + TSLOT_UNIT), 0xc) == 0) {
            slot = table_slot(table, index);
            EF_U8(slot + TSLOT_PHASE)++;
            EF_U8(slot + TSLOT_MEMBER) = 0;
        }
        break;
    case 2:
        if (flight_has_unit_in_mode(EF_S16(slot + TSLOT_UNIT), 0xb) != 0)
            break;
        if (object != 0 && EF_UNIT(object)->mode == EF_MODE_WAIT_FOR_RUNWAY) {
            if (g_last_ordered_object != (uint16_t)EF_UNIT(object)->id) {
                dispatch_unit_event_46254(0x899, EF_UNIT(object)->id, 0x4f, 0, 0, 0);
                g_last_ordered_object = (uint16_t)EF_UNIT(object)->id;
            }
        } else {
            EF_U8(table_slot(table, index) + TSLOT_MEMBER)++;
        }
        break;
    }

    slot = table_slot(table, index);
    if (EF_U8(slot + TSLOT_MEMBER) > 6)
        EF_U8(slot + TSLOT_MEMBER) = 0;
    slot = table_slot(table, index);
    if (flight_has_unit_on_ground(EF_S16(slot + TSLOT_UNIT)) == 0)
        EF_U16(table_slot(table, index) + TSLOT_UNIT) = 0xff;
}

/* 0x8f4c, 77 bytes. */
void update_table_slots_8f4c(uint8_t table)
{
    ef_addr32 entry;
    uint32_t i;

    if (g_network_game != 0 && g_local_player != 0)
        return;
    entry = g_route_roster + (uint32_t)table * 34u;
    for (i = 0; (int32_t)i < (int32_t)EF_U8(entry + 0x13u); i++)
        step_table_slot_8cc4(table, (uint8_t)i);
}
