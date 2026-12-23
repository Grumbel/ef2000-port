/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Creation, damage and removal of units. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x27348, 361 bytes. Release the parts of the unit U (EAX) that are marked as detached (bit 4 of byte +0x16 in the 0x44 byte part records at [U+0x48], counted by the type byte table 0x123819 + 0xa4 * (byte U+0x3a)). The unit's rotation matrix is built from its angle words +0xe, +0xc, +0x10 (0xd0b68, 0xd0ebc, 0xd0dbc, 0xd0fb8); each marked part gets the world position U.pos + (offset(+0x28, +0x2c, +0x30) * matrix) >> 15, is created as a unit of its own with 0x87db8 (its +0xa and +0xc words, byte +0x19, owner U) and loses the mark. */
void detach_parts_27348(ef_addr32 u)
{
    int32_t m[9];
    uint16_t i;
    ef_addr32 mp = ef_guest_address(m);
    initialize_scene_angle_record(mp);
    update_scene_angle_first(mp, EF_U16(u + 0xeu));
    update_scene_angle_second(mp, EF_U16(u + 0xcu));
    update_scene_angle_third(mp, EF_U16(u + 0x10u));
    for (i = 0u; (int16_t)EF_U8(0x00123819u + (uint32_t)EF_U8(u + 0x3au) * 0xa4u) > (int16_t)i; i++) {
        ef_addr32 r = EF_U32(u + 0x48u) + (uint32_t)i * 0x44u;
        int32_t ox, oy, oz;
        if ((EF_U8(r + 0x16u) & 0x4u) == 0u)
            continue;
        ox = (int32_t)EF_U32(r + 0x28u);
        oy = (int32_t)EF_U32(r + 0x2cu);
        oz = (int32_t)EF_U32(r + 0x30u);
        EF_U32(r) = EF_U32(u)
            + (uint32_t)(((int32_t)((uint32_t)ox * (uint32_t)m[0])) >> 15)
            + (uint32_t)(((int32_t)((uint32_t)oy * (uint32_t)m[1])) >> 15)
            + (uint32_t)(((int32_t)((uint32_t)oz * (uint32_t)m[2])) >> 15);
        EF_U32(r + 4u) = EF_U32(u + 4u)
            + (uint32_t)(((int32_t)((uint32_t)ox * (uint32_t)m[3])) >> 15)
            + (uint32_t)(((int32_t)((uint32_t)oy * (uint32_t)m[4])) >> 15)
            + (uint32_t)(((int32_t)((uint32_t)oz * (uint32_t)m[5])) >> 15);
        EF_U32(r + 8u) = EF_U32(u + 8u)
            + (uint32_t)(((int32_t)((uint32_t)ox * (uint32_t)m[6])) >> 15)
            + (uint32_t)(((int32_t)((uint32_t)oy * (uint32_t)m[7])) >> 15)
            + (uint32_t)(((int32_t)((uint32_t)oz * (uint32_t)m[8])) >> 15);
        create_unit_87db8(EF_U32(r), EF_U32(r + 4u), EF_U32(r + 8u), (uint32_t)((int32_t)EF_U32(r + 0xau) >> 16),
                          (uint32_t)((int32_t)EF_U32(r + 0xcu) >> 16), 0u, 0u, EF_U8(r + 0x19u), 0u, u);
        EF_U8(r + 0x16u) = (uint8_t)(EF_U8(r + 0x16u) & 0xfbu);
    }
}

