/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Points, texts and scripts of the shape pages. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9e508, 175 bytes. Run the INDEXth text of the page PAGE: select the page (word 0x41722a, record 0x417174 from the id lookup, table entry 0x41717c from the table at 0x40d200), and when INDEX is below the page's text count (byte +8) run 0x9e7bc on the text at offset-table entry INDEX (6-byte records after +0xa) with the handler 0xa0b5c in 0x417178. The previous page state is restored afterwards. */
void run_page_text_9e508(int32_t page, uint32_t index)
{
    uint16_t saved_page = (uint16_t)g_active_page_identifier;
    uint32_t saved_rec = g_active_page_record_data;
    uint32_t saved_handler = g_page_text_handler;
    uint32_t saved_table = g_active_page_point_data;
    uint32_t rec;
    uint32_t table;
    uint32_t p;
    g_active_page_identifier = (uint16_t)page;
    rec = lookup_id_b3f58((int16_t)page);
    g_active_page_record_data = rec;
    table = EF_U32(0x0040d200u + (uint32_t)EF_U16(rec) * 4u);
    g_active_page_point_data = table;
    if ((index & 0xffffu) < (uint32_t)EF_U8(table + 8u)) {
        g_page_text_handler = 0x000a0b5cu;
        p = (uint32_t)EF_U8(table + 9u) * 6u + (table + 0xau) + (uint32_t)(int32_t)(int16_t)index * 2u;
        p += (uint32_t)((int32_t)(int16_t)EF_U16(p) * 2);
        run_page_script_9e7bc(p);
    }
    g_active_page_identifier = saved_page;
    g_active_page_record_data = saved_rec;
    g_page_text_handler = saved_handler;
    g_active_page_point_data = saved_table;
}

/* 0x9f664, 170 bytes. For the 6-byte point entry INDEX of the current page (table at 0x41717c + 0xa) copy its Y word to 0x417226, let the hook at 0x132af4 transform the point, add the offset 0x417194..98 and compute the bearing (out 0x417150) from the position 0x159094..9c to the offset point. */
void update_bearing_9f664(int32_t index)
{
    uint32_t e = g_active_page_point_data + 0xau + (uint32_t)((int32_t)(int16_t)index * 6);
    uint16_t from[3];
    uint16_t to[3];
    g_page_point_work_coordinates[1] = EF_U16(e + 2u);
    guest_callptr2r_x(g_page_point_setup_hook, (int16_t)EF_U16(e), (int16_t)EF_U16(e + 4u));
    to[0] = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    to[1] = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    to[2] = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    from[0] = (uint16_t)g_scene_input_high.x;
    from[1] = (uint16_t)g_horizon_height;
    from[2] = (uint16_t)g_scene_input_high.z;
    bearing_between_positions_dcaa4(0x00417150u, (uint32_t)(uintptr_t)from, (uint32_t)(uintptr_t)to);
}

/* 0x9f710, 189 bytes. Like 0x9f664 for an explicit point: store Y at 0x417226, let the hook at 0x132af4 transform (A, Z), add the offset 0x417194..98 to the result (written back to 0x417224..28), build the relative position to 0x159094..9c and the three words at +2..+6 of the record at [0x417174], and run the hook at 0x132ae0 on them with the scale C. */
void transform_and_relate_9f710(int32_t a, uint32_t y, int32_t z, int32_t c)
{
    uint16_t rel[3];
    uint16_t rec[3];
    uint32_t r = g_active_page_record_data;
    g_page_point_work_coordinates[1] = (uint16_t)y;
    guest_callptr2r_x(g_page_point_setup_hook, (int16_t)a, (int16_t)z);
    g_page_point_work_coordinates[0] = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    g_page_point_work_coordinates[1] = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    g_page_point_work_coordinates[2] = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    rel[0] = (uint16_t)(g_page_point_work_coordinates[0] - (uint16_t)g_scene_input_high.x);
    rel[1] = (uint16_t)(g_page_point_work_coordinates[1] - (uint16_t)g_horizon_height);
    rel[2] = (uint16_t)(g_page_point_work_coordinates[2] - (uint16_t)g_scene_input_high.z);
    rec[0] = EF_U16(r + 2u);
    rec[1] = EF_U16(r + 4u);
    rec[2] = EF_U16(r + 6u);
    guest_callptr3r_x(g_page_relation_hook, ef_guest_address(rel), ef_guest_address(rec), (uint32_t)(int16_t)c);
}

