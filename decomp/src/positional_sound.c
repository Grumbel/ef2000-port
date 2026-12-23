/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Sounds with a place in the world. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1d474, 343 bytes. Replay the queued effect events (see queue_effect_event_1d5f4) that are close to the camera (0x21444c, 0x214448, 0x214450 as x, y, z): walk the circular list headed at 0x425b88 (limit 0x2000 on each axis) and then the one at 0x425b24 (limit 0x1000). A slot is played when the scene gate (0x8bf1c on y << 8) allows it and its sound word (+0x10 >> 16) is not -1; slots of the first list first load their orientation words (+0xa, +0xc, +0xe >> 16) into the sound record with 0xa0ea8, then both lists start the sound with 0x9e0c4 using the position shifted left by 16. */
void play_queued_effects_1d474(void)
{
    ef_addr32 head = g_crater_ring;
    ef_addr32 s;
    if (head != 0u) {
        s = head;
        do {
            if ((int32_t)abs_cf94a(EF_U32(s) - g_camera_ground_position[0]) < 0x2000
                && (int32_t)abs_cf94a(EF_U32(s + 4u) - g_camera_height) < 0x2000
                && (int32_t)abs_cf94a(EF_U32(s + 8u) - g_camera_ground_position[1]) < 0x2000
                && scene_gate_allows((int32_t)(EF_U32(s + 4u) << 8)) != 0u
                && ((int32_t)EF_U32(s + 0x10u) >> 16) != -1) {
                set_record_words((int32_t)EF_U32(s + 0x10u) >> 16, (uint32_t)((int32_t)EF_U32(s + 0xau) >> 16),
                               (int32_t)EF_U32(s + 0xcu) >> 16, (uint32_t)((int32_t)EF_U32(s + 0xeu) >> 16));
                render_page_9e0c4((int32_t)EF_U32(s + 0x10u) >> 16, EF_U32(s) << 16, EF_U32(s + 4u) << 16, EF_U32(s + 8u) << 16);
            }
            head = g_crater_ring;
            s = EF_U32(s + 0x6au);
        } while (s != head);
    }
    head = g_crater_slot_ring;
    if (head != 0u) {
        s = head;
        do {
            if ((int32_t)abs_cf94a(EF_U32(s) - g_camera_ground_position[0]) < 0x1000
                && (int32_t)abs_cf94a(EF_U32(s + 4u) - g_camera_height) < 0x1000
                && (int32_t)abs_cf94a(EF_U32(s + 8u) - g_camera_ground_position[1]) < 0x1000
                && scene_gate_allows((int32_t)(EF_U32(s + 4u) << 8)) != 0u
                && ((int32_t)EF_U32(s + 0x10u) >> 16) != -1) {
                render_page_9e0c4((int32_t)EF_U32(s + 0x10u) >> 16, EF_U32(s) << 16, EF_U32(s + 4u) << 16, EF_U32(s + 8u) << 16);
            }
            head = g_crater_slot_ring;
            s = EF_U32(s + 0x6au);
        } while (s != head);
    }
}

