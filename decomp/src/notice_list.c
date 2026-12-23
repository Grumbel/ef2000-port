/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Notices waiting for the player. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x654b8, 181 bytes. Per-frame update of the notice list headed by dword 0x1a7c54 (link at +0x16): clear the notice count word 0x1a81b2, then for every record by its kind byte +0xc: kinds 1 and 2 insert it into the nearest list (0x65570) unless byte +0x10 is 1, kind 3 runs the range check 0x657c4, kind 4 inserts it and runs 0x65748; every record then ages its word +0x1a by word 0x127d92, clears byte +0xd and is released (0x65360, kind and the id word +0xe) once the age reaches 250. Afterwards advance both countdowns (0x658cc, 0x6583c) and apply the pending notices (0x6563c). */
void update_rwr_contacts(void)
{
    ef_addr32 node;
    ef_addr32 next;
    uint8_t kind;
    g_notice_count = 0u;
    for (node = g_notice_list; node != 0u; node = next) {
        kind = EF_U8(node + 0xcu);
        next = EF_U32(node + 0x16u);
        switch ((uint8_t)(kind - 1u)) {
        case 0: case 1:
            if (EF_U8(node + 0x10u) != 1u)
                insert_nearest_65570(node);
            break;
        case 2:
            flag_infrared_missile_range(node);
            break;
        case 3:
            insert_nearest_65570(node);
            flag_radar_missile_range(node);
            break;
        default:
            break;
        }
        EF_U16(node + 0x1au) = (uint16_t)(EF_U16(node + 0x1au) + g_simulation_tick_step);
        EF_U8(node + 0xdu) = 0u;
        if ((int16_t)EF_U16(node + 0x1au) >= 0xfa)
            release_entry_65360(EF_U8(node + 0xcu), EF_U16(node + 0xeu));
    }
    advance_countdown_x_658cc();
    advance_countdown_y_6583c();
    apply_pending_notices_6563c();
}

/* 0x65570, 204 bytes. Insert the record REC (fixed point position at +0 and +8, ids at +0xc and +0xe) into the list of the six nearest records at 0x1a6d30 (8-byte entries: word at +0xe, byte at +0xc as word, squared distance to the view origin 0x1a5bec/0x1a5be8 as dword), kept sorted by distance; the count word 0x1a81b2 is capped at 6. Only active while the byte 0x1a81e5 is set. */
void insert_nearest_65570(ef_addr32 rec)
{
    int16_t count = g_notice_count;
    if (g_ecm_enabled != 0u) {
        int32_t d1 = (g_player_y - ((int32_t)EF_U32(rec + 8u) >> 8)) >> 8;
        int32_t d0 = (g_player_x - ((int32_t)EF_U32(rec) >> 8)) >> 8;
        int32_t dist = d0 * d0 + d1 * d1;
        int16_t i = 0;
        int16_t k;
        if (count > 0) {
            do {
                if (dist <= (int32_t)EF_U32(0x001a6d34u + (uint32_t)(int32_t)i * 8u))
                    break;
                i++;
            } while (i < count);
        }
        if (i < count && i < 5) {
            k = 5;
            do {
                EF_U32(0x001a6d30u + (uint32_t)(int32_t)k * 8u) = EF_U32(0x001a6d28u + (uint32_t)(int32_t)k * 8u);
                EF_U32(0x001a6d34u + (uint32_t)(int32_t)k * 8u) = EF_U32(0x001a6d2cu + (uint32_t)(int32_t)k * 8u);
                k--;
            } while (k > i);
        }
        if ((int32_t)i < 6) {
            EF_U16(0x001a6d30u + (uint32_t)(int32_t)i * 8u) = EF_U16(rec + 0xeu);
            EF_U16(0x001a6d32u + (uint32_t)(int32_t)i * 8u) = EF_U8(rec + 0xcu);
            count++;
            EF_U32(0x001a6d34u + (uint32_t)(int32_t)i * 8u) = (uint32_t)dist;
        }
        if ((int32_t)count > 6)
            count = 6;
    }
    g_notice_count = (int16_t)count;
}

