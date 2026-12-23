/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The roster of units, pilots and slots. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x77a8, 280 bytes. Initialise the roster state for N units: word 0x1972e4 = N, the table 0x1972e0 from 0x7780(N, 0x22), the anchor/limit longs 0x197270..0x1972bc (0xc0200000, 0xc0240000, 0xc0490000, 0x40200000, 0xc04e0000, ... zeros elsewhere; 0x1972b4 and 0x1972bc are stored twice, the later values win) and the mode bytes 0x1972e8..ed (1, 1, 2, 2, 3, 3). */
void init_roster_state_77a8(uint32_t n)
{
    g_airbase_owner_limit = (int16_t)(n & 0xffu);
    g_route_roster = alloc_zero_product_7780(n & 0xffu, 0x22u);
    EF_U32(0x0019727cu) = 0xc0200000u;
    EF_U32(0x00197284u) = 0xc0240000u;
    EF_U32(0x00197290u) = 0u;
    EF_U32(0x00197294u) = 0xc0490000u;
    EF_U32(0x00197298u) = 0u;
    EF_U32(0x0019729cu) = 0xc0200000u;
    EF_U32(0x001972a0u) = 0u;
    EF_U32(0x001972a8u) = 0u;
    g_table_slot_count = 0u;
    EF_U8(0x001972e8u) = 1u;
    EF_U8(0x001972e9u) = 1u;
    EF_U32(0x001972acu) = 0x40200000u;
    EF_U32(0x001972b0u) = 0u;
    EF_U32(0x001972b8u) = 0u;
    EF_U32(0x00197270u) = 0u;
    EF_U32(0x00197274u) = 0u;
    EF_U32(0x00197278u) = 0u;
    EF_U32(0x00197280u) = 0u;
    EF_U32(0x00197288u) = 0u;
    EF_U32(0x001972a4u) = 0xc04e0000u;
    EF_U8(0x001972ecu) = 3u;
    EF_U32(0x0019728cu) = 0x40200000u;
    EF_U32(0x001972bcu) = 0x40200000u;
    EF_U8(0x001972eau) = 2u;
    EF_U8(0x001972ebu) = 2u;
    EF_U32(0x001972b4u) = 0xc05b8000u;
    EF_U8(0x001972edu) = 3u;
}

/* 0x7bc0, 231 bytes. Pick a roster slot for the unit UNIT (AX, signed) in group GROUP (DL): keep the unit's own slot (byte +0x20b) when it still matches (0x7b38), otherwise take the first slot of the group (count in byte +0x15 of the 0x22-byte record at [0x1972e0]) that matches, reporting a missing slot table (dword +0x1e, 0x1803d4 through 0x132a74) on the way; then assign it (0x740e4 with the unit's bytes +0x209, +0x20a, +0x16d). Returns the slot, or 0xff when the unit does not exist or no slot fits. */
uint32_t pick_roster_slot_7bc0(uint32_t unit, uint32_t group)
{
    int32_t id = (int16_t)unit;
    uint8_t g = (uint8_t)group;
    uint8_t best = 0xffu;
    ef_addr32 u = lookup_filtered_indexed_object(id);
    ef_addr32 rec;
    int16_t i;
    if (u == 0u)
        return 0xffu;
    if (EF_U8(u + 0x20bu) != 0xffu && slot_matches_unit_7b38(g, EF_U8(u + 0x20bu), (int16_t)id) != 0u)
        best = EF_U8(u + 0x20bu);
    for (i = 0;; i++) {
        rec = g_route_roster + (uint32_t)g * 0x22u;
        if (i >= (int16_t)EF_U8(rec + 0x15u))
            break;
        if (EF_U32(rec + 0x1eu) == 0u)
            guest_callptr3_x(g_gui_error_hook, 0x001803d4u, best, g);
        if (best == 0xffu && slot_matches_unit_7b38(g, (uint8_t)i, (int16_t)id) != 0u)
            best = (uint8_t)i;
    }
    assign_roster_slot_740e4((uint32_t)id, EF_U8(u + 0x209u), EF_U8(u + 0x20au), EF_U8(u + 0x16du), best);
    return best;
}

