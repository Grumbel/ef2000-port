/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Orders, unit states and events between the players. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x55928, 385 bytes. Build (or refresh) the unit described by the mission record R (EAX) of type TYPE (DL): look for an existing unit with the tag byte +0x13 / word +0x14 (0x87f9c) or take a fresh one (0x879c4) whose +0x50 comes from the type table 0x135878 (entry + 6) and +0x51 from R+0x14. Copy class (+0x18 -> +0x18, with its word from the 145 byte table at 0x12bc8c into +0x2e), position (+1, +5, +9), heading words (+0xd, +0xf, +0x11), clear +0x53, +0x42, +0x19, mark +0x47/+0x49 as 0x1234; classes 0x1f and 0x20 get +0x56 = 0xff and the unit of the dword +0x14 >> 16 as +0x4b, others take +0x56 from R+0x16. A valid word in +0x54 >> 16 links that unit back (+0x30, its +0x1c). Then copy +0x14 to +0x51, +0x19 to +0x26, +0x1d to +0x58, give the type's word +0xb to +0x8b (+0x8d = 0) and, for a new class-1 unit (table byte 0x12bca7), refresh its +0x68 strip word via 0x80d40/0x80abc. Finishes with 0x89e08. */
void build_unit_from_record_55928(ef_addr32 r, uint32_t type)
{
    uint8_t created = 0u;
    uint8_t t = (uint8_t)type;
    ef_addr32 u = find_ui_linked_tag(EF_U8(r + 0x13u), (int16_t)((int32_t)EF_U32(r + 0x12u) >> 16));
    uint32_t cls;
    ef_addr32 ti;
    if (u == 0u) {
        u = guest_fn_879c4_x();
        ti = EF_U32(0x00135878u + (uint32_t)t * 32u);
        EF_U8(u + 0x50u) = EF_U8(ti + 6u);
        EF_U16(u + 0x51u) = EF_U16(r + 0x14u);
        created = 1u;
    }
    cls = EF_U8(r + 0x18u);
    EF_U8(u + 0x18u) = (uint8_t)cls;
    EF_U16(u + 0x2eu) = EF_U16(0x0012bc8cu + cls * 145u);
    EF_U32(u) = EF_U32(r + 1u);
    EF_U32(u + 4u) = EF_U32(r + 5u);
    EF_U32(u + 8u) = EF_U32(r + 9u);
    EF_U16(u + 0xcu) = EF_U16(r + 0xdu);
    EF_U16(u + 0xeu) = EF_U16(r + 0xfu);
    EF_U8(u + 0x53u) = 0u;
    EF_U16(u + 0x47u) = 0x1234u;
    EF_U16(u + 0x49u) = 0x1234u;
    EF_U8(u + 0x42u) = 0u;
    EF_U8(u + 0x19u) = 0u;
    EF_U16(u + 0x10u) = EF_U16(r + 0x11u);
    if (EF_U8(r + 0x18u) == 0x20u || EF_U8(r + 0x18u) == 0x1fu) {
        EF_U16(u + 0x56u) = 0xffu;
        EF_U32(u + 0x4bu) = lookup_filtered_indexed_object((int32_t)EF_U32(r + 0x14u) >> 16);
    } else {
        EF_U16(u + 0x56u) = EF_U16(r + 0x16u);
    }
    {
        int32_t link = (int32_t)EF_U32(u + 0x54u) >> 16;
        if (link != 0xff) {
            ef_addr32 other = lookup_filtered_indexed_object(link);
            if (other != 0u) {
                EF_U32(u + 0x30u) = other;
                EF_UNIT(other)->missile = u;
            }
        }
    }
    EF_U16(u + 0x51u) = EF_U16(r + 0x14u);
    EF_U32(u + 0x26u) = EF_U32(r + 0x19u);
    ti = EF_U32(0x00135878u + (uint32_t)t * 32u);
    EF_U16(u + 0x8du) = 0u;
    EF_U16(u + 0x8bu) = EF_U16(ti + 0xbu);
    EF_U8(u + 0x58u) = EF_U8(r + 0x1du);
    if (created != 0u && EF_U8(0x0012bca7u + (uint32_t)EF_U8(u + 0x18u) * 145u) == 1u) {
        update_ui_record_from_template((int16_t)((int32_t)EF_U32(u + 0x2cu) >> 16), u + 0x68u);
        EF_U16(u + 0x68u) = (uint16_t)advance_panel_strip();
    }
    advance_object_89e08(u);
}