/* 0x9f850, 240 bytes. Queue the 29-byte record INDEX (AX, signed; table at [0x417174] + 0xb) as a table entry: run the hook at 0x132af4 with (0, 0), copy the words 0x41718e/0x417190 (+ word 0x417222)/0x417192 to 0x417188..8c, fill the descriptor 0x1600a8..b8 (record word, record + 0x14, scratch 0x417154, position 0x417188, count 1) and, when the record byte +0x1c is non-zero, add the first point of its list (at [0x41717c] + 2 * (dword +0x10 >> 16)) to the position and use that byte as the count; then append the entry (0x16018a). */
void queue_record_entry_9f850(uint32_t index)
{
    ef_addr32 rec = g_active_page_record_data + 0xbu + (uint32_t)((int32_t)(int16_t)index * 29);
    ef_addr32 list = g_active_page_point_data + (uint32_t)(((int32_t)EF_U32(rec + 0x10u) >> 16) * 2);
    guest_callptr2r_x(g_page_point_setup_hook, 0, 0);
    g_page_record_adjusted_rotation[0] = (uint16_t)g_page_record_rotation[0];
    g_page_record_adjusted_rotation[1] = (uint16_t)((uint16_t)g_page_record_rotation[1] + g_page_record_rotation_bias);
    g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
    g_script_record_rotation = 0x00417188u;
    g_script_record_repeat = 1u;
    g_script_record_identifier = (uint32_t)(int32_t)(int16_t)EF_U16(rec);
    g_script_record_parameters = rec + 0x14u;
    g_script_record_world_position = 0x00417154u;
    if (EF_U8(rec + 0x1cu) != 0u) {
        g_page_record_adjusted_rotation[0] = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(list));
        g_page_record_adjusted_rotation[1] = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(list + 2u));
        g_page_record_adjusted_rotation[2] = (uint16_t)(g_page_record_adjusted_rotation[2] + EF_U16(list + 4u));
        g_script_record_repeat = EF_U8(rec + 0x1cu);
    }
    append_table_entry_16018a();
}

/* Both starters run the point setup hook. Only 0x9fb00 adds the yaw
 * the hook just selected for this page (call 0x9fb34, load 0x9fb40). */
static void start_script_record(int32_t n, int apply_page_yaw)
{
    int16_t idx = (int16_t)n;
    uint32_t rec = (uint32_t)((int32_t)idx * 0x1d) + g_active_page_record_data + 0xbu;
    uint32_t pos = g_active_page_point_data + (uint32_t)((int32_t)(int16_t)EF_U16(rec + 0x12u) * 2);
    uint16_t yaw_bias;

    guest_callptr4_x(g_page_point_setup_hook, 0u, 0u, 0u, pos);
    yaw_bias = apply_page_yaw ? g_page_record_rotation_bias : 0u;
    g_page_record_adjusted_rotation[0] = (uint16_t)g_page_record_rotation[0];
    g_page_record_adjusted_rotation[1] = (uint16_t)((uint16_t)g_page_record_rotation[1] + yaw_bias);
    g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
    g_script_record_rotation = 0x00417188u;
    g_script_record_identifier = (uint32_t)(int32_t)(int16_t)EF_U16(rec);
    g_script_record_repeat = 1u;
    g_script_record_parameters = rec + 0x14u;
    g_script_record_world_position = 0x00417154u;
    if (EF_U8(rec + 0x1cu) != 0u) {
        g_page_record_adjusted_rotation[0] = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(pos));
        g_page_record_adjusted_rotation[1] = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(pos + 2u));
        g_page_record_adjusted_rotation[2] = (uint16_t)(g_page_record_adjusted_rotation[2] + EF_U16(pos + 4u));
        g_script_record_repeat = EF_U8(rec + 0x1cu);
    }
    g_script_record_lookup_result = guest_callptr_stack1_ret_x(
        g_script_record_lookup_hook, (uint32_t)(int32_t)(int16_t)EF_U16(rec));
    append_positioned_script_entry_160255();
}

