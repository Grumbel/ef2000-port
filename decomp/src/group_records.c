/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text records of groups and their components. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xf260, 180 bytes. Parse one record from the text parser into the record EAX: skip the line and token, byte +0xb from the enum reader (0xe9bc), byte +0xc from the 106-name enum reader (0xec8c), dword +0xd a duplicated token, words +0x9 and +0x23 and the double +0x27 (converted from the decimal reader) and byte +0x2f from integers, then the six-field record at +0x11 after a new line; after another line and token read the entry count into word +0x48, allocate nine bytes per entry through the allocation hook at 0x121ebc into dword +0x4a and read each nine-byte entry (0xee0c). Returns 1. */
uint32_t parse_record_f260(ef_addr32 rec)
{
	double d;
	int32_t n, i;

	read_parser_line();
	read_parser_token();
	EF_BASE(rec)->side = (uint8_t)read_parser_enum();
	EF_BASE(rec)->type = (uint8_t)read_parser_enum_106_names();
	EF_BASE(rec)->name = duplicate_parser_token();
	EF_BASE(rec)->number = (int16_t)read_parser_integer();
	EF_BASE(rec)->supply = (int16_t)read_parser_integer();
	d = (double)(int32_t)read_parser_decimal();
	memcpy(&EF_BASE(rec)->weight, &d, sizeof d);
	EF_BASE(rec)->reserved_2f = (uint8_t)read_parser_integer();
	read_parser_line();
	read_parser_six_field_record(ef_guest_address(&EF_BASE(rec)->position));
	read_parser_line();
	read_parser_token();
	EF_BASE(rec)->slot_count = (int16_t)read_parser_integer();
	n = EF_BASE(rec)->slot_count;
	EF_BASE(rec)->slots = guest_callptr_eax_ret_x(g_parser_text_allocator, (uint32_t)(n * (int32_t)sizeof(ef_campaign_slot)));
	for (i = 0; i < EF_BASE(rec)->slot_count; i++)
		read_record_ee0c(ef_guest_address(EF_BASE_SLOT(rec, i)));
	return 1u;
}

