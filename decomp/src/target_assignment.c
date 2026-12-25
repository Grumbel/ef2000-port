/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Pairing units with the targets of their flight. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x33b4, 689 bytes. For the group record GROUP (0xca bytes each at the table pointed to by 0x19bb58) pick a target object and publish it in 0x197061 (object), 0x19705f (id word) and 0x197083 (slot): first the first member whose object lacks flags 0x08/0x04 (the last looked-up object is kept even when the scan runs out); then, when the record has a reference block at +0xb5, the member object nearest to the reference point; finally, for type 2 records, the member whose own target (object +0x144) is nearest to it. Distance is the max of the three absolute axis deltas. */
void find_nearest_object_33b4(int16_t group)
{
    int32_t best1 = -1;
    int32_t best2 = -1;
    ef_addr32 obj = 0u;
    ef_flight_group *rec;
    ef_addr32 ref;
    int32_t j = 0;
    int32_t k;
    uint32_t d;

    while ((int16_t)j < (int16_t)EF_FLIGHT_GROUP(group)->count) {
        rec = EF_FLIGHT_GROUP(group);
        obj = lookup_filtered_indexed_object(rec->units[(int16_t)j]);
        if (obj != 0u && (EF_UNIT(obj)->flags & EF_UNIT_FREE) == 0u && (EF_UNIT(obj)->flags & EF_UNIT_DYING) == 0u)
            break;
        j++;
    }
    if (obj == 0u)
        return;
    rec = EF_FLIGHT_GROUP(group);
    g_aid_player = obj;
    g_aid_player_index = (uint16_t)rec->units[(int16_t)j];
    ref = rec->target_points;
    g_aid_reference_index = (uint16_t)j;
    if (ref != 0u) {
        int32_t refA = (int32_t)(((uint32_t)(EF_S32(ref) >> 16) << 19) +
                                 (((uint32_t)(EF_S32(ref + 0x18u) >> 16) << 8) + 0x40000u));
        int32_t refB = (int32_t)((uint32_t)(-(EF_S16(ref + 0x1cu))) << 8);
        int32_t refC = (int32_t)(((uint32_t)(int32_t)(int16_t)EF_U16(ref) << 19) +
                                 (((uint32_t)(EF_S32(ref + 0x16u) >> 16) << 8) + 0x40000u));

        k = 0;
        while ((int16_t)k < (int16_t)EF_FLIGHT_GROUP(group)->count) {
            rec = EF_FLIGHT_GROUP(group);
            obj = lookup_filtered_indexed_object(rec->units[(int16_t)k]);
            if (obj != 0u && (EF_UNIT(obj)->flags & EF_UNIT_FREE) == 0u && (EF_UNIT(obj)->flags & EF_UNIT_DYING) == 0u) {
                uint32_t dz = abs_a28f2((int32_t)((uint32_t)EF_UNIT(obj)->z - (uint32_t)refC));
                uint32_t dy = abs_a28f2((int32_t)((uint32_t)EF_UNIT(obj)->y - (uint32_t)refB));
                uint32_t dx = abs_a28f2((int32_t)((uint32_t)EF_UNIT(obj)->x - (uint32_t)refA));

                d = (uint32_t)max3_signed((int32_t)dx, (int32_t)dy, (int32_t)dz);
                if (d < (uint32_t)best1) {
                    best1 = (int32_t)d;
                    rec = EF_FLIGHT_GROUP(group);
                    g_aid_player = obj;
                    g_aid_player_index = (uint16_t)rec->units[(int16_t)k];
                    g_aid_reference_index = (uint16_t)k;
                }
            }
            k++;
        }
    }
    if (EF_FLIGHT_GROUP(group)->mode != EF_MODE_DOGFIGHT)
        return;
    k = 0;
    while ((int16_t)k < (int16_t)EF_FLIGHT_GROUP(group)->count) {
        uint16_t id = (uint16_t)EF_FLIGHT_GROUP(group)->units[(int16_t)k];

        if (id != (uint16_t)g_watched_unit) {
            obj = lookup_filtered_indexed_object((int16_t)id);
            if (obj != 0u && (EF_UNIT(obj)->flags & EF_UNIT_FREE) == 0u && (EF_UNIT(obj)->flags & EF_UNIT_DYING) == 0u &&
                EF_U16(obj + 0x146u) != 0xffu) {
                ef_addr32 target = lookup_filtered_indexed_object(EF_UNIT(obj)->target);

                if (target != 0u) {
                    uint32_t dz = abs_a28f2((int32_t)((uint32_t)EF_UNIT(obj)->z - (uint32_t)EF_UNIT(target)->z));
                    uint32_t dy = abs_a28f2((int32_t)((uint32_t)EF_UNIT(obj)->y - (uint32_t)EF_UNIT(target)->y));
                    uint32_t dx = abs_a28f2((int32_t)((uint32_t)EF_UNIT(obj)->x - (uint32_t)EF_UNIT(target)->x));

                    d = (uint32_t)max3_signed((int32_t)dx, (int32_t)dy, (int32_t)dz);
                    if (d < (uint32_t)best2) {
                        best2 = (int32_t)d;
                        g_aid_player = obj;
                        g_aid_player_index = id;
                        g_aid_reference_index = (uint16_t)k;
                    }
                }
            }
        }
        k++;
    }
}