/* 0x9fb00, 254 bytes. Queue record N with the current page's yaw bias. */
void start_script_record_9fb00(int32_t n)
{
    start_script_record(n, 1);
}

/* 0x9fea8, 288 bytes. Claim the lowest rated 78-byte slot of the table at 0x416e40 (0x9fdd4) for a new record: word +2 = A (EAX), +0 = word 0x41722a, +4 = previous word 0x132b26 (which then becomes the slot index), +6 = 10, +0x3c..+0x44 = dwords 0x132b28/2c/30. The vector at +0x18 is loaded from the three words of the entry B (EDX) of the table at pointer 0x41717c (entries of 6 bytes starting at +0xa) and scaled by 100.0f; the vector at +0x30 comes from entry C (BX, stack word) at offset +0xa/+0xc/+0xe and is scaled by 1000.0f; the vectors at +0x0c and +0x24 are cleared. */
void init_record_slot_9fea8(uint32_t a, int32_t b, uint32_t c)
{
	int32_t idx = (int32_t)(int16_t)select_lowest_rated_entry_9fdd4();
	ef_addr32 r = 0x00416e40u + (uint32_t)(idx * 78);
	ef_addr32 ent;
	uint16_t old;

	EF_U16(r + 2u) = (uint16_t)a;
	EF_U16(r) = (uint16_t)g_active_page_identifier;
	old = (uint16_t)g_page_record_chain_head;
	g_page_record_chain_head = (uint16_t)idx;
	EF_U16(r + 4u) = old;
	EF_U16(r + 6u) = 10u;
	EF_U32(r + 0x3cu) = EF_U32(0x00132b28u);
	EF_U32(r + 0x40u) = EF_U32(0x00132b2cu);
	EF_U32(r + 0x44u) = EF_U32(0x00132b30u);
	ent = g_active_page_point_data + 0xau + (uint32_t)((int32_t)(int16_t)b * 6);
	store_triple_ea864(r + 0x18u, (uint32_t)(int32_t)(int16_t)EF_U16(ent),
	                   (uint32_t)(int32_t)(int16_t)EF_U16(ent + 2u),
	                   (uint32_t)(int32_t)(int16_t)EF_U16(ent + 4u));
	scale_vector3_ea8cc(r + 0x18u, 0x42c80000u);
	ent = g_active_page_point_data + (uint32_t)((int32_t)(int16_t)c * 6);
	store_triple_ea864(r + 0x30u, (uint32_t)(int32_t)(int16_t)EF_U16(ent + 0xau),
	                   (uint32_t)(int32_t)(int16_t)EF_U16(ent + 0xcu),
	                   (uint32_t)(int32_t)(int16_t)EF_U16(ent + 0xeu));
	scale_vector3_ea8cc(r + 0x30u, 0x447a0000u);
	clear_vector3(r + 0xcu);
	clear_vector3(r + 0x24u);
}