/* 0xf314, 749 bytes. Parse one component record from the text parser into the record EAX (DL = parent kind byte). Byte +1 is the count; byte +0 is a name read with the 39-, 18- or 27-name reader according to the family word 0x197aba (0, 1, 2; the matching running total word 0x197ab4, 0x197ab8 or 0x197ab6 grows by the count; other families report through the error hook, format 0x180f74). Bytes +2 and +3 come from the enum readers 0xec3c and 0xece0. Family 0 reads twenty enum bytes into +0x55..+0x68 (0xeea0). Then the six-field record at +8, words +0x1c, +0x1a and +0x1e (the first must be nonzero, format 0x180fac, and the third below the first, format 0x180fd4), and word-count (+0x1c) 25-byte entries allocated through the hook at 0x121ebc into +0x20 (0xed80). After skipping tokens words +0x6e and +0x70 follow. Kinds 2, 10 and 4 with a parent of 6, 7 or 10 read byte +0x3a, a token copy in +0x3b, the six-field record at +0x3f and, except for kind 5, count entries of 21 bytes into +0x51 (0xeefc); otherwise +0x3b and +0x51 are cleared. Kinds 2, 10, 1 and 11 get a 7-byte group list in +0x74 (0xf08c). With family 0 and byte 0x121eb8 set, count 22-byte text records are read into +0x69 (0xfe4c). Dword +0x78 is cleared. Returns 1. */
uint32_t parse_component_record_f314(ef_addr32 rec, uint32_t parent)
{
	ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(rec);
	uint32_t fam, kind, i;
	int16_t cnt, lim;

	read_parser_line();
	read_parser_token();
	flight->count = (uint8_t)read_parser_integer();
	fam = EF_U16(0x00197abau);
	if (fam == 0u) {
		EF_U16(0x00197ab4u) = (uint16_t)(EF_U16(0x00197ab4u) + flight->count);
		flight->type = (uint8_t)read_parser_enum_39_names();
	} else if (fam == 1u) {
		EF_U16(0x00197ab8u) = (uint16_t)(EF_U16(0x00197ab8u) + flight->count);
		flight->type = (uint8_t)read_parser_enum_18_names();
	} else if (fam == 2u) {
		EF_U16(0x00197ab6u) = (uint16_t)(EF_U16(0x00197ab6u) + flight->count);
		flight->type = (uint8_t)read_parser_enum_27_names();
	} else {
		guest_callptr3_x(g_gui_error_hook, 0x00180f74u, 0x00197abeu, g_parser_error_context);
	}
	flight->role = (uint8_t)parse_enum_ec3c();
	flight->status = (uint8_t)read_parser_enum_10_names();
	if (EF_U16(0x00197abau) == 0u) {
		for (i = 0; i < sizeof flight->pylons; i++)
			flight->pylons[i] = (uint8_t)parse_enum_eea0();
	}
	read_parser_line();
	read_parser_six_field_record(ef_guest_address(&flight->start));
	read_parser_line();
	read_parser_token();
	flight->waypoint_count = (int16_t)read_parser_integer();
	flight->speed = (int16_t)read_parser_integer();
	flight->last_waypoint = (int16_t)read_parser_integer();
	if (flight->waypoint_count == 0u)
		guest_callptr2_x(g_gui_error_hook, 0x00180facu, g_parser_error_context);
	lim = flight->waypoint_count;
	if (flight->last_waypoint >= lim)
		guest_callptr2_x(g_gui_error_hook, 0x00180fd4u, g_parser_error_context);
	cnt = flight->waypoint_count;
	flight->waypoints = guest_callptr_eax_ret_x(g_parser_text_allocator, (uint32_t)((int32_t)cnt * 25));
	for (i = 0; (int32_t)i < flight->waypoint_count; i++)
		read_record_ed80(ef_guest_address(EF_MISSION_WAYPOINT(flight, i)));
	read_parser_line();
	read_parser_token();
	read_parser_token();
	flight->target_mission = (int16_t)read_parser_integer();
	read_parser_token();
	flight->target_flight = (int16_t)read_parser_integer();
	kind = flight->role;
	if ((kind == 2u || kind == 10u || kind == 4u) && ((parent & 0xffu) == 6u || (parent & 0xffu) == 7u || (parent & 0xffu) == 10u)) {
		read_parser_line();
		read_parser_token();
		flight->area_kind = (uint8_t)read_parser_enum_106_names();
		flight->area_name = duplicate_parser_token();
		read_parser_line();
		read_parser_six_field_record(ef_guest_address(&flight->area));
		if (flight->role == 5u) {
			flight->targets = 0u;
		} else {
			flight->targets = guest_callptr_eax_ret_x(g_parser_text_allocator, (uint32_t)flight->count * 21u);
			for (i = 0; i < flight->count; i++)
				read_record_eefc(ef_guest_address(EF_MISSION_TARGET(flight, i)));
		}
	} else {
		flight->area_name = 0u;
		flight->targets = 0u;
	}
	kind = flight->role;
	if (kind == 2u || kind == 10u || kind == 1u || kind == 11u) {
		flight->attack_route = guest_callptr_eax_ret_x(g_parser_text_allocator, 7u);
		read_group_list_f08c(flight->attack_route);
	} else {
		flight->attack_route = 0u;
	}
	if (EF_U16(0x00197abau) == 0u && EF_U8(0x00121eb8u) != 0u) {
		flight->pilots = guest_callptr_eax_ret_x(g_parser_text_allocator, (uint32_t)flight->count * 22u);
		for (i = 0; i < flight->count; i++)
			read_parser_text_record(flight->pilots + i * 0x16u);
	} else {
		flight->pilots = 0u;
	}
	flight->unit_numbers = 0u;
	return 1u;
}