/* 0x29dd0, 386 bytes. Per-unit damage tick for unit AX (signed). Does nothing for a missing unit. A unit without a target (+0x1c) with a nonzero counter (word +0x1d8) raises event 0x88664 and decrements the counter; with a zero counter and byte 0x41f833 equal to 0x74 it triggers sound 0x42. With a target and a nonzero counter: when the larger axis distance (x or z, dwords +0 and +8) to the target exceeds 0x2b40d5, raise the event with 0 and return without decrementing; otherwise compute a level 0..100, either from the byte table at 0x1264e5 (5-byte rows indexed by byte 0x1264e2) when 0x7574c accepts the unit or as 10.0 minus the double at record +0x128637 (0xe5-byte rows, row from the high half of 0x126302, capped at 9.0), raise the event with that level and decrement the counter. */
void unit_damage_tick_29dd0(uint32_t ax)
{
    uint32_t unit, target, dist, row;
    int32_t dx, dz;
    int16_t level;
    double d;

    unit = lookup_filtered_indexed_object((int32_t)(int16_t)ax);
    if (unit == 0u)
        return;
    target = EF_U32(unit + 0x1cu);
    if (target == 0u) {
        if (EF_U16(unit + 0x1d8u) != 0u) {
            unit_event_88664(unit, 0u);
            EF_U16(unit + 0x1d8u) = (uint16_t)(EF_U16(unit + 0x1d8u) - 1u);
        } else if (g_key_scancode == 0x74u) {
            trigger_sound_8160c(0x42u);
        }
        return;
    }
    if (EF_U16(unit + 0x1d8u) == 0u)
        return;
    dx = (int32_t)(EF_U32(target) - EF_U32(unit));
    dz = (int32_t)(EF_U32(target + 8u) - EF_U32(unit + 8u));
    if (abs_cf94a(dx) > abs_cf94a(dz))
        dist = abs_cf94a(dx);
    else
        dist = abs_cf94a(dz);
    if ((int32_t)dist > 0x2b40d5) {
        unit_event_88664(unit, 0u);
        return;
    }
    if (object_uses_secondary_grid((int16_t)ax)) {
        level = (int16_t)EF_U8(0x001264e5u + g_combat_skill_level * 5u);
    } else {
        row = (uint32_t)(EF_S16(0x00126304u) * 0xe5);
        memcpy(&d, ef_guest_memory_ptr(0x00128637u + row), sizeof d);
        if (d > 9.0)
            d = 9.0;
        level = (int16_t)(int32_t)truncate_9d72c(10.0 - d);
    }
    if (level < 0)
        level = 0;
    if (level > 100)
        level = 100;
    unit_event_88664(unit, (uint32_t)(uint16_t)level);
    EF_U16(unit + 0x1d8u) = (uint16_t)(EF_U16(unit + 0x1d8u) - 1u);
}

/* 0x73734, 234 bytes. Record that unit A now targets unit B (word +0x143 of A's record). When A is the player unit (word 0x1f71ca) the target's class byte (+0xe9, record stride 0xe5 in 0x128636) goes to 0x65030; otherwise, for unit types 1, 3, 4 and 6 that already had a target, an event 0x2a (different owner word +0x15 in the 0x19bb58 table) or 0x2b (same owner) is raised through 0x46168. */
void set_unit_target_73734(int32_t a, int32_t b)
{
    int16_t ia = (int16_t)a;
    int16_t ib = (int16_t)b;
    uint32_t ra = lookup_filtered_indexed_object(ia);
    uint32_t rb;
    uint32_t t;
    if (ra == 0u)
        return;
    rb = lookup_filtered_indexed_object(ib);
    if (rb == 0u)
        return;
    if ((uint16_t)ia == (uint16_t)g_watched_unit) {
        uint32_t cls = EF_U8(rb + 0xe9u) * 0xe5u;
        add_to_rwr_65030(1u, (int32_t)ib, EF_U8(0x00128636u + cls));
    } else {
        t = EF_U8(ra + 0x16cu);
        if ((t == 1u || t == 3u || t == 4u || t == 6u) && EF_U16(ra + 0x143u) != 0u) {
            if (EF_FLIGHT_GROUP(EF_S16(rb + 0x28u))->side != EF_FLIGHT_GROUP(EF_S16(ra + 0x28u))->side)
                draw_object_entries_46168((int32_t)ia, 0x2au, (uint32_t)(int32_t)ib, 0u, 0u);
            else
                draw_object_entries_46168((int32_t)ia, 0x2bu, (uint32_t)(int32_t)ib, 0u, 0u);
        }
    }
    EF_U16(ra + 0x143u) = (uint16_t)ib;
}