/* 0xa00e8, 137 bytes. Advance the float at 0x132b38 by the float at 0x132b20; once it reaches 1.0 add the double at 0x18b310 and age the chain of 0x4e-byte records starting at the index word 0x132b26, unlinking each record whose countdown expired. */
void age_record_chain_a00e8(void)
{
	float *acc = (float *)ef_guest_memory_ptr((ef_addr32)0x132b38);
	int32_t idx;
	uint32_t cx;

	*acc = *(float *)ef_guest_memory_ptr((ef_addr32)0x132b20) + *acc;
	if (1.0 >= (double)*acc)
		return;
	*acc = (float)((double)*acc + (-1.0));
	idx = g_page_record_chain_head;
	for (;;) {
		uint32_t off;
		if (idx == -1)
			return;
		off = (uint32_t)idx * 0x4e;
		if (countdown_record_a00a4(0x416e40 + off) != 0) {
			cx = EF_U16(0x416e46 + off);
			g_page_record_chain_head = EF_U16(0x416e44 + off);
			EF_U16(0x416e46 + off) = (uint16_t)(cx - 1);
		}
		idx = (int16_t)EF_U16(0x416e44 + off);
	}
}

/* 0xa0174, 177 bytes. Advance the two vector pairs of the object OBJ: copy the vector at +0x3c to 0x132b28, then add the vector at +0x30 scaled by [0x132b20] to +0x24, the vector at +0x18 scaled by [0x132b20] to +0xc, and update +0x18 by (+0x18 scaled by [0x132b34]) + the vector at 0x132b28, scaled by [0x132b20] (all scaling truncates toward zero). */
void advance_object_vectors_a0174(ef_addr32 obj)
{
    uint32_t tmp[3];
    uint32_t t = (uint32_t)(uintptr_t)tmp;
    EF_U32(0x00132b28u) = EF_U32(obj + 0x3cu);
    EF_U32(0x00132b2cu) = EF_U32(obj + 0x40u);
    EF_U32(0x00132b30u) = EF_U32(obj + 0x44u);
    copy_vector3(t, obj + 0x30u);
    scale_vector3_ea8cc(t, EF_U32(0x00132b20u));
    add_vector3(obj + 0x24u, t);
    copy_vector3(t, obj + 0x18u);
    scale_vector3_ea8cc(t, EF_U32(0x00132b20u));
    add_vector3(obj + 0xcu, t);
    copy_vector3(t, obj + 0x18u);
    scale_vector3_ea8cc(t, EF_U32(0x00132b34u));
    add_vector3(t, 0x00132b28u);
    scale_vector3_ea8cc(t, EF_U32(0x00132b20u));
    add_vector3(obj + 0x18u, t);
}

/* 0xa060c, 245 bytes. Start the script record number N of the current page. */
void start_script_record_a060c(int32_t n)
{
    start_script_record(n, 0);
}

/* 0xa1500, 141 bytes. Step the timer word entry idx of the current page (entries are 2 bytes wide at 0x417174 + 0xb + 29 * [[0x41717c]+1]); the entry must be a type 0x0b word. Counts down byte +7 while byte +4 is below byte +2 and returns 1 when it reaches zero or below; otherwise resets bytes +4/+5 when the limit is exceeded. Returns 0 for locked entries. */
uint8_t step_timer_entry_a1500(uint32_t idx)
{
    uint32_t kind = EF_U8(g_active_page_point_data + 1u);
    uint32_t p = g_active_page_record_data + 0xbu + kind * 29u + (uint32_t)((int32_t)(int16_t)idx) * 2u;
    int8_t cur;
    int8_t lim;
    if ((EF_U16(p) & 0x7c00u) != 0x2c00u)
        guest_callptr1_x(g_gui_error_hook, 0x0018b318u);
    if (EF_U8(p + 1u) & 0x80u)
        return 0u;
    if (g_page_script_state != 0u)
        return 0u;
    cur = (int8_t)EF_U8(p + 4u);
    lim = (int8_t)EF_U8(p + 2u);
    if (cur < lim) {
        EF_U8(p + 7u) = (uint8_t)(EF_U8(p + 7u) - 1u);
        return (int8_t)EF_U8(p + 7u) < 1 ? 1u : 0u;
    }
    if (lim > (int8_t)EF_U8(p + 5u))
        return 0u;
    EF_U8(p + 4u) = 0u;
    EF_U8(p + 5u) = 0u;
    return 0u;
}