/* 0x55f54, 174 bytes. Build and send the 43-byte command packet of type 0x29: fields A (EAX), B (EDX), C (EBX) and D (ECX) at +1/+5/+9/+0xd, then the seven stack arguments at +0x11 (dword), +0x15 (dword), +0x19 (word), +0x21 (dword), +0x1d (word), +0x1f (word) and +0x1b (word); word +0x25 is 0xffff and dword +0x27 is (running counter 0x127db0 << 4) + player byte 0x1a666b (the counter is incremented). The packet is emitted (0xa3f74), pushed on the message ring (0x56268) and copied to 0x1a663c. Stack-only parameters with ret 0x1c. */
void send_command_packet_55f54(uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                               uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3,
                               uint32_t s4, uint32_t s5, uint32_t s6)
{
    uint8_t p[0x2b];
    uint32_t i, counter;
    p[0] = 0x29u;
    *(uint32_t *)&p[1] = a;
    *(uint32_t *)&p[5] = b;
    *(uint32_t *)&p[9] = c;
    *(uint32_t *)&p[0xd] = d;
    *(uint32_t *)&p[0x11] = s0;
    *(uint32_t *)&p[0x15] = s1;
    *(uint16_t *)&p[0x19] = (uint16_t)s2;
    *(uint32_t *)&p[0x21] = s3;
    *(uint16_t *)&p[0x1d] = (uint16_t)s4;
    *(uint16_t *)&p[0x25] = 0xffffu;
    *(uint16_t *)&p[0x1f] = (uint16_t)s5;
    *(uint16_t *)&p[0x1b] = (uint16_t)s6;
    counter = EF_U32(0x00127db0u);
    *(uint32_t *)&p[0x27] = (counter << 4) + g_local_player;
    EF_U32(0x00127db0u) = counter + 1u;
    append_packet_a3f74((uint32_t)(uintptr_t)p, 0x2bu);
    push_message_entry_56268((uint32_t)(uintptr_t)p);
    for (i = 0u; i < 0x2bu; i++)
        EF_U8(0x001a663cu + i) = p[i];
}

/* 0x56268, 109 bytes. Append a message entry to the ring of ten 55-byte records at 0x1a63c0 (next index in dword 0x127db4): clear the first eight bytes, set the words +8 = 0x14 and +0xa = 5, copy the 43 bytes at SRC to +0xc, advance the index modulo ten. */
void push_message_entry_56268(ef_addr32 src)
{
    uint32_t idx = EF_U32(0x00127db4u);
    uint32_t rec = 0x001a63c0u + idx * 55u;
    uint32_t i;
    for (i = 0u; i < 8u; i++)
        EF_U8(rec + i) = 0u;
    EF_U16(rec + 8u) = 0x14u;
    EF_U16(rec + 0xau) = 5u;
    for (i = 0u; i < 43u; i++)
        EF_U8(rec + 0xcu + i) = EF_U8(src + i);
    idx++;
    if ((int32_t)idx >= 10)
        idx = 0u;
    EF_U32(0x00127db4u) = idx;
}