/* 0x74480, 259 bytes. Credit a hit by the unit A on the unit named by the word 0x197c28 (ignored when either is 0xff/-1, missing, or flagged 4 or 2 in byte +0x24): bumps the victim's owner counter byte (+0xc9 of its 0xca-byte owner record, owner word +0x28). Remote (non-local owner, 0x127da9 set) hits are reported through 0x571f0, local ones raise event 0x23 through 0x46168. */
void credit_hit_74480(int32_t a)
{
    int16_t ia = (int16_t)a;
    int16_t tgt = (int16_t)g_hit_shooter;
    uint32_t ra;
    uint32_t rb;
    ef_flight_group *owner;
    uint32_t flags;
    if (tgt == -1 || tgt == 0xff || ia == 0xff)
        return;
    ra = lookup_filtered_indexed_object(ia);
    rb = lookup_filtered_indexed_object(tgt);
    if (ra == 0u || rb == 0u)
        return;
    flags = EF_U8(ra + 0x24u);
    if ((flags & 4u) != 0u || (flags & 2u) != 0u)
        return;
    owner = EF_FLIGHT_GROUP(EF_S16(rb + 0x28u));
    owner->unknown_c9++;
    if (g_network_game != 0u && EF_U16(rb + 0x18u) != g_local_player) {
        send_byte_word_byte_packet_3e(EF_U8(rb + 0x18u), (uint32_t)(int32_t)(int16_t)EF_U16(rb + 0x16u), owner->unknown_c9);
        return;
    }
    draw_object_entries_46168((int32_t)(int16_t)EF_U16(rb + 0x16u), 0x23u, owner->unknown_c9, 0u, 0u);
}

/* 0x74718, 382 bytes. Destroy the unit ID (AX). Units that use the secondary grid (0x7574c) are removed with the effect 0x5f/2 (0x106b0 with the position >> 8, then 0x10750; in play mode also announced with packet 0x56974); other units first unlink from their leader (the unit of dword +0x144 >> 16 loses its +0x158 back reference when it points at ID) and, unless bit 0x10 of +0x24 is already set, explode: 0x106b0, bit 0x10 set, 0x10750(ID, 1, 0x64) and the matching packet. Units owned by us (word +0x18 equal 0xff or byte 0x1a666b) that are not yet flagged (bit 2 of +0x24) and not on the secondary grid get the wreck timer +0x22 = 0x96 and the wreck model byte +0x187 from the map 0x74448 of byte +0xe9. Bit 2 is set in every case. */
void destroy_unit_74718(uint32_t id)
{
    int32_t uid = (int16_t)id;
    ef_addr32 u = lookup_filtered_indexed_object(uid);
    if (u == 0u)
        return;
    if (object_uses_secondary_grid((int16_t)uid) != 0u) {
        guest_fn_106b0_x(0xffffffffu, (uint32_t)((int32_t)EF_U32(u) >> 8), (uint32_t)((int32_t)EF_U32(u + 4u) >> 8), (uint32_t)((int32_t)EF_U32(u + 8u) >> 8), 0u);
        record_combat_result_10750(uid, 2, 0x5f);
        if (g_network_game != 0u)
            send_packet_2b((int16_t)uid, 2, 0x5f);
    } else {
        if (EF_U16(u + 0x146u) != 0xffu) {
            ef_addr32 p = lookup_filtered_indexed_object((int32_t)EF_U32(u + 0x144u) >> 16);
            if (p != 0u && EF_U16(p + 0x158u) == (uint16_t)uid) {
                EF_U32(p + 0x15au) = 0u;
                EF_U32(p + 0x15eu) = 0u;
                EF_U16(p + 0x158u) = 0xffu;
            }
        }
        if ((EF_U8(u + 0x24u) & 0x10u) == 0u) {
            guest_fn_106b0_x(0xffffffffu, (uint32_t)((int32_t)EF_U32(u) >> 8), (uint32_t)((int32_t)EF_U32(u + 4u) >> 8), (uint32_t)((int32_t)EF_U32(u + 8u) >> 8), 0u);
            EF_U8(u + 0x24u) = (uint8_t)(EF_U8(u + 0x24u) | 0x10u);
            record_combat_result_10750(uid, 1, 0x64);
            if (g_network_game != 0u)
                send_packet_2b((int16_t)uid, 1, 0x64);
        }
    }
    if (((int32_t)EF_U32(u + 0x16u) >> 16) == 0xff || (uint16_t)g_local_player == EF_U16(u + 0x18u)) {
        if ((EF_U8(u + 0x24u) & 0x2u) == 0u && object_uses_secondary_grid((int16_t)uid) == 0u) {
            uint32_t m = map_code_74448(EF_U8(u + 0xe9u));
            EF_U16(u + 0x22u) = 0x96u;
            EF_U8(u + 0x187u) = (uint8_t)m;
        }
    }
    EF_U8(u + 0x24u) = (uint8_t)(EF_U8(u + 0x24u) | 0x2u);
}