/* 0xa1d00, 80 bytes. Select the record ID (AX, signed) as the current page: store the id in word 0x41722a, look the record up (0xb3f58), set the page cells 0x41717c (dword table 0x40d200 indexed by the record's first word) and 0x417174 (the record); when the record's byte +0xa has its top bit set write 4 bytes of state at 0x417160 (0xa1b28), reset the value (0xa1d50) and store it, then increment dword 0x417160. */
void select_page_a1d00(uint32_t id)
{
    ef_addr32 rec;
    uint32_t v;
    g_active_page_identifier = (uint16_t)id;
    rec = lookup_id_b3f58((int16_t)id);
    g_active_page_point_data = EF_U32(0x0040d200u + (uint32_t)EF_U16(rec) * 4u);
    g_active_page_record_data = rec;
    if ((EF_U8(rec + 0xau) & 0x80u) != 0u) {
        write_checked_a1b28(0x00417160u, 4u);
        v = write_page_record_a1d50();
        g_page_load_remaining = v;
    }
    g_page_load_remaining = g_page_load_remaining + 1u;
}

/* 0xa1d50, 376 bytes. Write the current page record (pointer 0x417174, entry table 0x41717c) to the save stream with 0xa1b28: first the 13-byte header (name hash of the record's name from the pointer table 0x411080, the table's two leading bytes, the flag byte holding the low five bits of record byte +0xa, and the record words +2, +4 and +6), then for every entry of the table (count = table byte 1) a 43-byte block (8 bytes from +0x14, byte +0x1c, the 16-byte name of the entry's word +0 from 0xdead0, 16 bytes from +2 and word +0x12), and finally the table's first-byte count of bytes of entry data from record + 0xb + 29 * count. Returns that count (left in EDX by the original). */
uint32_t write_page_record_a1d50(void)
{
    uint8_t buf[0x3c];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    ef_addr32 rec = g_active_page_record_data;
    ef_addr32 tab = g_active_page_point_data;
    ef_addr32 ent;
    ef_addr32 name;
    uint32_t hash;
    uint32_t n;
    uint32_t cnt;
    int16_t i;
    memset(buf, 0, sizeof(buf));
    hash = name_hash_ebfd0(EF_U32(0x00411080u + (uint32_t)EF_U16(rec) * 4u));
    memcpy(&buf[0x2c], &hash, 4);
    buf[0x30] = EF_U8(tab);
    buf[0x31] = EF_U8(tab + 1u);
    buf[0x32] = (uint8_t)(EF_U8(rec + 0xau) & 0x1fu);
    { uint16_t w = EF_U16(rec + 2u); memcpy(&buf[0x33], &w, 2); }
    { uint16_t w = EF_U16(rec + 4u); memcpy(&buf[0x35], &w, 2); }
    { uint16_t w = EF_U16(rec + 6u); memcpy(&buf[0x37], &w, 2); }
    write_checked_a1b28(b + 0x2cu, 0xdu);
    for (i = 0; (int16_t)i < (int16_t)EF_U8(g_active_page_point_data + 1u); i++) {
        ent = rec + 0xbu + (uint32_t)((int32_t)i * 0x1d);
        (void)memcpy_dc832(b, ent + 0x14u, 8u);
        buf[8] = EF_U8(ent + 0x1cu);
        (void)memcpy_dc832(b + 0x19u, ent + 2u, 0x10u);
        { uint16_t w = EF_U16(ent + 0x12u); memcpy(&buf[0x29], &w, 2); }
        name = find_table_entry_dead0((uint32_t)(int32_t)(int16_t)EF_U16(ent));
        (void)memcpy_dc832(b + 9u, name, 0x10u);
        write_checked_a1b28(b, 0x2bu);
    }
    tab = g_active_page_point_data;
    n = EF_U8(tab + 1u);
    cnt = EF_U8(tab);
    write_checked_a1b28(rec + 0xbu + n * 29u, cnt);
    return cnt;
}