/* Original 0x759c: per-frame update of the tracked target object pair (low-level AI hit bookkeeping). */
void update_tracked_pair_759c(int32_t id)
{
	uint32_t p, base;
	ef_flight_group *flight, *other;
	uint32_t slot;
	int32_t v;
	uint8_t q;

	if (g_tracked_pair_count == 0u)
		return;
	if ((uint16_t)g_flight_count == 0u)
		return;
	if (EF_U8(0x00121e54u) != 0u) {
		v = g_flight_count;
		EF_U8(0x00121e54u) = 0;
		if (v > 0x12c)
			g_contact_reply_odds = 1;
		else
			g_contact_reply_odds = (uint8_t)(600 / (v * (int32_t)g_tracked_pair_count));
		if (g_contact_reply_odds == 0u)
			g_contact_reply_odds = 1;
		q = (uint8_t)((uint32_t)g_contact_reply_odds / 10u);
		EF_U8(0x00197268u) = q;
		if (q == 0u)
			EF_U8(0x00197268u) = 1;
	}
	p = lookup_filtered_indexed_object((int16_t)id);
	if (p == 0u)
		return;
	slot = EF_UNIT(p)->tanker_row;
	if (slot == 0xffu)
		return;
	EF_U16(0x00197266u) = (uint16_t)id;
	base = g_tracked_pairs;
	EF_U16(base + slot * 5u + 3u) = (uint16_t)(EF_U16(base + slot * 5u + 3u) + 1u);
	{
		uint32_t e = base + (uint32_t)EF_UNIT(p)->tanker_row * 5u;
		if (!(g_flight_count > (int16_t)EF_U16(e + 3u)))
			EF_U16(e + 3u) = 0;
	}
	v = EF_UNIT(p)->flight;
	flight = EF_FLIGHT_GROUP(v);
	g_contact_player_flight = EF_U16(g_tracked_pairs + (uint32_t)EF_UNIT(p)->tanker_row * 5u + 3u);
	v = g_contact_player_flight;
	if (v == 0xff)
		return;
	other = EF_FLIGHT_GROUP(v);
	if (other->mode == 0u)
		return;
	v = g_active_group;
	if (v != 0xff) {
		if (flight->side == EF_FLIGHT_GROUP(v)->side) {
			EF_U32(0x00121e5cu) = 0u;
			EF_U32(0x00121e60u) = 0x3ff00000u;
		} else {
			EF_U32(0x00121e5cu) = 0u;
			EF_U32(0x00121e60u) = 0u;
		}
	}
	if (record_value_not_above_limit(ef_guest_address(other)) == 0u) {
		other->detected = 0;
		return;
	}
	guest_fn_73ec_x(ef_guest_address(flight), ef_guest_address(other));
}

/* Original 0x84b8: refresh an object's best sub-entry. ESI is an extra
 * register input that is forwarded as ECX to the 0x46254 notification on the
 * "no free slot" paths. */
