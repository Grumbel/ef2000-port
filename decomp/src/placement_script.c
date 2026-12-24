/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placement tables and triggers. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3c5b8, 261 bytes. Parse a table from the text reader: the first line (read_line_3c558 into 0x1a2df0, format 0x18365c) gives the entry count stored as a word at the table 0x1a2e78; then per entry read a line for a 4-byte item (format 0x183660) stored at table + 2 + i * 0x49, and a second line (format 0x1264a8, ten values) filling the word at +0x3c and the bytes +0x40..+0x48. */
void load_table_3c5b8(void)
{
    uint32_t v[10];
    uint32_t count = 0;
    int32_t i;
    read_line_3c558();
    guest_fn_df26f_x(0x001a2df0u, 0x0018365cu, ef_guest_address(&count));
    EF_U16(g_scenery_name_table) = (uint16_t)count;
    for (i = 0; (int32_t)(int16_t)EF_U16(g_scenery_name_table) > i; i++) {
        ef_addr32 e = g_scenery_name_table + 2u + (uint32_t)i * 0x49u;
        read_line_3c558();
        guest_fn_df26f_x(0x001a2df0u, 0x00183660u, e);
        read_line_3c558();
        guest_fn_df26f_x(0x001a2df0u, 0x001264a8u,
                         ef_guest_address(&v[9]), ef_guest_address(&v[8]),
                         ef_guest_address(&v[7]), ef_guest_address(&v[6]),
                         ef_guest_address(&v[5]), ef_guest_address(&v[4]),
                         ef_guest_address(&v[3]), ef_guest_address(&v[2]),
                         ef_guest_address(&v[1]), ef_guest_address(&v[0]));
        EF_U16(e + 0x3cu) = (uint16_t)v[9];
        EF_U8(e + 0x40u) = (uint8_t)v[8];
        EF_U8(e + 0x41u) = (uint8_t)v[7];
        EF_U8(e + 0x42u) = (uint8_t)v[6];
        EF_U8(e + 0x43u) = (uint8_t)v[5];
        EF_U8(e + 0x44u) = (uint8_t)v[4];
        EF_U8(e + 0x45u) = (uint8_t)v[3];
        EF_U8(e + 0x46u) = (uint8_t)v[2];
        EF_U8(e + 0x47u) = (uint8_t)v[1];
        EF_U8(e + 0x48u) = (uint8_t)v[0];
    }
}

/* 0x3c790, 441 bytes. Load the placement list of page AX (signed 16-bit) from the table at 0x1836d8 (0x3c730): allocate (0xcc6c0, tag 0x1836e0) one 21-byte record per count entry (word +0x2a of the record at dword 0x1264c8) into dword 0x1a2e84 and fill them from the 16-bit word stream. Each entry starts with its marker string (0x1836f4 is compared, 0x9d524, and a mismatch reports 0x1836fc with the entry number through the error hook); the zero words after the string are skipped, then a kind byte (+0), three coordinate words and an angle word follow. The coordinates are stored at +7, +0x9, +0xb rotated according to the view angle word 0x1a2ea4 (0x5a: +9 = -w1, +0xb = w2, +7 = w3; 0xb4: +7 = -w1, +0xb = w2, +9 = -w3; 0x10e: +9 = w1, +0xb = w2, +7 = -w3; otherwise +7 = w1, +0xb = w2, +9 = w3). The record's angle (+0x11) is the last word plus the view angle, wrapped by 0x168. */
void load_placement_list_3c790(uint32_t ax)
{
	uint32_t rec = g_placement_record;
	uint32_t p = guest_table_entry_3c730(0x001836d8u, (int32_t)(int16_t)ax);
	uint32_t base, dest, p0, p1;
	int32_t cnt;
	int16_t i;
	uint16_t mode, w1, w2, w3;

	cnt = EF_AREA(rec)->part_count;
	base = guest_fn_cc6c0_x((uint32_t)(cnt * 21), 0x001836e0u);
	EF_U32(0x001a2e84u) = base;
	for (i = 0; (int16_t)i < EF_AREA(g_placement_record)->part_count; i++) {
		if (ascii_stricmp_9d524(0x001836f4u, p) != 0u)
			guest_callptr3_x(g_gui_error_hook, 0x001836fcu, g_placement_shape_name, (uint32_t)((int32_t)i + 1));
		while (EF_U16(p) != 0u)
			p += 2u;
		while (EF_U16(p) == 0u)
			p += 2u;
		p0 = p;
		p1 = p0 + 2u;
		dest = base + (uint32_t)((int32_t)i * 21);
		EF_PART(dest)->kind = EF_U8(p0);
		mode = g_placement_angle;
		w1 = EF_U16(p1);
		w2 = EF_U16(p1 + 2u);
		w3 = EF_U16(p1 + 4u);
		if (mode == 0x5au) {
			EF_PART(dest)->y = (uint16_t)(0u - (uint32_t)w1);
			EF_PART(dest)->height = w2;
			EF_PART(dest)->x = w3;
		} else if (mode == 0xb4u) {
			EF_PART(dest)->x = (uint16_t)(0u - (uint32_t)w1);
			EF_PART(dest)->height = w2;
			EF_PART(dest)->y = (uint16_t)(0u - (uint32_t)w3);
		} else if (mode == 0x10eu) {
			EF_PART(dest)->y = w1;
			EF_PART(dest)->height = w2;
			EF_PART(dest)->x = (uint16_t)(0u - (uint32_t)w3);
		} else {
			EF_PART(dest)->x = w1;
			EF_PART(dest)->height = w2;
			EF_PART(dest)->y = w3;
		}
		p = p1 + 6u;
		EF_PART(dest)->heading = (uint16_t)(g_placement_angle + EF_U16(p));
		p += 2u;
		if ((int32_t)(int16_t)EF_PART(dest)->heading >= 0x168)
			EF_PART(dest)->heading = (uint16_t)(EF_PART(dest)->heading - 0x168u);
	}
}