/* 0x8fe4, 220 bytes. Assign object INDEX (sign-extended word) to a free sub-slot of table TABLE: find a slot with 0x825c, clear its byte +0x25, set byte +0x26, flag it via 0x8394, and when the index is below the object count (word 0x19bb5c) and the object (0xca-byte records at 0x19bb58) has type 0xc, store the index at slot +0x20, clear +0x22 and post event 0x899 (dword +0x4e of the object >> 16). Slot records are 0x38 bytes in the array at +0x16 of the 0x22-byte table entries at 0x1972e0. */
void assign_table_slot_8fe4(uint32_t index, uint32_t table)
{
    uint32_t tbl = table & 0xffu;
    uint32_t slot = find_free_slot_825c((uint8_t)tbl) & 0xffu;
    int16_t idx = (int16_t)index;
    uint32_t ent, base;
    ef_flight_group *obj;
    if (slot == 0xffu || slot == 0xfeu || (int32_t)idx == 0xff)
        return;
    ent = g_route_roster + tbl * 34u;
    base = slot * 56u;
    EF_U8(EF_U32(ent + 0x16u) + base + 0x25u) = 0u;
    EF_U8(base + EF_U32(ent + 0x16u) + 0x26u) = 1u;
    flag_sub_entry_side_8394((uint8_t)tbl, (uint8_t)slot);
    if (idx >= g_unit_count)
        return;
    obj = EF_FLIGHT_GROUP(idx);
    if (obj->mode != EF_MODE_IN_HANGAR)
        return;
    ent = g_route_roster + tbl * 34u;
    EF_U16(base + EF_U32(ent + 0x16u) + 0x20u) = (uint16_t)idx;
    EF_U8(EF_U32(ent + 0x16u) + base + 0x22u) = 0u;
    dispatch_unit_event_46254(0x899u, obj->units[0], 0x4eu, slot, 0u, 0u);
}

/* 0x9338, 306 bytes. Choose the mode byte 0x12583b for the kind KIND (AX, signed) and store it in the keyed cell named 0x180548 (0xa7ec4): the kind falls into class A (5..7, 20, 21), class B (8..19) or class C (everything else) and the high half of dword 0x41f32c selects the column (2, 1 or other); the nine class/column pairs give 9, 7, 8 / 3, 1, 2 / 6, 4, 5. */
void select_mode_byte_9338(uint32_t kind)
{
    int32_t k = (int16_t)kind;
    int32_t col;
    uint8_t cls;
    uint8_t c;
    if ((k >= 5 && k < 8) || (k > 0x13 && k <= 0x15))
        cls = 0u;
    else if (k >= 8 && k <= 0x13)
        cls = 1u;
    else
        cls = 2u;
    col = g_campaign_orientation_kind;
    c = (col == 2) ? 0u : (col == 1) ? 1u : 2u;
    {
        static const uint8_t mode[3][3] = { { 9u, 7u, 8u }, { 3u, 1u, 2u }, { 6u, 4u, 5u } };
        g_marker_selection_value = mode[cls][c];
    }
    EF_U32(lookup_key_a7ec4(0x00180548u)) = g_marker_selection_value;
}

/* 0x50658, 248 bytes. Tally the roster kinds: for each of the 0x1a5531 entries (kind byte 0x1a5510[i], 1..4) count the kind in 0x1a5536[kind - 1] and mark the first entry of every kind in 0x1a5520[i]; 0x1a5534 receives the number of marked entries and 0x1a5535 the number of distinct kinds seen. */
void tally_roster_kinds_50658(void)
{
    uint8_t seen[4] = { 0u, 0u, 0u, 0u };
    int16_t i;
    EF_U8(0x001a5534u) = 0u;
    for (i = 0; i < 4; i++)
        EF_U8(0x001a5536u + (uint32_t)i) = 0u;
    for (i = 0; i < (int16_t)g_assignment_entry_count; i++) {
        uint8_t k;
        EF_U8(0x001a5520u + (uint32_t)i) = 0u;
        k = (uint8_t)(EF_U8(0x001a5510u + (uint32_t)i) - 1u);
        if (k > 3u)
            continue;
        EF_U8(0x001a5536u + k)++;
        if (seen[k] == 0u) {
            EF_U8(0x001a5520u + (uint32_t)i) = 1u;
            EF_U8(0x001a5534u)++;
        }
        seen[k] = 1u;
    }
    g_campaign_launch_group_count = (uint8_t)(seen[0] + seen[1] + seen[2] + seen[3]);
}