/* 0x1d5f4, 266 bytes. In play mode (byte 0x125847) queue a sound/effect event for the vector VEC (EAX, three dwords; a positive second component is clamped to 0) and type TYPE (DX): look up an orientation record for VEC with 0x7bb00, take the next free slot from the ring pointed to by 0x425b24 (types in words 0x425bde, 0x425bea, 0x425bee, 0x425bd4) or by 0x425b88 (all other types) via its next-pointer at +0x6a, copy the vector into +0, +4, +8 and the orientation words (or zeros) into +0xc, +0xe, +0x10, load word +0x12 from the per-type table at +0x14 + 2 * TYPE, make the slot current and finally trigger 0x9e508 with that word. */
void queue_effect_event_1d5f4(ef_addr32 vec, uint32_t type)
{
    int16_t t = (int16_t)type;
    ef_addr32 orient;
    ef_addr32 slot;
    ef_addr32 ring;
    if (g_flight_world_active == 0u)
        return;
    if ((int32_t)EF_U32(vec + 4u) > 0)
        EF_U32(vec + 4u) = 0u;
    orient = terrain_slope_at_7bb00(vec);
    if (t == (int16_t)EF_U16(0x00425bdeu) || t == (int16_t)EF_U16(0x00425beau)
        || t == (int16_t)EF_U16(0x00425beeu) || t == (int16_t)EF_U16(0x00425bd4u))
        ring = 0x00425b24u;
    else
        ring = 0x00425b88u;
    slot = EF_U32(EF_U32(ring) + 0x6au);
    EF_U32(slot) = EF_U32(vec);
    EF_U32(slot + 4u) = EF_U32(vec + 4u);
    EF_U32(ring) = slot;
    EF_U32(slot + 8u) = EF_U32(vec + 8u);
    if (orient != 0u) {
        EF_U16(slot + 0xcu) = EF_U16(orient);
        EF_U16(slot + 0xeu) = EF_U16(orient + 2u);
        EF_U16(slot + 0x10u) = EF_U16(orient + 4u);
    } else {
        EF_U16(slot + 0xcu) = 0u;
        EF_U16(slot + 0xeu) = 0u;
        EF_U16(slot + 0x10u) = 0u;
    }
    EF_U16(slot + 0x12u) = EF_U16(slot + (uint32_t)((int32_t)t * 2) + 0x14u);
    run_page_text_9e508((int32_t)(int16_t)EF_U16(slot + 0x12u), 0u);
}

/* 0x7f6d8, 260 bytes. Squared distance from the camera (words 0x21444c, 0x214448, 0x214450) to the position at REC (three 8.8-ish coordinates, bits 8..23 of each dword); 0 gives 0. For the tracked record 0x12b0c8 in play mode (byte 0x127da9, record_mismatches_marker nonzero) the result is cached in 0x12b0c0 with the z delta in word 0x12b0c4: a cache hit with a z delta too far from the stored one (|abs(word 0x12b0c2 >> 16) - abs(dz)| > 0x1f4) returns the cached value, and byte 0x1a3647 forces the constant 0x40. A different record just becomes the tracked one. */
uint32_t camera_distance_sq_7f6d8(ef_addr32 rec)
{
    int32_t dx, dy, dz;
    int32_t sx, sy, sz;
    if (rec == 0u)
        return 0u;
    dx = (int32_t)((g_camera_ground_position[0] & 0xffffu) - ((EF_U32(rec) >> 8) & 0xffffu));
    dy = (int32_t)((g_camera_height & 0xffffu) - ((EF_U32(rec + 4u) >> 8) & 0xffffu));
    dz = (int32_t)((g_camera_ground_position[1] & 0xffffu) - ((EF_U32(rec + 8u) >> 8) & 0xffffu));
    sx = (int16_t)dx;
    sy = (int16_t)dy;
    sz = (int16_t)dz;
    if (g_network_game != 0u && record_mismatches_marker(rec) != 0u) {
        if (rec == EF_U32(0x0012b0c8u)) {
            if (g_time_accelerated != 0u)
                return 0x40u;
            {
                int32_t diff = (int32_t)abs_a28f2(EF_S16(0x0012b0c4u)) - (int32_t)abs_a28f2(sz);
                if ((int32_t)abs_a28f2(diff) > 0x1f4)
                    return EF_U32(0x0012b0c0u);
            }
            EF_U16(0x0012b0c4u) = (uint16_t)dz;
            EF_U32(0x0012b0c0u) = (uint32_t)(sz * sz + sx * sx + sy * sy);
        } else {
            EF_U32(0x0012b0c8u) = rec;
        }
    }
    return (uint32_t)(sx * sx + sy * sy + sz * sz);
}