/* 0x7548c, 221 bytes. Build the display name of unit INDEX (16-bit, looked up with 0x7489c) into DEST. When the record's word +0x28 equals word 0x19bb5e, copy its name (+0x2b), or the table string 0x12684c[byte +0x2a], or the default format 0x12f44d when that byte is 0. Otherwise copy the name of the object whose index is the high half of dword +0x26 (0xca-byte records at 0x19bb58, name at +1), append the separator string 0x186c10 and then the unit's name as above. */
void build_unit_name_7548c(uint32_t dest, uint32_t index)
{
    char tmp[0x50];
    uint32_t rec = lookup_filtered_indexed_object((int32_t)(int16_t)index);
    uint32_t name, kind;
    if (rec == 0u)
        return;
    name = rec + 0x2bu;
    kind = EF_U8(rec + 0x2au);
    if ((uint16_t)g_active_group == EF_U16(rec + 0x28u)) {
        if (name != 0u) {
            copy_string_9d749(dest, name);
        } else if (kind == 0u) {
            guest_sprintf_a4342((uint32_t)(uintptr_t)tmp, 0x0012f44du);
        } else {
            copy_string_9d749((uint32_t)(uintptr_t)tmp, EF_U32(0x0012684cu + kind * 4u));
        }
        return;
    }
    copy_string_9d749(dest, ef_guest_address(EF_FLIGHT_GROUP(EF_S16(rec + 0x28u))->name));
    strcat_9ca57(dest, 0x00186c10u);
    if (name != 0u) {
        copy_string_9d749((uint32_t)(uintptr_t)tmp, name);
    } else {
        if (kind == 0u) {
            guest_sprintf_a4342((uint32_t)(uintptr_t)tmp, 0x0012f44du);
        } else {
            copy_string_9d749((uint32_t)(uintptr_t)tmp, EF_U32(0x0012684cu + kind * 4u));
        }
    }
    strcat_9ca57(dest, (uint32_t)(uintptr_t)tmp);
}

/* 0x777f4, 339 bytes. Test the position POS (three dwords) against the entries of the pointer table at dword 0x1f8900 (count word 0x1f891c, scanned from the end, key word 0x1f891e must not be 0xffff): for each entry without flag 8 (byte +0x24) and within 0x40000 units on all three axes, call 0xa0ea8; then ask 0xd0470 (coordinates >> 8) whether the entry is hit and, if so, trigger the two impact effects (0x106b0 at the entry and at POS, each followed by 0x748f4 on the object ID word +0x16 with kind 0x64) and stop. Returns 1 when something was hit, else 0. */
uint32_t check_position_hit_777f4(uint32_t pos)
{
    uint16_t n = g_marked_object_count;
    uint8_t found = 0u;
    uint32_t e;
    if ((uint16_t)g_marked_objects_page == 0xffffu)
        return 0u;
    while (n != 0u && found == 0u) {
        n--;
        e = EF_U32(g_marked_objects + (uint32_t)(int32_t)(int16_t)n * 4u);
        if (!(EF_U8(e + 0x24u) & 8u)) {
            if ((int32_t)abs_a28f2((int32_t)(EF_U32(e) - EF_U32(pos))) < 0x40000 &&
                (int32_t)abs_a28f2((int32_t)(EF_U32(e + 4u) - EF_U32(pos + 4u))) < 0x40000 &&
                (int32_t)abs_a28f2((int32_t)(EF_U32(e + 8u) - EF_U32(pos + 8u))) < 0x40000) {
                set_record_words(g_marked_objects_page, (uint32_t)(int32_t)(int16_t)EF_U16(e + 0xcu),
                               (int16_t)EF_U16(e + 0xeu), (uint32_t)(int32_t)(int16_t)EF_U16(e + 0x10u));
            }
        }
        if (segment_hits_object_d0470(g_marked_objects_page, (int32_t)EF_U32(e) >> 8, (int32_t)EF_U32(e + 4u) >> 8,
                           (int32_t)EF_U32(e + 8u) >> 8) != 0u) {
            found = 1u;
            guest_fn_106b0_x(0xffffffffu, (uint32_t)((int32_t)EF_U32(e) >> 8), (uint32_t)((int32_t)EF_U32(e + 4u) >> 8),
                             (uint32_t)((int32_t)EF_U32(e + 8u) >> 8), 0u);
            send_or_defer_748f4((int16_t)EF_U16(e + 0x16u), 0u, 0u, 0x64u);
            guest_fn_106b0_x(0xffffffffu, (uint32_t)((int32_t)EF_U32(pos) >> 8), (uint32_t)((int32_t)EF_U32(pos + 4u) >> 8),
                             (uint32_t)((int32_t)EF_U32(pos + 8u) >> 8), 0u);
            send_or_defer_748f4((int16_t)EF_U16(pos + 0x16u), 0u, 0u, 0x64u);
        }
    }
    return found;
}