/* 0x50b68, 193 bytes. Store the state code for KIND (0..11 -> 0, 1, 2, 3, 4, 5, 0x12, 7, 6, 0x10, 0x11, 0x16) in the byte at 0x1a553b + INDEX; other kinds leave it unchanged. */
void set_slot_state_50b68(uint32_t index, uint32_t kind)
{
    static const uint8_t codes[12] = { 0, 1, 2, 3, 4, 5, 0x12, 7, 6, 0x10, 0x11, 0x16 };
    kind &= 0xffu;
    if (kind > 11u)
        return;
    EF_U8(0x001a553bu + (index & 0xffu)) = codes[kind];
}

/* 0x740e4, 263 bytes. Assign the unit A to the slot SLOT (stack byte, 0xff = none) of its owner's roster: the unit's previous slot (byte +0x20b) is cleared (word +0xd of the 25-byte slot entry in the owner's table 0x1972e0[owner byte +0x5f]) when the new slot is 0xff, a new slot receives the unit number; then the bytes +0x209 (B), +0x20a (C) and +0x16d (D) and the slot number are stored in the unit record. (Registers EAX/EDX/EBX/ECX plus one stack byte, ret 4.) */
void assign_roster_slot_740e4(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t slot)
{
    uint32_t rec = lookup_filtered_indexed_object((int16_t)a);
    ef_flight_group *owner;
    uint32_t prev;
    uint32_t table;
    if (rec == 0u || g_flight_world_active == 0u)
        return;
    slot &= 0xffu;
    owner = EF_FLIGHT_GROUP(EF_S16(rec + 0x28u));
    table = g_route_roster + (uint32_t)owner->base * 0x22u;
    if (slot == 0xffu) {
        prev = EF_U8(rec + 0x20bu);
        if (prev != 0xffu) {
            /* the original recomputes the owner record here; same value */
            EF_U16(EF_U32(table + 0x1eu) + prev * 25u + 0xdu) = 0xffu;
        }
    }
    if (slot != 0xffu)
        EF_U16(EF_U32(table + 0x1eu) + slot * 25u + 0xdu) = (uint16_t)a;
    EF_U8(rec + 0x209u) = (uint8_t)b;
    EF_U8(rec + 0x20au) = (uint8_t)c;
    EF_U8(rec + 0x20bu) = (uint8_t)slot;
    EF_U8(rec + 0x16du) = (uint8_t)d;
}

/* 0x76b80, 321 bytes. Bind unit ID (16-bit) to the first free 25-byte entry (word +1 == 0xff) of the table at dword 0x1f8918 (count in byte 0x1f8920): report an error through the callback at 0x132a74 when the table is full (string 0x186d44) or the unit does not exist (0x186d58), store the entry index in the unit (byte +0x187) and the ID in the entry, set the three words at +0x13 to 0xff, reset the unit's eight slots to 0xff and flag byte 0 of the entry when the unit's type byte (+0xe9) is 0x21. */
void bind_unit_entry_76b80(uint32_t id)
{
    uint32_t tbl = g_object_link_record_base;
    uint32_t n = EF_U8(0x001f8920u);
    uint32_t i, slot = 0xffu, unit;
    for (i = 0u; i < n; i++) {
        if ((int16_t)EF_U16(tbl + i * 25u + 1u) == 0xff && slot == 0xffu)
            slot = i;
    }
    if (slot == 0xffu)
        guest_callptr1_x(g_gui_error_hook, 0x00186d44u);
    unit = lookup_filtered_indexed_object((int16_t)id);
    if (unit == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00186d58u, (uint32_t)(int32_t)(int16_t)id);
    tbl = g_object_link_record_base;
    EF_U8(unit + 0x187u) = (uint8_t)slot;
    EF_U16(tbl + slot * 25u + 1u) = (uint16_t)id;
    for (i = 0u; i < 3u; i++)
        EF_U16(tbl + slot * 25u + 0x13u + i * 2u) = 0xffu;
    for (i = 0u; i < 8u; i++)
        attach_object_link_child(unit, 0xff, i);
    EF_U8(tbl + slot * 25u) = EF_U8(unit + 0xe9u) == 0x21u ? 1u : 0u;
}