/* 0x56318, 298 bytes. Tick the broadcast ring entry 0x127db8 (55-byte entries from 0x1a63c0, at most 10): its countdown word (+8) falls by the frame step 0x127d92; on expiry it restarts at 20, the repeat counter (+0xa) drops by one and, while it was nonzero, every other player (below the count byte 0x12583a, not the local player 0x1a666b) whose flag byte in the entry is clear gets the message 0x2b through 0xa3f74 (the player is recorded in +0x31). The ring position advances (wrapping at 10) and the idle word 0x127dae counts down to 0. */
void tick_broadcast_ring_56318(void)
{
    uint32_t e = (uint32_t)g_broadcast_ring_index * 0x37u;
    uint32_t base = 0x001a63c0u + e;
    int16_t i;
    if (EF_U16(base + 8u) != 0u || EF_U16(base + 0xau) != 0u) {
        EF_U16(base + 8u) = (uint16_t)(EF_U16(base + 8u) - g_simulation_tick_step);
        if ((int16_t)EF_U16(base + 8u) < 0) {
            uint16_t rep = EF_U16(base + 0xau);
            EF_U16(base + 8u) = 0x14u;
            if (rep != 0u) {
                EF_U16(base + 0xau) = (uint16_t)(rep - 1u);
                for (i = 0; i < (int16_t)g_network_player_count; i++) {
                    if ((uint16_t)i != g_local_player && EF_U8(base + (uint32_t)(int32_t)i) == 0u) {
                        EF_U16(0x001a63f1u + e) = (uint16_t)i;
                        guest_fn_a3f74_x(base + 0xcu, 0x2bu);
                    }
                }
            } else {
                EF_U16(base + 8u) = rep;
            }
        }
    }
    g_broadcast_ring_index = g_broadcast_ring_index + 1;
    if (g_broadcast_ring_index >= 10)
        g_broadcast_ring_index = 0;
    if (g_player_loss_lockout != 0u)
        g_player_loss_lockout = (uint16_t)(g_player_loss_lockout - g_simulation_tick_step);
    if ((int16_t)g_player_loss_lockout < 0)
        g_player_loss_lockout = 0u;
}

/* 0x564f4, 446 bytes. Handle an incoming unit state packet REC (EAX; signed unit id word +1, kind byte +3, reply code byte +4, words +5, +7, +9, +0xb, +0xd, byte +0xf). Ignored when the unit is missing, or when it is the selected unit (word 0x1f71ca), flag 0x127da8 is set and word 0x127dae is non-zero. Otherwise the packet words are copied to 0x197c28, 0x197c2a, 0x197c2c, 0x197c24, 0x197c26 and byte 0x121ec6 and the unit is updated with 0x74970. With flag 0x127da8 set, when byte 0x1a666b equals the unit's word +0x18 and the unit's bit 2 of word +0x24 differs from its value before the update, a reply is sent (0x577ac): -1 for another unit; for the selected unit code 0 when byte 0x12584b is 1 or when the unit named by word 0x197c28 is on another side, otherwise the score word 0x1a6398[owner of that unit] is reduced by 5. The player's counter word 0x1a6378[0x1a666b] is then incremented and word 0x127dae is set to 1500. */
void handle_unit_state_packet_564f4(ef_addr32 rec)
{
	int32_t id = (int32_t)(int16_t)EF_U16(rec + 1u);
	uint32_t unit = lookup_filtered_indexed_object(id);
	uint32_t other;
	ef_flight_group *rowb;
	ef_flight_group *rowa;
	uint8_t before;
	uint32_t player;

	if (unit == 0u)
		return;
	if ((uint16_t)g_watched_unit == (uint16_t)EF_UNIT(unit)->id && g_linked_session != 0u && g_player_loss_lockout != 0u)
		return;
	before = (uint8_t)((EF_U16(unit + 0x24u) >> 2) & 1u);
	g_hit_shooter = EF_U16(rec + 5u);
	g_hit_x = EF_U16(rec + 7u);
	g_hit_z = EF_U16(rec + 9u);
	g_runtime_residual_x = EF_U16(rec + 0xbu);
	g_runtime_residual_y = EF_U16(rec + 0xdu);
	g_hit_on_mapped_object = EF_U8(rec + 0xfu);
	apply_unit_damage_74970(id, 0u, 0u, EF_U8(rec + 3u));
	if (g_linked_session == 0u)
		return;
	if (g_local_player != EF_UNIT(unit)->owner)
		return;
	if ((uint32_t)((EF_U16(unit + 0x24u) >> 2) & 1u) == before)
		return;
	if ((uint16_t)g_watched_unit != EF_U16(rec + 1u)) {
		send_packet_2c(EF_U8(rec + 4u), 0xffu, 0u, 0u, 0u);
		return;
	}
	player = g_local_player;
	if (g_kots_mode == 1u) {
		send_packet_2c(EF_U8(rec + 4u), (uint8_t)player, 0u, 0u, 0u);
	} else {
		other = lookup_filtered_indexed_object((int16_t)g_hit_shooter);
		if (other != 0u) {
			rowa = EF_FLIGHT_GROUP(EF_UNIT(unit)->flight);
			rowb = EF_FLIGHT_GROUP(EF_UNIT(other)->flight);
			if ((uint16_t)rowa->side != (uint16_t)rowb->side)
				send_packet_2c(EF_U8(rec + 4u), (uint8_t)player, 0u, 0u, 0u);
			else
				EF_U16(0x001a6398u + (uint32_t)(((int32_t)EF_U32(other + 0x16u) >> 16) * 2)) =
				    (uint16_t)(EF_U16(0x001a6398u + (uint32_t)(((int32_t)EF_U32(other + 0x16u) >> 16) * 2)) - 5u);
		}
	}
	EF_U16(0x001a6378u + player * 2u) = (uint16_t)(EF_U16(0x001a6378u + player * 2u) + 1u);
	g_player_loss_lockout = 0x5dcu;
}