/* 0x779f4, 264 bytes. Randomise the pilot record OBJ: a random 1-in-3 (word / 0x3333 equal to 1) picks the first name table (flag +0x34 = 1) instead of the second, and the strings of the name tables are copied to +0, +0x24, +0xc and +0x18; +0x32 = 3, the counters +0x35/37/39 and bytes +0x3b/3c are cleared, +0x33 = 0x14 + random / 0xa3d and the words +0x3d/3f/41 get random / 0x1111. */
void randomize_pilot_779f4(uint32_t obj)
{
    uint32_t t;
    if ((step_generator_a45b3() & 0xffffu) / 0x3333u == 1u) {
        EF_U8(obj + 0x34u) = 1u;
        copy_string_9d749(obj, random_table_77b20());
        t = random_table_77bb0();
    } else {
        EF_U8(obj + 0x34u) = 0u;
        copy_string_9d749(obj, lookup_table_by_quotient());
        t = random_table_77b8c();
    }
    copy_string_9d749(obj + 0x24u, t);
    copy_string_9d749(obj + 0xcu, random_table_77b44());
    copy_string_9d749(obj + 0x18u, random_table_77b68());
    EF_U8(obj + 0x32u) = 3u;
    EF_U16(obj + 0x35u) = 0u;
    EF_U16(obj + 0x37u) = 0u;
    EF_U16(obj + 0x39u) = 0u;
    EF_U8(obj + 0x3bu) = 0u;
    EF_U8(obj + 0x3cu) = 0u;
    EF_U8(obj + 0x33u) = (uint8_t)((step_generator_a45b3() & 0xffffu) / 0xa3du + 0x14u);
    EF_U16(obj + 0x3du) = (uint16_t)((step_generator_a45b3() & 0xffffu) / 0x1111u);
    EF_U16(obj + 0x3fu) = (uint16_t)((step_generator_a45b3() & 0xffffu) / 0x1111u);
    EF_U16(obj + 0x41u) = (uint16_t)((step_generator_a45b3() & 0xffffu) / 0x1111u);
}

/* 0x7e670, 229 bytes. Run the unit setup passes for up to 0x4074 clock ticks (clock hook 0x15b620): after 0xe2988(0x1e), repeat { for every unit (count word 0x2119f4, 0x7489c) that is not flagged (bit 3 of +0x24), whose owner word (+0x16 high) is not 0xff and differs from byte 0x1a666b (an owner of 0xfe first becomes 0x1a666b), count it and run 0x545b8(unit, 1); then 0x581b0 and 0x58094 } while some unit was handled, word 0x126518 is zero and the deadline has not passed. Report the number of units still handled through the error hook (0x18866c) when the word 0x126518 is zero. Returns 1. */
uint32_t run_unit_setup_7e670(void)
{
    uint32_t deadline = guest_callptr0_ret_x(g_clock_callback) + 0x4074u;
    uint32_t count;
    int16_t i;
    wait_for_counter_15f748(0x1eu);
    do {
        count = 0u;
        for (i = 0; i < (int16_t)g_indexed_object_count; i++) {
            ef_addr32 u = lookup_filtered_indexed_object((int32_t)i);
            if (u == 0u)
                continue;
            if (((int32_t)EF_U32(u + 0x16u) >> 16) == 0xfe)
                EF_U16(u + 0x18u) = (uint16_t)g_local_player;
            if ((uint16_t)g_local_player == EF_U16(u + 0x18u))
                continue;
            if (((int32_t)EF_U32(u + 0x16u) >> 16) == 0xff)
                continue;
            if ((EF_U8(u + 0x24u) & 8u) != 0u)
                continue;
            count++;
            guest_fn_545b8_x((int32_t)i, 1u);
        }
        get_net_data_581b0();
        guest_fn_58094();
    } while ((uint16_t)count != 0u && g_flight_finished == 0u && guest_callptr0_ret_x(g_clock_callback) < deadline);
    if ((uint16_t)count != 0u && g_flight_finished == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018866cu, (uint32_t)(int32_t)(int16_t)count);
    return 1u;
}