void assign_object_sub_entry_84b8(int16_t obj, uint32_t esi_in)
{
	uint8_t best, slot;
	uint32_t rec, ent;
	int i;

	best = find_min_metric_index_8184(ef_guest_address(EF_FLIGHT_GROUP(obj)->position));
	EF_FLIGHT_GROUP(obj)->base = best;
	if (EF_U8(0x001285a1u + (uint32_t)EF_FLIGHT_GROUP(obj)->aircraft * 0xe5u) != 0u) {
		for (i = 0; i < 6; i++)
			dispatch_unit_event_46254(0x899u, (int32_t)EF_FLIGHT_GROUP(obj)->units[i],
			               0x55u, 0u, 0u, 0u);
		return;
	}
	slot = find_free_slot_825c(best);
	if (slot == 0xfe) {
		dispatch_unit_event_46254(0x899u, (int32_t)EF_FLIGHT_GROUP(obj)->units[0], 0x57u, esi_in, 0xfeu, 0u);
		return;
	}
	if (slot == 0xff) {
		dispatch_unit_event_46254(0x899u, (int32_t)EF_FLIGHT_GROUP(obj)->units[0], 0x56u, esi_in, 0xffu, 0u);
		return;
	}
	rec = g_route_roster + (uint32_t)best * 34u;
	ent = EF_U32(rec + 0x16u) + (uint32_t)slot * 56u;
	if (EF_S16(ent + 0x20u) != 0xff && EF_U16(ent + 0x20u) != (uint16_t)obj)
		return;
	flag_sub_entry_side_8394(best, slot);
	rec = g_route_roster + (uint32_t)best * 34u;
	EF_U8(EF_U32(rec + 0x16u) + (uint32_t)slot * 56u + 0x25u) = 1;
	EF_U16(EF_U32(rec + 0x16u) + (uint32_t)slot * 56u + 0x20u) = (uint16_t)obj;
	EF_U8(EF_U32(rec + 0x16u) + (uint32_t)slot * 56u + 0x26u) = 1;
	{
		int32_t h = sub_entry_heading_8424(best, slot);
		dispatch_unit_event_46254(0x899u, (int32_t)EF_FLIGHT_GROUP(obj)->units[0],
		               0x54u, (uint32_t)(int32_t)(int16_t)h, (uint32_t)slot, 0u);
	}
}

/* Original 0x8ecdc (604 bytes): for every active record (0x19bb58 table,
 * 0xca bytes each) walk its six linked object slots, test whether the
 * neighbour at (X=edx, Z=ecx) is within range and visible, notify 0x8e940
 * and count the hits.  The single stack argument is unused. */
uint8_t scan_neighbours_8ecdc(uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t unused)
{
	uint16_t cnt = 0;
	int16_t o, j;
	uint32_t obj, cur, ah;
	ef_flight_group *rec;
	int32_t id;

#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	(void)unused;
	if (g_flight_count <= 0)
		return (uint8_t)cnt;
	o = 0;
	do {
		if ((int32_t)o != 0xff) {
			rec = EF_FLIGHT_GROUP(o);
			if (rec->active == 1u) {
				for (j = 0; j < 6; j++) {
					rec = EF_FLIGHT_GROUP(o);
					id = HI(ef_guest_address(&rec->units[j - 1]));
					obj = lookup_filtered_indexed_object(id);
					cur = g_current_scene_node;
					if (obj == 0u)
						continue;
					if ((int32_t)abs_cf94a((uint32_t)EF_UNIT(obj)->x - p1) > 0x80000)
						continue;
					if ((int32_t)abs_cf94a((uint32_t)EF_UNIT(obj)->z - p3) > 0x80000)
						continue;
					ah = EF_UNIT(obj)->flags;
					if (ah & 4u)
						continue;
					if (ah & 8u)
						continue;
					if (obj == cur)
						continue;
					if ((uint16_t)g_tactical_full_picture != 0u && EF_U8(0x001a364au) != 0u &&
					    (uint16_t)o == (uint16_t)g_active_group)
						continue;
					if (segment_hits_object_d0470(HI(obj + 0x1eu) , EF_UNIT(obj)->x >> 8,
					                   EF_UNIT(obj)->y >> 8,
					                   EF_UNIT(obj)->z >> 8) == 0u)
						continue;
					cnt++;
					if (cur != 0u)
						g_hit_shooter = EF_U16(cur + 0x16u);
					rec = EF_FLIGHT_GROUP(o);
					hit_unit_with_round_8e940((int16_t)HI(ef_guest_address(&rec->units[j - 1])),
					                          p0, (int32_t)p1, (int32_t)p2, (int32_t)p3);
					if (!(EF_UNIT(obj)->flags & EF_UNIT_DYING))
						continue;
					if (cur == 0u)
						continue;
					if (cur != lookup_filtered_indexed_object(HI(cur + 0x14u)))
						continue;
					if ((uint16_t)g_watched_unit != EF_U16(cur + 0x16u))
						continue;
					if (g_local_player >= 8u)
						continue;
					if ((uint16_t)g_local_player == EF_UNIT(obj)->owner)
						continue;
					if (HI(obj + 0x16u) == 0xff)
						continue;
					if (g_kots_mode != 1u) {
						ef_flight_group *b = EF_FLIGHT_GROUP(HI(obj + 0x26u));
						ef_flight_group *d = EF_FLIGHT_GROUP(HI(cur + 0x26u));
						if ((uint16_t)b->side == (uint16_t)d->side)
							continue;
					}
					EF_U16(0x001a6388u + (uint32_t)g_local_player * 2u) =
						(uint16_t)(EF_U16(0x001a6388u + (uint32_t)g_local_player * 2u) + 1u);
				}
			}
		}
		o++;
	} while (o < g_flight_count);
#undef HI
	return (uint8_t)cnt;
}