/* 0x3c994, 407 bytes. Split one text line at LINE (EAX) into its four fields by overwriting the separators with zeros: name (pointer kept in 0x1a2e8c), second field (0x1a2e90), the angle number (parsed by 0x9d4cd into word 0x1a2ea4), third field (0x1a2e80) and a quoted string (0x1a2e88, the closing quote is zeroed). Every missing field (newline reached first) is reported through the error hook with 0x183728, 0x183750, 0x183778 and 0x1837a0. The angle 90, 180 or 270 selects the variant 1, 2 or 3 (0 otherwise) for 0x9de08 on the third field, whose result goes to word 0x1a2ea2. Returns the pointer after the line's newline. */
ef_addr32 parse_table_line_3c994(ef_addr32 line)
{
    ef_addr32 p = line;
    uint32_t variant;
    uint16_t angle;
    EF_U32(0x001a2e8cu) = line;
    while (EF_U8(p) != 0x20u && EF_U8(p) != 0x09u && EF_U8(p) != 0x0au)
        p++;
    if (EF_U8(p) == 0x0au)
        guest_callptr1_x(g_gui_error_hook, 0x00183728u);
    while (EF_U8(p) == 0x20u || EF_U8(p) == 0x09u) {
        EF_U8(p) = 0u;
        p++;
    }
    EF_U32(0x001a2e90u) = p;
    while (EF_U8(p) != 0x20u && EF_U8(p) != 0x09u && EF_U8(p) != 0x0au)
        p++;
    if (EF_U8(p) == 0x0au)
        guest_callptr1_x(g_gui_error_hook, 0x00183750u);
    while (EF_U8(p) == 0x20u || EF_U8(p) == 0x09u) {
        EF_U8(p) = 0u;
        p++;
    }
    g_placement_angle = (uint16_t)parse_int(p);
    while (EF_U8(p) != 0x20u && EF_U8(p) != 0x09u && EF_U8(p) != 0x0au)
        p++;
    if (EF_U8(p) == 0x0au)
        guest_callptr1_x(g_gui_error_hook, 0x00183778u);
    while (EF_U8(p) == 0x20u || EF_U8(p) == 0x09u) {
        EF_U8(p) = 0u;
        p++;
    }
    g_placement_shape_name = p;
    while (EF_U8(p) != 0x20u && EF_U8(p) != 0x09u && EF_U8(p) != 0x0au)
        p++;
    if (EF_U8(p) == 0x0au)
        guest_callptr1_x(g_gui_error_hook, 0x001837a0u);
    while (EF_U8(p) == 0x20u || EF_U8(p) == 0x09u || EF_U8(p) == 0x22u) {
        EF_U8(p) = 0u;
        p++;
    }
    EF_U32(0x001a2e88u) = p;
    while (EF_U8(p) != 0x22u)
        p++;
    EF_U8(p) = 0u;
    p++;
    while (EF_U8(p) != 0x0au)
        p++;
    angle = g_placement_angle;
    p++;
    if (angle == 0x5au)
        variant = 1u;
    else if (angle == 0xb4u)
        variant = 2u;
    else if (angle == 0x10eu)
        variant = 3u;
    else
        variant = 0u;
    g_placement_page = (int16_t)load_page_9de08(g_placement_shape_name, variant);
    return p;
}