/* 0x872c8, 217 bytes. Spawn a unit at the current position of the selected object: look up the object named by the high word of 0x1f71c8 (nothing if missing), build the position vector from the dwords 0x1a5bec, 0x1a5bf0 and 0x1a5be8 shifted left by 8, run 0xe9b38 with the vector, the three signed high words at 0x127d3a, 0x127d3c, 0x127d3e and 0x85c90 of the top byte of object+0x1d4, then (with the flag word 0x20f194 set around it) create the unit record at 0x20f1a0 through 0x87a20 with the vector and the stack values: the three high words, 0x1a5be4, the signed word A (EAX), B (EDX) and the object. */
void spawn_at_selected_872c8(uint32_t a, uint32_t b)
{
    ef_addr32 obj = lookup_filtered_indexed_object(g_watched_unit);
    uint32_t vec[3];
    uint32_t w3a;
    uint32_t w3c;
    uint32_t w3e;
    if (obj == 0u)
        return;
    vec[0] = (uint32_t)g_player_x << 8;
    vec[1] = (uint32_t)g_player_height << 8;
    vec[2] = (uint32_t)g_player_y << 8;
    w3a = (uint32_t)g_view_pitch;
    w3c = (uint32_t)g_view_heading;
    w3e = (uint32_t)g_view_roll;
    guest_fn_e9b38_x(page_row_85c90((int16_t)((int32_t)EF_U32(obj + 0x1d4u) >> 24)), w3e, w3c, w3a,
                     (uint32_t)(uintptr_t)vec);
    g_preview_initializing = 1u;
    guest_fn_87a20_x(0x0020f1a0u, vec[0], vec[1], vec[2], w3a, w3c, w3e, (uint32_t)g_player_speed,
                     (uint32_t)(int32_t)(int16_t)a, b, obj);
    g_preview_initializing = 0u;
}

/* 0x87db8, 196 bytes. Create and initialise a unit record: allocate one (0x879c4), mark the words at +0x47/+0x49 as 0x1234 and remember it in 0x1fd9f8, then fill it in with 0x87a20 (EAX = A, EDX = B, EBX = C, ECX = D plus the six stack arguments S0..S5, several reduced to signed words) while the word 0x20f194 is zero. Afterwards set +0x50 from byte 0x1a666b and +0x56 to 0xff, give a class-1 unit (class byte at +0x18 indexing the 0x91 byte table at 0x12bca7) its word at +0x68 from 0x80abc, run 0x88100 and, when byte 0x127da9 is set and bit 0 of +0x67 is clear, send its state with 0x55aac. */
void create_unit_87db8(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5)
{
    ef_addr32 unit = guest_fn_879c4_x();
    EF_U16(unit + 0x47u) = 0x1234u;
    EF_U32(0x001fd9f8u) = unit;
    EF_U16(unit + 0x49u) = 0x1234u;
    g_preview_initializing = 0u;
    guest_fn_87a20_x(unit, a, b, c, (uint32_t)(int32_t)(int16_t)d, (uint32_t)(int32_t)(int16_t)s0,
                     (uint32_t)(int32_t)(int16_t)s1, s2, (uint32_t)(int32_t)(int16_t)s3, s4, s5);
    g_preview_initializing = 1u;
    EF_U8(unit + 0x50u) = g_local_player;
    EF_U16(unit + 0x56u) = 0xffu;
    if (EF_U8((uint32_t)EF_U8(unit + 0x18u) * 0x91u + 0x0012bca7u) == 1u)
        EF_U16(unit + 0x68u) = (uint16_t)advance_panel_strip();
    refresh_object_child_slot(unit);
    if (g_network_game != 0u && (EF_U8(unit + 0x67u) & 1u) == 0u)
        send_record_state_55aac(unit);
}

/* 0x8bde8, 83 bytes. Sum of two scores for the same arguments A (EAX), B (EDX), C (EBX), D (ECX) and the signed word S (stack, ret 4): the byte result of 0x8ecdc(A, B, C, D, S) plus the result of 0x90438(A, B, C, D, S). */
uint32_t sum_scores_8bde8(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s)
{
    uint32_t sw = (uint32_t)(int32_t)(int16_t)s;
    uint32_t r1 = guest_fn_8ecdc_x(a, b, c, d, sw) & 0xffu;
    return r1 + guest_fn_90438_x(a, b, c, d, sw);
}