/* 0x56890, 152 bytes. Apply the order record REC (EAX; unit id word +1) to its unit (0x8ffe8) unless the unit's word +0x18 equals byte 0x1a666b: select the unit's cell (high half of dword +0x1e, 0xcd150), add the difference of the record word +6 and the cell value (0xcd258) to the progress (0xcd2e8), clear the unit's scene children (0x90074) when the record word +8 is 1, run 0x106b0 with the record word +0xa, the unit position >> 8 and the record byte +0xc, and finally 0x10a9c with the unit id, record word +8 and word +6. */
void apply_order_record_56890(ef_addr32 rec)
{
    int32_t id = (int16_t)EF_U16(rec + 1u);
    ef_addr32 obj = lookup_scene_node(id);
    uint32_t v;
    if (obj == 0u)
        return;
    if ((uint16_t)g_local_player == EF_U16(obj + 0x18u))
        return;
    (void)open_entry_cd150((int32_t)EF_U32(obj + 0x1eu) >> 16);
    v = cursor_table_word() & 0xffffu;
    add_progress_cd2e8((int16_t)(EF_U16(rec + 6u) - v));
    if (((int32_t)EF_U32(rec + 6u) >> 16) == 1)
        clear_scene_node_children((int16_t)EF_U16(rec + 1u));
    guest_fn_106b0_x((uint32_t)((int32_t)EF_U32(rec + 8u) >> 16), (uint32_t)((int32_t)EF_U32(obj) >> 8),
                     (uint32_t)((int32_t)EF_U32(obj + 4u) >> 8), (uint32_t)((int32_t)EF_U32(obj + 8u) >> 8),
                     EF_U8(rec + 0xcu));
    guest_fn_10a9c_x((int16_t)EF_U16(rec + 1u), (int32_t)EF_U32(rec + 6u) >> 16, (int32_t)EF_U32(rec + 4u) >> 16);
}

