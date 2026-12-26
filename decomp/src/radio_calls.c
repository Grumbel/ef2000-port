/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Radio calls and messages between units. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x6e74, 211 bytes. Bind the object ID (looked up with 0x7489c) to the first free entry of the 5-byte table at [0x197260] (0x121e55 entries; free means the id word at +1 is 0xff while the object's slot byte at +0x187 is still 0xff): clear the entry, store the id and the slot number in the object. Errors through 0x132a74 when no entry was free. Afterwards bump the counter byte 0x19726a and flag the owner (byte 0x1fcc63 + word at +0x15 of its record) as used. */
void bind_object_slot_6e74(uint32_t id)
{
    uint32_t obj = lookup_filtered_indexed_object((int16_t)id);
    uint8_t i;
    uint32_t table;
    if (obj == 0u)
        return;
    table = g_tracked_pairs;
    if (g_tracked_pair_capacity != 0u) {
        i = 0u;
        do {
            uint32_t e = table + (uint32_t)i * 5u;
            if ((int16_t)EF_U16(e + 1u) == 0xff && EF_UNIT(obj)->tanker_row == 0xffu) {
                EF_U8(e) = 0u;
                EF_U16(e + 3u) = 0u;
                EF_U16(e + 1u) = (uint16_t)id;
                EF_UNIT(obj)->tanker_row = i;
            }
            i++;
        } while (i < g_tracked_pair_capacity);
    }
    if (EF_UNIT(obj)->tanker_row == 0xffu)
        guest_callptr1_x(g_gui_error_hook, 0x0018038cu);
    g_tracked_pair_count = (uint8_t)(g_tracked_pair_count + 1u);
    EF_U8(0x001fcc63u + (uint32_t)(int32_t)EF_FLIGHT_GROUP(EF_UNIT(obj)->flight)->side) = 1u;
}

/* 0x6f48, 229 bytes. Maybe fire a radio call from unit A (EAX) in answer to B (EDX): B's owner record is the one named by the high word of B+0x20 (nothing when missing); it must have the same side word (+0x15) as A. If the word 0x197264 differs from its word +0x24 or its byte +0x26 is set, B's word +0x22 is set to 0xff and nothing is sent. Otherwise, with probability 1/byte(0x197269), send message 0x3c with 0x46254(A's id, owner's id, 0x3c, angle from the distance 0x2bab0, the rounded value 0x2bae0 * double 0x18039c, the byte derived from the double at B+0x71). */
void maybe_radio_call_6f48(ef_addr32 from, ef_addr32 at)
{
    const ef_flight_group *a = ef_guest_memory_ptr(from);
    ef_flight_group *b = ef_guest_memory_ptr(at);
    ef_flight_group *owner = EF_FLIGHT_GROUP(b->intercepted_by);
    ef_addr32 pos;
    int32_t angle;
    int32_t hw;
    double v;
    double k;
    int32_t rounded;
    uint32_t ctl;
    if ((uint16_t)owner->side != (uint16_t)a->side)
        return;
    if ((uint16_t)g_contact_player_flight != (uint16_t)owner->intercept_target || owner->intercept_kind != EF_TARGET_FLIGHT) {
        b->intercepted_by = 0xffu;
        return;
    }
    hw = g_contact_player_flight;
    pos = ef_guest_address(owner->position);
    angle = (int16_t)scale_to_angle_45fc4(guest_fn_2bab0_x(pos, hw));
    k = 0.5393743257820928;
    v = guest_fn_2bae0_x(pos, g_contact_player_flight) * k;
    rounded = (int32_t)truncate_9d72c(v);
    ctl = scale_to_byte_4600c(b->position[2]);
    if ((half_word_9c960() & 0xffffu) % g_contact_reply_odds != 0u)
        return;
    dispatch_unit_event_46254((uint32_t)(a->units[0]), owner->units[0], 0x3cu,
                   (uint32_t)angle, (uint32_t)rounded, ctl & 0xffu);
}

/* 0x71fc, 266 bytes. Hand a task to the nearest record for object B (EDX) of unit A (EAX): search with 0x2c454 at B+0x61 (owner word from A's +0x13 high half, modes 0xd and 0xc), skip when none (0xff), its flag byte +0x1a is clear or its grid distance (0x2bb3c from the word 0x197262) exceeds the double 0x1803ac. Otherwise fill its task block (pointer at +0x8a): byte +0x18 = 1, words +0x10..+0x16 from 0x12583c, 0x12583e, 0x125840 + 3 and 0x125842, advance the clock at +0x10 by ((word 0x121e82 * 0x1e + 3) * 0x32) with 0x407c4, set the record's words +0x24 = word 0x197264 and byte +0x26 = 0, mark B (+0x22 = id, only when byte 0x127da9 is clear or byte 0x1a666b equals B's first byte) and finish with 0x2b634(id). */
void assign_task_71fc(ef_addr32 from, ef_addr32 at)
{
    const ef_flight_group *a = ef_guest_memory_ptr(from);
    ef_flight_group *b = ef_guest_memory_ptr(at);
    int32_t id = (int16_t)find_nearest_flight(ef_guest_address(b->position), a->side, 0xdu, 0xcu);
    uint32_t idw = (uint32_t)id;
    ef_flight_group *rec;
    ef_waypoint *task;
    int16_t amount;
    if (id == 0xff)
        return;
    rec = EF_FLIGHT_GROUP(idw);
    if (rec->mode == EF_MODE_NONE)
        return;
    {
        double lim;
        lim = 83430.0;
        if (distance_between_flights((int16_t)g_contact_player_flight, (int16_t)id) > lim)
            return;
    }
    task = EF_WAYPOINT(rec, 0);
    task->kind = EF_WAYPOINT_MOVE;
    EF_WAYPOINT(rec, 0)->time[0] = g_mission_hour;
    EF_WAYPOINT(rec, 0)->time[1] = g_mission_minute;
    EF_WAYPOINT(rec, 0)->time[2] = (uint16_t)(g_mission_second + 3u);
    EF_WAYPOINT(rec, 0)->time_ticks = EF_U16(0x00125842u);
    amount = (int16_t)((((int16_t)(EF_U16(0x00121e82u) * 0x1eu)) + 3) * 0x32);
    advance_clock_ticks_407c4(
        ef_guest_address(EF_WAYPOINT(rec, 0)->time), amount);
    rec->intercept_kind = EF_TARGET_FLIGHT;
    rec->intercept_target = (uint16_t)g_contact_player_flight;
    if (g_network_game == 0u || g_local_player == b->owner)
        b->intercepted_by = (uint16_t)idw;
    guest_fn_2b634_x(id);
}

/* 0x7308, 201 bytes. Occasionally fire a message from object B (EDX) at the nearest record of the owner of A (EAX; owner word at +0x15 of... high word of +0x13): search the table with 0x2c454 at B+0x61 (first with mode 0xd, then 0), skip when none (0xff) or the record's flag byte +0x1a is clear or its grid distance to the target word at 0x197262 scaled by the double 0x1803b4 exceeds the double 0x1803bc, and fire only when a random number (0x9c960) is a multiple of the byte 0x197268 (the original divides by it unchecked). Then call 0x46254 with the words at +0x4e of A and the record, the code 0x3a, the target word and two zero stack values. */
void maybe_fire_message_7308(ef_addr32 from, ef_addr32 at)
{
    const ef_flight_group *a = ef_guest_memory_ptr(from);
    ef_addr32 p = ef_guest_address(((ef_flight_group *)ef_guest_memory_ptr(at))->position);
    int32_t hw = a->side;
    int32_t id = (int16_t)find_nearest_flight(p, hw, 0xdu, 1u);
    ef_flight_group *rec;
    double d;
    double limit;
    double scale;
    uint32_t r;
    uint32_t div;
    int32_t target = g_contact_player_flight;
    if (id == 0xff) {
        id = (int16_t)find_nearest_flight(p, a->side, 0u, 1u);
        if (id == 0xff)
            return;
    }
    rec = EF_FLIGHT_GROUP(id);
    if (rec->mode == EF_MODE_NONE)
        return;
    scale = 0.0005393743257820927;
    limit = 300.0;
    d = distance_between_flights((int16_t)id, (int16_t)target) * scale;
    if (d > limit)
        return;
    r = half_word_9c960() & 0xffffu;
    div = EF_U8(0x00197268u);
    if (r % div != 0u)
        return;
    dispatch_unit_event_46254((uint32_t)(a->units[0]), rec->units[0], 0x3au,
                   (uint32_t)target, 0u, 0u);
}

/* 0x47764, 259 bytes. Queue a message in the 9-slot table at 0x12668e (0x14-byte slots: word +2 = SI id, +4 = DI, dwords +0xa/+0xe/+0x12 = EBX, ECX and the stack argument, dword +6 = serial number from 0x12668c) for the unit DI (signed word, must exist or be 0x899 / 0xff) when SI is in 1..0x84 and the entry 0x126a5c[SI * 7] is not 0x12f3d2. Nothing is queued when a slot already holds the same SI / DI pair; the first free slot (id 0xff) is used. Also sets word 0x126658 to 0x6e and byte 0x126655 to 1. */
void queue_message_47764(uint32_t di, uint32_t si, uint32_t ebx, uint32_t ecx, uint32_t s0)
{
    int32_t unit = (int16_t)di;
    int32_t id = (int16_t)si;
    uint8_t dl, done = 0u;
    if (!(lookup_filtered_indexed_object(unit) != 0u || unit == 0x899 || unit == 0xff))
        return;
    if (id <= 0 || id >= 0x85)
        return;
    if (EF_U32(0x00126a5cu + (uint32_t)id * 7u) == EF_LOCALIZED(0x0012f3d2u))
        return;
    for (dl = 0; dl < 9u; dl++) {
        uint32_t rec = 0x0012668eu + (uint32_t)dl * 0x14u;
        if ((uint16_t)si == EF_U16(rec + 2u) && (uint16_t)di == EF_U16(rec + 4u))
            return;
        if ((int16_t)EF_U16(rec + 2u) == 0xff && !done) {
            EF_U16(rec + 2u) = (uint16_t)si;
            EF_U16(rec + 4u) = (uint16_t)di;
            EF_U32(rec + 0xeu) = ecx;
            EF_U32(rec + 0xau) = ebx;
            EF_U32(rec + 0x12u) = s0;
            EF_U32(rec + 6u) = EF_U32(0x0012668cu);
            g_message_timer = 0x6eu;
            EF_U32(0x0012668cu) = EF_U32(0x0012668cu) + 1u;
            g_message_visible = 1u;
            done = 1u;
        }
    }
}

/* 0x73c38, 228 bytes. Round-robin hail: for the unit UNIT (AX) advance its cursor byte +0x142 (wrapping to 0 at the signed word 0x2119f4) and look up the unit it names; when that unit exists, 0x2e910(its side, own side) holds (sides are the bytes at +0x15 of the owner records, owner word at +0x26 of each) and the distance 0x6a5f0(UNIT, cursor) is below byte(+0x140) * 0x9c40, send message 0x72 with 0x46254(UNIT, cursor, 0x72, byte(+0x140), 0, 0). */
void hail_next_unit_73c38(uint32_t unit)
{
    int32_t sid = (int16_t)unit;
    ef_addr32 obj = lookup_filtered_indexed_object(sid);
    ef_addr32 other;
    int16_t cursor;
    if (obj == 0u)
        return;
    EF_UNIT(obj)->ecm_cursor = (uint8_t)(EF_UNIT(obj)->ecm_cursor + 1u);
    cursor = (int16_t)EF_UNIT(obj)->ecm_cursor;
    if (cursor >= (int16_t)g_indexed_object_count)
        EF_UNIT(obj)->ecm_cursor = 0u;
    other = lookup_filtered_indexed_object((int32_t)EF_UNIT(obj)->ecm_cursor);
    if (other == 0u)
        return;
    if ((uint8_t)guest_fn_2e910_x((uint8_t)EF_FLIGHT_GROUP(EF_UNIT(other)->flight)->side,
                                  (uint8_t)EF_FLIGHT_GROUP(EF_UNIT(obj)->flight)->side) == 0u)
        return;
    if (!(guest_fn_6a5f0_x(sid, (int32_t)EF_UNIT(obj)->ecm_cursor) < (double)(int32_t)((uint32_t)EF_UNIT(obj)->ecm_power * 0x9c40u)))
        return;
    dispatch_unit_event_46254((uint32_t)sid, (int32_t)EF_UNIT(obj)->ecm_cursor, 0x72u, EF_UNIT(obj)->ecm_power, 0u, 0u);
}

/* 0x78848, 235 bytes. Number radio commands starting at one, with
 * zero on the tenth row. The original drawing loop has a 127-row cap. */
void draw_entry_list_78848(void)
{
    char buf[0x50];
    unsigned i;
    if (g_linked_session)
        return;
    if (g_radio_menu_cursor > 12 || g_radio_menu_items[g_radio_menu_cursor] == 0xff)
        g_radio_menu_cursor = 0;
    for (i = 0; i < 0x7f; ++i) {
        uint8_t id = g_radio_menu_items[i];
        if (id == 0xff)
            break;
        sprintf_pair(ef_guest_address(buf), ef_guest_address(g_radio_item_format),
                              (i + 1) % 10, g_radio_phrases[id].text);
        g_tactical_text_shadow = 1;
        draw_shadowed_text_48c90(g_radio_menu_cursor == i ? 12 : 15, 10,
                                 (int16_t)(50 + 10 * i), ef_guest_address(buf));
    }
}

/* 0x8883c, 142 bytes. Classify the unit record REC (EAX) for the radio menu: *OUT1 (EDX) is set to 4 and *OUT2 (EBX) to 0. Nothing more happens when 0xcd258 returns 100 or word 0x1f8ec2 is zero. Otherwise the scene group named 0x18a460 (0xa1a40) is searched for the entry numbered by that word (0xa1a90); without an entry *OUT1 becomes 6. With an entry its first byte, the unit's type byte +0x18 mapped through 0x8ac64 are looked up with 0xbbdc4 (kind 3) into *OUT2, which is passed to 0xcd2e8; *OUT1 is the percentage class (0x75620) of the new 0xcd258 result. */
void classify_radio_target_8883c(ef_addr32 rec, ef_addr32 out1, ef_addr32 out2)
{
	uint32_t name, entry;
	uint32_t dl, bl;

	EF_U8(out1) = 4u;
	EF_U8(out2) = 0u;
	if ((int16_t)cursor_table_word() == 0x64)
		return;
	if (EF_U16(0x001f8ec2u) == 0u)
		return;
	name = (uint32_t)lookup_name_value_a1a40(0x0018a460u);
	entry = find_page_pair_a1a90(EF_S16(0x001f8ec2u), name);
	if (entry == 0u) {
		EF_U8(out2) = 0u;
		EF_U8(out1) = 6u;
		return;
	}
	dl = EF_U8(entry);
	bl = tfx2_weapon_type_8ac64(EF_U8(rec + 0x18u)) & 0xffu;
	EF_U8(out2) = (uint8_t)lookup_mapped_code_bbdc4(3u, dl, bl);
	add_progress_cd2e8(EF_U8(out2));
	EF_U8(out1) = (uint8_t)classify_object_percentage((uint8_t)(cursor_table_word() & 0xffu));
}

/* 0x6e18, 89 bytes. */
void reset_slots_6e18(void)
{
    uint8_t count = g_tracked_pair_capacity;
    uint8_t i;
    g_tracked_pair_count = 0;
    EF_U8(0x00121e54u) = 1;
    alloc_zero_5x_6df0(count);
    count = g_tracked_pair_capacity;
    for (i = 0; i < count; ++i) {
        ef_addr32 slot = g_tracked_pairs + (uint32_t)i * 5u;
        EF_U16(slot + 1u) = 0xffu;
        EF_U16(slot + 3u) = 0;
    }
    g_tracked_pair_capacity = count;
}
