/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The targets of the player and of computer-controlled units. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x65a88, 402 bytes. Advance the current target selection (word 0x1a823e, mirrored to 0x1a8238): starting from the retry budget 0x2119f4 (decremented by 0x1a822a per round), step to the next unit with 0x663a4 (mode 0 when 0x1a8246 is set, or 0x127da8 with 0x12584b == 1; otherwise mode 2 keeping the old value on failure) and reject the candidate object (0x7489c of the index in the high word of 0x1a823c) when it is the player's own record (+0x16 == 0x1f71ca), has byte +0x18d set, its record is inactive or farther than 0x2800 (0x23760 of the position >> 8), has flag 8 at +0x24, or is refused by 0x66bf4. Ends with 0xffff when no candidate is left. */
void select_next_target_65a88(void)
{
    uint16_t budget = (uint16_t)g_indexed_object_count;
    ef_addr32 obj = lookup_filtered_indexed_object((int16_t)g_watched_unit);

    if (obj == 0u) {
        g_target_unit = 0xffffu;
        g_target_unit_mirror = 0xffffu;
        return;
    }
    for (;;) {
        int32_t index;

        if (g_target_changed_by_key != 0u || (g_linked_session != 0u && g_kots_mode == 1u)) {
            g_target_unit = (uint16_t)find_next_unit_663a4((uint32_t)g_target_unit, 0u);
        } else {
            uint16_t old = (uint16_t)g_target_unit;
            uint16_t found = (uint16_t)find_next_unit_663a4((uint32_t)(int32_t)(int16_t)old, 2u);

            g_target_unit = found;
            if ((int16_t)found == -1)
                g_target_unit = old;
        }
        index = g_target_unit;
        if (index == -1) {
            g_target_unit = 0xffffu;
            g_target_unit_mirror = 0xffffu;
            obj = 0u;
        } else {
            obj = lookup_filtered_indexed_object(index);
            if (obj != 0u) {
                int32_t vec[3];
                int32_t metric;

                vec[0] = (int32_t)EF_S32(obj) >> 8;
                vec[1] = (int32_t)EF_S32(obj + 4u) >> 8;
                vec[2] = (int32_t)EF_S32(obj + 8u) >> 8;
                metric = position_delta_metric(ef_guest_address(vec));
                if (EF_U16(obj + 0x16u) == (uint16_t)g_watched_unit)
                    obj = 0u;
                if (obj != 0u && EF_U8(obj + 0x18du) != 0u)
                    obj = 0u;
                if (obj != 0u) {
                    uint8_t active = active_unit_record_contains((int16_t)((int32_t)EF_S32(obj + 0x14u) >> 16));

                    if (!(active != 0u && g_radar_page_enabled != 0u) && metric > 0x2800)
                        obj = 0u;
                }
                if (obj != 0u && (EF_U8(obj + 0x24u) & 8u) != 0u)
                    obj = 0u;
                if (obj != 0u && request_los_66bf4(obj) != 0u)
                    obj = 0u;
            }
        }
        budget = (uint16_t)(budget - EF_U16(0x001a822au));
        if (obj != 0u || (int16_t)budget <= 0)
            break;
    }
    if (obj != 0u && (EF_U8(obj + 0x24u) & 8u) != 0u)
        obj = 0u;
    if (obj == 0u)
        g_target_unit = 0xffffu;
    g_target_unit_mirror = (uint16_t)g_target_unit;
}

#define HI(a) (((int32_t)EF_U32(a)) >> 16)