/* 0x7fc34, 166 bytes. Remaining share of entry INDEX in the table at 0x1f9078: when the record's size (0xd7730) is 1 the value is the record's own 0xd771c result; with a nonzero SCALE and a positive size the value is the own result minus SCALE * own / size (clamped at 0), otherwise the plain own result. */
uint32_t remaining_share_7fc34(uint32_t scale, uint32_t index)
{
    uint32_t rec = EF_U32(g_effect_samples + index * 4u);
    uint32_t own;
    uint32_t q;
    if (get_dword_d7730(rec) == 1u)
        return get_high_word_d771c(rec);
    if (scale != 0u && (int32_t)get_dword_d7730(EF_U32(g_effect_samples + index * 4u)) > 0) {
        uint32_t prod = get_high_word_d771c(EF_U32(g_effect_samples + index * 4u)) * scale;
        uint32_t size = get_dword_d7730(EF_U32(g_effect_samples + index * 4u));
        q = prod / size;
        own = get_high_word_d771c(EF_U32(g_effect_samples + index * 4u));
        if (q < own)
            return get_high_word_d771c(EF_U32(g_effect_samples + index * 4u)) - q;
        return 0u;
    }
    return get_high_word_d771c(EF_U32(g_effect_samples + index * 4u));
}

/* 0x7fcdc, 313 bytes. Starts positional sound effect INDEX if the source is
 * audible. ORIGINAL BUG: the source position pointer is whatever EDX held on
 * entry (the d771c call does not set it); modelled as an input parameter. */
uint32_t start_positional_sound_7fcdc(uint32_t eax, ef_addr32 edx)
{
	uint8_t bl = (uint8_t)eax;
	uint32_t esi, ebp, record, res, slot;
	int32_t dx, dy, dz, a, b, r16, sc;

	if (bl > 0x47u)
		guest_callptr2_x(g_gui_error_hook, 0x18873cu, bl);
	if (g_sound_effects_on == 0)
		return 0;
	if (bl > 0x47u)
		guest_callptr2_x(g_gui_error_hook, 0x188758u, bl);
	esi = bl;
	ebp = esi * 4u;
	record = EF_U32(g_effect_samples + ebp);
	(void)get_high_word_d771c(record);
	dx = (int16_t)(EF_U16(0x21444cu) - EF_U16(edx));
	dy = (int16_t)(EF_U16(0x214448u) - EF_U16(edx + 2u));
	dz = (int16_t)(EF_U16(0x214450u) - EF_U16(edx + 4u));
	res = remaining_share_7fc34((uint32_t)(dx * dx + dy * dy + dz * dz), esi);
	r16 = (int16_t)res;
	if ((uint16_t)res == 0)
		return 0;
	a = (int32_t)(g_view_rotation_q15[8] * dx + g_view_rotation_q15[2] * dz) >> 15;
	b = (int32_t)(g_view_rotation_q15[0] * dz + dx * g_view_rotation_q15[6]) >> 15;
	sc = scale_by_magnitude_d77dc((int16_t)a, (int16_t)b);
	record = EF_U32(g_effect_samples + ebp);
	slot = claim_device_slot_d70a0((uint8_t)(read_field_d7738(record) & 0xffu));
	if ((uint8_t)slot == 0xe)
		return 0;
	slot &= 0xffu;
	EF_U8(slot + 0x1f9088u) = bl;
	ui_dispatch_indexed_control(slot, esi, 1, r16);
	record = EF_U32(g_effect_samples + ebp);
	set_dword_d7800(record, (uint32_t)sc);
	return 0;
}

/* 0x7ff0c, 84 bytes. (ret 12) Create an entry through 0xd7764 with the caller's EAX/EDX/EBX/ECX and three stack arguments and append it to the table at 0x1f9078 (count at 0x12b090, capacity 0x12b0b4); reports an error through 0x132a74 when full. */
void append_entry_7ff0c(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1, uint32_t s2)
{
    uint32_t entry;
    uint32_t count;
    if (g_effect_sample_count == g_ui_control_limit)
        guest_callptr1_x(g_gui_error_hook, 0x00188790u);
    entry = create_entry_d7764(eax, edx, ebx, ecx, s0, s1, s2);
    count = g_effect_sample_count;
    EF_U32(g_effect_samples + count * 4u) = entry;
    g_effect_sample_count = count + 1u;
}