/* 0x76cc4, 358 bytes. Allocate the 30 link records between objects (25 bytes
 * each, word +1 is 0xff when free) and set the link points of the two
 * profiles: two for the first, three for the second. */
void init_object_links(void)
{
    uint8_t n;
    uint8_t i;
    EF_U8(0x001f8920u) = 0x1eu;
    alloc_table_25_76b10(0x1eu);
    n = EF_U8(0x001f8920u);
    if (n != 0u) {
        i = 0u;
        do {
            EF_U16(g_object_link_record_base + (uint32_t)i * 0x19u + 1u) = 0xffu;
            i++;
        } while (i < n);
    }
    g_object_link_profiles[0].slot_count = 2u;
    EF_U32(0x0012a6cdu) = 0xcccccccdu;
    EF_U32(0x0012a6d1u) = 0xc0430cccu;
    EF_U32(0x0012a6d5u) = 0x9fbe76c9u;
    EF_U32(0x0012a6d9u) = 0xc0339f1au;
    EF_U32(0x0012a6ddu) = 0x6a7ef9dbu;
    EF_U32(0x0012a6e5u) = 0xcccccccdu;
    EF_U32(0x0012a6e9u) = 0xc0430cccu;
    EF_U32(0x0012a6edu) = 0x9fbe76c9u;
    EF_U32(0x0012a6f5u) = 0x6a7ef9dbu;
    EF_U32(0x0012a6e1u) = 0x401cf4bcu;
    EF_U32(0x0012a6f1u) = 0x40339f1au;
    EF_U32(0x0012a6f9u) = 0x401cf4bcu;
    EF_U32(0x0012a74au) = 0xc04b6e97u;
    EF_U32(0x0012a74eu) = 0x00000000u;
    EF_U32(0x0012a752u) = 0x00000000u;
    EF_U32(0x0012a756u) = 0xcc81e6d8u;
    EF_U32(0x0012a746u) = 0x8d4fdf3bu;
    EF_U32(0x0012a75au) = 0x3ffbde0fu;
    EF_U32(0x0012a732u) = 0xc0447713u;
    EF_U32(0x0012a736u) = 0x602393a2u;
    EF_U32(0x0012a73au) = 0x40313e33u;
    EF_U32(0x0012a73eu) = 0xd6ce5247u;
    EF_U32(0x0012a71au) = 0xc0447713u;
    EF_U32(0x0012a71eu) = 0x602393a2u;
    EF_U32(0x0012a726u) = 0xd6ce5247u;
    EF_U32(0x0012a72eu) = 0x9a2f6587u;
    EF_U32(0x0012a742u) = 0x40064b3fu;
    EF_U32(0x0012a716u) = 0x9a2f6587u;
    EF_U32(0x0012a722u) = 0xc0313e33u;
    EF_U32(0x0012a72au) = 0x40064b3fu;
    EF_U8(0x0012a715u) = 3u;
    EF_U8(0x001f8920u) = n;
}