/* 0xa207c, 266 bytes. Step the animation script of OBJ (script pointer +0, time +4, wait +6): once the time word is at least 0x4000 the wait is cleared and opcodes are executed until one sets a wait: 0 loads the 3 words at +0xe, 1 copies the 6 bytes +0x14 to +0xe, 2 loads the 3 words at +0x14, 3 selects the frame handler +0x1a from the table 0x132b44, 4 restarts the time and loads the wait, 5 jumps by a signed word offset, 6 flags OTHER (+0x1c |= 0x40) and ends the step at once; unknown opcodes are skipped. Afterwards the handler is called and the wait is added to the time. */
void step_animation_script_a207c(uint32_t obj, uint32_t other)
{
    uint32_t ptr;
    uint16_t op;
    if (EF_U16(obj + 4u) >= 0x4000u) {
        EF_U16(obj + 6u) = 0u;
        while (EF_U16(obj + 6u) == 0u) {
            ptr = EF_U32(obj);
            EF_U32(obj) = ptr + 2u;
            op = EF_U16(ptr);
            ptr += 2u;
            switch (op) {
            case 0:
                EF_U16(obj + 0xeu) = EF_U16(ptr);
                EF_U16(obj + 0x10u) = EF_U16(ptr + 2u);
                EF_U16(obj + 0x12u) = EF_U16(ptr + 4u);
                EF_U32(obj) = ptr + 6u;
                break;
            case 1:
                EF_U32(obj + 0xeu) = EF_U32(obj + 0x14u);
                EF_U16(obj + 0x12u) = EF_U16(obj + 0x18u);
                break;
            case 2:
                EF_U16(obj + 0x14u) = EF_U16(ptr);
                EF_U16(obj + 0x16u) = EF_U16(ptr + 2u);
                EF_U16(obj + 0x18u) = EF_U16(ptr + 4u);
                EF_U32(obj) = ptr + 6u;
                break;
            case 3:
                EF_U32(obj) = ptr + 2u;
                EF_U32(obj + 0x1au) = EF_U32(0x00132b44u + (uint32_t)(int32_t)(int16_t)EF_U16(ptr) * 4u);
                break;
            case 4:
                EF_U16(obj + 4u) = 0u;
                EF_U32(obj) = ptr + 2u;
                EF_U16(obj + 6u) = EF_U16(ptr);
                break;
            case 5:
                EF_U32(obj) = ptr + (uint32_t)((int32_t)(int16_t)EF_U16(ptr) * 2);
                break;
            case 6:
                EF_U8(other + 0x1cu) |= 0x40u;
                return;
            default:
                break;
            }
        }
    }
    guest_callptr_eax_x(EF_U32(obj + 0x1au), obj);
    EF_U16(obj + 4u) = (uint16_t)(EF_U16(obj + 4u) + EF_U16(obj + 6u));
}

/* 0xa2500, 308 bytes. Computes the midpoint of two 3D points (words at +0xe..+0x18, overlapping stride-2 layout) and offsets it along a rotated vector scaled by the half-extent length; stores the three result words at +8,+0xa,+0xc. */
void midpoint_offset_a2500(ef_addr32 p)
{
    int32_t mx = ((int32_t)EF_S16(p + 0x14u) + (int32_t)EF_S16(p + 0x0eu)) / 2;
    int32_t my = ((int32_t)EF_S16(p + 0x16u) + (int32_t)EF_S16(p + 0x10u)) / 2;
    int32_t mz = ((int32_t)EF_S16(p + 0x18u) + (int32_t)EF_S16(p + 0x12u)) / 2;
    int16_t dx = (int16_t)(mx - (int32_t)EF_U16(p + 0x0eu));
    int16_t dy = (int16_t)(my - (int32_t)EF_U16(p + 0x10u));
    int16_t dz = (int16_t)(mz - (int32_t)EF_U16(p + 0x12u));
    int32_t r = (int16_t)length_squared_dec90(dx, dy, dz);
    int32_t idx = (int32_t)(((int32_t)EF_S16(p + 4u) * 0x400) / 0x4000) & 0xffff;
    uint32_t off = (uint32_t)idx << 7;
    int32_t c1 = (((int32_t)EF_S16(off + 0x141e08u)) * 0x4000) / 0x8000;
    int32_t c2 = (((int32_t)EF_S16(off + 0x142e08u)) * 0x4000) / 0x8000;
    int32_t a = ((int32_t)(int16_t)c1 * r) / 0x4000;
    int32_t b = ((int32_t)(int16_t)c2 * r) / 0x4000;

    EF_U16(p + 8u) = (uint16_t)(a + (int32_t)(int16_t)mx);
    EF_U16(p + 0x0au) = (uint16_t)my;
    EF_U16(p + 0x0cu) = (uint16_t)(b + (int32_t)(int16_t)mz);
}