/* 0xf6a8, 591 bytes. Load a text data file into the scene: EAX and EBX are guest pointers to words that receive the header and record counts, EDX and ECX are the owner arguments for the header and 0x53-byte records, the four stack words (s0..s3) are guest pointers receiving four integers and the last stack argument (ret 0x14) is the file name. Sets the allocation hook 0x121ebc to 0xe744, clears 0x121eac and the running totals 0x197ab4/0x197ab8/0x197ab6, checks the name through the size hook at 0x132ab4 (error format 0x180ffc) and opens it (0x9ccb8, error format 0x181028; handle in 0x197ab0). Then reads the header count into word EAX, flag 0x121eb8 (first keyword equals 0x181054), four integers into the stack-word destinations, optionally (second keyword equals 0x181064) the header list through 0xf198 with hook 0xe764, otherwise clears 0x1379c4. Each header record (0x1b bytes, 0xf604) is attached with 0xbc570; the second count (word EBX) 0x53-byte records parsed with 0xf260 and attached the same way (error formats 0x181078 and 0x18109c for failed allocations); a final count (word 0x1a5a8e) allocates sixteen-byte entries at 0x1a5904 filled by 0xef5c. The file is closed (0x9ce84). Returns 1. */
uint32_t load_data_file_f6a8(ef_addr32 count_a, ef_addr32 owner_a, ef_addr32 count_b, ef_addr32 owner_b,
	ef_addr32 dst0, ef_addr32 dst1, ef_addr32 dst2, ef_addr32 dst3, ef_addr32 name)
{
	uint32_t state_a[2] = { 0u, 0u };
	uint32_t i, p;

	g_parser_text_allocator = 0x0000e744u;
	g_parser_error_context = 0u;
	EF_U16(0x00197ab4u) = 0u;
	EF_U16(0x00197ab8u) = 0u;
	EF_U16(0x00197ab6u) = 0u;
	if (guest_callptr_eax_ret_x(g_resource_size_hook, name) == 0u)
		guest_callptr2_x(g_gui_error_hook, 0x00180ffcu, name);
	g_campaign_variable_handle = open_resource_9ccb8(name);
	if (g_campaign_variable_handle == 0xffffffffu)
		guest_callptr2_x(g_gui_error_hook, 0x00181028u, name);
	initialize_parser_records();
	read_parser_line();
	read_parser_token();
	EF_U16(count_a) = (uint16_t)read_parser_integer();
	read_parser_token();
	EF_U8(0x00121eb8u) = guest_strcmp(0x00197abeu, 0x00181054u) == 0u ? 1u : 0u;
	read_parser_line();
	read_parser_token();
	EF_U16(dst0) = (uint16_t)read_parser_integer();
	EF_U16(dst1) = (uint16_t)read_parser_integer();
	EF_U16(dst2) = (uint16_t)read_parser_integer();
	EF_U16(dst3) = (uint16_t)read_parser_integer();
	read_parser_token();
	release_parser_buffers();
	if (guest_strcmp(0x00197abeu, 0x00181064u) == 0u) {
		g_parser_text_allocator = 0x0000e764u;
		read_header_list_f198();
		g_parser_text_allocator = 0x0000e744u;
	} else {
		g_current_mission = 0u;
	}
	for (i = 0; (int32_t)i < (int16_t)EF_U16(count_a); i++) {
		p = guest_callptr_eax_ret_x(g_parser_text_allocator, 0x1bu);
		read_record_header_f604(p);
		if (p != 0u)
			guest_fn_bc570_x(p, owner_a, (uint32_t)(uintptr_t)&state_a[1]);
		else
			guest_callptr1_x(g_gui_error_hook, 0x00181078u);
	}
	read_parser_line();
	read_parser_token();
	EF_U16(count_b) = (uint16_t)read_parser_integer();
	for (i = 0; (int32_t)i < (int16_t)EF_U16(count_b); i++) {
		p = guest_callptr_eax_ret_x(g_parser_text_allocator, 0x53u);
		parse_record_f260(p);
		if (p != 0u)
			guest_fn_bc570_x(p, owner_b, (uint32_t)(uintptr_t)&state_a[0]);
		else
			guest_callptr1_x(g_gui_error_hook, 0x0018109cu);
	}
	read_parser_line();
	g_secondary_parser_text = 0u;
	read_parser_token();
	g_burst_zone_count = (uint16_t)read_parser_integer();
	if (g_burst_zone_count > 0) {
		g_secondary_parser_text = guest_callptr_eax_ret_x(g_parser_text_allocator, (uint32_t)(int32_t)g_burst_zone_count << 4);
		for (i = 0; (int32_t)i < g_burst_zone_count; i++)
			fill_random_ef5c(g_secondary_parser_text + i * 16u);
	}
	close_request_9ce84(g_campaign_variable_handle);
	return 1u;
}