/* 0x76e2c, 297 bytes. Refresh the roster of unit B (DX, signed) for class A (AX, signed): look the unit up (0x7489c) and take its roster table row (byte +0x187, 25-byte rows at [0x1f8918]) and the class record A (0xca-byte rows at [0x19bb58]); classes with byte +0x1a equal to 0xe are skipped. For every one of the class's count (byte +0x4f) entries find the first of the eight roster columns whose word (row +3 + 2 * column) is 0xff, bind it with 0x76b30 (column, entry word +0x50) and note whether that entry equals the high half of dword 0x1f71c8. Then redraw the record (0x461e8) with 0x84 when A matches word 0x19bb5e and no entry matched, otherwise with 0x42. */
void refresh_unit_roster_76e2c(uint32_t a, uint32_t b)
{
    int32_t cls = (int16_t)a;
    int32_t unit = (int16_t)b;
    ef_addr32 u = lookup_filtered_indexed_object(unit);
    ef_addr32 row;
    ef_flight_group *crec;
    uint8_t matched = 0u;
    uint8_t n;
    uint8_t ch;
    uint8_t cl;
    uint8_t found;
    if (u == 0u)
        return;
    row = g_object_link_record_base + (uint32_t)EF_U8(u + 0x187u) * 25u;
    crec = EF_FLIGHT_GROUP(cls);
    if (crec->mode == EF_MODE_REFUEL)
        return;
    n = crec->count;
    for (ch = 0u; ch < n; ch++) {
        found = 0u;
        for (cl = 0u; cl < 8u; cl++) {
            if (found != 0u)
                continue;
            if ((int16_t)EF_U16(row + (uint32_t)cl * 2u + 3u) != 0xff)
                continue;
            attach_object_link_child(u, crec->units[ch], cl);
            found = 1u;
            if (EF_FLIGHT_MEMBER_IS(crec, ch, g_watched_unit))
                matched = 1u;
        }
    }
    if ((uint16_t)a == (uint16_t)g_active_group && matched == 0u)
        draw_record_entries_461e8((uint32_t)unit, (uint32_t)cls, 0x84u, 0u, 0u, 0u);
    else
        draw_record_entries_461e8((uint32_t)unit, (uint32_t)cls, 0x42u, 0u, 0u, 0u);
}

/* 0x775f0, 315 bytes. Release unit EDX from its link with unit EAX: free its
 * slot in the link record, return it to state 1, play the page texts, and
 * for the player's unit withdraw the probe and its sound. In a network game
 * tell the other side. */
void release_unit_link(uint32_t eax, uint32_t edx)
{
	int16_t a = (int16_t)eax;
	int16_t b = (int16_t)edx;
	ef_addr32 ua = lookup_filtered_indexed_object(a);
	ef_addr32 ub;
	ef_addr32 table;
	uint8_t idx;

	if (ua == 0) {
		return;
	}
	ub = lookup_filtered_indexed_object(b);
	if (ub == 0) {
		return;
	}
	table = g_object_link_record_base + (uint32_t)EF_U8(ua + 0x187) * 0x19;
	idx = EF_U8(ub + 0x18b);
	EF_U8(ub + 0x25) &= 0xfb;
	EF_U8(ub + 0x18a) = 0;
	EF_U16(table + 0x13 + (uint32_t)idx * 2) = 0xff;
	transition_indexed_object_state(b, 1);
	if (g_flight_world_active != 0) {
		run_page_text_9e508((int16_t)EF_S16(ub + 0x20), 0xe);
		run_page_text_9e508((int16_t)EF_S16(ub + 0x20), 0x17);
	}
	if ((uint16_t)b == (uint16_t)g_watched_unit) {
		claim_ui_slot_801e4(1, 1, 1);
		ui_release_matching_control(0x2f);
		g_player_probe_out = 0;
		run_page_text_9e508((int16_t)EF_S16(ua + 0x20), 0xe);
		run_page_text_9e508((int16_t)EF_S16(ua + 0x20), 0x10);
	}
	if ((uint16_t)g_local_player != EF_U16(ua + 0x18) && EF_S16(ua + 0x18) != 0xff && g_network_game != 0) {
		send_word_byte_packet_3d((uint16_t)a, idx);
	}
}