/* 0x80374, 80 bytes. Create two entries with 0xd7764 (the first with the caller's EAX and parameters 1, 1, 0x5622, 0x7f, 1, 1; the second for the string 0x18878c), store them at 0x1f9020/0x1f9024, set 0x12b0f4 and process the list at 0x1f9020. */
void init_sound_entries_80374(uint32_t eax)
{
    g_menu_animation_panel_active = 1u;
    g_ui_panel_config_ptr = create_entry_d7764(eax, 1u, 1u, 0x5622u, 0x7fu, 1u, 1u);
    EF_U32(0x001f9024u) = create_entry_d7764(0x0018878cu, 0u, 0u, 0u, 0u, 0u, 0u);
    guest_fn_d6f90(0x001f9020u);
}

/* 0x9021c, 345 bytes. Per-frame handling of a ground sound source U (EAX): when it lies within 0x100000 of the camera (fixed point, compare with 0x21444c, 0x214448, 0x214450 shifted by 8) set its height +4 to the negative cell distance (0x7b16c, plane 0) shifted left by 8, load its orientation words into the sound record (0xa0ea8) and, if the scene gate (0x8bf1c) allows the height, snapshot the camera and source positions into the line-of-sight block 0x420904.. (source y raised by -10) and its word copies 0x420930... Unless 0x7b7d8 reports it as muted start the sound with 0x9e0c4 using the position shifted left by 8. */
void update_ground_sound_9021c(ef_addr32 u)
{
    uint32_t d;
    if ((int32_t)abs_cf94a(EF_U32(u) - (g_camera_ground_position[0] << 8)) >= 0x100000)
        return;
    if ((int32_t)abs_cf94a(EF_U32(u + 4u) - (g_camera_height << 8)) >= 0x100000)
        return;
    if ((int32_t)abs_cf94a(EF_U32(u + 8u) - (g_camera_ground_position[1] << 8)) >= 0x100000)
        return;
    d = cell_distance_at_7b16c(0u, (int32_t)EF_U32(u) >> 8, (int32_t)EF_U32(u + 8u) >> 8);
    EF_U32(u + 4u) = (0u - d) << 8;
    set_record_words((int32_t)EF_U32(u + 0x1eu) >> 16, (uint32_t)((int32_t)EF_U32(u + 0xau) >> 16),
                   (int32_t)EF_U32(u + 0xcu) >> 16, (uint32_t)((int32_t)EF_U32(u + 0xeu) >> 16));
    if (scene_gate_allows((int32_t)EF_U32(u + 4u)) != 0u) {
        g_projectile_new_x = g_camera_ground_position[0];
        g_projectile_new_y = g_camera_height;
        g_projectile_new_z = g_camera_ground_position[1];
        g_projectile_old_x = (uint32_t)((int32_t)EF_U32(u) >> 8);
        g_projectile_old_y = (uint32_t)(((int32_t)EF_U32(u + 4u) >> 8) - 0xa);
        g_projectile_old_z = (uint32_t)((int32_t)EF_U32(u + 8u) >> 8);
        g_projectile_segment[0] = EF_U16(0x0021444cu);
        g_projectile_segment[1] = EF_U16(0x00214448u);
        g_projectile_segment[2] = EF_U16(0x00214450u);
        g_projectile_segment[3] = EF_U16(0x00420914u);
        g_projectile_segment[4] = EF_U16(0x00420908u);
        g_projectile_segment[5] = EF_U16(0x0042091cu);
    }
    if (draw_marker_line_7b7d8() == 0u)
        render_page_9e0c4((int32_t)EF_U32(u + 0x1eu) >> 16, EF_U32(u) << 8, EF_U32(u + 4u) << 8, EF_U32(u + 8u) << 8);
}
