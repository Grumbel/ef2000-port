/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Repeated draw calls. */

/* 0x461e8, 106 bytes. Call 0x46254 for each of the seven 16-bit entries (+0x4e) of a 0xca-byte record. */
void draw_record_entries_461e8(uint32_t x, uint32_t index, uint32_t y, uint32_t c, uint32_t s0, uint32_t s1)
{
    uint32_t i;
    ef_flight_group *rec = EF_FLIGHT_GROUP((int16_t)index);
    for (i = 0; i < 7u; i++) {
        dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)x,
                       (int32_t)rec->units[i],
                       (uint32_t)(int32_t)(int16_t)y, c, s0, s1);
    }
}

/* 0x46168, 128 bytes. For the object found by 0x7489c, call 0x46254 for each of its page record's seven 16-bit entries (+0x50) that differ from the key. */
void draw_object_entries_46168(uint32_t key, uint32_t b, uint32_t c, uint32_t d, uint32_t s0)
{
    ef_addr32 obj = lookup_filtered_indexed_object((int32_t)(int16_t)key);
    uint32_t i;
    if (obj == 0u)
        return;
    for (i = 0; i < 7u; i++) {
        ef_flight_group *rec = EF_FLIGHT_GROUP(EF_UNIT(obj)->flight);
        if (!EF_FLIGHT_MEMBER_IS(rec, i, (int16_t)key)) {
            dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)key,
                           (int32_t)rec->units[i],
                           (uint32_t)(int32_t)(int16_t)b, c, d, s0);
        }
    }
}

/* 0x2c600, 218 bytes. Send event 0x3e with ARG from the leader of a flight
 * to the leaders of the other flights of its mission group. When there is
 * none and the player leads the flight, send it with 0x47764. */
void report_to_mission_group(uint32_t page, uint32_t arg)
{
    int16_t p = (int16_t)page;
    int16_t a = (int16_t)arg;
    uint8_t found = 0u;
    ef_flight_group *rec = EF_FLIGHT_GROUP(p);
    int16_t i;
    for (i = 0; i < 8; i++) {
        uint32_t list = g_mission_groups + (uint32_t)(rec->mission_group * 0x11);
        uint16_t other = EF_U16(list + (uint32_t)i * 2u + 1u);
        if ((int16_t)other != 0xff && other != (uint16_t)p) {
            dispatch_unit_event_46254((uint32_t)(int32_t)rec->units[0], (int32_t)EF_FLIGHT_GROUP((int16_t)other)->units[0],
                           0x3eu, (uint32_t)(int32_t)a, 0u, 0u);
            found = 1u;
        }
    }
    if (!found && (uint16_t)rec->side != 0u && EF_FLIGHT_MEMBER_IS(rec, 0, g_watched_unit)) {
        guest_fn_47764_x((int32_t)rec->units[0], 0x3eu, (int32_t)a, 0u, 0u);
    }
}

/* Transfer a link from object a's unit to object b's when the three units belong to different pages with matching sides, then redraw. link_off is the word +0x156/+0x144 naming the third unit's index (high word at +2), copy_off the word copied into b at +0x146. */
static void transfer_link_common(uint32_t a, uint32_t b, uint32_t link_off, uint32_t copy_off, uint32_t colour)
{
    int16_t sa = (int16_t)a, sb = (int16_t)b;
    ef_addr32 u1 = lookup_filtered_indexed_object((int32_t)sa);
    ef_addr32 u2 = lookup_filtered_indexed_object((int32_t)sb);
    ef_addr32 u3 = lookup_filtered_indexed_object((int32_t)EF_S16(u1 + link_off + 2u));
    ef_flight_group *p2;
    ef_flight_group *p1;
    ef_flight_group *p3;
    if (u2 == 0u || u3 == 0u || u1 == u2 || u1 == u3 || u2 == u3)
        return;
    p3 = EF_FLIGHT_GROUP(EF_UNIT(u3)->flight);
    p1 = EF_FLIGHT_GROUP(EF_UNIT(u1)->flight);
    p2 = EF_FLIGHT_GROUP(EF_UNIT(u2)->flight);
    if ((uint16_t)p3->side == (uint16_t)p1->side)
        return;
    if ((uint16_t)p2->side != (uint16_t)p1->side)
        return;
    if (EF_UNIT(u3)->flags & EF_UNIT_DYING)
        return;
    if (EF_UNIT(u3)->flags & EF_UNIT_FREE)
        return;
    EF_UNIT(u2)->target = EF_U16(u1 + copy_off);
    set_indexed_object_mode(sb, 0u);
    dispatch_unit_event_46254((uint32_t)(int32_t)sb, (int32_t)sa, colour, 0u, 0u, 0u);
}

/* 0x485a8, 245 bytes. Transfer the unit's link word (+0x158) from a to b. */
void transfer_link_485a8(uint32_t a, uint32_t b)
{
    transfer_link_common(a, b, 0x156u, 0x158u, 0x37u);
}

/* 0x486a0, 245 bytes. Transfer the unit's word at +0x146 from a to b. */
void transfer_link_486a0(uint32_t a, uint32_t b)
{
    transfer_link_common(a, b, 0x144u, 0x146u, 0x34u);
}