/* 0x7eda4, 246 bytes. Draw the roster list centred on the 320x200 screen (after 0xdc2c0, before 0xdc250): for each of the byte 0x12583a entries (names at 0x1368bc, flag byte at 0x1a5c32 + 0x1b * i) copy and upper-case the name, format it with 0x1886d0 (colour 0xf, flag set) or 0x1886dc (colour 0xc), and draw it with 0x48c90 centred horizontally at row 8 * (i + 1) below the vertical start (200 - 8 * count) / 2. */
void draw_roster_list_7eda4(void)
{
    uint8_t frame[0x3c];
    ef_addr32 text = ef_guest_address(frame);
    ef_addr32 name = ef_guest_address(frame + 0x28);
    int32_t y = (0xc8 - (int32_t)(g_network_player_count << 3)) >> 1;
    int16_t i;
    clear_screen_buffer();
    for (i = 0; i < (int16_t)g_network_player_count; i++) {
        uint32_t flag = EF_U8((uint32_t)(int32_t)i * 0x1bu + 0x001a5c32u);
        int32_t w;
        int32_t x;
        copy_string_9d749(name, EF_U32((uint32_t)(int32_t)i * 4u + 0x001368bcu));
        uppercase_string(name);
        guest_sprintf_a4342(text, flag != 0u ? 0x001886d0u : 0x001886dcu, name);
        y += 8;
        w = (int16_t)formatted_width_48d5c(text);
        x = (int16_t)((0x140 - w) >> 1);
        draw_shadowed_text_48c90(flag != 0u ? 0xfu : 0xcu, x, (int16_t)y, text);
    }
    flip_video_page();
}

/* 0x76f58, 218 bytes. Report the formation members and leader to the roster function 0x76b30. */
void report_formation_76f58(uint32_t roster, ef_addr32 formation)
{
    uint8_t i;
    ef_addr32 leader;

    for (i = 0; i < 7; i++) {
        ef_addr32 unit = lookup_filtered_indexed_object((int32_t)EF_U32(formation + (uint32_t)i * 2u + 3u) >> 16);
        uint32_t value = 0xffu;

        if (unit != 0) {
            ef_flight_group *owner = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));

            if (owner->active == 1)
                value = (uint32_t)((int32_t)EF_U32(unit + 0x14u) >> 16);
        }
        attach_object_link_child(roster, (int16_t)value, i);
    }
    attach_object_link_child(roster, 0xff, 7);
    leader = lookup_filtered_indexed_object((int32_t)EF_U32(formation + 0xdu) >> 16);
    if (leader != 0) {
        const ef_flight_group *owner = EF_FLIGHT_GROUP(EF_S16(leader + 0x28u));
        int16_t leader_index = EF_S16(leader + 0x16u);

        if (!EF_FLIGHT_MEMBER_IS(owner, owner->count - 1, leader_index)) {
            uint16_t word = (uint16_t)owner->units[EF_U8(leader + 0x2au) + 1];

            attach_object_link_child(roster, (int16_t)word, 7);
        }
    }
}

/* 0x77088, 74 bytes. */
void assign_slot_77088(ef_addr32 unit, uint8_t slot)
{
    ef_addr32 record = g_object_link_record_base + (uint32_t)EF_U8(unit + 0x187u) * 25u;
    int16_t value = EF_S16(record + 3u);

    EF_U16(record + (uint32_t)slot * 2u + 0x13u) = (uint16_t)value;
    send_slot_command_77034(EF_S16(unit + 0x16u), value, slot);
    report_formation_76f58(unit, record);
}

/* 0x90c0, 83 bytes. */
void update_unit_90c0(int16_t index)
{
    ef_flight_group *record;
    uint32_t type;
    if ((uint8_t)grid_is_current_or_external(index) != 0)
        g_time_skip_blocked = 1;
    record = EF_FLIGHT_GROUP(index);
    type = (uint32_t)record->aircraft * 0xe5u;
    if (EF_U8(0x001285a1u + type) != 0) {
        run_unit_slots_8f9c((int32_t)index);
        return;
    }
    assign_table_slot_8fe4((int32_t)index, record->base);
}