/* 0xfcf4, 343 bytes. Parse one record from the text parser into the record EAX: skip line and token, byte +0xb from the two-family enum reader (0xea0c) selects the name reader for byte +0xc (0 the 39-name, 1 the 18-name, 2 the 27-name list; anything else reports the unknown name through the error hook, format 0x18113c with 0x197abe and dword 0x121eac), byte +0xd the 10-name enum, byte +0xe an enum, dword +0xf a duplicated token, then integers: word +0x13 (overwritten by the running counter word 0x121ea6), bytes +0x15 and +0x16, words +0x17, +0x29, +0x2b, +0x2d, +0x2f, +0x19, +0x1b, +0x1d, +0x1f, +0x21, +0x23, +0x25, +0x27, three reads into +0x31 (the last wins) and +0x51. Word +0x53 is cleared, the text record whose pointer is dword +0x4d is parsed (0xfe4c) and the six-field record at +0x3b is read. Returns 1. */
uint32_t parse_record_fcf4(ef_addr32 rec)
{
	uint32_t kind;
	uint16_t counter;

	read_parser_line();
	read_parser_token();
	kind = read_parser_enum_two_families() & 0xffu;
	EF_MOBILE(rec)->kind = (uint8_t)kind;
	switch (kind) {
	case 0:
		EF_MOBILE(rec)->type = (uint8_t)read_parser_enum_39_names();
		break;
	case 1:
		EF_MOBILE(rec)->type = (uint8_t)read_parser_enum_18_names();
		break;
	case 2:
		EF_MOBILE(rec)->type = (uint8_t)read_parser_enum_27_names();
		break;
	default:
		guest_callptr3_x(g_gui_error_hook, 0x0018113cu, 0x00197abeu, g_parser_error_context);
		break;
	}
	EF_MOBILE(rec)->status = (uint8_t)read_parser_enum_10_names();
	EF_MOBILE(rec)->side = (uint8_t)read_parser_enum();
	EF_MOBILE(rec)->name = duplicate_parser_token();
	EF_MOBILE(rec)->number = (uint16_t)read_parser_integer();
	counter = g_campaign_mobile_index;
	EF_MOBILE(rec)->number = counter;
	g_campaign_mobile_index = (uint16_t)(counter + 1u);
	EF_MOBILE(rec)->health = (uint8_t)read_parser_integer();
	EF_MOBILE(rec)->repair = (uint8_t)read_parser_integer();
	EF_MOBILE(rec)->mission_count = (uint16_t)read_parser_integer();
	EF_MOBILE(rec)->positions[0] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->positions[1] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->positions[2] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->positions[3] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->missions[0] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->missions[1] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->missions[2] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->missions[3] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->flights[0] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->flights[1] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->flights[2] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->flights[3] = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->base = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->base = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->base = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->weapon_load = (int16_t)read_parser_integer();
	EF_MOBILE(rec)->reserved_53 = 0u;
	read_parser_text_record(EF_MOBILE(rec)->pilot);
	read_parser_six_field_record(ef_guest_address(&EF_MOBILE(rec)->position));
	return 1u;
}

/* 0xfecc, 231 bytes. Load a resource of group records: NAME (EBX) is checked with the size hook 0x132ab4 and opened (0x9ccb8, kept in 0x197ab0), reporting through the error hook 0x132a74 when either fails. After the setup calls 0xe7dc, 0xe810 and 0xe89c the record count from 0xe95c is stored to *COUNTP (EAX); each of the records is allocated with the hook at 0x121ebc (initially 0xe764, 0x24 bytes), initialised with 0xfc54 and filled with 0xbc570(record, ARG = EDX, local state), or reported with 0xcd12e when the allocation failed. The handle is closed with 0x9ce84; returns 1. */
uint32_t load_group_records_fecc(ef_addr32 countp, uint32_t arg, ef_addr32 name)
{
    uint32_t state = 0u;
    int32_t i;
    g_parser_text_allocator = 0xe764u;
    g_parser_error_context = 0u;
    if (guest_callptr_eax_ret_x(g_resource_size_hook, name) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00181174u, name);
    g_campaign_variable_handle = open_resource_9ccb8(name);
    if (g_campaign_variable_handle == 0xffffffffu)
        guest_callptr2_x(g_gui_error_hook, 0x001811a0u, name);
    initialize_parser_records();
    read_parser_line();
    read_parser_token();
    EF_U32(countp) = read_parser_integer();
    for (i = 0; i < (int32_t)EF_U32(countp); i++) {
        ef_addr32 p = guest_callptr_eax_ret_x(g_parser_text_allocator, 0x24u);
        if (p == 0u)
            guest_callptr3_x(g_gui_error_hook, 0x001811ccu, 0x24u, (uint32_t)i);
        read_group_header_fc54(p);
        if (p != 0u)
            guest_fn_bc570_x(p, arg, ef_guest_address(&state));
        else
            guest_fn_cd12e(0x001811f8u, 0u, 0u);
    }
    close_request_9ce84(g_campaign_variable_handle);
    return 1u;
}