/* 0xcfa9c, 204 bytes. Distance of the point (XB = ECX, YB = stack, ret 4) from the entry found for the point (XA = EDX, YA = EBX) in the shape of page ID (AX): fetch the page pair (0xa1a40 key 0x18f690, 0xa1a90) and the orientation 0xa1858(ID, YB); rotate the offset (XB - XA, YB - YA) by that quarter turn (0 = as is, 1 = (-dy, dx), 2 = (-dx, -dy), 3 = (dy, -dx)); look the rotated point up with 0xcfa24 (entry count word first, entries after it). Returns |(hi(+0x28) * X + hi(+0x2c) * Y + (hi(+0x2e) << 15)) / hi(+0x2a)| (hi = signed high word of the dword), or 0 when nothing is found. */
uint32_t page_point_distance_cfa9c(uint32_t id, uint32_t xa, uint32_t ya, uint32_t xb, uint32_t yb)
{
    int32_t sid = (int16_t)id;
    uint32_t key = guest_fn_a1a40_key(0x0018f690u);
    ef_addr32 page;
    ef_addr32 entries;
    int32_t count;
    int32_t dx;
    int32_t dy;
    int32_t x;
    int32_t y;
    ef_addr32 e;
    int32_t num;
    int32_t den;
    if (key == 0u)
        return 0u;
    page = find_page_pair_a1a90(sid, key);
    if (page == 0u)
        return 0u;
    entries = page + 2u;
    count = (int16_t)EF_U16(page);
    dx = (int32_t)(xb - xa);
    dy = (int32_t)(yb - ya);
    switch ((uint16_t)record_flag_bits56(sid)) {
    case 1:
        x = -dy;
        y = dx;
        break;
    case 2:
        x = -dx;
        y = -dy;
        break;
    case 3:
        x = dy;
        y = -dx;
        break;
    default:
        x = dx;
        y = dy;
        break;
    }
    e = find_entry_at_point_cfa24((uint32_t)count, entries, x, y);
    if (e == 0u)
        return 0u;
    num = ((int32_t)EF_U32(e + 0x28u) >> 16) * x + ((int32_t)EF_U32(e + 0x2cu) >> 16) * y +
          (((int32_t)EF_U32(e + 0x2eu) >> 16) << 15);
    den = (int32_t)EF_U32(e + 0x2au) >> 16;
    return abs_a28f2(num / den);
}

/* Original 0xa1ec8 (405 bytes): read one record from the stream at 0xa1afc into
 * the structure at 0x417174 (table 0x41717c gives the byte counts).  When the
 * stored name hash or either count differs the stream is skipped instead. */