/* 0x57820, 315 bytes. Build the status message for the event record REC (bytes: +1 first slot, +2 second slot, signed, -1 = none; +3/+4/+5 select the message form) into the text buffer 0x1a5d20 from the 17-byte names at 0x1a62f0 (an empty name shows as "UNKNOWN"), store the matching colour byte (table 0x12584c) at 0x1a6667 and set the message timers (word 0x127dac = 300, word 0x1a662c = 200). Does nothing when a slot is out of range of the word at 0x1357b0. */
void format_event_message_57820(uint32_t rec)
{
    char unknown[8] = { 'U', 'N', 'K', 'N', 'O', 'W', 'N', 0 };
    uint32_t n1, n2, name1, name2;
    uint32_t colour;
    int32_t limit = g_tactical_lookup_count;
    g_scoreboard_caption[0] = 0u;
    if ((int32_t)EF_U8(rec + 1u) >= limit)
        return;
    if ((int8_t)EF_U8(rec + 2u) < 0)
        return;
    if ((int32_t)(int8_t)EF_U8(rec + 2u) >= limit)
        return;
    n1 = 0x001a62f0u + EF_U8(rec + 1u) * 17u;
    n2 = 0x001a62f0u + (uint32_t)((int32_t)(int8_t)EF_U8(rec + 2u) * 17);
    name1 = EF_U8(n1) != 0u ? n1 : (uint32_t)(uintptr_t)unknown;
    name2 = EF_U8(n2) != 0u ? n2 : (uint32_t)(uintptr_t)unknown;
    if (EF_U8(rec + 3u) != 0u) {
        guest_sprintf_a4342(0x001a5d20u, 0x00132727u, name2);
        colour = EF_U8(0x0012584cu + (uint32_t)(int32_t)(int8_t)EF_U8(rec + 2u));
    } else if (EF_U8(rec + 4u) != 0u) {
        guest_sprintf_a4342(0x001a5d20u, 0x00132748u, name1);
        colour = EF_U8(0x0012584cu + EF_U8(rec + 1u));
    } else {
        if (EF_U8(rec + 5u) != 0u) {
            uint32_t s = EF_U8(0x0012584cu + EF_U8(rec + 1u)) != 0u ? 0x00185c68u : 0x00185c70u;
            guest_sprintf_a4342(0x001a5d20u, 0x00132761u, name1, s);
        } else {
            guest_sprintf_a4342(0x001a5d20u, 0x0012fee7u, name2, name1);
        }
        colour = EF_U8(0x0012584cu + EF_U8(rec + 1u));
    }
    g_scoreboard_red_caption = (uint8_t)colour;
    g_scoreboard_timer = 0x12cu;
    g_scoreboard_y = 0xc8u;
}