/* 0x10f70, 164 bytes. Is the point INDEX (DL) of the 6-byte point list at BASE (EAX; words at +0x18, +0x1a hold y and x) inside the current script window? When byte 0x121ec6 is clear, orient the pair with the mode from the unit of word 0x1f8ec0 (0xa1858, then 0x10f28) and test it strictly inside the rectangle at 0xcd29c (left +0, right +6, top +4, bottom +0xa); otherwise it must equal the cursor words 0x197c24/0x197c26. */
uint8_t point_in_window_10f70(ef_addr32 base, uint32_t index)
{
    uint32_t v[2];
    ef_addr32 p = base + (index & 0xffu) * 6u;
    ef_addr32 r;
    int16_t x, y;
    v[0] = EF_U16(p + 0x18u);
    v[1] = EF_U16(p + 0x1au);
    if (g_hit_on_mapped_object == 0u) {
        uint32_t mode = record_flag_bits56((int16_t)EF_S16(0x001f8ec2u));
        transform_runtime_word_pair((uint16_t)(int16_t)mode, ef_guest_address(&v[1]), ef_guest_address(&v[0]));
        r = script_cursor_data_cd29c();
        x = (int16_t)v[1];
        y = (int16_t)v[0];
        if (x > (int16_t)EF_U16(r) && x < (int16_t)EF_U16(r + 6u)
            && y > (int16_t)EF_U16(r + 4u) && y < (int16_t)EF_U16(r + 0xau))
            return 1u;
        return 0u;
    }
    if ((int16_t)v[1] == g_runtime_residual_x && (int16_t)v[0] == g_runtime_residual_y)
        return 1u;
    return 0u;
}

/* 0x11014, 216 bytes. Find the entry of OBJ's list (count word at +0x2a, pointer at +0x2c, 21-byte entries with the word pair at +7/+9) that matches the cursor: with the runtime view active (0x125847 set, 0x121ec6 clear) the pair is transformed for the current orientation and tested against the window at the script cursor data, otherwise it is compared with the saved point 0x197c24/0x197c26. Returns the entry index, 0 when none matches. */
uint32_t find_entry_at_cursor_11014(ef_addr32 obj)
{
    uint16_t orient = 0u;
    uint32_t win = 0u;
    int16_t i;
    if (g_flight_world_active != 0u && g_hit_on_mapped_object == 0u) {
        orient = record_flag_bits56((int16_t)EF_U16(0x001f8ec2u));
        win = script_cursor_data_cd29c();
    }
    for (i = 0; i < (int16_t)EF_U16(obj + 0x2au); i++) {
        uint32_t e = EF_U32(obj + 0x2cu) + (uint32_t)(int32_t)i * 0x15u;
        uint32_t px = EF_U16(e + 7u);
        uint32_t py = EF_U16(e + 9u);
        if (g_flight_world_active != 0u && g_hit_on_mapped_object == 0u) {
            transform_runtime_word_pair(orient, (uint32_t)(uintptr_t)&px, (uint32_t)(uintptr_t)&py);
            if ((int16_t)px > (int16_t)EF_U16(win) && (int16_t)px < (int16_t)EF_U16(win + 6u)
                && (int16_t)py > (int16_t)EF_U16(win + 4u) && (int16_t)py < (int16_t)EF_U16(win + 0xau))
                return (uint32_t)(int32_t)i;
        } else if ((uint16_t)px == (uint16_t)g_runtime_residual_x && (uint16_t)py == (uint16_t)g_runtime_residual_y) {
            return (uint32_t)(int32_t)i;
        }
    }
    return 0u;
}

/* 0xf604, 163 bytes. Read a record header and its list of 124-byte sub-records. */
uint32_t read_record_header_f604(ef_addr32 record)
{
    uint32_t count;
    uint32_t i = 0;
    uint32_t offset = 0;

    read_parser_line();
    read_parser_token();
    EF_MISSION(record)->kind = (uint8_t)read_parser_enum_two_families();
    EF_U16(0x00197abau) = EF_MISSION(record)->kind;
    EF_MISSION(record)->side = (uint8_t)read_parser_enum();
    EF_MISSION(record)->type = (uint8_t)read_parser_enum_30_names();
    EF_U16(0x00197abcu) = EF_MISSION(record)->type;
    EF_MISSION(record)->status = (uint8_t)read_parser_enum_10_names();
    EF_MISSION(record)->base = (int16_t)read_parser_integer();
    EF_MISSION(record)->number = (int16_t)read_parser_integer();
    count = (uint32_t)read_parser_integer() & 0xffu;
    EF_MISSION(record)->flight_count = (uint8_t)count;
    EF_MISSION(record)->flights = guest_allocate_parser_text(count * 124u, count);
    while (i < EF_MISSION(record)->flight_count) {
        i++;
        guest_fn_f314(EF_MISSION(record)->flights + offset, EF_MISSION(record)->type);
        offset += 0x7cu;
    }
    return 1;
}