/* 0x3cb2c, 250 bytes. Parse the placement script TEXT (EAX): normalise line endings, clear the list heads at 0x1a2e94/0x1a2e98, then for each line (0x3c994 parses it into the scratch fields at 0x1a2e80..0x1a2ea4) allocate a 0x38-byte record (pointer kept in 0x1264c8), link it at the list head and fill it from the scratch fields; finally expand the table entry and placement list named by the high word of 0x1a2ea0. */
void load_placement_script_3cb2c(ef_addr32 text)
{
	ef_addr32 cur, rec;
	uint32_t v;

	cur = text;
	normalize_script_line_endings(text);
	EF_U32(0x001a2e98u) = 0u;
	EF_U32(0x001a2e94u) = 0u;
	if (EF_U8(text) == 0u)
		return;
	do {
		cur = parse_table_line_3c994(cur);
		rec = guest_fn_cc6c0_x((uint32_t)sizeof(ef_campaign_target_area), 0x001837c8u);
		g_placement_record = rec;
		list_insert_head(rec, 0x001a2e98u, 0x001a2e94u);
		EF_AREA(rec)->name = alloc_checked_cc744(EF_U32(0x001a2e88u));
		EF_AREA(rec)->shape_name = alloc_checked_cc744(g_placement_shape_name);
		EF_AREA(rec)->position.x = (uint32_t)parse_int(EF_U32(0x001a2e8cu));
		EF_AREA(rec)->position.y = 0u;
		v = (uint32_t)parse_int(EF_U32(0x001a2e90u));
		rec = g_placement_record;
		EF_AREA(rec)->position.offset_x = 0u;
		EF_AREA(rec)->position.offset_y = 0u;
		EF_AREA(rec)->position.offset_height = 0u;
		EF_AREA(rec)->position.height = v;
		EF_AREA(rec)->angle = g_placement_angle;
		copy_table_entry_to_record(g_placement_page);
		load_placement_list_3c790((uint32_t)g_placement_page);
		EF_U32(g_placement_record + 0x2cu) = EF_U32(0x001a2e84u);
	} while (EF_U8(cur) != 0u);
}

/* 0x3d950, 210 bytes. For each of the [0x1a5a86] 26-byte trigger records at 0x12b268 whose flag test (0xa0e98 on the id word) succeeds and which is not yet marked (byte 0x1a35d8 + index): mark it, count it (0x1a5a82, 0x127d14), notify the callback at +0xa when set, remember the value at +6 in 0x1a35ac unless it is -1, and advance the cursor word 0x12b360 (wrapping at the record count). */
void scan_triggers_3d950(void)
{
    int16_t i = 0;
    if (g_trigger_count > 0) {
        do {
            uint32_t rec = (uint32_t)(int32_t)i * 0x1au;
            if ((record_flag_bit4((int16_t)EF_U16(0x0012b268u + rec)) & 0xffu) != 0u && EF_U8(0x001a35d8u + (uint32_t)(int32_t)i) == 0u) {
                uint32_t cb;
                uint32_t v;
                EF_U8(0x001a35d8u + (uint32_t)(int32_t)i) = 1u;
                g_fired_trigger_count = (uint16_t)(g_fired_trigger_count + 1u);
                EF_U32(0x00127d14u) += 1u;
                cb = EF_U32(0x0012b272u + rec);
                if (cb != 0u)
                    guest_fn_151c4(cb);
                v = EF_U32(0x0012b26eu + rec);
                if (v != 0xffffffffu)
                    g_mission_timer = v;
                g_next_trigger_index = (int16_t)((uint16_t)g_next_trigger_index + 1u);
                if (g_next_trigger_index >= g_trigger_count)
                    g_next_trigger_index = 0u;
            }
            i++;
        } while (i < g_trigger_count);
    }
}

/* 0x3c558, 93 bytes. Copy the next CR-terminated line from the input buffer to 0x1a2df0. */
void read_line_3c558(void)
{
    ef_addr32 source = EF_U32(0x001a2e6cu);
    int32_t remaining = EF_S32(0x001a2e70u);
    ef_addr32 destination = 0x001a2df0u;

    /* Text without a line break at its end leaves -1 behind, not 0. The
     * next line is then read from past the end. */
    if (remaining != 0) {
        while (--remaining != -1) {
            uint8_t c = EF_U8(source);

            if (c == 0xd)
                break;
            EF_U8(destination++) = c;
            source++;
        }
    }
    if (EF_U8(source) == 0xd)
        source++;
    if (EF_U8(source) == 0xa)
        source++;
    EF_U8(destination) = 0;
    EF_U32(0x001a2e6cu) = source;
    EF_U32(0x001a2e70u) = (uint32_t)remaining;
}