/* 0x8ef38, 270 bytes. Clear nine named object references for the object's id. */
void clear_named_references_8ef38(ef_addr32 object)
{
    static const uint32_t names[9] = {
        0x0018a974u, 0x0018a980u, 0x0018a98cu, 0x0018a994u, 0x0018a99cu,
        0x0018a9a8u, 0x0018a9b4u, 0x0018a9c0u, 0x0018a9ccu
    };
    uint32_t i;

    for (i = 0; i < 9; i++) {
        int16_t v = (int16_t)load_shape_de864(names[i]);

        set_page_word_e7c50((int16_t)(EF_S32(object + 0x1eu) >> 16), (uint16_t)v, (int16_t)(0x15u + i));
    }
}

/* 0x8f3f4, 218 bytes. Make the other object the tracked one if it is at least as close as the current one. */
void track_closer_object_8f3f4(ef_addr32 object, ef_addr32 other)
{
    uint32_t dx;
    uint32_t dz;
    uint32_t new_distance;
    uint32_t old_distance;
    ef_addr32 current;

    if ((indexed_object_is_canonical(object) & 0xffu) == 0)
        return;
    if (other == EF_U32(object + 0x1cu))
        return;
    dx = abs_cf94a((EF_S32(other) >> 16) - (EF_S32(object) >> 16));
    dz = abs_cf94a((EF_S32(other + 8u) >> 16) - (EF_S32(object + 8u) >> 16));
    if ((int32_t)dx > (int32_t)dz)
        new_distance = abs_cf94a((EF_S32(other) >> 16) - (EF_S32(object) >> 16));
    else
        new_distance = abs_cf94a((EF_S32(other + 8u) >> 16) - (EF_S32(object + 8u) >> 16));
    current = EF_U32(object + 0x1cu);
    if (current != 0) {
        dx = abs_cf94a((EF_S32(current) >> 16) - (EF_S32(object) >> 16));
        dz = abs_cf94a((EF_S32(EF_U32(object + 0x1cu) + 8u) >> 16) - (EF_S32(object + 8u) >> 16));
        if ((int32_t)dx > (int32_t)dz)
            old_distance = abs_cf94a((EF_S32(EF_U32(object + 0x1cu)) >> 16) - (EF_S32(object) >> 16));
        else
            old_distance = abs_cf94a((EF_S32(EF_U32(object + 0x1cu) + 8u) >> 16) - (EF_S32(object + 8u) >> 16));
        if ((int32_t)old_distance < (int32_t)new_distance)
            return;
    }
    EF_U32(object + 0x1cu) = other;
}