/* 0x8cf10, 287 bytes. Remove unit UNIT (AX, sign extended) from play unless its flag +0x24 bit 2 is set. When it is the local player's unit (word 0x1f71ce) the working state is reset and, in a network game (0x127da8), the owner's loss counter (word array 0x1a6378) is bumped, its score (0x1a6398) lowered by 4 (8 in game mode 3) and the owner summary and a packet are sent. Then the unit's +0x12/+0x91/+0x95 are cleared, bit 3 of +0x26 dropped, 0x7ef14 run, the position packed and a kind-0x64 message sent; a linked panel strip (+0x20b) is cleared. */
void destroy_unit_8cf10(int32_t unit)
{
	ef_addr32 u = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
	int32_t player;

	if (u == 0u)
		return;
	if ((EF_U8(u + 0x24u) & 4u) != 0u)
		return;
	if ((uint16_t)unit == g_player_unit) {
		g_flight_frozen = 1u;
		reset_working_state_e76c8();
		g_right_engine_running = 0u;
		player = (int32_t)g_local_player;
		g_left_engine_running = 0u;
		if (player < 8 && g_linked_session != 0u) {
			EF_U16(0x001a6378u + (uint32_t)player * 2u) = (uint16_t)(EF_U16(0x001a6378u + (uint32_t)player * 2u) + 1u);
			if (g_kots_mode == 3u)
				EF_U16(0x001a6398u + (uint32_t)player * 2u) = (uint16_t)(EF_U16(0x001a6398u + (uint32_t)player * 2u) - 8u);
			else
				EF_U16(0x001a6398u + (uint32_t)player * 2u) = (uint16_t)(EF_U16(0x001a6398u + (uint32_t)player * 2u) - 4u);
			send_owner_summary_56a4c();
			send_packet_2c(0u, g_local_player, 1u, 0u, 0u);
		}
	}
	EF_U32(u + 0x12u) = 0u;
	EF_U32(u + 0x91u) = 0u;
	EF_U32(u + 0x95u) = 0u;
	EF_U8(u + 0x26u) = (uint8_t)(EF_U8(u + 0x26u) & 0xf7u);
	update_view_sound_7ef14();
	pack_runtime_position(-1, (int32_t)EF_U32(u) >> 8, (int32_t)EF_U32(u + 8u) >> 8, 0u);
	send_or_defer_748f4((int16_t)unit, 0u, 0u, 0x64u);
	if (EF_U8(u + 0x22fu) != 0u)
		clear_panel_strip((int16_t)((int32_t)EF_U32(u + 0x20bu) >> 16));
}

/* 0x8d330, 161 bytes. Retire the unit INDEX: skipped when its owner byte (+0x18) equals the current player byte 0x1a666b or the owner word is 0xff; otherwise clears the UI links (0x8d0e0, when 0x127da8 is set, also zeroing +0x1c), runs the page texts 0 and 3 of the unit's page (word +0x20) around 0xcd150/0xcd20c, releases its named references (0x8ef38), clears flag bits 0x14 of +0x24 and re-applies the word at +0x28 through 0x8ca24. */
void retire_unit_8d330(int32_t index)
{
    int16_t i = (int16_t)index;
    uint32_t rec = lookup_filtered_indexed_object(i);
    int16_t page;
    if (g_local_player == EF_U16(rec + 0x18u))
        return;
    if ((int16_t)EF_U16(rec + 0x18u) == 0xff)
        return;
    if (g_linked_session != 0u) {
        mark_ui_links_by_slot(i);
        EF_U32(rec + 0x1cu) = 0u;
    }
    page = (int16_t)EF_U16(rec + 0x20u);
    select_page_9e3f8((uint32_t)(int32_t)page);
    run_page_text_9e508((int32_t)page, 0u);
    open_entry_cd150((int32_t)page);
    guest_fn_cd20c_w(0u);
    run_page_text_9e508((int32_t)page, 3u);
    clear_named_references_8ef38(rec);
    EF_U8(rec + 0x24u) &= 0xebu;
    init_weapon_slots_8ca24(rec, (int32_t)(int16_t)EF_U16(rec + 0x28u));
}