/* 0x80b14, 293 bytes. Register the update message P (EAX) in the 16-entry table at 0x1fc8a2 (12-byte entries keyed by word P[0] % 16): when the key matches, mark the 56-byte record 0x1f90a0 + 56 * (entry.hi + entry.idx) as active (byte 0 = 1, dword 8 = 1), build a rotation from the angles P[0xe..0x12] >> 16, transform the vector P[0x16..0x1e], store float positions (P[2], P[6], P[0xa] plus the transformed values >> 8) in the record at +0x24/+0x28/+0x2c, advance entry.idx modulo 16 and copy word P[0xe] to entry+8. All registers are preserved. */
void register_update_message_80b14(ef_addr32 p)
{
	int32_t out[3];
	int32_t sum, v, rem;
	ef_addr32 ent, rec;
	int16_t idx;
	float f;

	rem = (int32_t)(int16_t)EF_U16(p) % 16;
	ent = 0x001fc8a2u + (uint32_t)(rem * 12);
	if (EF_U16(p) != EF_U16(ent))
		return;
	idx = (int16_t)EF_U16(ent + 4u);
	sum = ((int32_t)EF_U32(ent) >> 16) + idx;
	rec = 0x001f90a0u + (uint32_t)(sum * 56);
	EF_U8(rec) = 1u;
	EF_U32(rec + 8u) = 1u;
	build_rotation_e994c(1u, (uint32_t)((int32_t)EF_U32(p + 0xeu) >> 16), (uint32_t)((int32_t)EF_U32(p + 0x10u) >> 16), (uint32_t)((int32_t)EF_U32(p + 0x12u) >> 16));
	transform_vector_e99b8(ef_guest_address(out), (int32_t)EF_U32(p + 0x16u), (int32_t)EF_U32(p + 0x1au), (int32_t)EF_U32(p + 0x1eu));
	v = (int32_t)EF_U32(p + 2u) + (out[0] >> 8);
	f = (float)v;
	memcpy(&sum, &f, 4);
	EF_U32(rec + 0x24u) = (uint32_t)sum;
	v = (int32_t)EF_U32(p + 6u) + (out[1] >> 8);
	f = (float)v;
	memcpy(&sum, &f, 4);
	EF_U32(rec + 0x28u) = (uint32_t)sum;
	v = (int32_t)EF_U32(p + 0xau) + (out[2] >> 8);
	f = (float)v;
	memcpy(&sum, &f, 4);
	EF_U32(rec + 0x2cu) = (uint32_t)sum;
	EF_U16(ent + 4u) = (uint16_t)(((int32_t)idx + 1) % 16);
	EF_U16(ent + 8u) = EF_U16(p + 0xeu);
}

/* 0x8fbc8, 91 bytes. Append the 24-byte record at SRC (EAX) to the ring of ten records at 0x20f460 (index word 0x2119f0), announce the high half of its dword +0x14 with 0x9e508 and advance the index, wrapping to 0 at ten. */
void push_ring_record_8fbc8(ef_addr32 src)
{
    int32_t idx = g_event_ring_index;
    ef_addr32 dst = 0x0020f460u + (uint32_t)(idx * 24);
    uint32_t i;
    for (i = 0u; i < 24u; i++)
        EF_U8(dst + i) = EF_U8(src + i);
    run_page_text_9e508((int32_t)EF_U32(dst + 0x14u) >> 16, 0u);
    g_event_ring_index = (int16_t)((uint16_t)g_event_ring_index + 1u);
    if (g_event_ring_index >= 10)
        g_event_ring_index = 0u;
}

/* 0x8fdb8, 56 bytes. Map the record type (low 7 bits of the first byte, 14..17) of the record at eax to 0x4a, 0x3a, 0x2e or 0x22; anything else (or null) gives 0. */
uint32_t record_type_size_8fdb8(uint32_t rec)
{
    if (rec == 0u)
        return 0u;
    switch ((uint32_t)(EF_U8(rec) & 0x7fu)) {
    case 0xeu: return 0x4au;
    case 0xfu: return 0x3au;
    case 0x10u: return 0x2eu;
    case 0x11u: return 0x22u;
    default: return 0u;
    }
}

/* 0x56928, 44 bytes. Copy dwords +1/+5/+9 to a local triple and pass it with
 * the signed high word of dword +0xd to 0x1d5f4. */
void dispatch_event_triple(ef_addr32 record)
{
    uint32_t triple[3];
    triple[0] = EF_U32(record + 1u);
    triple[1] = EF_U32(record + 5u);
    triple[2] = EF_U32(record + 9u);
    guest_dispatch_event_triple(triple, EF_S32(record + 0xdu) >> 16);
}

/* 0x6b444, 104 bytes. */
void notify_unit_6b444(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    uint8_t type;
    if (record == 0 || (uint16_t)unit == (uint16_t)g_watched_unit)
        return;
    type = EF_UNIT(record)->mode;
    if (type != 1 && type != 5 && type != 6)
        return;
    if (lookup_filtered_indexed_object(EF_UNIT(record)->threat) == 0)
        return;
    draw_object_entries_46168((int32_t)unit, 0x2e, (uint16_t)EF_UNIT(record)->threat, 0, 0);
}