/* 0x6563c, 267 bytes. Apply the pending 8-byte notices at 0x1a6d2e (count word 0x1a81b2, only while byte 0x1a81e5 is set): look up each node (0x653d8; kind = word +4, id = word +2), mark it with byte +0xd = 1, and by kind set byte +0x13f of the unit (kind 1, 0x7489c), byte +0x3d of the object (kind 2, 0x8ffe8) or run 0x87f9c with the top nibble of the first word and the low 12 bits of the id (kind 4); afterwards advance the clock word 0x1a81be by word 0x127d92, wrapping by 0x19 when it exceeds 0x19. */
void apply_pending_notices_6563c(void)
{
    int16_t i;
    if (g_ecm_enabled == 0u || (uint16_t)g_notice_count == 0u)
        return;
    for (i = 0; i < g_notice_count; i++) {
        ef_addr32 b = 0x001a6d2eu + (uint32_t)((int32_t)i * 8);
        int32_t id = (int16_t)EF_U16(b + 2u);
        uint16_t kind = EF_U16(b + 4u);
        ef_addr32 node = find_node_653d8(kind, (uint32_t)id);
        ef_addr32 o;
        if (node == 0u)
            continue;
        EF_U8(node + 0xdu) = 1u;
        switch (kind) {
        case 1:
            o = lookup_filtered_indexed_object(id);
            if (o != 0u)
                EF_U8(o + 0x13fu) = 1u;
            break;
        case 2:
            o = lookup_scene_node(id);
            if (o != 0u)
                EF_U8(o + 0x3du) = 1u;
            break;
        case 4:
            (void)find_ui_linked_tag((uint32_t)(((int32_t)EF_U32(b) >> 28) & 0xff), (uint32_t)(int32_t)(int16_t)(EF_U16(b + 2u) & 0x0fffu));
            break;
        default:
            break;
        }
    }
    g_radar_altitude_filter = (uint16_t)((uint16_t)g_radar_altitude_filter + g_simulation_tick_step);
    if (g_radar_altitude_filter > 0x19)
        g_radar_altitude_filter = (uint16_t)((uint16_t)g_radar_altitude_filter - 0x19u);
}

/* 0x653d8, 53 bytes. Find the node with this kind and id in the list at 0x1a7c54. */
ef_addr32 find_node_653d8(uint32_t kind, uint32_t id)
{
    ef_addr32 node;

    for (node = g_notice_list; node != 0; node = EF_U32(node + 0x16u)) {
        if ((uint16_t)EF_U8(node + 0xcu) == (uint16_t)kind && EF_U16(node + 0xeu) == (uint16_t)id)
            return node;
    }
    return 0;
}

/* 0x65410, 135 bytes. Move a node from the free list to the head of the active list and fill it. */
void activate_node_65410(uint32_t a, uint32_t b, uint32_t c, uint8_t kind,
                         uint16_t stack_word, uint8_t stack_b, uint8_t stack_c)
{
    ef_addr32 node = g_notice_free_list;
    ef_addr32 next_free = node;

    if (node != 0) {
        ef_addr32 head;

        next_free = EF_U32(node + 0x16u);
        if (next_free != 0)
            EF_U32(next_free + 0x12u) = 0;
        head = g_notice_list;
        EF_U32(node + 0x12u) = 0;
        if (head != 0)
            EF_U32(head + 0x12u) = node;
        EF_U16(node + 0x1au) = 0;
        EF_U8(node + 0xdu) = 0;
        EF_U32(node) = a;
        EF_U32(node + 4u) = b;
        EF_U32(node + 8u) = c;
        EF_U8(node + 0xcu) = kind;
        EF_U16(node + 0xeu) = stack_word;
        EF_U8(node + 0x10u) = stack_b;
        EF_U8(node + 0x11u) = stack_c;
        head = g_notice_list;
        g_notice_list = node;
        g_rwr_contact_count = (uint16_t)(g_rwr_contact_count + 1u);
        EF_U32(node + 0x16u) = head;
    }
    g_notice_free_list = next_free;
}