/* 0x3c94c, 69 bytes. Store a 16-bit value split over two byte planes at (row, 0x18f - column). */
void store_plane_pixel_3c94c(int16_t row, int16_t column, int16_t value)
{
    uint32_t offset = (uint32_t)((int32_t)row * 25) << 4;
    uint32_t index = 0x18fu - (uint32_t)(int32_t)column;

    EF_U8(g_active_plane_low + offset + index) = (uint8_t)value;
    EF_U8(g_active_plane_high + offset + index) = (uint8_t)((int32_t)value >> 8);
}

/* 0x3cc94, 85 bytes. Plot a pixel for each step of the string walker. */
void plot_trail_3cc94(ef_addr32 start)
{
    ef_addr32 cursor = start;
    uint32_t first;
    uint32_t second;

    normalize_script_line_endings(start);
    if (EF_U8(start) == 0)
        return;
    do {
        cursor = parse_table_line_3c994(cursor);
        first = (uint32_t)parse_int(EF_U32(0x001a2e8cu));
        second = (uint32_t)parse_int(EF_U32(0x001a2e90u));
        store_plane_pixel_3c94c((int16_t)first, (int16_t)second, g_placement_page);
    } while (EF_U8(cursor) != 0);
}

/* 0x3c6c0, 97 bytes. Copy a string into a fresh buffer and register it. */
void register_string_3c6c0(ef_addr32 text)
{
    ef_addr32 copy;

    EF_U32(0x001a2e70u) = guest_callptr_eax_ret_x(g_resource_size_hook, text);
    if (EF_U32(0x001a2e70u) == 0)
        guest_report_parser_enum_error(0x00183664u, text, 0);
    copy = arena_alloc_e2a94(EF_U32(0x001a2e70u));
    if (copy == 0)
        ui_report_missing_record(0x0018367cu);
    guest_callptr_eaxedx_x(g_resource_load_hook, text, copy);
    EF_U32(0x001a2e6cu) = copy;
    load_table_3c5b8();
    guest_fn_e2af4(copy);
}

/* 0x3c730, 56 bytes. Find a named entry in the scene or abort. */
ef_addr32 find_entry_or_abort_3c730(ef_addr32 name, int16_t page)
{
    int32_t key = lookup_name_value_a1a40(name);

    if (key != 0) {
        ef_addr32 entry = find_page_pair_a1a90(page, key);

        if (entry != 0)
            return entry;
    }
    guest_report_parser_enum_error(0x0018369cu, name, g_placement_shape_name);
    return 0;
}

/* 0x3ccec, 47 bytes. Duplicate a string into freshly allocated memory. */
ef_addr32 duplicate_string_3ccec(ef_addr32 text)
{
    uint32_t length = guest_callptr_eax_ret_x(g_resource_size_hook, text);
    ef_addr32 copy;

    if (length == 0)
        return 0;
    copy = arena_alloc_e2a94(length + 1u);
    guest_callptr_eaxedx_x(g_resource_load_hook, text, copy);
    EF_U8(copy + length) = 0;
    return copy;
}

/* 0x3c434, 10 bytes. Free the scenery name table. */
uint32_t free_scenery_names(void)
{
    return guest_fn_e2af4(g_scenery_name_table);
}

/* 0x3c768, 37 bytes. Copy byte +0 and word +2 of the table entry returned
 * by 0x3c730(0x1836c4, signed index) into the record at dword 0x1264c8,
 * at +0x0b and +0x2a. */
void copy_table_entry_to_record(int16_t index)
{
    ef_addr32 entry = guest_table_entry_3c730(0x001836c4u, (int32_t)index);
    ef_addr32 target = g_placement_record;
    EF_AREA(target)->type = EF_U8(entry);
    EF_AREA(target)->part_count = EF_U16(entry + 2u);
}

/* 0x3cd24, 26 bytes. When 0x3ccec returns a nonzero object run 0x3cc94 and
 * 0xe2af4(object); returns that result, else 0. */
uint32_t activate_object_3cc94(ef_addr32 name)
{
    uint32_t object = duplicate_string_3ccec(name);
    if (object == 0)
        return 0;
    plot_trail_3cc94(object);
    return guest_fn_e2af4(object);
}

/* 0x3cd40, 31 bytes. As 0x3cd24 with 0x3cb2c, returning dword 0x1a2e98. */
uint32_t activate_object_3cb2c(ef_addr32 name)
{
    uint32_t object = duplicate_string_3ccec(name);
    if (object == 0)
        return 0;
    load_placement_script_3cb2c(object);
    guest_fn_e2af4(object);
    return EF_U32(0x001a2e98u);
}