/* 0x6bee8: update the player's target/lock slot (+0x146) and copy the target's state. */
void update_ai_target_6bee8(void)
{
	ef_addr32 P = g_current_object;
	ef_addr32 obj;
	uint32_t v;
	uint32_t si = 0;
	if (EF_U8(P + 0x16cu) == 1u) {
		const ef_flight_group *flight = EF_FLIGHT_GROUP(EF_S16(P + 0x28u));
		if (!EF_FLIGHT_MEMBER_IS(flight, 0, g_current_unit_index))
			EF_S16(P + 0x146u) = flight->units[0];
	}
	P = g_current_object;
	v = EF_U8(P + 0x16cu);
	if (v == 3u || v == 4u) {
		P = g_current_object;
		v = EF_U8(P + 0x2au);
		if (v == 1u || v == 3u)
			EF_U16(P + 0x146u) = EF_U16(P + 0x43u);
	}
	P = g_current_object;
	v = EF_U8(P + 0x16cu);
	if (v == 0xfu || v == 0x10u || v == 0xeu)
		EF_U16(P + 0x146u) = EF_U16(P + 0x188u);
	P = g_current_object;
	obj = lookup_filtered_indexed_object(HI(P + 0x144u));
	if (obj == 0) {
		P = g_current_object;
		if (EF_U8(P + 0x16cu) != 2u)
			return;
		if (EF_U32(P + 0x1cu) != 0) {
			EF_U16(P + 0x146u) = 0xffu;
			return;
		}
		if (choose_fighter_target_6aeb4(HI(0x001f71c6u)) != 0)
			return;
		transition_indexed_object_state(HI(0x001f71c6u), 1u);
		P = g_current_object;
		EF_U16(P + 0x146u) = 0xffu;
		EF_U32(P + 0x150u) = 0;
		EF_U32(P + 0x154u) = 0;
		return;
	}
	P = g_current_object;
	if (EF_U8(P + 0x16cu) == 2u) {
		uint8_t fl = EF_U8(obj + 0x24u);
		int matched = 0;
		if (!((fl & 4u) || (fl & 8u))) {
			uint32_t pr = (uint8_t)EF_FLIGHT_GROUP(EF_S16((P) + 0x28u))->side;
			uint32_t orr = (uint8_t)EF_FLIGHT_GROUP(EF_S16(obj + 0x28u))->side;
			matched = (guest_fn_2e910_x(orr, pr) != 0);
		}
		if (!matched) {
			P = g_current_object;
			EF_U16(P + 0x146u) = 0xffu;
			EF_U32(P + 0x150u) = 0;
			EF_U32(P + 0x154u) = 0;
			if (choose_fighter_target_6aeb4(HI(0x001f71c6u)) != 0)
				goto copy;
			goto call_clear;
		}
		if (EF_U32(obj + 0x1cu) == 0)
			goto copy;
		P = g_current_object;
		si = EF_U16(P + 0x146u);
		if (choose_fighter_target_6aeb4(HI(0x001f71c6u)) == 0) {
			transition_indexed_object_state(HI(0x001f71c6u), 1u);
			P = g_current_object;
			EF_U16(P + 0x146u) = 0xffu;
			EF_U32(P + 0x150u) = 0;
			obj = 0;
			EF_U32(P + 0x154u) = 0;
		}
		P = g_current_object;
		if ((uint32_t)EF_U16(P + 0x146u) != (uint32_t)(int32_t)(int16_t)si)
			EF_U32(P + 0x150u) = 0;
		else
			goto copy;
		EF_U32(P + 0x154u) = 0;
		goto copy;
	} else {
		uint8_t fl = EF_U8(obj + 0x24u);
		if (!((fl & 4u) || (fl & 8u)))
			goto copy;
		P = g_current_object;
		if (EF_U8(P + 0x16cu) == 5u)
			goto clear;
	}
call_clear:
	transition_indexed_object_state(HI(0x001f71c6u), 1u);
clear:
	P = g_current_object;
	EF_U16(P + 0x146u) = 0xffu;
	EF_U32(P + 0x150u) = 0;
	obj = 0;
	EF_U32(P + 0x154u) = 0;
copy:
	if (obj == 0)
		return;
	EF_U32(0x001f7020u) = EF_U32(obj + 0x49u);
	EF_U32(0x001f7024u) = EF_U32(obj + 0x4du);
	EF_U32(0x001f7028u) = EF_U32(obj + 0x51u);
	EF_U32(0x001f702cu) = EF_U32(obj + 0x55u);
	EF_U32(0x001f7030u) = EF_U32(obj + 0x59u);
	EF_U32(0x001f7034u) = EF_U32(obj + 0x5du);
	EF_U32(0x001f6fe0u) = EF_U32(obj + 0x91u);
	EF_U32(0x001f6fe4u) = EF_U32(obj + 0x95u);
}