/* 0xfb10, 187 bytes. Read a list of 25-byte points and clamp the inner ones into 12..387. */
uint32_t read_point_list_fb10(ef_addr32 list)
{
    int32_t count;
    int32_t i = 0;
    uint32_t offset = 0;

    read_parser_line();
    read_parser_token();
    count = (int16_t)read_parser_integer();
    EF_U16(list) = (uint16_t)count;
    EF_U32(list + 2u) = guest_allocate_parser_text((uint32_t)(count * 25), 0);
    if (EF_U32(list + 2u) == 0)
        guest_report_parser_enum_error(0x001810c0u, (uint32_t)(int32_t)(int16_t)EF_U16(list), g_parser_error_context);
    while (i < (int16_t)EF_U16(list)) {
        ef_addr32 point = EF_U32(list + 2u) + offset;

        guest_fn_ed80(point);
        if (i > 0 && i != (int16_t)EF_U16(list) - 1) {
            if (0x183 < EF_S32(point))
                EF_U32(point) = 0x183;
            else if (0xc > EF_S32(point))
                EF_U32(point) = 0xc;
            point = EF_U32(list + 2u) + offset;
            if (0x183 < EF_S32(point + 4u))
                EF_U32(point + 4u) = 0x183;
            else if (0xc > EF_S32(point + 4u))
                EF_U32(point + 4u) = 0xc;
        }
        offset += 0x19u;
        i++;
    }
    return 1;
}

/* 0xfbcc, 136 bytes. Read a header and its list of point lists. */
uint32_t read_polyline_list_fbcc(ef_addr32 record)
{
    int32_t i = 0;
    uint32_t offset = 0;

    read_parser_line();
    read_parser_token();
    read_parser_token();
    EF_U16(record + 4u) = (uint16_t)read_parser_integer();
    EF_U16(record) = (uint16_t)read_parser_integer();
    EF_U16(record + 2u) = (uint16_t)read_parser_integer();
    EF_U32(record + 6u) = guest_allocate_parser_text((uint32_t)(((int32_t)EF_U32(record + 2u) >> 16) * 6), 0);
    if (EF_U32(record + 6u) == 0)
        guest_fatal_arg(0x001810ecu, EF_U32(record + 2u) >> 16);
    while (i < ((int32_t)EF_U32(record + 2u) >> 16)) {
        ef_addr32 entry = EF_U32(record + 6u) + offset;

        i++;
        read_point_list_fb10(entry);
        offset += 6u;
    }
    return 1;
}

/* 0xfc54, 159 bytes. Read a group header and its list of 10-byte polyline records. */
uint32_t read_group_header_fc54(ef_addr32 group)
{
    int32_t i = 0;
    uint32_t offset = 0;

    read_parser_line();
    read_parser_token();
    EF_U8(group + 0x1bu) = (uint8_t)read_parser_enum_106_names();
    EF_U16(group + 0x1cu) = (uint16_t)read_parser_integer();
    /* ORIGINAL BUG: the byte at +0x1b is overwritten by the next number. */
    EF_U8(group + 0x1bu) = (uint8_t)read_parser_integer();
    EF_U16(group + 0x1eu) = (uint16_t)read_parser_integer();
    read_parser_line();
    read_parser_six_field_record(group + 9u);
    EF_U32(group + 0x20u) = guest_allocate_parser_text((uint32_t)(((int32_t)EF_U32(group + 0x1cu) >> 16) * 10), 0);
    if (EF_U32(group + 0x20u) == 0)
        guest_report_parser_enum_error(0x0018110cu, EF_U32(group + 0x1cu) >> 16, g_parser_error_context);
    while (i < ((int32_t)EF_U32(group + 0x1cu) >> 16)) {
        ef_addr32 entry = EF_U32(group + 0x20u) + offset;

        i++;
        read_polyline_list_fbcc(entry);
        offset += 0xau;
    }
    return 1;
}