/* 0x6583c, 143 bytes. Advance the vertical countdown; step to the next frame when it expires. */
void advance_countdown_y_6583c(void)
{
    uint16_t value = EF_U16(0x001a81a8u);
    uint8_t frame = EF_U8(0x001a81dcu);

    if (EF_U8(0x001a81deu) == 0) {
        frame = 0;
        value = 0;
    } else {
        int16_t limit;

        value = (uint16_t)(value + (uint16_t)(EF_U8(0x001a81deu) * g_simulation_tick_step));
        limit = (int16_t)EF_U16(0x001282b2u + (uint32_t)frame * 2u);
        if ((int16_t)value > limit) {
            value = (uint16_t)(value - (uint16_t)limit);
            EF_U16(0x001a81a8u) = value;
            unit_damage_tick_29dd0(g_watched_unit);
            frame = (uint8_t)(EF_U8(0x001a81dcu) + 1u);
            value = EF_U16(0x001a81a8u);
            if (frame >= 4)
                frame = 0;
        }
        EF_U8(0x001a81deu) = 0;
    }
    EF_U8(0x001a81dcu) = frame;
    EF_U16(0x001a81a8u) = value;
}

/* 0x658cc, 143 bytes. Advance the horizontal countdown; step to the next frame when it expires. */
void advance_countdown_x_658cc(void)
{
    uint16_t value = EF_U16(0x001a81a6u);
    uint8_t frame = EF_U8(0x001a81dbu);

    if (EF_U8(0x001a81ddu) == 0) {
        frame = 0;
        value = 0;
    } else {
        int16_t limit;

        value = (uint16_t)(value + (uint16_t)(EF_U8(0x001a81ddu) * g_simulation_tick_step));
        limit = (int16_t)EF_U16(0x001282bau + (uint32_t)frame * 2u);
        if ((int16_t)value > limit) {
            value = (uint16_t)(value - (uint16_t)limit);
            EF_U16(0x001a81a6u) = value;
            unit_attack_tick_29b14(g_watched_unit);
            frame = (uint8_t)(EF_U8(0x001a81dbu) + 1u);
            value = EF_U16(0x001a81a6u);
            if (frame >= 4)
                frame = 0;
        }
        EF_U8(0x001a81ddu) = 0;
    }
    EF_U8(0x001a81dbu) = frame;
    EF_U16(0x001a81a6u) = value;
}

/* 0x65498, 14 bytes. Dword +0x16 of the record, or dword 0x1a7c54 when null. */
uint32_t record_field_16_or_default(ef_addr32 record)
{
    if (record == 0)
        return g_notice_list;
    return EF_U32(record + 0x16u);
}

/* 0x65748, 124 bytes. Warn of a radar missile (contact kind 4) flying at the
 * player: bit 4 of byte 0x1a81de when it is near, bit 1 when it is further
 * off. */
void flag_radar_missile_range(ef_addr32 object)
{
    ef_addr32 target = find_ui_linked_tag((EF_S32(object + 0xcu) >> 28) & 0xff, EF_U16(object + 0xeu) & 0xfffu);
    int32_t dx, dz, distance;
    if (target == 0 || (uint16_t)g_watched_unit != EF_U16(target + 0x56u))
        return;
    dx = (g_player_x - (EF_S32(object) >> 8)) >> 8;
    dz = (g_player_y - (EF_S32(object + 8u) >> 8)) >> 8;
    distance = dx * dx + dz * dz;
    if (distance >= 0x288)
        return;
    if (distance < 0xa2)
        EF_U8(0x001a81deu) |= 4;
    else
        EF_U8(0x001a81deu) |= 1;
}

/* 0x657c4, 120 bytes. Warn of an infrared missile (contact kind 3) flying at
 * the player: bit 4 of byte 0x1a81dd when it is near, bit 1 when it is
 * further off. Its differences are not divided by 256 as in 0x65748, so the
 * range is much shorter. */
void flag_infrared_missile_range(ef_addr32 object)
{
    ef_addr32 target = find_ui_linked_tag((EF_S32(object + 0xcu) >> 28) & 0xff, EF_U16(object + 0xeu) & 0xfffu);
    int32_t dx, dz, distance;
    if (target == 0 || (uint16_t)g_watched_unit != EF_U16(target + 0x56u))
        return;
    dx = g_player_x - (EF_S32(object) >> 8);
    dz = g_player_y - (EF_S32(object + 8u) >> 8);
    distance = dx * dx + dz * dz;
    if (distance >= 0x288)
        return;
    if (distance < 0xa2)
        EF_U8(0x001a81ddu) |= 4;
    else
        EF_U8(0x001a81ddu) |= 1;
}