/* 0x73964: unit `a` is spotted by unit `b`; update the contact record or start the radio call. */
void report_contact_73964(int16_t a, int16_t b)
{
	ef_addr32 obj, q;
	uint16_t cx = (uint16_t)a;
	int32_t di = (int16_t)b;
	obj = lookup_filtered_indexed_object((int16_t)a);
	if (obj == 0)
		return;
	q = lookup_scene_node((int16_t)b);
	if (q == 0)
		return;
	if (cx == (uint16_t)g_watched_unit) {
		uint32_t k = EF_U8(q + 0x3au);
		ef_flight_group *rec;
		uint32_t t;
		add_to_rwr_65030(2u, di, EF_U8(0x00123810u + k * 164u) == 0 ? 3u : 4u);
		rec = EF_FLIGHT_GROUP(EF_S16(obj + 0x28u));
		t = rec->mission;
		if (t == EF_FLIGHT_MISSION_WILD_WEASEL) {
			uint16_t dx = (uint16_t)rec->units[0];
			if (dx == cx) {
				rec->target = EF_U16(q + 0x38u);
				EF_FLIGHT_GROUP(EF_S16(obj + 0x28u))->target_kind = EF_TARGET_SITE;
				return;
			}
			dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, (int16_t)dx, 0x30u, (uint32_t)di, 0u, 0u);
			return;
		} else {
			int32_t u = (int16_t)find_linked_unit_2bb64(EF_S16(obj + 0x28u));
			int16_t si;
			int32_t d, r;
			if (u == 0xff)
				return;
			si = EF_FLIGHT_GROUP(u)->units[0];
			d = 10000 / (int32_t)g_simulation_tick_step;
			r = (int32_t)(uint16_t)half_word_9c960() % (d + 1);
			if (r != 0)
				return;
			dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, si, 0x30u, (uint32_t)di, 0u, 0u);
			return;
		}
	} else {
		uint32_t ty = EF_U8(obj + 0x16cu);
		if (ty == 1u || ty == 3u || ty == 2u || ty == 4u || ty == 6u) {
			ef_flight_group *rec = EF_FLIGHT_GROUP(EF_S16(obj + 0x28u));
			if (rec->mission == EF_FLIGHT_MISSION_WILD_WEASEL) {
				uint16_t dx = (uint16_t)rec->units[0];
				if (dx != cx) {
					dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, (int16_t)dx, 0x30u, (uint32_t)di, 0u, 0u);
					return;
				}
				if (rec->mode == EF_MODE_ATTACK_SITE) {
					int32_t e = rec->target;
					if (e != 0xff && rec->target_kind == EF_TARGET_SITE)
						return;
				}
				EF_FLIGHT_GROUP(EF_S16(obj + 0x28u))->target = EF_U16(q + 0x38u);
				EF_FLIGHT_GROUP(EF_S16(obj + 0x28u))->target_kind = EF_TARGET_SITE;
				set_grid_link_state((int16_t)(EF_S16(obj + 0x28u)), EF_MODE_ATTACK_SITE);
				return;
			}
		}
		{
			int32_t idx = EF_S16(obj + 0x28u);
			int32_t u;
			int16_t bx;
			int32_t d, r;
			if (EF_FLIGHT_GROUP(idx)->mission == EF_FLIGHT_MISSION_WILD_WEASEL)
				return;
			u = (int16_t)find_linked_unit_2bb64(idx);
			if (u == 0xff)
				return;
			bx = EF_FLIGHT_GROUP(u)->units[0];
			d = 10000 / (int32_t)g_simulation_tick_step;
			r = (int32_t)(uint16_t)half_word_9c960() % (d + 1);
			if (r != 0) {
				if ((uint8_t)object_uses_secondary_grid(bx) != 0)
					return;
			}
			dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, bx, 0x30u, (uint32_t)di, 0u, 0u);
		}
	}
}
#undef HI

/* Original 0x74584 (404 bytes). Release object ID: drop the back-link of the
 * object it was attached to, on first call mark it (bit 0x10 of +0x24) and
 * publish its position / state, then run the one-off teardown (state word
 * +0x22 counts down from 0x113 / 0x2d) and finally set bit 4. */