void load_record_a1ec8(void)
{
	uint8_t buf[0x80];
	uint8_t tmp[0x2b];
	uint8_t hdr[0x10];
	uint32_t p;
	uint32_t rec;
	uint32_t cur;
	int16_t i;
	uint8_t b;

	read_checked_a1afc((uint32_t)(uintptr_t)hdr, 0xd);
	rec = g_active_page_record_data;
	p = g_active_page_point_data;
	if (name_hash_ebfd0(EF_U32(0x00411080u + (uint32_t)EF_U16(rec) * 4u)) != *(uint32_t *)hdr ||
	    EF_U8(p) != hdr[4] || EF_U8(p + 1u) != hdr[5]) {
		for (i = 0; i < (int16_t)hdr[5]; i++)
			read_checked_a1afc((uint32_t)(uintptr_t)tmp, 0x2b);
		read_checked_a1afc((uint32_t)(uintptr_t)buf, EF_U8(g_active_page_point_data));
		return;
	}
	b = hdr[6];
	EF_U8(rec + 0xau) = (uint8_t)((((EF_U8(rec + 0xau) & 0xf0u) | (b & 0xfu)) & 0xefu) | (b & 0x10u));
	EF_U16(rec + 2u) = *(uint16_t *)(hdr + 7);
	EF_U16(rec + 4u) = *(uint16_t *)(hdr + 9);
	EF_U16(rec + 6u) = *(uint16_t *)(hdr + 11);
	cur = rec + 0xbu;
	for (i = 0; i < (int16_t)EF_U8(g_active_page_point_data + 1u); i++) {
		uint32_t e = cur + (uint32_t)((int32_t)i * 0x1d);
		read_checked_a1afc((uint32_t)(uintptr_t)tmp, 0x2b);
		memcpy_dc832(e + 0x14u, ef_guest_address(tmp), 8);
		EF_U8(e + 0x1cu) = tmp[8];
		memcpy_dc832(e + 2u, ef_guest_address(tmp + 0x19), 0x10);
		EF_U16(e + 0x12u) = *(uint16_t *)(tmp + 0x29);
		EF_U16(e) = (uint16_t)load_shape_de864(ef_guest_address(tmp + 9));
	}
	p = g_active_page_point_data;
	read_checked_a1afc(g_active_page_record_data + 0xbu + (uint32_t)EF_U8(p + 1u) * 0x1du, EF_U8(p));
}

/* 0xcfa24, 103 bytes. Return the first of count 0x4a-byte entries whose bounding box contains (x,y) and which passes the cf960 test, else 0. */
ef_addr32 find_entry_at_point_cfa24(uint32_t count, ef_addr32 base, int32_t x, int32_t y)
{
    ef_addr32 e = base;

    if (count == 0)
        return 0;
    do {
        if (x >= (EF_S32(e + 0x10u) >> 16) && x <= (EF_S32(e + 0x12u) >> 16)
            && y >= (EF_S32(e + 0x14u) >> 16) && y <= (EF_S32(e + 0x16u) >> 16)
            && guest_fn_cf960_x(e + 0x1eu, x, y) != 0)
            return e;
        e += 0x4au;
        count--;
    } while (count != 0);
    return 0;
}

/* 0x9e494, 116 bytes. Run the 0x9e7bc text routine with the current-page globals (0x417174/0x417178/0x41717c/0x41722a) temporarily pointed at page a, restoring them afterwards. */
void run_text_on_page_9e494(uint32_t page, ef_addr32 text)
{
    uint16_t saved_page = (uint16_t)g_active_page_identifier;
    uint32_t saved_cur = g_active_page_record_data;
    uint32_t saved_tab = g_active_page_point_data;
    uint32_t saved_fn = g_page_text_handler;
    uint32_t cur;
    g_active_page_identifier = (uint16_t)page;
    cur = (uint32_t)lookup_id_b3f58((int32_t)(int16_t)page);
    g_active_page_record_data = cur;
    g_active_page_point_data = EF_U32(0x0040d200u + (uint32_t)EF_U16(cur) * 4u);
    g_page_text_handler = 0x000a0b5cu;
    run_page_script_9e7bc(text);
    g_active_page_identifier = saved_page;
    g_active_page_record_data = saved_cur;
    g_active_page_point_data = saved_tab;
    g_page_text_handler = saved_fn;
}