void release_object_74584(int16_t id)
{
    ef_addr32 obj, other;
    uint8_t flags;

    obj = lookup_filtered_indexed_object(id);
    if (obj == 0u)
        return;
    if (EF_U16(obj + 0x146u) != 0xffu) {
        other = lookup_filtered_indexed_object((int16_t)((int32_t)EF_U32(obj + 0x144u) >> 16));
        if (other != 0u && (uint32_t)EF_U16(other + 0x158u) == (uint32_t)(int32_t)id) {
            EF_U32(other + 0x15au) = 0;
            EF_U32(other + 0x15eu) = 0;
            EF_U16(other + 0x158u) = 0xffu;
        }
    }
    flags = EF_U8(obj + 0x24u);
    if ((flags & 0x10u) == 0u) {
        EF_U8(obj + 0x24u) = (uint8_t)(flags | 0x10u);
        pack_runtime_position(-1, (int32_t)EF_U32(obj) >> 8, (int32_t)EF_U32(obj + 8u) >> 8, 0u);
        record_combat_result_10750((int32_t)id, 1, 0x64);
        if (g_network_game != 0u)
            send_packet_2b(id, 1, 0x64);
    }
    if ((EF_U8(obj + 0x24u) & 2u) != 0u) {
        EF_U16(obj + 0x22u) = 0;
        EF_U8(obj + 0x24u) = (uint8_t)(EF_U8(obj + 0x24u) & 0xfdu);
    }
    if (EF_U16(obj + 0x22u) == 0u && (EF_U8(obj + 0x24u) & 4u) == 0u) {
        if (g_network_game != 0u) {
            if ((uint32_t)g_local_player == (uint32_t)EF_U16(obj + 0x18u) ||
                ((int32_t)EF_U32(obj + 0x16u) >> 16) == 0xff)
                send_word_packet_2e((uint16_t)id);
        }
        EF_U16(obj + 0x22u) = 0x113u;
        if (object_uses_secondary_grid(id) != 0u && g_linked_session == 0u)
            EF_U16(obj + 0x18u) = 0xffu;
        report_tactical_object_action(obj);
        if ((uint16_t)g_watched_unit == (uint16_t)id) {
            if (g_linked_session == 0u)
                g_player_lost = 1u;
            EF_U16(obj + 0x22u) = 0x2du;
            g_time_accelerated = 0;
            transform_by_attitude_74228(obj);
            record_scene_event(EF_U32(obj + 0x12u) == 0u ? 0x45 : 0x42);
        }
    }
    EF_U8(obj + 0x24u) = (uint8_t)(EF_U8(obj + 0x24u) | 4u);
}

/* 0x65960, 202 bytes. Reset the target-tracking state. */
void reset_target_state_65960(void)
{
    int32_t owner;

    g_tactical_selected_object = 0;
    g_tactical_cursor_lock = 0;
    g_tactical_panel_mode = 0;
    g_last_panel_mode = 0;
    owner = g_watched_group;
    EF_U16(0x001a823au) = 0xffffu;
    g_target_unit_mirror = 0xffffu;
    g_target_unit = 0xffffu;
    g_radar_zoom_target = 0xffffu;
    g_nearest_tanker_unit = 0xffffu;
    EF_U16(0x001a8234u) = 0xffffu;
    EF_U16(0x001a8230u) = 0xffffu;
    EF_U16(0x001a822cu) = 0xffffu;
    if (owner != 0xff)
        g_view_target_unit = (uint16_t)EF_FLIGHT_GROUP(owner)->units[0];
    else
        g_view_target_unit = 1;
    EF_U8(0x001282c4u) = 0;
    g_tactical_tracked = 0;
    g_ground_target_candidate = 0;
    g_tactical_target = 0;
    g_seeker_lock = 0;
    g_seeker_candidate = 0;
    g_seeker_target = 0;
    g_shown_target_unit = 0xff;
}

/* 0x65a50, 56 bytes. Dispatch on the mode byte at 0x1282c5 (0..8) to the matching refresh routine, then flag the display dirty. */
void refresh_for_mode_65a50(void)
{
    switch (g_tactical_panel_mode) {
    case 0: case 1: case 6: guest_fn_65a88_x(); break;
    case 2: zoom_to_next_radar_contact(); break;
    case 7: guest_fn_65d24_x(); break;
    case 8: guest_fn_65c1c_x(); break;
    default: break;
    }
    g_target_changed_by_key = 1u;
}
