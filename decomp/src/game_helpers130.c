/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/archive_context.h"

/* Sub-record initialisation and area list dump. */

/* Draft call recipe: use a compiled C target directly when its confirmed signature matches the call. */

/* 0xb4fb4, 391 bytes. Initialise the sub-records (0x7c bytes each, count at +0x12, array at +0x13) of an object from a template: allocate each one's 0x19-byte state block, copy the template's position and extent words, and clear the remaining fields. */
void init_sub_records_b4fb4(ef_addr32 obj, ef_addr32 tmpl)
{
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(obj + 0x12u); i++) {
        uint32_t off = (uint32_t)((int32_t)i * 0x7c);
        ef_addr32 block;

        EF_U16(EF_U32(obj + 0x13u) + off + 0x1cu) = 1;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x1au) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x1eu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x20u) = guest_alloc_fmt_cc6c0(0x19u, 0x0018e8d0u, 0x19u);
        block = EF_U32(EF_U32(obj + 0x13u) + off + 0x20u);
        EF_U32(block) = EF_U32(tmpl + 0x11u);
        block = EF_U32(EF_U32(obj + 0x13u) + off + 0x20u);
        EF_U32(block + 4u) = EF_U32(tmpl + 0x15u);
        block = EF_U32(EF_U32(obj + 0x13u) + off + 0x20u);
        EF_U16(block + 8u) = EF_U16(tmpl + 0x1du);
        block = EF_U32(EF_U32(obj + 0x13u) + off + 0x20u);
        EF_U16(block + 0xau) = EF_U16(tmpl + 0x1fu);
        block = EF_U32(EF_U32(obj + 0x13u) + off + 0x20u);
        EF_U16(block + 0xcu) = 0;
        EF_U16(block + 0xeu) = 0;
        EF_U16(block + 0x10u) = 0;
        EF_U16(block + 0x12u) = 0;
        EF_U16(block + 0x14u) = 0;
        EF_U16(block + 0x16u) = 0;
        EF_U8(block + 0x18u) = 0x0d;
        EF_U8(EF_U32(obj + 0x13u) + off + 0x3au) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x3bu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x3fu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x43u) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x47u) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x4bu) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x4du) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x4fu) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x51u) = 0;
        EF_U8(EF_U32(obj + 0x13u) + off + 0x6du) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x6eu) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x70u) = 0;
        EF_U16(EF_U32(obj + 0x13u) + off + 0x72u) = 0;
        EF_U32(EF_U32(obj + 0x13u) + off + 0x74u) = 0;
    }
}

/* Clamp a coordinate to 0..0x18f. */
static int32_t clamp_screen_b31f0(int32_t v)
{
    if (v > 0x18f)
        v = 0x18f;
    if (v < 0)
        v = 0;
    return v;
}

/* 0xb31f0, 388 bytes. Dump the area list: the number of matching entries (type 0x14 whose first byte pairs with the entry's kind), then each match's clamped box (x-12, y+12, x+12, y-12) from the extent record behind +0x13. */
void dump_area_list_b31f0(ef_addr32 list_holder, uint32_t handle)
{
    ef_addr32 node;
    int16_t count = 0;

    for (node = EF_U32(list_holder); node != 0; node = EF_U32(node + 4u)) {
        if (EF_U8(node + 0xau) == 0x14
            && (uint16_t)pair_matches_cc81c(EF_U8(node + 9u), EF_U8(EF_U32(node + 0x13u))) != 0)
            count++;
    }
    print_to_handle_b1bb0(handle, 0x0018e5b0u, (int32_t)count);
    for (node = EF_U32(list_holder); node != 0; node = EF_U32(node + 4u)) {
        if (EF_U8(node + 0xau) == 0x14
            && (uint16_t)pair_matches_cc81c(EF_U8(node + 9u), EF_U8(EF_U32(node + 0x13u))) != 0) {
            ef_addr32 ext = EF_U32(EF_U32(node + 0x13u) + 0x20u);
            int32_t x = EF_S32(ext);
            int32_t y = EF_S32(ext + 4u);
            print_to_handle_b1bb0(handle, 0x0018e5bcu, clamp_screen_b31f0(x - 0xc), clamp_screen_b31f0(y + 0xc),
                                  clamp_screen_b31f0(x + 0xc), clamp_screen_b31f0(y - 0xc));
        }
    }
}

/* 0xb3168, 136 bytes. (ret 0x14) Write a debug dump to the file NAME (EAX): the list LIST (EDX; first node at +0, links at +4) with header text from 0xb3374, the window words S1..S4 (low halves, signed) and the word S0 for the point list POINTS (ECX), then the area list of LIST; EDX/EBX of 0xb2d04 are passed through. The file is closed afterwards. */
void dump_lists_to_file_b3168(ef_addr32 name, ef_addr32 list, uint32_t e, ef_addr32 points,
                              uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4)
{
    int32_t handle = open_slot_a7948(name);
    ef_addr32 header = report_message_b3374(0x0018e56cu);

    dump_list_b2d04(list, e, (uint32_t)handle, header, (uint32_t)(int32_t)(int16_t)s1,
                    (uint32_t)(int32_t)(int16_t)s2, (uint32_t)(int32_t)(int16_t)s3,
                    (uint32_t)(int32_t)(int16_t)s4);
    guest_fn_cc768(header);
    dump_point_list_b2e28((uint32_t)handle, points, (int16_t)s0, 0x0018e590u);
    dump_area_list_b31f0(list, (uint32_t)handle);
    close_handle_a7990((uint32_t)handle);
}

/* 0xbfb88, 336 bytes. Test whether the record OBJ (byte +0xb is its side, dwords +0xf/+0x13 and +0x11/+0x15 two positions, the high words of the first pair index a cell) falls inside a box: a base size (12 or 36 wide, 12 or 24 high, depending on the side) is shifted by the bytes 0x1a364b (when 0x1a364c is set; scaled by 1/3 above 0x46 or below 0x1e) and 0x1264e2 (9 - value), in opposite directions for the two sides. HEAD (EBX) is the cell list for 0xbfb2c and B (EDX) for 0xfba6c. Returns 1 when the cell count exceeds the box width and the match count is below its height. */
uint32_t position_in_box_bfb88(ef_addr32 obj, ef_addr32 b, ef_addr32 head)
{
    int32_t width = 0xc;
    int32_t height = 0xc;
    int32_t shift;
    int32_t half;
    int32_t extra;
    int16_t cells;
    int16_t matches;
    uint32_t first_side = (uint32_t)EF_U8(obj + 0xbu);

    if (first_side != 1u) {
        width = 0x24;
        height = 0x18;
    }
    if (g_performance_display != 0u) {
        int32_t level = (int32_t)g_performance_value;

        shift = 0;
        if (level >= 0x46)
            shift = (level - 0x46) / 3;
        level = (int32_t)g_performance_value;
        if (level <= 0x1e)
            shift = -(0x1e - level) / 3;
        half = (int32_t)(int16_t)shift;
        half = half / 2;
        if (EF_U8(obj + 0xbu) != 1u) {
            width -= shift;
            height = (int32_t)(int16_t)height - half;
        } else {
            width += shift;
            height = (int32_t)(int16_t)height + half;
        }
    }
    extra = 9 - (int32_t)g_combat_skill_level;
    half = extra / 2;
    if (EF_U8(obj + 0xbu) != 1u) {
        width -= extra;
        height = (int32_t)(int16_t)height - half;
    } else {
        width += extra;
        height = (int32_t)(int16_t)height + half;
    }
    cells = (int16_t)count_records_at_cell_bfb2c((int16_t)((int32_t)EF_U32(obj + 0xfu) >> 16),
                                                 (int16_t)((int32_t)EF_U32(obj + 0x13u) >> 16), head);
    matches = (int16_t)count_matching_entries_fba6c(EF_U32(obj + 0x11u), EF_U32(obj + 0x15u), b);
    return (int16_t)width > cells && matches < (int16_t)height;
}

/* 0xc1034, 142 bytes. For each index 0..count-1 of the object list LIST (count from 0xbc5d0), when a node of kind 0x19 exists for that index (0xcc51c) the running value (EDI, initially DI) is replaced by the result of 0xc1210, called with the sign-extended running value, the index byte, BP and LIST in registers and ARG4 plus five stack arguments. Returns the running value. */
uint32_t loop_objects_c1034(int32_t di, uint32_t bp, ef_addr32 list, uint32_t arg4, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5)
{
    uint32_t value = (uint32_t)di;
    int16_t count = (int16_t)guest_fn_bc5d0_x(list);
    int16_t i;

    for (i = 0; i < count; i++) {
        if ((uint16_t)find_node_matching_cc51c((uint32_t)(int32_t)i, list, 0x19u) != 0u)
            value = create_group_requests_c1210((int16_t)value, (uint8_t)i, bp, list, arg4, s1, s2, s3, s4, s5);
    }
    return value;
}

/* 0x418c4, 210 bytes. When the input-state copy (0xd530) leaves its flag byte zero and either 0x19769a or 0x126576 is set, walk the OBJ records (count word +0x1c, array at +0x20, stride 0x19): store each record's first word and 0x190 minus its word at +4 into the 5-byte table at 0x1a4aa0 (+0 previous record's byte at +0x18, +1/+3 the two words) and call 0x4161c with ARG, the index, the byte, the word and the second value. */
void draw_segment_records_418c4(ef_addr32 obj, int16_t arg)
{
    uint16_t input_a;
    uint16_t input_b;
    uint8_t flag;
    int16_t i;
    int16_t count;

    copy_runtime_input_state(ef_guest_address(&input_a), ef_guest_address(&input_b),
                             ef_guest_address(&flag));
    if (flag != 0u)
        return;
    if ((uint16_t)g_target_window_open == 0u && g_campaign_step_state == 0u)
        return;
    count = EF_S16(obj + 0x1cu);
    g_war_marker_count = (uint16_t)count;
    if (EF_U32(obj + 0x20u) == 0u || count <= 0)
        return;
    for (i = 0; i < count; i = (int16_t)(i + 1)) {
        uint32_t rec = EF_U32(obj + 0x20u) + (uint32_t)((int32_t)i * 0x19);
        uint16_t first = EF_U16(rec);
        uint16_t second = (uint16_t)(0x190u - EF_U16(rec + 4u));
        uint32_t slot = 0x001a4aa0u + (uint32_t)((int32_t)i * 5);
        uint8_t byte;

        EF_U16(slot + 1u) = first;
        EF_U16(slot + 3u) = second;
        if (i > 0)
            byte = EF_U8(EF_U32(obj + 0x20u) + (uint32_t)(((int32_t)i - 1) * 0x19) + 0x18u);
        else
            byte = EF_U8(EF_U32(obj + 0x20u) + 0x18u);
        EF_U8(slot) = byte;
        guest_fn_4161c((int32_t)arg, (int32_t)i, byte, (int16_t)first, (int16_t)second);
        count = EF_S16(obj + 0x1cu);
    }
}

/* 0xbfa58, 212 bytes. Walk the list whose head pointer is at HEAD (next at +4); for each node of type 0x31 (byte +0xc) with sign word +0x4e equal to 1 and count byte +0x32 above 4, create a slot record (0xfc0ec), and if fit_slot_record_bdbf8 accepts it call 0xbe59c with the node and the arguments, replacing VALUE with its result; the slot record is then freed (0xb16c0). Returns VALUE. */
uint16_t scan_nodes_bfa58(uint16_t value, ef_addr32 head, uint32_t arg_b, uint32_t arg_c, uint32_t s1, uint32_t s2, uint32_t s3)
{
    uint32_t node = EF_U32(head);

    while (node != 0u) {
        if (EF_U8(node + 0xcu) == 0x31u && ((int32_t)EF_U32(node + 0x4eu) >> 16) == 1 &&
            EF_U8(node + 0x32u) > 4u) {
            int32_t hi = (int32_t)(int16_t)value;
            uint32_t rec = create_slot_record_fc0ec(EF_U8(node + 0xbu), 1u);

            if ((uint16_t)fit_slot_record_bdbf8(rec, node, (int16_t)hi, s2, s3) != 0u)
                value = create_request_mission_be59c(rec, 0u, 0u, node, (uint32_t)hi, 0u, 1u, arg_c, s1, 0u, s2, head, arg_b, 0u, s3);
            free_entry_array_b16c0(rec);
        }
        node = EF_U32(node + 4u);
    }
    return value;
}

/* 0xb3084, 226 bytes. (ret 0x1c) Write CAMPAIGN.CG: the difficulty and
 * performance, the WORLD_STATUS line, then the target areas, the mobiles, the
 * sides and the territory map, each under a header from 0xb3374. */
void dump_state_b3084(ef_addr32 name, ef_addr32 targets, ef_addr32 mobiles, uint32_t sides,
                      ef_addr32 territory, uint32_t day, uint32_t hour, uint32_t minute,
                      uint32_t orientation_kind, uint32_t orientation_spread,
                      uint32_t orientation_heading)
{
    int32_t handle = open_slot_a7948(name);
    ef_addr32 header;

    print_status_lines_b1bf8((uint32_t)handle);
    print_to_handle_b1bb0((uint32_t)handle, 0x0018e4fcu, (int32_t)(int16_t)day, (int32_t)(int16_t)hour,
                          (int32_t)(int16_t)minute, (int32_t)(int16_t)orientation_kind,
                          (int32_t)(int16_t)orientation_spread, (int32_t)(int16_t)orientation_heading);
    header = report_message_b3374(0x0018e524u);
    dump_group_list_b3038(targets, (uint32_t)handle, header);
    guest_fn_cc768(header);
    header = report_message_b3374(0x0018e534u);
    dump_entry_list_b1c34(mobiles, (uint32_t)handle, header);
    guest_fn_cc768(header);
    header = report_message_b3374(0x0018e544u);
    guest_fn_b3648(sides, (uint32_t)handle, header);
    guest_fn_cc768(header);
    header = report_message_b3374(0x0018e558u);
    dump_buffer_b3580(territory, (uint32_t)handle, header);
    guest_fn_cc768(header);
    close_handle_a7990((uint32_t)handle);
}

/* 0xdb32c, 244 bytes. Parse one text line of the parameter file at the cursor 0x425af8 (split at LF/NUL; as in the 15 sibling readers the byte before the terminator is cleared too): scan a word plus three integers, append a suffix string, store the word value at 0x425bb8, then rotate a point by the two angles (the integers scaled from degrees by 1/360 of a full turn, 16-bit) and store the resulting words at 0x425bb2, 0x425bb4 and 0x425bb0. */
void parse_angle_line_db32c(void)
{
    char text[0x14];
    int16_t pt[2];
    int32_t a18;
    int32_t a1c;
    int32_t a20;
    ef_addr32 start = g_env_script_cursor;
    ef_addr32 end = start;
    int16_t saved;

    while (EF_U8(end) != 0u && EF_U8(end) != 10u)
        ++end;
    EF_U8(end) = 0u;
    ++end;
    EF_U8(end - 2u) = 0u;
    g_env_script_cursor = end;
    sscanf_df26f(0u, 0u, 0u, 0u, start, 0x00190328u, (uint32_t)(uintptr_t)text, (uint32_t)(uintptr_t)&a20,
                 (uint32_t)(uintptr_t)&a1c, (uint32_t)(uintptr_t)&a18);
    strcat_9ca57(ef_guest_address(text), 0x00190324u);
    g_heavenly_shape = load_shape_de864(ef_guest_address(text));
    load_sincos_dc7bc((uint32_t)((int32_t)((uint32_t)a18 << 16) / 0x168) & 0xffffu);
    rotate_point_dc7e4(ef_guest_address(pt), (int16_t)a20, 0);
    load_sincos_dc7bc((uint32_t)((int32_t)((uint32_t)a1c << 16) / 0x168) & 0xffffu);
    saved = pt[1];
    rotate_point_dc7e4(ef_guest_address(pt), 0, pt[0]);
    EF_U16(0x425bb2u) = (uint16_t)pt[0];
    g_heavenly_value2 = (uint16_t)saved;
    g_heavenly_value3 = (uint16_t)pt[1];
}

/* 0x4e204, 347 bytes. Pick a target at the screen point (X, Y) for the slot byte at 0x1a559f: unless its state byte (0x1a5672 + slot) is 8 (done) or the latch 0x1a5709 is already set, set the state to 0x12 (state 5 first clears the latch) and scan the list at 0x137960 for type-0x10 nodes accepted by 0xcc22c whose box words (+8, 0x190 - +0xc of the record at +0x13) are within 7 of the point; the last match's words and its value (a word at +0x55 of the record at +0x20, times 100) are stored in the slot's tables (0x1a55a2, 0x1a55d6, 0x1a560a), the state becomes 5 and the latch is set. */
void pick_target_at_4e204(int16_t x, int16_t y)
{
    uint32_t node = g_group_list_head;
    uint32_t slot = g_route_selected_slot;
    int32_t value = 0;
    uint32_t found_x = 0u;
    uint32_t found_y = 0u;

    if (EF_U8(0x001a5672u + slot) == 8u)
        return;
    if (EF_U8(0x001a5672u + slot) == 5u)
        EF_U8(0x001a5709u) = 0u;
    EF_U8(0x001a5672u + g_route_selected_slot) = 0x12u;
    if (EF_U8(0x001a5709u) == 1u)
        return;
    for (; node != 0u; node = EF_U32(node + 4u)) {
        if (EF_U8(node + 0xau) == 0x10u
            && (uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 0xbu), 0x00137980u) != 0u) {
            ef_addr32 ext = EF_U32(node + 0x13u);
            int16_t bx = EF_S16(ext + 8u);
            int16_t by = (int16_t)(0x190u - EF_U16(ext + 0xcu));

            if (x > (int32_t)bx - 7 && x < (int32_t)bx + 7 && y > (int32_t)by - 7 && y < (int32_t)by + 7) {
                value = ((int32_t)EF_U32(EF_U32(ext + 0x20u) + 0x55u) >> 16) * 100;
                found_x = (uint16_t)bx;
                found_y = (uint16_t)by;
            }
        }
    }
    if ((uint16_t)found_x == 0u && (uint16_t)found_y == 0u)
        return;
    slot = g_route_selected_slot;
    EF_U16(0x001a55a2u + slot * 2u) = (uint16_t)found_x;
    EF_U16(0x001a55d6u + g_route_selected_slot * 2u) = (uint16_t)found_y;
    EF_U8(0x001a5672u + g_route_selected_slot) = 5u;
    EF_U32(0x001a560au + g_route_selected_slot * 4u) = (uint32_t)value;
    EF_U8(0x001a5709u) = 1u;
}

/* 0xcfde4, 381 bytes. Intersect the ray ORIGIN + t*DIR (three dwords each) with the plane record PLANE (signed words: point at +0, normal at +0x2a..+0x2e, offset at +0x30, basis words from +0x32, polygon at +0x3e). The ray parameter is a fixed-point quotient (shifts from the bytes 0x15b7c8 and 0x15b7c9); when the plane is not parallel to the ray the hit point is stored at OUT and the hit is projected onto the basis and tested with 0xcf960. Returns 1 when that test succeeds, else 0. */
uint8_t ray_hits_plane_cfde4(ef_addr32 out, ef_addr32 dir, ef_addr32 origin, ef_addr32 plane)
{
    int32_t pa = EF_S16(plane + 0x2cu);
    int32_t pb = EF_S16(plane + 0x2au);
    int32_t pc = EF_S16(plane + 0x2eu);
    int32_t denom = (int32_t)((uint32_t)EF_S32(dir + 4u) * (uint32_t)pa + (uint32_t)EF_S32(dir) * (uint32_t)pb
                              + (uint32_t)EF_S32(dir + 8u) * (uint32_t)pc);
    int32_t numer;
    int32_t t;
    int32_t relx;
    int32_t rely;
    int32_t relz;
    int32_t u;
    int32_t v;

    denom >>= (EF_U8(0x0015b7c8u) & 31u);
    if (denom == 0)
        return 0;
    numer = (int32_t)((uint32_t)EF_S32(origin + 4u) * (uint32_t)pa + (uint32_t)pb * (uint32_t)EF_S32(origin)
                      + (uint32_t)pc * (uint32_t)EF_S32(origin + 8u)
                      + ((uint32_t)(int32_t)EF_S16(plane + 0x30u) << 15));
    t = numer / denom;
    {
        uint32_t sh = EF_U8(0x0015b7c9u) & 31u;

        EF_S32(out) = EF_S32(origin) - ((int32_t)((uint32_t)EF_S32(dir) * (uint32_t)t) >> sh);
        EF_S32(out + 4u) = EF_S32(origin + 4u) - ((int32_t)((uint32_t)EF_S32(dir + 4u) * (uint32_t)t) >> sh);
        EF_S32(out + 8u) = EF_S32(origin + 8u) - ((int32_t)((uint32_t)EF_S32(dir + 8u) * (uint32_t)t) >> sh);
    }
    relx = EF_S32(out) - EF_S16(plane);
    rely = EF_S32(out + 4u) - EF_S16(plane + 2u);
    relz = EF_S32(out + 8u) - EF_S16(plane + 4u);
    u = (int32_t)((uint32_t)rely * (uint32_t)(int32_t)EF_S16(plane + 0x34u)
                  + (uint32_t)EF_S16(plane + 0x32u) * (uint32_t)relx
                  + (uint32_t)relz * (uint32_t)(int32_t)EF_S16(plane + 0x36u));
    v = (int32_t)((uint32_t)EF_S16(plane + 0x3au) * (uint32_t)rely
                  + (uint32_t)EF_S16(plane + 0x38u) * (uint32_t)relx
                  + (uint32_t)EF_S16(plane + 0x3cu) * (uint32_t)relz);
    v = -v;
    return point_in_triangle_cf960(plane + 0x3eu, u >> 15, v >> 15) != 0u ? 1u : 0u;
}

/* 0xcaa28, 392 bytes. Initialise every node of the list whose head pointer is at HEAD (next at +4): when 0x137992 or 0x137994 is set swap the dwords at +0x1a and +0x1e, pick the words +0x32/+0x34 (random 1000..5000 for node types 0x31, 0x49, 0x0b, 0x56, else 1000/500), the word +0x28 from 0xca9fc and the byte +0xa from TABLE_A at the cell index (y/10*0x28 + x/10, y = 0x190 - dword +0x1a, x = dword +0x16); then always clear +0x30/+0x36, set the byte +9 from TABLE_B at the same index and reset the sub-records (count word +0x2a, array at +0x2c, stride 0x15: weight byte +6 from 0xcbd30, byte +5 = 100 when 0x137992 is set, dword +1 and byte +0x14 cleared). */
void init_nodes_from_grids_caa28(ef_addr32 head, ef_addr32 table_a, ef_addr32 table_b)
{
    ef_addr32 node;

    for (node = EF_U32(head); node != 0u; node = EF_U32(node + 4u)) {
        int32_t cell;
        int16_t count;
        int16_t i;

        if (g_campaign_conflict != 0u || g_campaign_load_mode != 0u) {
            uint32_t first = EF_U32(node + 0x1eu);
            uint32_t second = EF_U32(node + 0x1au);
            uint8_t type;

            EF_U32(node + 0x1au) = first;
            type = EF_U8(node + 0xbu);
            EF_U32(node + 0x1eu) = second;
            if (type == 0x31u || type == 0x49u || type == 0x0bu || type == 0x56u) {
                uint32_t r = (uint16_t)step_generator_a45b3();
                int32_t v;

                EF_U16(node + 0x32u) = (uint16_t)(((int32_t)(r % 5u) + 1) * 1000);
                v = EF_S16(node + 0x32u);
                EF_U16(node + 0x34u) = (uint16_t)(v / 2);
            } else {
                EF_U16(node + 0x32u) = 0x3e8u;
                EF_U16(node + 0x34u) = 0x1f4u;
            }
            EF_U16(node + 0x28u) = (uint16_t)grid_index_ca9fc((int32_t)EF_U32(node + 0x16u),
                                                              0x190 - (int32_t)EF_U32(node + 0x1au));
            cell = ((0x190 - (int32_t)EF_U32(node + 0x1au)) / 10) * 0x28 + (int32_t)EF_U32(node + 0x16u) / 10;
            EF_U8(node + 0xau) = EF_U8(table_a + (uint32_t)cell);
        }
        cell = ((0x190 - (int32_t)EF_U32(node + 0x1au)) / 10) * 0x28 + (int32_t)EF_U32(node + 0x16u) / 10;
        EF_U8(node + 0x30u) = 0u;
        EF_U16(node + 0x36u) = 0u;
        EF_U8(node + 9u) = EF_U8(table_b + (uint32_t)cell);
        count = EF_S16(node + 0x2au);
        for (i = 0; i < count; i = (int16_t)(i + 1)) {
            uint32_t rec = EF_U32(node + 0x2cu) + (uint32_t)((int32_t)i * 0x15);

            EF_U8(rec + 6u) = scan_code_weight_cbd30(EF_U8(rec));
            if (g_campaign_conflict != 0u)
                EF_U8(rec + 5u) = 0x64u;
            EF_U32(rec + 1u) = 0u;
            EF_U8(rec + 0x14u) = 0u;
            count = EF_S16(node + 0x2au);
        }
    }
}

/* 0x65a88, 402 bytes. Advance the current target selection (word 0x1a823e, mirrored to 0x1a8238): starting from the retry budget 0x2119f4 (decremented by 0x1a822a per round), step to the next unit with 0x663a4 (mode 0 when 0x1a8246 is set, or 0x127da8 with 0x12584b == 1; otherwise mode 2 keeping the old value on failure) and reject the candidate object (0x7489c of the index in the high word of 0x1a823c) when it is the player's own record (+0x16 == 0x1f71ca), has byte +0x18d set, its record is inactive or farther than 0x2800 (0x23760 of the position >> 8), has flag 8 at +0x24, or is refused by 0x66bf4. Ends with 0xffff when no candidate is left. */
void select_next_target_65a88(void)
{
    uint16_t budget = g_ui_record_pool_count;
    ef_addr32 obj = lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16));

    if (obj == 0u) {
        EF_U16(0x001a823eu) = 0xffffu;
        EF_U16(0x001a8238u) = 0xffffu;
        return;
    }
    for (;;) {
        int32_t index;

        if (EF_U8(0x001a8246u) != 0u || (g_linked_session != 0u && g_kots_lock == 1u)) {
            EF_U16(0x001a823eu) = (uint16_t)find_next_unit_663a4((uint32_t)((int32_t)EF_S32(0x001a823cu) >> 16), 0u);
        } else {
            uint16_t old = EF_U16(0x001a823eu);
            uint16_t found = (uint16_t)find_next_unit_663a4((uint32_t)(int32_t)(int16_t)old, 2u);

            EF_U16(0x001a823eu) = found;
            if ((int16_t)found == -1)
                EF_U16(0x001a823eu) = old;
        }
        index = (int32_t)EF_S32(0x001a823cu) >> 16;
        if (index == -1) {
            EF_U16(0x001a823eu) = 0xffffu;
            EF_U16(0x001a8238u) = 0xffffu;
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

                    if (!(active != 0u && g_cockpit_alert_enabled != 0u) && metric > 0x2800)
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
        EF_U16(0x001a823eu) = 0xffffu;
    EF_U16(0x001a8238u) = EF_U16(0x001a823eu);
}

/* 0x14d58, 409 bytes. Draw the framed box described by record INDEX of the 19-byte table at 0x1225d4 (byte +1 text slot, +2 x, +4 y, +6 width, +8 height, byte +0 colour pair index into the 3-byte table at 0x12285a): when 0xcd7f0 accepts the slot, enter scroll mode with its result, fill the interior with the first colour and draw the four edges with the second colour through the 0x4208e4.. line record (0xcf78c), then leave scroll mode. */
void draw_framed_box_14d58(int16_t index)
{
    uint32_t rec = 0x001225d4u + (uint32_t)((int32_t)index * 19);
    int32_t x = EF_S16(rec + 2u);
    int32_t w = EF_S16(rec + 6u);
    int32_t h = EF_S16(rec + 8u);
    int32_t y = EF_S16(rec + 4u);
    uint32_t colours;
    uint32_t slot;
    int32_t right;
    int32_t bottom;

    (void)y;
    slot = get_text_slot_cd7f0((int16_t)EF_U8(rec + 1u));
    if (slot == 0u)
        return;
    enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
    colours = 0x0012285au + (uint32_t)EF_U8(rec) * 3u;
    y = (int16_t)EF_U16(rec + 4u);
    fill_rect_ceccc(EF_U8(colours), x + 1, y + 1, x + w - 2, y + h - 2);
    right = x + w - 1;
    bottom = y + h - 1;
    g_tactical_pending_line.color = EF_U8(colours + 1u);
    g_tactical_pending_line.x0 = (uint16_t)x;
    g_tactical_pending_line.y0 = (uint16_t)y;
    g_tactical_pending_line.x1 = (uint16_t)right;
    g_tactical_pending_line.y1 = (uint16_t)y;
    forward_record_cf78c();
    g_tactical_pending_line.color = EF_U8(colours + 1u);
    g_tactical_pending_line.x0 = (uint16_t)x;
    g_tactical_pending_line.x1 = (uint16_t)x;
    g_tactical_pending_line.y0 = (uint16_t)y;
    g_tactical_pending_line.y1 = (uint16_t)bottom;
    forward_record_cf78c();
    g_tactical_pending_line.color = EF_U8(colours + 1u);
    g_tactical_pending_line.x0 = (uint16_t)right;
    g_tactical_pending_line.x1 = (uint16_t)right;
    g_tactical_pending_line.y0 = (uint16_t)y;
    g_tactical_pending_line.y1 = (uint16_t)bottom;
    forward_record_cf78c();
    g_tactical_pending_line.color = EF_U8(colours + 1u);
    g_tactical_pending_line.x0 = (uint16_t)x;
    g_tactical_pending_line.y0 = (uint16_t)bottom;
    g_tactical_pending_line.x1 = (uint16_t)right;
    g_tactical_pending_line.y1 = (uint16_t)bottom;
    forward_record_cf78c();
    leave_scroll_mode_c39ac();
}

/* 0xeb520, 373 bytes. Normalise NAME into a lowercase key (strip the context prefix at +0x94/+0x124, replace a leading known directory prefix by its index digit and a known extension by its letter), hash it and binary-search the context's entry table; returns the entry or 0. */
ef_addr32 lookup_name_entry_eb520(ef_addr32 name, ef_addr32 context)
{
#ifdef EF_DECOMP_NATIVE
    /* Native host stack pointers do not fit in the 32-bit guest ABI. */
    extern ef_addr32 ef_decomp_archive_frame(void);
    ef_addr32 keyAddr = ef_decomp_archive_frame();
    ef_addr32 workAddr = keyAddr + 0x90u;
    ef_addr32 hashAddr = workAddr + 0x9cu;
#else
    char key[0x90];
    char work[0x9c];
    uint32_t hash;
    ef_addr32 keyAddr = ef_guest_address(key);
    ef_addr32 workAddr = ef_guest_address(work);
    ef_addr32 hashAddr = ef_guest_address(&hash);
#endif
    const ef_archive_context *archive;
    int32_t index;
    ef_addr32 dot;

    if (context == 0u)
        return 0u;
    archive = ef_guest_memory_ptr(context);
    copy_string_9d749(workAddr, name);
    lowercase_string(workAddr);
    if (archive->prefix_length != 0u &&
        compare_strings_e5c03(workAddr, context + offsetof(ef_archive_context, prefix),
                              archive->prefix_length) == 0)
        copy_string_9d749(workAddr, workAddr + archive->prefix_length + 1u);
    copy_string_9d749(keyAddr, workAddr);
    for (index = 0; index < archive->directory_count; ++index) {
        ef_addr32 directory = EF_U32(archive->directories + index * 4u);
        uint32_t length = strlen_ds(directory);
        if (compare_strings_e5c03(keyAddr, directory, length) == 0) {
            copy_string_9d749(keyAddr + 1u, keyAddr + length);
            EF_U8(keyAddr) = (uint8_t)(index + '0');
            break;
        }
    }
    dot = find_last_char(keyAddr, '.');
    if (dot != 0u) {
        for (index = 0; index < archive->extension_count; ++index) {
            ef_addr32 extension = EF_U32(archive->extensions + index * 4u);
            if (guest_strcmp(dot, extension) == 0)
                break;
        }
        if (index < archive->extension_count) {
            EF_U8(dot) = (uint8_t)(index + 'A');
            EF_U8(dot + 1u) = 0u;
        } else {
            copy_string_9d749(dot, dot + 1u);
        }
    }
    EF_U32(hashAddr) = name_hash_ebfd0(keyAddr);
    return bsearch_entries_eb4dc(hashAddr, archive->entries, archive->entry_count);
}

/* 0xb9c68, 426 bytes. Allocate COUNT (byte 0x1a55a0) 25-byte records, fill each from the parallel tables at 0x1a55a2/0x1a55d6/0x1a560a/0x1a5672 (and a time offset from add_time_offset_b54d0), mirror x/y into the 5-byte table at 0x1a4aa1, register the first record in the table entry, and return the records. */
ef_addr32 build_object_records_b9c68(uint8_t mode, uint8_t slot, uint8_t flag)
{
    uint32_t count = EF_U8(0x001a55a0u);
    ef_addr32 buf;
    int16_t i;
    uint32_t edx2;

    buf = guest_fn_cc6c0_z(count * 25u, 0x0018eb3cu, 0x19u);
    g_war_marker_count = (uint16_t)EF_U8(0x001a55a0u);
    for (i = 0; i < (int16_t)EF_U8(0x001a55a0u); i++) {
        ef_addr32 rec = buf + (uint32_t)((int32_t)i * 25);
        uint16_t x = EF_U16(0x001a55a2u + (uint32_t)i * 2u);
        uint16_t y = EF_U16(0x001a55d6u + (uint32_t)i * 2u);
        uint32_t v0 = 0u, v4 = 0u, v8 = 0u;

        EF_U32(rec) = x;
        EF_U32(rec + 4u) = y;
        EF_U16(0x001a4aa1u + (uint32_t)i * 5u) = x;
        EF_U16(0x001a4aa3u + (uint32_t)i * 5u) = (uint16_t)(0x190u - y);
        EF_U16(rec + 0xcu) = EF_U16(0x001a560au + (uint32_t)i * 4u);
        EF_U16(rec + 0x16u) = g_route_speed;
        if (slot == 3u) {
            EF_U8(rec + 0x18u) = 0u;
        } else if (mode == 1u || mode == 0u || mode == 0xbu) {
            uint8_t t = EF_U8(0x001a5672u + (uint32_t)i);

            EF_U8(rec + 0x18u) = (t == 8u || t == 3u) ? 0u : t;
        } else {
            EF_U8(rec + 0x18u) = EF_U8(0x001a5672u + (uint32_t)i);
        }
        add_time_offset_b54d0(ef_guest_address(&v0), ef_guest_address(&v8),
                              ef_guest_address(&v4),
                              EF_S32(0x001a5718u + (uint32_t)flag * 2u) >> 16,
                              (uint32_t)(EF_S32(EF_U32(0x001a550au) + 0x46u) >> 16));
        EF_U16(rec + 0x10u) = (uint16_t)v0;
        EF_U16(rec + 0x14u) = 0u;
        EF_U16(rec + 0x12u) = (uint16_t)v8;
        EF_U16(rec + 0xeu) = EF_U16(0x001a5712u + (uint32_t)flag * 2u);
    }
    edx2 = g_campaign_launch_group;
    set_table_entry_b4e74((int16_t)(EF_S32(buf + 0xcu) >> 16), EF_U8(edx2 + 0xau), 1u, 0u,
                          (uint32_t)(EF_S32(edx2 + 0xeu) >> 16), EF_U32(0x001a550au));
    return buf;
}

/* 0x9a6fc, 440 bytes. Recount the 0x31-typed nodes of the list at 0x137988 into the three counters at 0x40cfd8/da/dc by flag group, then for the request (selector word at +0x10) find the target node's flag byte and group, bump the matching counters at 0x40d00e/0x40d016/0x40d01e and the result mode at 0x40d028; returns the target's byte (upper word 0xffff when none found, as in the original). */
uint32_t classify_target_flags_9a6fc(ef_addr32 request)
{
    uint32_t node;
    uint32_t result = 0xffffffffu;
    uint32_t flag;
    uint16_t selector;
    uint32_t index;

    guest_fn_b3fb0(0x0040cfd8u, 0u, 6u);
    for (node = g_campaign_targets.head; node != 0u; node = EF_U32(node + 4u)) {
        if (EF_U8(node + 0xbu) != 0x31u)
            continue;
        if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 9u), 0x00137980u))
            EF_U16(0x0040cfd8u)++;
        else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 9u), 0x00137980u))
            EF_U16(0x0040cfdcu)++;
        else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 9u), 0x00137980u))
            EF_U16(0x0040cfdau)++;
    }
    selector = EF_U16(request + 0x10u);
    if (selector <= 2u) {
        ef_addr32 entry = list_nth(0x00137960u, (uint32_t)(EF_S32(request + 0x14u) >> 16));

        flag = EF_U8(entry + 0xbu);
        if ((EF_S32(request + 0x18u) >> 16) == -1)
            result = (result & 0xffff0000u) | EF_U8(EF_U32(entry + 0x13u));
    } else if (selector == 3u) {
        uint32_t walk = g_campaign_targets.head;

        if (EF_S16(request + 0x12u) > 0) {
            int16_t n = 0;

            do {
                n++;
                walk = EF_U32(walk + 4u);
            } while (n < EF_S16(request + 0x12u));
        }
        flag = EF_U8(walk + 9u);
        result = (result & 0xffff0000u) | EF_U8(walk + 0xbu);
    } else {
        return result;
    }
    if ((flag & 0xffu) == 0xffu)
        return result;
    index = (uint32_t)(EF_S32(request + 0xeu) >> 16);
    if ((uint16_t)group_flag_positive_cc22c(0u, flag & 0xffu, 0x00137980u)) {
        g_event_counter_slot = 0u;
        EF_U16(0x0040d00eu + index * 2u)++;
    } else if ((uint16_t)group_flag_zero_cc1ec(0u, flag & 0xffu, 0x00137980u)) {
        g_event_counter_slot = 1u;
        EF_U16(0x0040d016u + index * 2u)++;
    } else if ((uint16_t)group_flag_negative_cc1ac(0u, flag & 0xffu, 0x00137980u)) {
        g_event_counter_slot = 2u;
        EF_U16(0x0040d01eu + index * 2u)++;
    }
    return result;
}

/* 0x6c1c, 461 bytes. Sum the 12 status bytes (+0x18e) of the object selected by 0x1f71c8, average them to a percentage (forced to 100 by 0x121e51), and when above 25% randomly clear or set bits in the damage-word table at 0x197244 on a countdown (0x121e52, reloaded to 50), setting the flicker byte 0x197254 from a random roll; when the byte at 0x121e50 is zero, clear the counters and refresh the label display instead. */
void update_damage_flags_6c1c(void)
{
    int32_t sum = 0;
    int16_t pct;
    int16_t step;
    int16_t i;
    ef_addr32 object = lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16));

    if (EF_U8(0x00121e50u) != 0u) {
        if (object != 0u) {
            for (i = 0; i < 12; i++)
                sum += EF_U8(object + 0x18eu + (uint32_t)i);
        }
    } else {
        EF_U16(0x00197244u) = 0u;
        EF_U16(0x00197246u) = 0u;
        EF_U16(0x00197248u) = 0u;
        EF_U8(0x00121e4eu) = 0u;
        EF_U8(0x00197254u) = 0u;
        if (EF_U8(0x00121e4fu) != 0u) {
            refresh_all_event_slots();
            draw_label_entries_150d4();
            EF_U8(0x00121e4fu) = 0u;
        }
    }
    pct = (int16_t)((int16_t)sum / 5);
    if (EF_U8(0x00121e51u) != 0u)
        pct = 100;
    if (pct <= 0x19)
        return;
    step = pct < 0x4b ? 2 : 8;
    EF_U16(0x00121e52u) = (uint16_t)(EF_U16(0x00121e52u) - g_simulation_tick_step);
    if ((int16_t)EF_U16(0x00121e52u) <= 0) {
        uint32_t slot = (uint16_t)step_generator_a45b3() % 4u;

        if ((int16_t)slot < 3) {
            uint32_t offset;

            if ((uint16_t)step_generator_a45b3() % (uint32_t)(int32_t)step == 0u) {
                uint32_t bit = (uint16_t)step_generator_a45b3() % 4u;

                offset = slot * 2u;
                EF_U16(0x00197244u + offset) = (uint16_t)((uint32_t)(EF_S32(0x00197242u + offset) >> 16) & ~(1u << bit));
            } else {
                offset = slot * 2u;
                if ((uint16_t)step_generator_a45b3() % 4u == 0u) {
                    uint32_t bit = (uint16_t)step_generator_a45b3() % 4u;

                    EF_U16(0x00197244u + offset) = (uint16_t)((uint32_t)(EF_S32(0x00197242u + offset) >> 16) | (1u << bit));
                }
            }
        }
        EF_U16(0x00121e52u) = 0x32u;
    }
    if ((uint16_t)step_generator_a45b3() % (uint32_t)(10 - step) == 0u)
        EF_U8(0x00197254u) = 1u;
    else
        EF_U8(0x00197254u) = 0u;
}

/* 0x31818, 402 bytes. Place the camera beside the midpoint of the base
 * point 0x19e560 and the target 0x19e572: the half differences go to
 * 0x19e5c1/0x19e5c5/0x19e5c9, the unit-2048 vector rotated to the target
 * heading + 90 degrees (0xdc91c, 0x32414) is scaled by the half distance
 * times 0.00125 (at least 1.0) and its x and z components, truncated, plus
 * the base point offset the camera sideways; the camera pitch word
 * 0x19e5d3 is cleared and its heading 0x19e5d5 faces the line (heading -
 * 90 degrees). */
void place_midpoint_camera_31818(void)
{
    uint16_t heading[4];
    uint16_t turn[3];
    int32_t ahead[3];
    int32_t side[3];
    int32_t dx, dy, dz;
    double dist;

    direction_angles_dc91c(ef_guest_address(heading), 0x0019e572u, 0x0019e560u);
    dx = (int32_t)(EF_U32(0x0019e572u) - (uint32_t)g_key_view_focus[0]) >> 1;
    dy = (int32_t)(EF_U32(0x0019e576u) - (uint32_t)g_key_view_focus[1]) >> 1;
    dz = (int32_t)(EF_U32(0x0019e57au) - (uint32_t)g_key_view_focus[2]) >> 1;
    dist = (double)dx * (double)dx;
    dist = (double)dy * (double)dy + dist;
    dist = guest_fn_a4470((double)dz * (double)dz + dist);
    g_camera_view_target[0] = (uint32_t)dx;
    g_camera_view_target[1] = (uint32_t)dy;
    g_camera_view_target[2] = (uint32_t)dz;

    ahead[0] = 0;
    ahead[1] = 0;
    ahead[2] = 0x800;
    turn[0] = 0;
    turn[1] = (uint16_t)(heading[1] + 0x4000u);
    turn[2] = 0;
    rotate_vector_by_angles_32414(ef_guest_address(turn), ef_guest_address(ahead),
        ef_guest_address(side));
    dist *= *(double *)ef_guest_memory_ptr(0x00182a11u); /* 0.00125 */
    if (1.0 > dist)
        dist = 1.0;
    side[0] = (int32_t)truncate_9d72c((double)side[0] * dist);
    side[2] = (int32_t)truncate_9d72c((double)side[2] * dist);

    g_camera_view_target[0] += (uint32_t)side[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] += (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] += (uint32_t)side[2] + (uint32_t)g_key_view_focus[2];
    g_camera_view_angles.target_pitch = 0;
    g_camera_view_angles.target_roll = (uint16_t)(heading[1] - 0x4000u);
}

/* 0x31b40, 462 bytes. Rebuild the view-angle results at 0x19e5d3/0x19e5d5/0x19e5d7 from the camera state at 0x19e55f..0x19e5b5: rotate the offset vector by the camera angles, take the direction angles to the target (or the explicit target at 0x19e572), and for the tracking mode (0x19e558 != 2) or the 2 mode use a scratch scene built from the angle words to derive the angle results. */
void update_view_angles_31b40(void)
{
    uint32_t frame[0x11];
    uint32_t *a = &frame[9];
    uint32_t *b = &frame[12];
    uint16_t *out = (uint16_t *)&frame[15];
    ef_addr32 scene = ef_guest_address(frame);
    ef_addr32 aAddr = ef_guest_address(a);
    ef_addr32 bAddr = ef_guest_address(b);
    ef_addr32 outAddr = ef_guest_address(out);

    init_bounds_d0b68(scene);
    update_scene_angle_first(scene, (uint16_t)g_key_view_focus_angles[1]);
    update_scene_angle_second(scene, (uint16_t)g_key_view_focus_angles[0]);
    update_scene_angle_third(scene, (uint16_t)g_key_view_focus_angles[2]);
    rotate_vector_by_angles_32414(0x0019e56cu, 0x0019e58bu, aAddr);
    a[0] += (uint32_t)g_key_view_focus[0];
    a[1] += (uint32_t)g_key_view_focus[1];
    a[2] += (uint32_t)g_key_view_focus[2];
    if (EF_U8(0x0019e58au) == 0u)
        direction_angles_dc91c(outAddr, aAddr, 0x0019e5b5u);
    else
        direction_angles_dc91c(outAddr, 0x0019e572u, 0x0019e5b5u);
    g_camera_view_angles.target_pitch = out[0];
    g_camera_view_angles.target_roll = out[1];
    if (g_camera_view_mode == 0u && g_key_view_position_mode != 2u) {
        a[0] = EF_U32(0x0019e58bu);
        a[1] = EF_U32(0x0019e58fu);
        a[2] = EF_U32(0x0019e593u);
        b[0] = EF_U32(0x0019e57eu);
        b[1] = EF_U32(0x0019e582u);
        b[2] = EF_U32(0x0019e586u);
        direction_angles_dc91c(outAddr, aAddr, bAddr);
        update_scene_angle_first(scene, out[1]);
        update_scene_angle_second(scene, out[0]);
        g_camera_view_angles.target_yaw = (uint16_t)angle_d13ec(scene);
    }
    if (g_key_view_position_mode == 2u) {
        update_scene_angle_first(scene, (uint16_t)g_key_view_coverage_offset);
        update_scene_angle_second(scene, (uint16_t)g_sam_coverage_width);
        if (g_key_view_orbit_mode == 0u) {
            g_camera_view_angles.target_pitch = (uint16_t)angle_d13ac(scene);
            g_camera_view_angles.target_roll = (uint16_t)forward_pair_d13dc(scene);
            if ((uint16_t)g_sam_coverage_width != 0u)
                g_scene_direction_changed = 1u;
            if ((uint16_t)g_key_view_coverage_offset != 0u)
                g_scene_direction_changed = 1u;
        }
        g_camera_view_angles.target_yaw = (uint16_t)angle_d13ec(scene);
    }
}

/* 0x324b0, 488 bytes. Rotate the (to - from) offset (x,y scaled >>8) into the frame given by the angle triple ANGLES, take its direction angles into OUT (two words) and, when the limit flags at 0x19e5a9/0x19e5af are 1, clamp each angle into its [min,max] window at 0x19e5ab/ad and 0x19e5b1/b3 by snapping to the nearer bound. */
void aim_angles_to_point_324b0(ef_addr32 from, ef_addr32 angles, ef_addr32 to, ef_addr32 out)
{
    uint32_t m[9];
    int32_t v[3];
    int32_t r[3];
    uint32_t zero[3] = {0u, 0u, 0u};
    uint16_t ang[2];
    ef_addr32 scene = ef_guest_address(m);
    int32_t dz;
    uint32_t w;
    uint32_t hi;
    uint32_t lo;

    v[0] = (EF_S32(to) - EF_S32(from)) >> 8;
    v[1] = (EF_S32(to + 4u) - EF_S32(from + 4u)) >> 8;
    dz = EF_S32(to + 8u) - EF_S32(from + 8u);
    init_bounds_d0b68(scene);
    update_scene_angle_first(scene, EF_U16(angles + 2u));
    update_scene_angle_second(scene, EF_U16(angles));
    v[2] = dz >> 8;
    update_scene_angle_third(scene, EF_U16(angles + 4u));
    r[0] = (int32_t)((uint32_t)(v[1] * (int32_t)m[3] + v[0] * (int32_t)m[0] + v[2] * (int32_t)m[6]) ) >> 15;
    r[1] = (int32_t)((uint32_t)(v[0] * (int32_t)m[1] + v[1] * (int32_t)m[4] + v[2] * (int32_t)m[7])) >> 15;
    r[2] = (int32_t)((uint32_t)(v[0] * (int32_t)m[2] + v[1] * (int32_t)m[5] + v[2] * (int32_t)m[8])) >> 15;
    direction_angles_dc91c(ef_guest_address(ang), ef_guest_address(r),
                           ef_guest_address(zero));
    w = ang[0];
    hi = EF_U16(0x0019e5abu);
    lo = EF_U16(0x0019e5adu);
    if (EF_U16(0x0019e5a9u) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        ang[0] = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
    w = ang[1];
    hi = EF_U16(0x0019e5b1u);
    lo = EF_U16(0x0019e5b3u);
    if (EF_U16(0x0019e5afu) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        ang[1] = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
    EF_U16(out) = ang[0];
    EF_U16(out + 2u) = ang[1];
}

/* 0x3287c, 512 bytes. Apply the direction key bits at 0x2144aa to the camera: in mode 1 (byte 0x19e557) bits 0x10/0x20 change the zoom dword at 0x19e597 (clamped to 0x19e59b..0x19e59f) and the arrow bits step the two angle words at 0x19e5a5/0x19e5a7 by 500; otherwise only the angle words are stepped and then snapped into their limit windows (0x19e5ab/ad, 0x19e5b1/b3) when the limit flags are 1. */
void apply_camera_keys_3287c(void)
{
    uint32_t keys;
    uint32_t w;
    uint32_t hi;
    uint32_t lo;

    if (g_key_view_orbit_mode == 1u) {
        if (EF_U8(0x002144aau) & 0x10u)
            g_sam_coverage_range -= (uint32_t)(EF_S32(0x0019e5a1u) >> 16);
        if (EF_U8(0x002144aau) & 0x20u)
            g_sam_coverage_range += (uint32_t)(EF_S32(0x0019e5a1u) >> 16);
        if ((uint32_t)g_sam_coverage_range < EF_U32(0x0019e59bu))
            g_sam_coverage_range = EF_U32(0x0019e59bu);
        if ((uint32_t)g_sam_coverage_range > EF_U32(0x0019e59fu))
            g_sam_coverage_range = EF_U32(0x0019e59fu);
        if (EF_U8(0x002144aau) & 0x08u)
            g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width - 0x1f4u);
        if (EF_U8(0x002144aau) & 0x04u)
            g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width + 0x1f4u);
        if (EF_U8(0x002144aau) & 0x01u)
            g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset - 0x1f4u);
        if (EF_U8(0x002144aau) & 0x02u)
            g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset + 0x1f4u);
        return;
    }
    keys = EF_U8(0x002144aau);
    if (keys & 0x08u)
        g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width - 0x1f4u);
    if (EF_U8(0x002144aau) & 0x04u)
        g_sam_coverage_width = (uint16_t)((uint16_t)g_sam_coverage_width + 0x1f4u);
    if (EF_U8(0x002144aau) & 0x01u)
        g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset - 0x1f4u);
    if (EF_U8(0x002144aau) & 0x02u)
        g_key_view_coverage_offset = (uint16_t)((uint16_t)g_key_view_coverage_offset + 0x1f4u);
    w = (uint16_t)g_sam_coverage_width;
    hi = EF_U16(0x0019e5abu);
    lo = EF_U16(0x0019e5adu);
    if (EF_U16(0x0019e5a9u) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        g_sam_coverage_width = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
    w = (uint16_t)g_key_view_coverage_offset;
    hi = EF_U16(0x0019e5b1u);
    lo = EF_U16(0x0019e5b3u);
    if (EF_U16(0x0019e5afu) == 1u && w < hi && w > lo) {
        int32_t d1 = (int32_t)abs_a28f2((int32_t)(hi - w));
        int32_t d2 = (int32_t)abs_a28f2((int32_t)(lo - w));

        g_key_view_coverage_offset = (d1 > d2) ? (uint16_t)lo : (uint16_t)hi;
    }
}

/* 0xa3dc, 477 bytes. Write a text report of the selected group (index 0x125833) and member (byte 0x125837) of the list at 0x137960 to the stream opened by 0xbc36a: group number, position words, a name looked up from the object type byte, member number, the member's name from table 0x13315c (or a placeholder), its first byte, whether any of its records has state 5, and whether the group's word at +0x17 is set, then close the stream. */
void dump_selected_group_a3dc(void)
{
    int16_t member = (int16_t)g_reference_mirror[2];
    uint32_t stream = run_if_available_bc36a(0x00180660u, 0x0018065cu);
    uint16_t found = 0u;
    ef_addr32 node;
    ef_addr32 rec;
    ef_addr32 data;
    ef_addr32 name;
    int16_t i;

    if (stream == 0u)
        return;
    node = list_nth(0x00137960u, (uint32_t)(EF_S32(0x00125833u) >> 16));
    if (node == 0u)
        return;
    guest_fn_bc400(stream, 0x0018066cu, (int32_t)(int16_t)EF_U16(0x00125835u) + 1);
    rec = EF_U32(node + 0x13u) + (uint32_t)((int32_t)member * 124);
    data = EF_U32(rec + 0x20u);
    guest_fn_bc400(stream, 0x00180690u, (int32_t)EF_S16(data + 0x10u), (int32_t)EF_S16(data + 0x12u),
                   (int32_t)EF_S16(data + 0x14u));
    guest_fn_bc400(stream, 0x001806acu, EF_U32(0x00132ee4u + (uint32_t)EF_U8(node + 0xau) * 4u));
    guest_fn_bc400(stream, 0x001806b8u, (uint32_t)g_reference_mirror[2] + 1u);
    rec = EF_U32(node + 0x13u) + (uint32_t)((int32_t)member * 124);
    name = EF_U32(rec + 0x51u);
    if (name != 0u)
        guest_fn_bc400(stream, 0x001806c4u, EF_U32(0x0013315cu + (uint32_t)EF_U8(name) * 4u));
    else
        guest_fn_bc400(stream, 0x001806d0u);
    guest_fn_bc400(stream, 0x001806f8u,
                   (uint32_t)EF_U8(EF_U32(node + 0x13u) + (uint32_t)((int32_t)member * 124) + 1u));
    for (i = 0;; i++) {
        rec = EF_U32(node + 0x13u) + (uint32_t)((int32_t)member * 124);
        if (i >= (int16_t)EF_U16(rec + 0x1cu))
            break;
        if (EF_U8(EF_U32(rec + 0x20u) + (uint32_t)((int32_t)i * 25) + 0x18u) == 5u)
            found++;
    }
    guest_fn_bc400(stream, 0x00180708u);
    guest_fn_bc400(stream, found != 0u ? 0x00180714u : 0x0018071cu);
    guest_fn_bc400(stream, 0x00180720u);
    guest_fn_bc400(stream, EF_U16(node + 0x17u) != 0u ? 0x00180714u : 0x0018071cu);
    guest_fn_bc421_w(stream);
}

/* 0x82e40, 483 bytes. Load the small text file named by the pointer at 0x12b36c (1..0x400 bytes), blank its 0x1a bytes, rewrite eleven keyword lines in turn (find the keyword fragment, compact it and append the current status value written by the matching 0x827xx/0x82bxx writer) and save the buffer back to the same file. */
void rewrite_status_file_82e40(void)
{
    char buffer[0x401];
    ef_addr32 buf = ef_guest_address(buffer);
    uint32_t name = EF_U32(0x0012b36cu);
    uint32_t size = read_file_payload_size_b3b90(name);
    int16_t i;

    if (size == 0u || size > 0x400u)
        return;
    load_file_unpacked_b3c04(name, buf);
    buffer[size] = 0;
    for (i = 0; (int32_t)i < (int32_t)size; i++) {
        if ((uint8_t)buffer[i] == 0x1au)
            buffer[i] = 0;
    }
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188a90u));
    write_status_byte_15bdd0(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ad8u));
    format_state_bytes_82b6c(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188aa4u));
    write_status_byte_15b7e4(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ae0u));
    write_ui_status_float(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188aecu));
    write_status_high_word(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188aacu));
    write_status_byte_1a5c0d(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188a9cu));
    write_status_byte_1fcb30(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ab4u));
    write_ui_status_flags_a(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188b00u));
    write_status_queried_value(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188abcu));
    write_ui_status_flags_b(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188b14u));
    write_status_dword_122dc4(buf + guest_string_length(buf));
    write_whole_file_b3d00(EF_U32(0x0012b36cu), buf, guest_string_length(buf));
}

/* 0xb3648, 486 bytes. Print every node of the list whose head pointer is stored at LIST_HEAD to STREAM: a header with TAG and the list count, then per node its type byte, three signed byte arrays (+0xc/+0x10/+0x14, one entry per count), the 24 words of its block at +0x18 and a second line with 9 words at +0x1c.. and the bytes at +0x2e..+0x30. */
void dump_node_list_b3648(ef_addr32 list_head, uint32_t stream, uint32_t tag)
{
    ef_addr32 node = EF_U32(list_head);
    int16_t count = (int16_t)list_count(list_head);
    int16_t i;

    print_to_handle_b1bb0(stream, 0x0018e678u, tag);
    print_to_handle_b1bb0(stream, 0x0018e680u, (int32_t)count);
    while (node != 0u) {
        ef_addr32 extra;

        print_to_handle_b1bb0(stream, 0x0018e698u, (uint32_t)EF_U8(node + 0xbu));
        if (count > 0) {
            i = 0;
            do {
                print_to_handle_b1bb0(stream, 0x0018e4b0u, (int32_t)(int8_t)EF_U8(EF_U32(node + 0xcu) + (uint32_t)i));
                i++;
            } while (i < count);
        }
        if (count > 0) {
            i = 0;
            do {
                print_to_handle_b1bb0(stream, 0x0018e4b0u, (int32_t)(int8_t)EF_U8(EF_U32(node + 0x10u) + (uint32_t)i));
                i++;
            } while (i < count);
        }
        if (count > 0) {
            i = 0;
            do {
                print_to_handle_b1bb0(stream, 0x0018e4b0u, (int32_t)(int8_t)EF_U8(EF_U32(node + 0x14u) + (uint32_t)i));
                i++;
            } while (i < count);
        }
        extra = EF_U32(node + 0x18u);
        print_to_handle_b1bb0(stream, 0x0018e69cu,
                           (int32_t)EF_S16(extra + 0x0u),
                           (int32_t)EF_S16(extra + 0x2u),
                           (int32_t)EF_S16(extra + 0x4u),
                           (int32_t)EF_S16(extra + 0x6u),
                           (int32_t)EF_S16(extra + 0x8u),
                           (int32_t)EF_S16(extra + 0xau),
                           (int32_t)EF_S16(extra + 0xcu),
                           (int32_t)EF_S16(extra + 0xeu),
                           (int32_t)EF_S16(extra + 0x10u),
                           (int32_t)EF_S16(extra + 0x12u),
                           (int32_t)EF_S16(extra + 0x14u),
                           (int32_t)EF_S16(extra + 0x16u),
                           (int32_t)EF_S16(extra + 0x18u),
                           (int32_t)EF_S16(extra + 0x1au),
                           (int32_t)EF_S16(extra + 0x1cu),
                           (int32_t)EF_S16(extra + 0x1eu),
                           (int32_t)EF_S16(extra + 0x20u),
                           (int32_t)EF_S16(extra + 0x22u),
                           (int32_t)EF_S16(extra + 0x24u),
                           (int32_t)EF_S16(extra + 0x26u),
                           (int32_t)EF_S16(extra + 0x28u),
                           (int32_t)EF_S16(extra + 0x2au),
                           (int32_t)EF_S16(extra + 0x2cu),
                           (int32_t)EF_S16(extra + 0x2eu));
        print_to_handle_b1bb0(stream, 0x0018e700u,
                       (int32_t)EF_S16(node + 0x1cu), (int32_t)EF_S16(node + 0x1eu),
                       (int32_t)EF_S16(node + 0x20u), (int32_t)EF_S16(node + 0x22u),
                       (int32_t)EF_S16(node + 0x24u), (int32_t)EF_S16(node + 0x26u),
                       (int32_t)EF_S16(node + 0x28u), (int32_t)EF_S16(node + 0x2au),
                       (int32_t)EF_S16(node + 0x2cu), (uint32_t)EF_U8(node + 0x2eu),
                       (uint32_t)EF_U8(node + 0x2fu), (uint32_t)EF_U8(node + 0x30u));
        node = EF_U32(node + 4u);
    }
}

/* 0x78f3c, 489 bytes. Draw the info panel for the unit selected by the key in 0x12db9e ('-', '>' or '+'): pick its object id (the '+' key goes through the current group record table at 0x19bb58 and byte 0x12dc34), then print its uppercase name, a status word, its number plus group name and, when flag 0x127da9 is set, the labels of the eight table entries whose id matches the object's. */
void draw_unit_info_78f3c(void)
{
    char text[0x64];
    char name[0x34];
    ef_addr32 buf = ef_guest_address(text);
    ef_addr32 object;
    ef_addr32 rec;
    uint32_t id;
    uint8_t key = g_scene_control_code;
    uint8_t i;
    uint16_t state;
    uint32_t fmt;

    if (key == 0x2du) {
        id = EF_U32(0x001a8234u);
    } else if (key == 0x3eu) {
        id = g_position_bin_packed;
    } else if (key == 0x2bu) {
        if (lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16)) == 0u)
            return;
        id = EF_U32(g_world_grid_base + (uint32_t)(EF_S32(0x0019bb5cu) >> 16) * 0xcau + 0x4eu +
                    (uint32_t)EF_U8(0x0012dc34u) * 2u);
    } else {
        return;
    }
    object = lookup_filtered_indexed_object((int16_t)((int32_t)id >> 16));
    if (object == 0u)
        return;
    build_unit_name_7548c(buf, (uint32_t)(EF_S32(object + 0x14u) >> 16));
    uppercase_string(buf);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0xa, 0x14, buf);
    rec = g_world_grid_base + (uint32_t)(EF_S32(object + 0x26u) >> 16) * 0xcau;
    state = EF_U16(rec + 0x15u);
    if (state == 1u || state == 4u)
        fmt = 0x0012f4c8u;
    else if (state == 0u)
        fmt = 0x0012f4cdu;
    else
        fmt = 0x0012f4d7u;
    guest_sprintf_a4342(buf, fmt);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0xa, 0x1e, buf);
    rec = g_world_grid_base + (uint32_t)(EF_S32(object + 0x26u) >> 16) * 0xcau;
    guest_sprintf_a4342(buf, 0x0012f4e0u, (EF_S32(rec + 0x1au) >> 16) + 1);
    rec = g_world_grid_base + (uint32_t)(EF_S32(object + 0x26u) >> 16) * 0xcau;
    copy_string_9d749(ef_guest_address(name), 0x00125708u + (uint32_t)EF_U8(rec + 0x1bu) * 20u);
    strcat_9ca57(buf, ef_guest_address(name));
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0xa, 0x28, buf);
    if (g_world_grid_mode == 0u)
        return;
    for (i = 0u; i < 8u; i++) {
        if (EF_U16(object + 0x16u) == EF_U16(0x001a5c30u + (uint32_t)i * 27u)) {
            g_tactical_text_shadow = 1u;
            draw_shadowed_text_48c90(0xcu, 0xa, 0x32, 0x001a62f0u + (uint32_t)i * 17u);
        }
    }
}

/* 0x275e0, 502 bytes. Draw one row of the statistics table at (X,Y) in COLOUR: when ROW is the selected row (stack word), draw the highlighted frame text and then either five dotted placeholders (when the byte at 0x19b438+row*0x73 is set) or the five formatted dwords at 0x19b48d..0x19b4a7 right-aligned at x 0x55; otherwise draw the plain row marker. */
void draw_stat_row_275e0(int16_t x, int16_t y, uint32_t colour, int16_t row, uint16_t selected_row)
{
    char text[0x20];
    ef_addr32 buf = ef_guest_address(text);
    uint32_t base;
    uint32_t i;
    uint32_t py;

    if ((uint16_t)row != selected_row) {
        guest_fn_dd370(0x31u, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, colour);
        return;
    }
    guest_fn_dd370(0u, (uint32_t)(int32_t)(int16_t)(x + 1), (uint32_t)(int32_t)(int16_t)(y + 1), colour);
    guest_fn_dd370(0x9cu, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, colour);
    base = (uint32_t)((int32_t)row * 0x73);
    if (EF_U8(0x0019b438u + base) != 0u) {
        py = 0x93u;
        for (i = 0u; (int16_t)i < 5; i++) {
            guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(0x00182174u)),
                           (uint32_t)(int32_t)(int16_t)py, 0x00182174u);
            py += 8u;
        }
        return;
    }
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b48du + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0x93u, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b491u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0x9bu, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b495u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0xa3u, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b4a3u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0xabu, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b4a7u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0xb3u, buf);
}

/* 0x9457c, 583 bytes. Update the scene camera for OBJECT: when OBJECT or ENABLED is zero only reset the pending flag (0x21449c = 1) and copy the mode byte 0x214486 to 0x12db9e; otherwise derive the view angles from the navigation component (0x92254), apply the zoom keys (0x2144aa bits 0x10/0x20 on 0x12dba0), scale the basis axes at 0x21440c/18/24 by the zoom, add the object position (>>8 and <<8 forms) to the camera, fall back to the remaining scene metric when the threshold check fails, and push the angles, scene pair and input triplet to the scene helpers. */
void update_scene_camera_9457c(ef_addr32 object, uint32_t enabled)
{
    uint16_t a;
    uint16_t b;
    int32_t zoom;
    uint16_t negPitch;
    uint16_t negYaw;

    if (object == 0u || enabled == 0u) {
        g_scene_change_pending = 1u;
        g_scene_control_code = EF_U8(0x00214486u);
        return;
    }
    init_bounds_d0b68(0x00214404u);
    g_scene_direction_words[0] = 0u;
    g_scene_direction_words[1] = 0u;
    prepare_navigation_component(object, enabled);
    a = g_scene_direction_words[0];
    g_scene_angle_saved_third = 0u;
    g_scene_angle_saved_first = a;
    b = g_scene_direction_words[1];
    g_scene_angle_saved_second = b;
    negPitch = (uint16_t)(0u - b);
    negYaw = (uint16_t)(0u - a);
    g_scene_angle_saved_second = negPitch;
    g_scene_angle_saved_first = negYaw;
    update_scene_angle_first(0x00214404u, negPitch);
    update_scene_angle_second(0x00214404u, g_scene_angle_saved_first);
    if (EF_U8(0x002144aau) & 0x10u) {
        int16_t z = (int16_t)g_scene_update_latch;

        if (z > (int16_t)g_view_data_word)
            g_scene_update_latch = (uint16_t)(z - 1);
    }
    if (EF_U8(0x002144aau) & 0x20u)
        g_scene_update_latch = (uint16_t)(g_scene_update_latch + 1u);
    zoom = -(EF_S32(0x0012db9eu) >> 16);
    g_view_motion[0] = (uint32_t)(g_scene_combined_matrix[2] * zoom);
    g_view_motion[1] = (uint32_t)(g_scene_combined_matrix[5] * zoom);
    g_view_motion[2] = (uint32_t)(g_scene_combined_matrix[8] * zoom);
    g_scene_camera_position[0] = EF_U32(object);
    g_scene_camera_position[1] = EF_U32(object + 4u);
    g_scene_camera_position[2] = EF_U32(object + 8u);
    if (object == g_scene_subject)
        apply_rotated_offset_95bf4();
    g_scene_query_pair[0] = (uint32_t)((g_scene_camera_position[0] >> 8) + (g_view_motion[0] >> 16));
    g_scene_gate_limit = (uint32_t)((g_scene_camera_position[1] >> 8) + (g_view_motion[1] >> 16));
    g_scene_query_pair[1] = (uint32_t)((g_scene_camera_position[2] >> 8) + (g_view_motion[2] >> 16));
    g_scene_eye_position[1] = ((uint32_t)g_scene_camera_position[0] << 8) + (uint32_t)g_view_motion[0];
    g_scene_eye_position[0] = ((uint32_t)g_scene_camera_position[1] << 8) + (uint32_t)g_view_motion[1];
    g_scene_eye_position[2] = ((uint32_t)g_scene_camera_position[2] << 8) + (uint32_t)g_view_motion[2];
    if (scene_metric_reaches_threshold((int32_t)g_scene_query_pair[0], (int32_t)g_scene_gate_limit) == 0u) {
        int32_t metric = scene_metric_remaining();

        g_scene_gate_limit = (uint32_t)metric;
        g_scene_eye_position[0] = (uint32_t)metric << 16;
    }
    request_scene_pair((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_angles((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_second),
                     (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_input_triplet((int32_t)(uint32_t)g_scene_eye_position[1], (int32_t)(uint32_t)g_scene_eye_position[0],
                            (int32_t)(uint32_t)g_scene_eye_position[2]);
}

/* 0xc193c, 591 bytes. Walk the node list whose head pointer is at LISTHEAD and collect up to COLLECTION[1] unclaimed nodes whose keys at +0x3b/+0x3f equal KEYA/KEYB: allocate a word table (COLLECTION+0x78) and 22-byte record table (COLLECTION+0x69), claim each match (+9 = 1, +0x17 incremented, owner block +9 incremented), copy its owner block fields into the record and store its +0x13 id in the table. Returns the number of nodes collected. */
int32_t collect_list_entries_c193c(ef_addr32 collection, ef_addr32 listHead, uint32_t keyA, uint32_t keyB)
{
    uint32_t n = EF_U8(collection + 1u);
    ef_addr32 node;
    int32_t count;

    node = EF_U32(listHead);
    EF_U32(collection + 0x78u) = guest_fn_cc6c0_x(n * 2u, 0x0018ed98u);
    EF_U32(collection + 0x69u) = guest_fn_cc6c0_x(n * 22u, 0x0018ed98u);
    count = 0;
    while (node != 0u) {
        if ((int16_t)count >= (int16_t)n)
            break;
        if (EF_U8(node + 0xbu) == 0u && EF_U16(node + 9u) == 0u) {
            uint8_t flag = EF_U8(node + 0xdu);

            EF_U16(node + 9u) = 1u;
            if (flag == 0u && keyA == EF_U32(node + 0x3bu) && keyB == EF_U32(node + 0x3fu)) {
                int32_t index = (int16_t)count;
                ef_addr32 idTable = EF_U32(collection + 0x78u);
                ef_addr32 rec;
                ef_addr32 src;

                EF_U16(idTable + (uint32_t)index * 2u) = EF_U16(node + 0x13u);
                EF_U16(node + 0x17u) = (uint16_t)(EF_U16(node + 0x17u) + 1u);
                EF_U8(EF_U32(node + 0x4du) + 9u) = (uint8_t)(EF_U8(EF_U32(node + 0x4du) + 9u) + 1u);
                {
                    uint32_t block = alloc_checked_cc744(EF_U32(EF_U32(node + 0x4du)));

                    rec = EF_U32(collection + 0x69u) + (uint32_t)index * 0x16u;
                    EF_U32(rec) = block;
                }
                src = EF_U32(node + 0x4du);
                EF_U8(rec + 4u) = EF_U8(src + 4u);
                EF_U8(rec + 5u) = EF_U8(src + 5u);
                EF_U8(rec + 6u) = EF_U8(src + 6u);
                EF_U8(rec + 7u) = EF_U8(src + 7u);
                EF_U8(rec + 8u) = EF_U8(src + 8u);
                EF_U16(rec + 0xau) = EF_U16(src + 0xau);
                EF_U8(rec + 9u) = EF_U8(src + 9u);
                EF_U16(rec + 0xcu) = EF_U16(src + 0xcu);
                EF_U16(rec + 0xeu) = EF_U16(src + 0xeu);
                EF_U16(rec + 0x10u) = EF_U16(src + 0x10u);
                EF_U16(rec + 0x12u) = EF_U16(src + 0x12u);
                EF_U16(rec + 0x14u) = EF_U16(src + 0x14u);
                count++;
                EF_U16(EF_U32(collection + 0x78u) + (uint32_t)index * 2u) = EF_U16(node + 0x13u);
            }
        }
        node = EF_U32(node + 4u);
    }
    return count;
}

/* 0x33b4, 689 bytes. For the group record GROUP (0xca bytes each at the table pointed to by 0x19bb58) pick a target object and publish it in 0x197061 (object), 0x19705f (id word) and 0x197083 (slot): first the first member whose object lacks flags 0x08/0x04 (the last looked-up object is kept even when the scan runs out); then, when the record has a reference block at +0xb5, the member object nearest to the reference point; finally, for type 2 records, the member whose own target (object +0x144) is nearest to it. Distance is the max of the three absolute axis deltas. */
void find_nearest_object_33b4(int16_t group)
{
    int32_t best1 = -1;
    int32_t best2 = -1;
    ef_addr32 obj = 0u;
    ef_addr32 rec;
    ef_addr32 ref;
    int32_t j = 0;
    int32_t k;
    uint32_t d;

#define EF_GROUP_REC() (g_world_grid_base + (uint32_t)((int32_t)group * 0xca))
    while ((int16_t)j < (int16_t)EF_U8(EF_GROUP_REC() + 0x4fu)) {
        rec = EF_GROUP_REC();
        obj = lookup_filtered_indexed_object((int16_t)EF_U16(rec + 0x50u + (uint32_t)((int32_t)(int16_t)j * 2)));
        if (obj != 0u && (EF_U8(obj + 0x24u) & 0x08u) == 0u && (EF_U8(obj + 0x24u) & 0x04u) == 0u)
            break;
        j++;
    }
    if (obj == 0u)
        return;
    rec = EF_GROUP_REC();
    g_aid_player = obj;
    g_aid_player_index = EF_U16(rec + 0x50u + (uint32_t)((int32_t)(int16_t)j * 2));
    ref = EF_U32(rec + 0xb5u);
    g_aid_reference_index = (uint16_t)j;
    if (ref != 0u) {
        int32_t refA = (int32_t)(((uint32_t)(EF_S32(ref) >> 16) << 19) +
                                 (((uint32_t)(EF_S32(ref + 0x18u) >> 16) << 8) + 0x40000u));
        int32_t refB = (int32_t)((uint32_t)(-(EF_S32(ref + 0x1au) >> 16)) << 8);
        int32_t refC = (int32_t)(((uint32_t)(int32_t)(int16_t)EF_U16(ref) << 19) +
                                 (((uint32_t)(EF_S32(ref + 0x16u) >> 16) << 8) + 0x40000u));

        k = 0;
        while ((int16_t)k < (int16_t)EF_U8(EF_GROUP_REC() + 0x4fu)) {
            rec = EF_GROUP_REC();
            obj = lookup_filtered_indexed_object((int16_t)EF_U16(rec + 0x50u + (uint32_t)((int32_t)(int16_t)k * 2)));
            if (obj != 0u && (EF_U8(obj + 0x24u) & 0x08u) == 0u && (EF_U8(obj + 0x24u) & 0x04u) == 0u) {
                uint32_t dz = abs_a28f2((int32_t)(EF_U32(obj + 8u) - (uint32_t)refC));
                uint32_t dy = abs_a28f2((int32_t)(EF_U32(obj + 4u) - (uint32_t)refB));
                uint32_t dx = abs_a28f2((int32_t)(EF_U32(obj) - (uint32_t)refA));

                d = (uint32_t)max3_signed((int32_t)dx, (int32_t)dy, (int32_t)dz);
                if (d < (uint32_t)best1) {
                    best1 = (int32_t)d;
                    rec = EF_GROUP_REC();
                    g_aid_player = obj;
                    g_aid_player_index = EF_U16(rec + 0x50u + (uint32_t)((int32_t)(int16_t)k * 2));
                    g_aid_reference_index = (uint16_t)k;
                }
            }
            k++;
        }
    }
    if (EF_U8(EF_GROUP_REC() + 0x1au) != 2u)
        return;
    k = 0;
    while ((int16_t)k < (int16_t)EF_U8(EF_GROUP_REC() + 0x4fu)) {
        uint16_t id = EF_U16(EF_GROUP_REC() + 0x50u + (uint32_t)((int32_t)(int16_t)k * 2));

        if (id != (uint16_t)g_watched_unit) {
            obj = lookup_filtered_indexed_object((int16_t)id);
            if (obj != 0u && (EF_U8(obj + 0x24u) & 0x08u) == 0u && (EF_U8(obj + 0x24u) & 0x04u) == 0u &&
                EF_U16(obj + 0x146u) != 0xffu) {
                ef_addr32 target = lookup_filtered_indexed_object((int16_t)(EF_S32(obj + 0x144u) >> 16));

                if (target != 0u) {
                    uint32_t dz = abs_a28f2((int32_t)(EF_U32(obj + 8u) - EF_U32(target + 8u)));
                    uint32_t dy = abs_a28f2((int32_t)(EF_U32(obj + 4u) - EF_U32(target + 4u)));
                    uint32_t dx = abs_a28f2((int32_t)(EF_U32(obj) - EF_U32(target)));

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
#undef EF_GROUP_REC
}

/* 0x11e7c, 706 bytes. Draw button INDEX (29-byte records at 0x121fb4): unless its flag byte +0x0e bit 0 is set, look up the two text slots, enter scroll mode, blit the masked frame cell chosen by the record, clip the view to the screen and draw the label centred in the box (colour 0xe when the record's state byte is set, else 2 when the label flag +0x0d is set, else 1; the label is the shared string 0x12288c when 0x122888>>16 == 1, otherwise the pointer at +0x14), then leave scroll mode. */
void draw_button_11e7c(int16_t index)
{
    uint32_t rec = (uint32_t)((int32_t)index * 29);
    uint32_t state;
    uint32_t cell;
    ef_addr32 src;
    ef_addr32 fmt;
    int32_t width;
    int32_t x;
    int32_t y;
    uint32_t colour;

    if (EF_U8(0x00121fc2u + rec) & 1u)
        return;
    state = EF_U8(0x00121fb4u + rec);
    src = get_text_slot_cd7f0((int16_t)EF_U8(0x00121ed5u + state * 29u));
    if (src == 0u)
        return;
    {
        uint32_t second = get_text_slot_cd7f0((int16_t)EF_U8(0x00121fb5u + rec));

        if (second == 0u)
            return;
        enter_scroll_mode_c39f0(second, 0x100u, 0xc0u);
    }
    cell = ((state + EF_U8(0x00121fb6u + rec)) & 0xffu) * 29u;
    blit_masked_cd82c(EF_U16(0x00121fbau + rec), EF_U16(0x00121fb8u + rec),
                      EF_U16(0x00121edeu + cell), EF_U16(0x00121edcu + cell),
                      EF_U16(0x00121edau + cell), EF_U16(0x00121ed8u + cell), src);
    if ((EF_S32(0x00122888u) >> 16) == 1) {
        fmt = 0x0012288cu;
    } else {
        fmt = EF_U32(0x00121fc8u + rec);
        if (fmt == 0u) {
            leave_scroll_mode_c39ac();
            return;
        }
    }
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    width = formatted_text_width_48c34(1u, fmt);
    y = (int16_t)((EF_S32(0x00121fbcu + rec) >> 17) + (EF_S32(0x00121fb8u + rec) >> 16) - 2);
    x = (int16_t)((((EF_S32(0x00121fbau + rec) >> 16) - (int16_t)width) >> 1) + (EF_S32(0x00121fb6u + rec) >> 16));
    if (state != 0u)
        colour = 0x0eu;
    else if (EF_U8(0x00121fc1u + rec) != 0u)
        colour = 2u;
    else
        colour = 1u;
    draw_formatted_text_mode_48bb0(colour, 1u, x, y, fmt);
    leave_scroll_mode_c39ac();
}

/* 0x1f994, 1011 bytes. Advance the scrolling text box INDEX (10-byte records at 0x127a98: centre x, centre y, width, height, slot byte): when the record names a text slot, enter scroll mode on it, otherwise draw into FALLBACKBITMAP (the caller's EDI). Latch the box as the clip rectangle, then consume one character of the current text (0x1237f0, filled from the queue when empty) at the cursor (column 0x1237ec, row 0x1237ee): CR/# and end of text start a new line, LF only ends the character, '>' jumps to the next 70-pixel stop, TAB to the next 16-pixel stop, a space wraps the line when the following word would not fit, and any other glyph is drawn upper-cased in colour 0xf. When the cursor passes the bottom the bitmap is scrolled up by one 8-pixel row and the freed rows are filled with colour 3. */
void draw_text_box_1f994(int16_t index, ef_addr32 fallbackBitmap)
{
    uint32_t rec = 0x00127a98u + (uint32_t)((int32_t)index * 10);
    int16_t cx = (int16_t)EF_U16(rec);
    int16_t yc = (int16_t)EF_U16(rec + 2u);
    int16_t width = (int16_t)EF_U16(rec + 4u);
    uint16_t heightWord = EF_U16(rec + 6u);
    int8_t slotByte = (int8_t)EF_U8(rec + 8u);
    int16_t left = (int16_t)(cx - (width >> 1));
    int16_t top = (int16_t)(yc - ((int16_t)heightWord >> 1));
    uint16_t strWord = EF_U16(0x0001e680u);
    ef_addr32 dst = fallbackBitmap;
    uint8_t glyph[4];
    uint8_t wordBuf[0x60];
    ef_addr32 text;
    int32_t advance = 0;
    int32_t x1;
    int32_t x2;
    int32_t y1;
    int32_t y2;

    if (slotByte != -1) {
        uint32_t slot = get_text_slot_cd7f0((int16_t)slotByte);

        if (slot == 0u)
            return;
        dst = slot;
        enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
    }
    dst += (uint32_t)(((int32_t)top << 8) + (int32_t)left);
    y1 = (int32_t)yc - ((int16_t)heightWord >> 1);
    y2 = (int32_t)yc + ((int16_t)heightWord >> 1);
    x1 = (int32_t)cx - (width >> 1);
    x2 = (int32_t)cx + (width >> 1);
    latch_values_ce328((uint32_t)x1, (uint32_t)x2, (uint32_t)y1, (uint32_t)y2);
    store_four_dwords_17cf9c((uint32_t)x1, (uint32_t)x2, (uint32_t)y1, (uint32_t)y2);
    left = (int16_t)(left + 4);

    text = g_scroll_text_cursor;
    if (text == 0u) {
        g_scroll_text_cursor = queue_pop_1f8c4();
        return;
    }
    {
        uint8_t c = EF_U8(text);

        if (c == 0u) {
            g_scroll_text_cursor = 0u;
            g_scroll_text_column = 0u;
            g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
            goto after_char;
        }
        if (c == 0x0du || c == 0x23u) {
            g_scroll_text_column = 0u;
            g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
            advance = 0;
        } else if (c == 0x3eu) {
            int32_t col = (int16_t)g_scroll_text_column;

            g_scroll_text_column = (uint16_t)(col - col % 0x46 + 0x46);
            advance = 0;
        } else if (c == 0x09u) {
            int32_t col = (int16_t)g_scroll_text_column;

            g_scroll_text_column = (uint16_t)(0x10 - col % 0x10 + col);
            advance = 0;
        } else if (c == 0x0au) {
            advance = 0;
        } else {
            int draw = 1;

            if (c == 0x20u) {
                int16_t n = 1;
                int16_t len;

                for (;;) {
                    uint8_t ch = EF_U8(g_scroll_text_cursor + (uint32_t)(int32_t)n);

                    if (ch == 0u || ch == 0x20u || ch == 0x23u || ch == 0x0du)
                        break;
                    n++;
                }
                len = (int16_t)(n - 1);
                if (len != 0) {
                    int32_t w;
                    int32_t pos;

                    (void)memcpy_dc832(ef_guest_address(wordBuf), g_scroll_text_cursor, (uint32_t)(int32_t)len);
                    wordBuf[len] = 0u;
                    w = formatted_text_width_48c34(1u, ef_guest_address(wordBuf));
                    pos = (int32_t)(int16_t)w + (int32_t)left + (int16_t)g_scroll_text_column;
                    if (pos > (int32_t)width - 5) {
                        g_scroll_text_column = 0u;
                        g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
                        advance = 0;
                        draw = 0;
                    }
                }
            }
            if (draw) {
                uint8_t ch = EF_U8(g_scroll_text_cursor);

                glyph[0] = ch;
                glyph[1] = (uint8_t)(strWord >> 8);
                glyph[2] = 0u;
                glyph[3] = 0u;
                if (ch >= 0x61u && ch <= 0x7au)
                    glyph[0] = (uint8_t)(ch - 0x20u);
                advance = formatted_text_width_48c34(1u, ef_guest_address(glyph));
                draw_formatted_text_mode_48bb0(0x0fu, 1u,
                                               (int16_t)((uint16_t)left + g_scroll_text_column),
                                               (int16_t)((uint16_t)top + g_scroll_text_row),
                                               ef_guest_address(glyph));
            }
        }
        g_scroll_text_cursor = g_scroll_text_cursor + 1u;
        g_scroll_text_column = (uint16_t)(g_scroll_text_column + (uint16_t)advance);
    }
after_char:
    if ((int16_t)g_scroll_text_column > (int32_t)width - 5) {
        g_scroll_text_column = 0u;
        g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
    }
    if ((int16_t)g_scroll_text_row <= (int32_t)(int16_t)heightWord - 10)
        return;
    {
        int32_t row;
        int32_t dx;

        g_scroll_text_row = (uint16_t)(g_scroll_text_row - 8u);
        for (row = 0; row < (int32_t)(int16_t)heightWord - 8; row++) {
            ef_addr32 d = dst + ((uint32_t)row << 8);
            ef_addr32 s = d + 0x800u;
            int16_t i;

            if (width > 0) {
                for (i = 0; i < width; i++)
                    EF_U8(d + (uint32_t)i) = EF_U8(s + (uint32_t)i);
            }
        }
        for (dx = (int32_t)(int16_t)heightWord - 8; (int16_t)dx < (int16_t)heightWord; dx++) {
            ef_addr32 d = dst + ((uint32_t)(int32_t)(int16_t)dx << 8);
            int16_t i;

            for (i = 0; i < width; i++)
                EF_U8(d + (uint32_t)i) = 3u;
        }
    }
}

/* 0x2e494, 681 bytes. Append the current position of the tracked group (S16 0x1f71cc, 0xca-byte records at 0x19bb58; doubles at +0x69 and +0x61 scaled by 0xb4250, y mirrored as 0x190 - y) to the 10-byte sample table at 0x1a3650 (count at 0x126550, limit 0x1f3) together with the three words at 0x12583c..0x125840; when the new point lies within one unit of the previous sample only the three trailing words of that sample are overwritten. Skipped when 0x126518 or 0x1a666b is set or the group is 0xff. */
static int32_t scaled_double_2e494(ef_addr32 addr)
{
    union {
        uint32_t w[2];
        double d;
    } v;

    v.w[0] = EF_U32(addr);
    v.w[1] = EF_U32(addr + 4u);
    return double_to_scaled_b4250(v.d);
}

static void append_track_sample_2e494(void)
{
    int32_t group = (int16_t)(uint16_t)g_watched_group;
    uint32_t sample;
    uint32_t scaledX;
    uint32_t scaledY;

    scaledX = (uint32_t)scaled_double_2e494(g_world_grid_base + (uint32_t)(group * 0xca) + 0x69u);
    sample = 0x001a3650u + (uint32_t)((int32_t)(int16_t)(uint16_t)g_war_track_count * 10);
    EF_U16(sample) = (uint16_t)scaledX;
    group = (int16_t)(uint16_t)g_watched_group;
    scaledY = 0x190u - (uint32_t)scaled_double_2e494(g_world_grid_base + (uint32_t)(group * 0xca) + 0x61u);
    sample = 0x001a3650u + (uint32_t)((int32_t)(int16_t)(uint16_t)g_war_track_count * 10);
    EF_U16(sample + 2u) = (uint16_t)scaledY;
    EF_U16(sample + 4u) = EF_U16(0x0012583cu);
    EF_U16(sample + 6u) = EF_U16(0x0012583eu);
    EF_U16(sample + 8u) = EF_U16(0x00125840u);
    g_war_track_count = (uint16_t)((uint16_t)g_war_track_count + 1u);
}

void record_track_sample_2e494(void)
{
    int32_t count = (int16_t)(uint16_t)g_war_track_count;
    int32_t group;

    if (count >= 0x1f3 || g_flight_finished != 0u || g_world_grid_marker != 0u)
        return;
    group = (int16_t)(uint16_t)g_watched_group;
    if (group == 0xff)
        return;
    if ((uint16_t)g_war_track_count == 0u) {
        append_track_sample_2e494();
        return;
    }
    {
        uint32_t prev = 0x001a3650u + (uint32_t)((count - 1) * 10);
        int16_t prevX = (int16_t)EF_U16(prev);
        int16_t prevY = (int16_t)EF_U16(prev + 2u);
        uint32_t rec = g_world_grid_base + (uint32_t)(group * 0xca);
        int32_t nx = scaled_double_2e494(rec + 0x69u);
        int32_t ny;

        rec = g_world_grid_base + (uint32_t)((int32_t)(int16_t)(uint16_t)g_watched_group * 0xca);
        ny = 0x190 - scaled_double_2e494(rec + 0x61u);
        if (abs_a28f2((int32_t)prevX - (int16_t)nx) > 1u || abs_a28f2((int32_t)prevY - (int16_t)ny) > 1u) {
            append_track_sample_2e494();
            return;
        }
        prev = 0x001a3650u + (uint32_t)(((int32_t)(int16_t)(uint16_t)g_war_track_count - 1) * 10);
        EF_U16(prev + 4u) = EF_U16(0x0012583cu);
        EF_U16(prev + 6u) = EF_U16(0x0012583eu);
        EF_U16(prev + 8u) = EF_U16(0x00125840u);
    }
}

/* 0x58714, 610 bytes. Debug overlay: clip to the full screen, print the selected object's header lines (object looked up by the id word at 0x1a823c, flag bits of +0x24, owner record +0x28) and then one line per non-empty row of the 80x8-word table at 0x1a5df0. */
void draw_debug_overlay_58714(void)
{
    uint32_t width = g_video_width;
    uint32_t height = g_video_height;
    ef_addr32 obj;
    int32_t y = 0x10;
    int16_t row;

    latch_values_ce328(0u, width - 1u, 0u, height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    obj = lookup_filtered_indexed_object((int16_t)(uint16_t)g_view_target_unit);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0x0cu, 0, 0, 0x00185d30u);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0x0fu, 0, 8, 0x00185d40u, g_world_grid_mode, g_external_grid_count, g_external_grid_marked_count);
    if (obj != 0u) {
        uint16_t flags;
        int32_t owner;

        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x10, 0x00185d64u, EF_S32(obj + 0x16u) >> 16, g_world_grid_marker);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x18, 0x00185d7cu, EF_S32(obj + 0x14u) >> 16,
                                 (int32_t)g_grid_secondary_selector >> 16);
        flags = EF_U16(obj + 0x24u);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x20, 0x00185d8cu, (uint32_t)((flags >> 3) & 1u),
                                 (uint32_t)((flags >> 2) & 1u), (uint32_t)((flags >> 1) & 1u));
        owner = EF_S32(obj + 0x26u) >> 16;
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x28, 0x00185da8u, owner,
                                 (uint32_t)EF_U8(g_world_grid_base + (uint32_t)(owner * 0xca) + 0x20u));
        y = 0x30;
    }
    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    for (row = 0; row < 0x50; row++) {
        uint32_t base = 0x001a5df0u + ((uint32_t)(int32_t)row << 4);
        uint16_t sum = 0u;
        int32_t k;

        for (k = 0; k < 8; k++)
            sum = (uint16_t)(sum + EF_U16(base + (uint32_t)(k * 2)));
        if (sum == 0u)
            continue;
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0fu, 0, (int16_t)y, 0x00185dc0u, (int32_t)row,
                                 EF_S32(base - 2u) >> 16, EF_S32(base) >> 16, EF_S32(base + 2u) >> 16,
                                 EF_S32(base + 4u) >> 16, EF_S32(base + 6u) >> 16, EF_S32(base + 8u) >> 16,
                                 EF_S32(base + 10u) >> 16, EF_S32(base + 12u) >> 16);
        y += 8;
    }
}

/* Original 0x5e21c (677 bytes). Odometer-style number renderer.  Inputs are
 * EAX=x offset, EDX=y offset (both shifted by the mode byte at 0x12b369) and
 * EBX=string.  The original keeps its locals packed in overlapping stack
 * words; the semantic locals below mirror them, including the stale "mode"
 * dword that the minus branch overwrites with the 16-bit x position.  The
 * string is truncated destructively one character at a time. */
void odometer_text_5e21c(int32_t xOffset, int32_t yOffset, ef_addr32 text)
{
    uint32_t shift = g_tactical_display_mode & 31u;
    int16_t x = (int16_t)(g_tactical_coordinate_offset_x + ((uint32_t)xOffset << shift));
    int16_t y = (int16_t)(g_tactical_coordinate_offset_y + ((uint32_t)yOffset << shift));
    uint8_t buf[2];
    uint8_t flag = 0u;
    int16_t length, mode, digit, idx, width, firstWidth, X, yy, slot;
    int32_t scaled;
    uint32_t modeSlot;

    buf[0] = (uint8_t)EF_U16(0x00058cb2u);
    buf[1] = (uint8_t)(EF_U16(0x00058cb2u) >> 8);
    if (text == 0u)
        return;
    length = (int16_t)guest_string_length(text);
    if (length <= 1)
        return;
    mode = g_tactical_display_mode ? 8 : 6;
    modeSlot = (uint32_t)(int32_t)mode;
    scaled = ((int32_t)EF_U8(text + (uint32_t)(int32_t)length - 1u) - 0x30) * (int32_t)modeSlot;
    digit = (int16_t)((int16_t)scaled / 10);
    if (digit >= 10 || digit < 0)
        return;
    width = (int16_t)formatted_text_width_48c34(g_tactical_display_mode == 1u ? 0u : 1u, text);
    firstWidth = width;
    store_four_dwords_17cf9c((uint32_t)(int32_t)x, (uint32_t)((int32_t)width + x),
                             (uint32_t)(int32_t)y, (uint32_t)((int32_t)(int16_t)modeSlot + y));
    for (idx = (int16_t)(length - 2); idx >= 0; idx--) {
        uint8_t c;
        uint8_t bl;

        c = EF_U8(text + (uint32_t)(int32_t)idx);
        EF_U8(text + (uint32_t)(int32_t)idx) = 0u;
        width = (int16_t)formatted_text_width_48c34(g_tactical_display_mode == 1u ? 0u : 1u, text);
        X = (int16_t)(width + x);
        bl = (uint8_t)(1u - g_tactical_display_mode);
        buf[0] = c;
        if (c == 0x2eu) {
            draw_formatted_text_mode_48bb0(g_tactical_marker_code, bl, X, y, 0x00185fe4u);
        } else if (c == 0x2bu) {
            draw_formatted_text_mode_48bb0(g_tactical_marker_code, bl, X, y, 0x00185fe8u);
        } else if (c == 0x2du) {
            yy = (int16_t)(y - digit);
            draw_formatted_text_mode_48bb0(g_tactical_marker_code, bl, X, yy,
                                           ef_guest_address(buf));
            modeSlot = (uint32_t)(int32_t)X;
            slot = (int16_t)(yy + (int16_t)(uint16_t)modeSlot);
            draw_formatted_text_mode_48bb0(g_tactical_marker_code,
                                           (uint8_t)(1u - g_tactical_display_mode),
                                           (int32_t)firstWidth,
                                           (int16_t)slot, 0x00185fe8u);
        } else {
            yy = (int16_t)(y - digit);
            draw_formatted_text_mode_48bb0(g_tactical_marker_code,
                                           (uint8_t)(1u - g_tactical_display_mode), X, yy,
                                           ef_guest_address(buf));
            if (digit != 0) {
                buf[0]++;
                if (buf[0] > 0x39u) {
                    buf[0] = 0x30u;
                    flag = 1u;
                } else {
                    flag = 0u;
                }
                draw_formatted_text_mode_48bb0(g_tactical_marker_code,
                                               (uint8_t)(1u - g_tactical_display_mode), X,
                                               (int16_t)(yy + (int16_t)(uint16_t)modeSlot),
                                               ef_guest_address(buf));
            }
            if (flag == 0u)
                digit = 0;
        }
    }
}

/* Original 0x76370 (688 bytes). Palette fade/tint update for the current
 * screen mode (byte 0x12db9e); returns the blend factor (nominally 25). */
int32_t update_screen_palette_76370(uint32_t xIndex, uint32_t yIndex)
{
    int32_t a = EF_S32(0x00142e06u + ((xIndex & 0xffffu) >> 3) * 2u) >> 31;
    int32_t b = EF_S32(0x00142e06u + ((yIndex & 0xffffu) >> 3) * 2u) >> 31;
    int32_t factor = (int32_t)((int16_t)a * (int32_t)(int16_t)b) / 0x19 + 0x19;
    uint8_t mode, slot;

    if (EF_U8(0x001f88eau) != g_scene_control_code)
        g_vision_tint_changed = 1u;
    if ((int16_t)factor != EF_S16(0x0012855cu) || g_vision_tint_changed != 0u) {
        EF_U16(0x0012855cu) = (uint16_t)factor;
        EF_U16(0x001f88eau) = (uint16_t)g_scene_control_code;
    }
    blend_palette_757bc((int16_t)factor, 0x001f74e0u, 0x001f71e0u, 0x001f74e0u, 0x100u, 0u);
    if (g_palette_flash_level != 0u) {
        blend_palette_758c0(g_palette_flash_level, 0x001f74e0u, 0x001f74e0u, 0x3fu, 0x3fu, 0x3fu);
        g_palette_flash_level = (uint8_t)(g_palette_flash_level + 1u);
        if (g_palette_flash_level > 0x32u)
            g_palette_flash_level = 0u;
    }
    mode = g_scene_control_code;
    if (mode == 0x0cu || (mode >= 0x12u && mode <= 0x16u) || mode == 0x1bu || mode == 0x20u ||
        mode == 0x29u || mode == 0x30u || mode == 0x35u || mode == 0x36u || mode == 0x46u ||
        mode == 0x47u) {
        slot = g_vision_fade_mode;
        if (slot == 1u) {
            claim_ui_slot_801e4(0x41, 1u, 0u);
            blend_palette_758c0((uint16_t)(EF_S32(0x001f88eeu) >> 16), 0x001f74e0u,
                                0x001f74e0u, 0x3fu, 0u, 0u);
        } else if (slot == 2u) {
            claim_ui_slot_801e4(0x41, 1u, 0u);
            blend_palette_758c0((uint16_t)(EF_S32(0x001f88ecu) >> 16), 0x001f74e0u,
                                0x001f74e0u, 0u, 0u, 0u);
        }
    }
    mode = g_scene_control_code;
    if (mode == 0x10u || mode == 0x21u) {
        if (g_alternate_palette_active == 0u) {
            apply_palette_d663c(0x00425190u);
            g_alternate_palette_active = 1u;
        }
        return factor;
    }
    if ((g_campaign_render_flags & 0x80u) != 0u && EF_U8(0x0012854au) != 0u &&
        g_scene_transition_flags == 0u &&
        (mode == 0x12u || mode == 0x0cu || mode == 0x13u || mode == 0x14u || mode == 0x36u ||
         mode == 0x15u || mode == 0x16u || mode == 0x29u || mode == 0x18u)) {
        if (g_alternate_palette_active == 0u) {
            apply_palette_d663c(0x00425190u);
            g_alternate_palette_active = 1u;
        }
        return factor;
    }
    if (g_vision_tint_changed != 0u) {
        fade_palette_76948();
        apply_palette_d663c(0x001f74e0u);
        g_vision_tint_changed = 0u;
        g_alternate_palette_active = 0u;
        return factor;
    }
    if (g_alternate_palette_active != 0u) {
        apply_palette_d663c(0x001f74e0u);
        g_vision_tint_changed = 0u;
        g_alternate_palette_active = 0u;
    }
    return factor;
}

/* Original 0x92668 (793 bytes). Pick the current target object for the
 * active display mode; returns its guest pointer or 0. */
ef_addr32 select_target_object_92668(void)
{
    uint8_t mode;
    int32_t id;
    ef_addr32 own, target, other;
    int32_t vec[3];
    int32_t dist;

    if (EF_U32(0x0020f154u) != 0u && g_scene_control_code == 0x18u)
        return EF_U32(0x0020f154u);
    mode = g_scene_control_code;
    if (mode == 0x14u || mode == 0x18u || mode == 0x36u) {
        id = EF_S32(0x001a823cu) >> 16;
        if (id == -1 || id == 0xff)
            return 0u;
        return lookup_filtered_indexed_object((int16_t)id);
    }
    if (mode >= 0x15u && mode <= 0x17u && ((int32_t)g_grid_secondary_selector >> 16) != 0xff &&
        (EF_S32(0x0019bb5cu) >> 16) != 0xff) {
        own = g_world_grid_base + (uint32_t)((EF_S32(0x0019bb5cu) >> 16) * 0xca);
        own = lookup_filtered_indexed_object(
            (int16_t)(EF_S32(own + 0x4eu + (uint32_t)EF_U8(0x0012dc34u) * 2u) >> 16));
        if (own != 0u && (EF_U8(own + 0x24u) & 8u) == 0u) {
            if (mode == 0x15u) {
                target = own;
                vec[0] = EF_S32(target) >> 8;
                vec[1] = EF_S32(target + 4u) >> 8;
                vec[2] = EF_S32(target + 8u) >> 8;
                dist = position_delta_metric(ef_guest_address(vec));
                if (dist <= 0x5000) {
                    EF_U16(0x001a823eu) = EF_U16(target + 0x16u);
                    EF_U16(0x001a8238u) = EF_U16(target + 0x16u);
                }
                return target;
            }
            if (mode == 0x16u) {
                uint32_t partner = EF_U16(own + 0x146u);

                if (partner != 0xffu && partner != (uint32_t)((int32_t)g_grid_secondary_selector >> 16)) {
                    other = lookup_filtered_indexed_object(
                        (int16_t)(EF_S32(own + 0x144u) >> 16));
                    if (other != 0u) {
                        vec[0] = EF_S32(other) >> 8;
                        vec[1] = EF_S32(other + 4u) >> 8;
                        vec[2] = EF_S32(other + 8u) >> 8;
                        dist = position_delta_metric(ef_guest_address(vec));
                        if (dist <= 0x2800) {
                            EF_U16(0x001a823eu) = EF_U16(own + 0x146u);
                            EF_U16(0x001a8238u) = EF_U16(own + 0x16u);
                        }
                        return other;
                    }
                }
            } else {
                if (EF_U16(own + 0x158u) != 0xffu) {
                    other = lookup_filtered_indexed_object(
                        (int16_t)(EF_S32(own + 0x156u) >> 16));
                    if (other != 0u) {
                        vec[0] = EF_S32(other) >> 8;
                        vec[1] = EF_S32(other + 4u) >> 8;
                        vec[2] = EF_S32(other + 8u) >> 8;
                        dist = position_delta_metric(ef_guest_address(vec));
                        if (dist <= 0x2800)
                            EF_U16(0x001a823eu) = EF_U16(own + 0x158u);
                        return other;
                    }
                }
            }
        }
    }
    id = EF_S32(0x001a8234u) >> 16;
    if (id != 0xff) {
        target = lookup_filtered_indexed_object((int16_t)id);
        if (target != 0u)
            return target;
    }
    id = (int32_t)g_position_bin_packed >> 16;
    if (id != 0xff) {
        target = lookup_filtered_indexed_object((int16_t)id);
        if (target != 0u)
            return target;
    }
    if (g_tactical_selected_object != 0u)
        return g_tactical_selected_object;
    return EF_U32(g_scene_follow_source);
}

/* Original 0x92984 (633 bytes). Scene camera update for the node selected by
 * byte 0x12dc35: without a node reset the pending flag and mode byte, else
 * apply the direction keys (0x2144aa bits 0-3) to the angle bytes/words at
 * 0x21454e..0x214551, rebuild the angles, apply the zoom keys (bits 4/5),
 * place the camera at the node position offset by the zoom-scaled basis, and
 * push angles, pair and input triplet to the scene helpers. */
void update_scene_camera_node_92984(void)
{
    ef_addr32 node = lookup_scene_node((int16_t)EF_U8(0x0012dc35u));
    int32_t zoom;

    if (node == 0u) {
        g_scene_change_pending = 1u;
        g_scene_control_code = EF_U8(0x00214486u);
        return;
    }
    init_bounds_d0b68(0x00214404u);
    if (EF_U8(0x002144aau) & 1u)
        EF_U8(0x0021454fu) = (uint8_t)(EF_U8(0x0021454fu) + 2u);
    if (EF_U8(0x002144aau) & 2u)
        EF_U16(0x0021454eu) = (uint16_t)(EF_U16(0x0021454eu) - 0x200u);
    if (EF_U8(0x002144aau) & 4u)
        EF_U8(0x00214551u) = (uint8_t)(EF_U8(0x00214551u) + 2u);
    if (EF_U8(0x002144aau) & 8u)
        EF_U16(0x00214550u) = (uint16_t)(EF_U16(0x00214550u) - 0x200u);
    EF_U16(0x0021454cu) = 0u;
    update_scene_angle_first(0x00214404u, EF_U16(0x0021454eu));
    update_scene_angle_second(0x00214404u, EF_U16(0x00214550u));
    g_scene_angle_saved_first = (uint16_t)angle_d13ac(0x00214404u);
    g_scene_angle_saved_second = (uint16_t)forward_pair_d13dc(0x00214404u);
    g_scene_angle_saved_third = (uint16_t)angle_d13ec(0x00214404u);
    if (EF_U8(0x002144aau) & 0x10u)
        EF_U16(0x0012db9cu) = (uint16_t)(EF_U16(0x0012db9cu) - g_simulation_tick_step);
    if (EF_U8(0x002144aau) & 0x20u)
        EF_U16(0x0012db9cu) = (uint16_t)(EF_U16(0x0012db9cu) + g_simulation_tick_step);
    if ((EF_S32(0x0012db9au) >> 16) < 10)
        EF_U16(0x0012db9cu) = 10u;
    if ((EF_S32(0x0012db9au) >> 16) > 0x3e8)
        EF_U16(0x0012db9cu) = 0x3e8u;
    zoom = -(EF_S32(0x0012db9au) >> 16);
    g_view_motion[0] = (uint32_t)(g_scene_combined_matrix[2] * zoom);
    g_view_motion[1] = (uint32_t)(g_scene_combined_matrix[5] * zoom);
    g_view_motion[2] = (uint32_t)(g_scene_combined_matrix[8] * zoom);
    g_scene_query_pair[0] = (uint32_t)((EF_S32(node) >> 8) + (g_view_motion[0] >> 16));
    g_scene_gate_limit = (uint32_t)((EF_S32(node + 4u) >> 8) + (g_view_motion[1] >> 16));
    g_scene_query_pair[1] = (uint32_t)((EF_S32(node + 8u) >> 8) + (g_view_motion[2] >> 16));
    g_scene_eye_position[1] = (EF_U32(node) << 8) + (uint32_t)g_view_motion[0];
    g_scene_eye_position[0] = (EF_U32(node + 4u) << 8) + (uint32_t)g_view_motion[1];
    g_scene_eye_position[2] = (EF_U32(node + 8u) << 8) + (uint32_t)g_view_motion[2];
    if (scene_metric_reaches_threshold((int32_t)g_scene_query_pair[0], (int32_t)g_scene_gate_limit) == 0u) {
        int32_t metric = scene_metric_remaining();

        g_scene_gate_limit = (uint32_t)metric;
        g_scene_eye_position[0] = (uint32_t)metric << 16;
    }
    request_scene_pair((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_angles((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_second),
                     (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_input_triplet((int32_t)(uint32_t)g_scene_eye_position[1], (int32_t)(uint32_t)g_scene_eye_position[0],
                            (int32_t)(uint32_t)g_scene_eye_position[2]);
}

/* Original 0x98658 (1126 bytes). Draw the loading/progress panel: AL selects the
 * low-resolution (0) or high-resolution (nonzero) layout.  Restores the strip
 * saved by 0x98ac0, prints the message at 0x12dda0, draws a rectangular
 * frame through the record at 0x4208e4..0x4208ec, fills the percentage bar
 * from 0x40c11c, prints the percentage and saves the strips; at 100% the
 * strip rows are copied back and the saved positions invalidated. */
void draw_progress_panel_98658(uint8_t highRes)
{
    char buf[0x50];
    ef_addr32 text = ef_guest_address(buf);
    int32_t percent;
    int32_t length;
    int32_t filled;
    uint32_t textX, textY;

    restore_strip_98ac0(highRes);
    guest_sprintf_a4342(text, 0x0018ad88u, EF_U32(0x0012dda0u));
    length = (int32_t)guest_string_length(EF_U32(0x0012dda0u));
    if (highRes == 0u) {
        draw_glyph_string_eb008(0xfu, (uint32_t)(0x140 - (length * 4 + length)) >> 1, 0xa5u, text);
        filled = (int32_t)((uint32_t)EF_S32(0x0040c11cu) * 0xdau) / 100;
        put_screen_rows_eb050(0xfu, 0xa0u, 0x23u, 0x1eu, 0x0040c124u);
        g_tactical_pending_line.x0 = 0xfu;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.y0 = 0xa0u;
        g_tactical_pending_line.x1 = 0x32u;
        g_tactical_pending_line.y1 = 0xa0u;
        forward_record_cf78c();
        g_tactical_pending_line.x0 = 0x32u;
        g_tactical_pending_line.x1 = 0x32u;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.y0 = 0xa0u;
        g_tactical_pending_line.y1 = 0xbeu;
        forward_record_cf78c();
        g_tactical_pending_line.x0 = 0x32u;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.y0 = 0xbeu;
        g_tactical_pending_line.x1 = 0xfu;
        g_tactical_pending_line.y1 = 0xbeu;
        forward_record_cf78c();
        g_tactical_pending_line.x0 = 0xfu;
        g_tactical_pending_line.x1 = 0xfu;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.y0 = 0xbeu;
        g_tactical_pending_line.y1 = 0xa0u;
        forward_record_cf78c();
        fill_rect_ceccc(7u, 0x32, 0xae, filled + 0x32, 0xaf);
        filled += 0x32;
        save_and_draw_strip_98b68((uint32_t)(int32_t)(int16_t)filled, 0xa0u);
        textY = 0xadu;
        textX = 0u;
    } else {
        draw_glyph_string_eb008(0xfu, (uint32_t)(0x280 - (length * 4 + length)) >> 1, 0x16du, text);
        filled = (int32_t)((uint32_t)EF_S32(0x0040c11cu) * 0x1b6u) / 100;
        put_screen_rows_eb050(0x41u, 0x168u, 0x23u, 0x1eu, 0x0040c124u);
        g_tactical_pending_line.x1 = 0x64u;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.x0 = 0x41u;
        g_tactical_pending_line.y0 = 0x168u;
        g_tactical_pending_line.y1 = 0x168u;
        forward_record_cf78c();
        g_tactical_pending_line.x0 = 0x64u;
        g_tactical_pending_line.x1 = 0x64u;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.y0 = 0x168u;
        g_tactical_pending_line.y1 = 0x186u;
        forward_record_cf78c();
        g_tactical_pending_line.x1 = 0x64u;
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.x0 = 0x41u;
        g_tactical_pending_line.y0 = 0x186u;
        g_tactical_pending_line.y1 = 0x186u;
        forward_record_cf78c();
        g_tactical_pending_line.color = 7u;
        g_tactical_pending_line.x0 = 0x41u;
        g_tactical_pending_line.y0 = 0x168u;
        g_tactical_pending_line.x1 = 0x41u;
        g_tactical_pending_line.y1 = 0x186u;
        forward_record_cf78c();
        fill_rect_ceccc(7u, 0x64, 0x176, filled + 0x64, 0x177);
        filled += 0x64;
        save_and_draw_strip_98b68((uint32_t)(int32_t)(int16_t)filled, 0x168u);
        textY = 0x175u;
        textX = 1u;
    }
    guest_sprintf_a4342(text, 0x0018ad8cu, (uint32_t)EF_S32(0x0040c11cu));
    percent = EF_S32(0x0040c11cu);
    if (percent < 10)
        draw_glyph_string_eb008(0xfu, textX ? 0x4du : 0x1bu, textY, text);
    else if (percent < 100)
        draw_glyph_string_eb008(0xfu, textX ? 0x4au : 0x18u, textY, text);
    else
        draw_glyph_string_eb008(0xfu, textX ? 0x47u : 0x15u, textY, text);
    toggle_page_dc250();
    if (EF_S32(0x0040c11cu) == 100) {
        if (textX)
            put_screen_rows_eb050(0x41u, 0x168u, 0x1fcu, 0x1eu, 0x00408590u);
        else
            put_screen_rows_eb050(0xfu, 0xa0u, 0xfdu, 0x1eu, 0x00408590u);
        EF_U16(0x0040cd72u) = 0xffffu;
        EF_U16(0x0040cd74u) = 0xffffu;
    }
}

/* Original 0xacbe4 (980 bytes). Pointer hit test: poll the pointer device
 * (0xac854), store the position/button state in RESULT (+0x18..+0x1e), then
 * either keep the captured target at RESULT+0x45/0x49 (when its button bit is
 * held) or search the widget table at 0x41eda8 from the top for the first
 * enabled widget under the pointer (corner 3x3 excluded) and, inside it, for
 * the child (list head at +0x91, next at +0x21) under the pointer. */
void hit_test_pointer_acbe4(ef_addr32 result)
{
    int16_t px, py;
    uint8_t hitWidget = 0u;
    uint8_t hitInner = 0u;
    int16_t i;
    ef_addr32 obj = 0u;
    ef_addr32 child;
    int32_t slot;

    poll_pointer_device_ac854();
    px = (int16_t)(uint16_t)g_ui_cursor_x;
    py = (int16_t)(uint16_t)g_ui_cursor_y;
    EF_U16(result + 0x18u) = (uint16_t)px;
    EF_U16(result + 0x1au) = (uint16_t)py;
    EF_U8(result + 0x1cu) = EF_U8(0x0041f2f1u);
    EF_U8(result + 0x1eu) = (uint8_t)((EF_U8(result + 0x1eu) & 0xfeu) | (EF_U8(0x0041f2f2u) != 0u));
    EF_U8(result + 0x1eu) = (uint8_t)((EF_U8(result + 0x1eu) & 0xfdu) |
                                      ((EF_U8(0x0041f2f0u) != 0u) << 1));
    EF_U8(result + 0x1eu) = (uint8_t)((EF_U8(result + 0x1eu) & 0xfbu) |
                                      ((EF_U8(0x0041f2f3u) != 0u) << 2));
    if (EF_U32(result + 0x49u) != 0u && (EF_U8(result + 0x1eu) & 1u) != 0u) {
        EF_U16(result) = EF_U16(result + 0x4du);
        EF_U32(result + 4u) = EF_U32(result + 0x45u);
        EF_U16(result + 0xcu) = EF_U16(result + 0x4fu);
        EF_U32(result + 0x10u) = EF_U32(result + 0x49u);
        goto done;
    }
    for (i = (int16_t)(g_ui_state_word_41eed8 - 1u); i >= 0 && hitWidget == 0u; i--) {
        uint16_t id = EF_U16(0x0041eda8u + (uint32_t)(int32_t)i * 2u);
        int32_t x, y, w, h;

        if (id == 0u)
            continue;
        obj = EF_U32(0x0041edfcu + (uint32_t)id * 4u);
        if ((EF_U8(obj + 0x3bu) & 4u) == 0u)
            continue;
        if (EF_U8(obj + 0xc1u) < EF_U8(0x0041f2e0u))
            continue;
        x = EF_S16(obj + 0x41u);
        y = EF_S16(obj + 0x43u);
        w = EF_S16(obj + 0x45u);
        h = EF_S16(obj + 0x47u);
        if (px < x || x + w <= px || py < y || y + h <= py)
            continue;
        if (!(px >= x + 3 || py >= y + 3))
            continue;
        hitWidget = 1u;
        EF_U32(result + 4u) = obj;
        EF_U16(result) = id;
        {
            int32_t e = EF_S16(obj + 0x71u), g = EF_S16(obj + 0x73u);
            int32_t f = EF_S16(obj + 0x75u), hh = EF_S16(obj + 0x77u);

            if (px < x + e || px >= x + e + f)
                continue;
            if (py < y + g || py >= y + g + hh)
                continue;
            hitInner = 1u;
        }
    }
    if (hitWidget == 0u) {
        EF_U16(result) = 0u;
        EF_U32(result + 4u) = 0u;
        EF_U16(result + 0xcu) = 0u;
        EF_U32(result + 0x10u) = 0u;
        goto done;
    }
    EF_U16(result + 0xcu) = 0u;
    EF_U32(result + 0x10u) = 0u;
    slot = 1;
    child = EF_U32(obj + 0x91u);
    while (child != 0u) {
        int32_t cx = EF_S16(child);
        int32_t cy = EF_S16(child + 2u);
        int32_t cw = EF_U16(child + 4u);
        int32_t ch = EF_U16(child + 6u);
        int32_t ox = EF_S16(obj + 0x41u);
        int32_t oy = EF_S16(obj + 0x43u);
        int32_t lo, top;

        if ((EF_U8(child + 0x1du) & 0x40u) == 0u) {
            if ((EF_U8(child + 0x8cu) & 0x1fu) != 0u) {
                lo = ox + cx;
                top = oy + cy;
                if (px >= lo && px < lo + cw && py >= top && py < top + ch) {
                    EF_U32(result + 0x10u) = child;
                    EF_U16(result + 0xcu) = (uint16_t)slot;
                    break;
                }
            } else if (hitInner != 0u) {
                lo = EF_S16(obj + 0x71u) + ox - EF_S16(obj + 0x69u) + cx;
                top = EF_S16(obj + 0x73u) + oy - EF_S16(obj + 0x6bu) + cy;
                if (lo <= px && lo + cw > px && top <= py && top + ch > py) {
                    EF_U32(result + 0x10u) = child;
                    EF_U16(result + 0xcu) = (uint16_t)slot;
                    break;
                }
            }
        }
        child = EF_U32(child + 0x21u);
        slot++;
    }
done:
    g_pointer_x = (uint16_t)px;
    g_pointer_y = (uint16_t)py;
}

/* Original 0xb1f80 (618 bytes). Dump a record to HANDLE: the record type byte
 * at +0xb (0..2) picks one of three format strings/name tables and prints the
 * header fields, then the trailing records via 0xb21ec / 0xb2a2c. */
void dump_record_b1f80(ef_addr32 rec, uint32_t handle)
{
    uint8_t type = EF_U8(rec + 0xbu);
    uint32_t nameC, nameD, nameE, extra;
    ef_addr32 fmt;

    if (type <= 2u) {
        nameD = EF_U32(0x0013336cu + (uint32_t)EF_U8(rec + 0xdu) * 4u);
        nameE = EF_U32(0x00132f5cu + (uint32_t)EF_U8(rec + 0xeu) * 4u);
        extra = EF_U32(rec + 0xfu);
        if (type == 0u) {
            fmt = 0x0018dee4u;
            nameC = EF_U32(0x00132d34u + (uint32_t)EF_U8(rec + 0xcu) * 4u);
        } else if (type == 1u) {
            fmt = 0x0018df44u;
            nameC = EF_U32(0x001333f8u + (uint32_t)EF_U8(rec + 0xcu) * 4u);
        } else {
            fmt = 0x0018dfa4u;
            nameC = EF_U32(0x00133488u + (uint32_t)EF_U8(rec + 0xcu) * 4u);
        }
        print_to_handle_b1bb0(handle, fmt, nameC, nameD, nameE, extra,
                       (uint32_t)(EF_S32(rec + 0x11u) >> 16),
                       (uint32_t)EF_U8(rec + 0x15u), (uint32_t)EF_U8(rec + 0x16u),
                       (uint32_t)(EF_S32(rec + 0x15u) >> 16),
                       (uint32_t)(EF_S32(rec + 0x27u) >> 16), (uint32_t)(EF_S32(rec + 0x29u) >> 16),
                       (uint32_t)(EF_S32(rec + 0x2bu) >> 16), (uint32_t)(EF_S32(rec + 0x2du) >> 16),
                       (uint32_t)(EF_S32(rec + 0x17u) >> 16), (uint32_t)(EF_S32(rec + 0x19u) >> 16),
                       (uint32_t)(EF_S32(rec + 0x1bu) >> 16), (uint32_t)(EF_S32(rec + 0x1du) >> 16),
                       (uint32_t)(EF_S32(rec + 0x1fu) >> 16), (uint32_t)(EF_S32(rec + 0x21u) >> 16),
                       (uint32_t)(EF_S32(rec + 0x23u) >> 16), (uint32_t)(EF_S32(rec + 0x25u) >> 16),
                       (uint32_t)(EF_S32(rec + 0x2fu) >> 16), (uint32_t)(EF_S32(rec + 0x4fu) >> 16));
    }
    print_record_b21ec(EF_U32(rec + 0x4du), handle);
    print_to_handle_b1bb0(handle, 0x0018e004u);
    print_coordinate_record_b2a2c(rec + 0x3bu, handle);
}

/* Original 0xbd92c (666 bytes). Try to satisfy every entry (10-byte records at
 * DESC+6, count at DESC+5) of a requirement list against OBJ: for each entry
 * the pattern string (+4) is scanned up to 8 characters or a '%' for the first
 * character whose available amount (OBJ+0x33 minus OBJ+0x37 table) covers the
 * entry's amount (+3) and which 0xbd8c8 accepts; the choice is recorded in two
 * scratch byte tables and charged to OBJ+0x37.  When an entry cannot be met
 * the earlier charges are rolled back and 0 is returned; otherwise the claims
 * are issued through 0xbe208 and 1 is returned.  The early return for an OBJ
 * without +0x32 leaves the upper half of EDX in the result. */
uint32_t reserve_requirements_bd92c(ef_addr32 obj, ef_addr32 desc, ef_addr32 owner, uint16_t cx)
{
    ef_addr32 tableA, tableB;
    int16_t count, i, j;
    uint16_t flag;
    uint16_t claimed;

    if (EF_U8(obj + 0x32u) == 0u)
        return desc & 0xffff0000u;
    count = (int16_t)EF_U8(desc + 5u);
    tableA = guest_fn_cc6c0_x(EF_U8(desc + 5u), 0x0018ec30u);
    tableB = guest_fn_cc6c0_x(EF_U8(desc + 5u), 0x0018ec50u);
    fill_bytes_b3fb0(tableA, 0u, EF_U8(desc + 5u));
    fill_bytes_b3fb0(tableB, 0u, EF_U8(desc + 5u));
    for (i = 0; (int16_t)EF_U8(desc + 5u) > i; i++) {
        ef_addr32 entry = EF_U32(desc + 6u) + (uint32_t)((int32_t)i * 10);

        if (EF_U16(entry) == 0u)
            continue;
        flag = 1u;
        for (j = 0; j < 8 && flag != 0u; j++) {
            uint32_t ch = EF_U8(EF_U32(entry + 4u) + (uint32_t)(int32_t)j);
            uint32_t have, used, need;

            if (ch == 0x25u)
                break;
            have = EF_U8(EF_U32(obj + 0x33u) + ch);
            used = EF_U8(EF_U32(obj + 0x37u) + ch);
            need = EF_U8(entry + 3u);
            if ((int32_t)(have - used) < (int32_t)need)
                continue;
            if (nth_match_exists_bd8c8((uint8_t)ch, (int16_t)need, EF_U8(desc), obj, owner) == 0u)
                continue;
            EF_U8(entry + 8u) = (uint8_t)ch;
            EF_U8(tableA + (uint32_t)(int32_t)i) = (uint8_t)ch;
            EF_U8(tableB + (uint32_t)(int32_t)i) = EF_U8(entry + 3u);
            EF_U8(EF_U32(obj + 0x37u) + ch) = (uint8_t)(EF_U8(EF_U32(obj + 0x37u) + ch) + EF_U8(entry + 3u));
            flag = 0u;
            j++;
            break;
        }
        if (flag != 0u) {
            int16_t k;

            for (k = 0; k < i; k++) {
                if (EF_U16(EF_U32(desc + 6u) + (uint32_t)((int32_t)k * 10)) != 0u) {
                    uint32_t slot = EF_U8(tableA + (uint32_t)(int32_t)k);

                    EF_U8(EF_U32(obj + 0x37u) + slot) =
                        (uint8_t)(EF_U8(EF_U32(obj + 0x37u) + slot) - EF_U8(tableB + (uint32_t)(int32_t)k));
                }
            }
            if (tableA != 0u)
                guest_fn_cc768(tableA);
            if (tableB != 0u)
                guest_fn_cc768(tableB);
            return 0u;
        }
    }
    claimed = 0u;
    for (i = 0; i < (int16_t)EF_U8(desc + 5u); i++) {
        ef_addr32 entry = EF_U32(desc + 6u) + (uint32_t)((int32_t)i * 10);

        if (EF_U16(entry) != 0u) {
            claim_idle_nodes_be208((uint32_t)(int32_t)EF_S16(obj + 9u), (uint32_t)(int32_t)(int16_t)cx,
                                   (uint32_t)(int32_t)(int16_t)claimed, entry, owner);
            claimed++;
        }
    }
    (void)count;
    if (tableA != 0u)
        guest_fn_cc768(tableA);
    if (tableB != 0u)
        guest_fn_cc768(tableB);
    return 1u;
}

/* Original 0xbe7e4 (827 bytes). For each of the CTX+0x12 group records
 * (0x7c bytes each at CTX+0x13) allocate a 22-byte-per-slot record table
 * (+0x69) and a word table (+0x78) sized by the group's count (+1), then walk
 * the node list whose head pointer is stored at HEADPTR and, for every node
 * that matches the group (owner block byte +9 below LIMIT and the key words at
 * +0x19..+0x27 matching the group index/CTX+0x10, or VALUE for CTX+0xa == 2),
 * claim it (+0x17, owner +9 incremented), clone its owner block into the next
 * slot and remember its +0x13 id, until the group's slots are full. */
void collect_group_nodes_be7e4(ef_addr32 ctx, ef_addr32 headPtr, uint32_t value, uint8_t limit)
{
    int16_t j;

    for (j = 0; (int16_t)EF_U8(ctx + 0x12u) > j; j++) {
        ef_addr32 group = EF_U32(ctx + 0x13u) + (uint32_t)((int32_t)j * 0x7c);
        uint32_t m = EF_U8(group + 1u);
        ef_addr32 node, table, ids;
        int16_t k = 0;

        node = 0u;
        node = EF_U32(headPtr);
        EF_U32(group + 0x69u) = guest_fn_cc6c0_z(m * 0x16u, 0x0018ecbcu, m);
        EF_U32(group + 0x78u) = guest_fn_cc6c0_z(m * 2u, 0x0018ecf0u, m);
        if (node == 0u)
            continue;
        while (1) {
            ef_addr32 owner, src, slot;
            uint16_t match = 0u;

            if ((int16_t)EF_U8(group + 1u) <= k)
                break;
            if (EF_U8(node + 0xbu) == 0u) {
                owner = EF_U32(node + 0x4du);
                if (EF_U8(owner + 9u) < limit) {
                    if (EF_U8(ctx + 0xau) == 2u) {
                        if (EF_U16(node + 0x19u) == (uint16_t)value && EF_U16(node + 0x21u) == 0u)
                            match = 1u;
                    } else if (EF_U16(node + 0x19u) == EF_U16(ctx + 0x10u) &&
                               (uint16_t)j == EF_U16(node + 0x21u)) {
                        match = 1u;
                    } else if (EF_U16(node + 0x1bu) == EF_U16(ctx + 0x10u) &&
                               (uint16_t)j == EF_U16(node + 0x23u)) {
                        match = 1u;
                    } else if (EF_U16(node + 0x1du) == EF_U16(ctx + 0x10u) &&
                               (uint16_t)j == EF_U16(node + 0x25u)) {
                        match = 1u;
                    } else if (EF_U16(node + 0x1fu) == EF_U16(ctx + 0x10u) &&
                               (uint16_t)j == EF_U16(node + 0x27u)) {
                        match = 1u;
                    }
                }
            }
            if (match != 0u) {
                uint32_t copy;

                EF_U16(node + 0x17u) = (uint16_t)(EF_U16(node + 0x17u) + 1u);
                owner = EF_U32(node + 0x4du);
                EF_U8(owner + 9u) = (uint8_t)(EF_U8(owner + 9u) + 1u);
                copy = alloc_checked_cc744(EF_U32(EF_U32(node + 0x4du)));
                table = EF_U32(group + 0x69u);
                slot = table + (uint32_t)((int32_t)k * 0x16);
                EF_U32(slot) = copy;
                src = EF_U32(node + 0x4du);
                EF_U8(slot + 4u) = EF_U8(src + 4u);
                EF_U8(slot + 5u) = EF_U8(src + 5u);
                EF_U8(slot + 6u) = EF_U8(src + 6u);
                EF_U8(slot + 7u) = EF_U8(src + 7u);
                EF_U8(slot + 8u) = EF_U8(src + 8u);
                EF_U16(slot + 0xau) = EF_U16(src + 0xau);
                EF_U8(slot + 9u) = EF_U8(src + 9u);
                EF_U16(slot + 0xcu) = EF_U16(src + 0xcu);
                EF_U16(slot + 0xeu) = EF_U16(src + 0xeu);
                EF_U16(slot + 0x10u) = EF_U16(src + 0x10u);
                EF_U16(slot + 0x12u) = EF_U16(src + 0x12u);
                EF_U16(slot + 0x14u) = EF_U16(src + 0x14u);
                ids = EF_U32(group + 0x78u);
                EF_U16(ids + (uint32_t)((int32_t)k * 2)) = EF_U16(node + 0x13u);
                k++;
            }
            node = EF_U32(node + 4u);
            if (node == 0u)
                break;
        }
    }
}

/* Original 0xccdbc (882 bytes). Gather up to COUNT matching nodes from the
 * list whose head pointer is *HEADPTR (type B, unclaimed, same 64-bit key as
 * KEY, kind not 1/2 and pair-matching), claim them for request A, then create
 * the request object (type 2/0x14, 0x7c-byte group, 0x19-byte detail record),
 * insert it into the list and return A + 1. */
uint32_t build_group_request_ccdbc(uint32_t a, uint8_t b, uint8_t count, ef_addr32 key,
                                   ef_addr32 owner, uint32_t arg1, ef_addr32 headPtr,
                                   uint32_t arg3, uint32_t arg4)
{
    ef_addr32 table, node, req, grp, detail;
    int16_t n = 0;
    int16_t i;

    (void)arg3;
    table = guest_fn_cc6c0_x((uint32_t)count * 2u, 0x0018f454u);
    node = EF_U32(headPtr);
    while (node != 0u && n < (int16_t)count) {
        if (EF_U8(node + 0xcu) == b && EF_U16(node + 9u) == 0u &&
            EF_U32(node + 0x3bu) == EF_U32(key) && EF_U32(node + 0x3fu) == EF_U32(key + 4u) &&
            EF_U8(node + 0xdu) != 1u && EF_U8(node + 0xdu) != 2u &&
            ((uint16_t)pair_matches_cc7e8(EF_U8(node + 0xbu), EF_U8(node + 0xcu)) != 0u ||
             (uint16_t)pair_matches_cc81c(EF_U8(node + 0xbu), EF_U8(node + 0xcu)) != 0u)) {
            EF_U16(node + 0x21u) = 0u;
            EF_U16(node + 9u) = 1u;
            EF_U16(node + 0x19u) = (uint16_t)a;
            EF_U16(owner + 0x32u) = (uint16_t)(EF_U16(owner + 0x32u) - 1u);
            EF_U16(table + (uint32_t)((int32_t)n * 2)) = EF_U16(node + 0x13u);
            n++;
        }
        node = EF_U32(node + 4u);
    }

    req = guest_fn_cc6c0_z(0x1bu, 0x0018f484u, 0x1bu);
    EF_U8(req + 9u) = 2u;
    EF_U8(req + 0xau) = 0x14u;
    EF_U8(req + 0xcu) = 0u;
    EF_U16(req + 0xeu) = 0xffffu;
    EF_U8(req + 0x12u) = 1u;
    EF_U16(req + 0x17u) = 0u;
    EF_U16(req + 0x19u) = 0u;
    EF_U8(req + 0xbu) = EF_U8(owner + 9u);
    EF_U16(req + 0x10u) = (uint16_t)a;
    grp = guest_fn_cc6c0_z(0x7cu, 0x0018f4c0u, 0x7cu);
    EF_U32(req + 0x13u) = grp;
    EF_U8(grp) = b;
    EF_U8(grp + 1u) = count;
    EF_U8(grp + 2u) = 3u;
    EF_U8(grp + 3u) = 0u;
    EF_U32(grp + 8u) = EF_U32(owner + 0x16u);
    EF_U32(grp + 0xcu) = EF_U32(owner + 0x1au);
    EF_U32(grp + 0x10u) = EF_U32(owner + 0x1eu);
    EF_U16(grp + 0x14u) = EF_U16(key + 0xcu);
    EF_U16(grp + 0x16u) = EF_U16(key + 0xeu);
    EF_U16(grp + 0x18u) = EF_U16(key + 0x10u);
    EF_U8(grp + 0x3au) = 0xffu;
    EF_U32(grp + 0x3bu) = 0u;
    fill_bytes_b3fb0(grp + 0x3fu, 0u, 0x12u);
    EF_U32(grp + 0x69u) = 0u;
    EF_U32(grp + 0x51u) = 0u;
    fill_bytes_b3fb0(grp + 0x55u, 0u, 0x14u);
    EF_U32(grp + 0x74u) = 0u;
    EF_U8(grp + 0x6du) = 0xffu;
    EF_U16(grp + 0x6eu) = 0xffffu;
    EF_U16(grp + 0x70u) = 0xffffu;
    EF_U16(grp + 0x72u) = 1u;
    EF_U32(EF_U32(req + 0x13u) + 0x78u) = guest_fn_cc6c0_z((uint32_t)count * 2u, 0x0018f4f8u, 2u);
    for (i = 0; i < (int16_t)count; i++)
        EF_U16(EF_U32(EF_U32(req + 0x13u) + 0x78u) + (uint32_t)((int32_t)i * 2)) =
            EF_U16(table + (uint32_t)((int32_t)i * 2));
    grp = EF_U32(req + 0x13u);
    EF_U16(grp + 0x1au) = 0u;
    EF_U16(grp + 0x1cu) = 1u;
    EF_U16(grp + 0x1eu) = 0u;
    detail = guest_fn_cc6c0_z(0x19u, 0x0018f52cu, 0x19u);
    EF_U32(EF_U32(req + 0x13u) + 0x20u) = detail;
    EF_U32(detail) = EF_U32(owner + 0x16u);
    EF_U32(detail + 4u) = EF_U32(owner + 0x1au);
    EF_U16(detail + 8u) = EF_U16(key + 0xcu);
    EF_U16(detail + 0xau) = EF_U16(key + 0xeu);
    EF_U16(detail + 0xcu) = 0u;
    EF_U16(detail + 0xeu) = 0u;
    EF_U16(detail + 0x10u) = (uint16_t)g_campaign_hour;
    EF_U16(detail + 0x12u) = (uint16_t)g_campaign_minute;
    EF_U16(detail + 0x14u) = EF_U16(0x001379a4u);
    EF_U16(detail + 0x16u) = 0u;
    EF_U8(detail + 0x18u) =
        ((uint16_t)node_has_negative_flag_cc468(EF_U8(owner + 9u), arg4) != 0u) ? 0xfu : 0xeu;
    guest_fn_bc570_x(req, arg1, headPtr);
    a++;
    if (table != 0u)
        guest_fn_cc768(table);
    return a;
}

/* Original 0xcff80 (728 bytes). Intersect the segment SEG (two 3-vectors at
 * +0 and +0xc) with COUNT 0x4a-byte planes at PLANES; the nearest hit to the
 * segment start (approximate distance) is stored at 0x4208f0..0x4208f8.
 * Returns whether any plane was hit. */
uint32_t nearest_segment_hit_cff80(ef_addr32 seg, uint32_t count, ef_addr32 planes)
{
    int32_t org[3], dir[3], out[3];
    int32_t best = 0x7fffffff;
    int32_t lo, hi, a, b;
    ef_addr32 plane = planes;
    int32_t s0, s1, s2, e0, e1, e2;

    if (count == 0u)
        return 0u;
    s0 = (int32_t)EF_U32(seg);
    s1 = (int32_t)EF_U32(seg + 4u);
    s2 = (int32_t)EF_U32(seg + 8u);
    e0 = (int32_t)EF_U32(seg + 0xcu);
    e1 = (int32_t)EF_U32(seg + 0x10u);
    e2 = (int32_t)EF_U32(seg + 0x14u);
    lo = (s1 >= e1) ? e1 : s1;
    hi = (s1 > e1) ? s1 : e1;
    a = forward_triple_cff64(seg);
    b = forward_triple_cff64(seg + 0xcu);
    if (a > b) {
        org[0] = s0; org[1] = s1; org[2] = s2;
        dir[0] = e0 - s0; dir[1] = e1 - s1; dir[2] = e2 - s2;
    } else {
        org[0] = e0; org[1] = e1; org[2] = e2;
        dir[0] = s0 - e0; dir[1] = s1 - e1; dir[2] = s2 - e2;
    }
    EF_U8(0x0015b7c9u) = 0xfu;
    EF_U8(0x0015b7c8u) = 0xfu;
    if (forward_triple_cff64(ef_guest_address(dir)) < 0x64) {
        EF_U8(0x0015b7c9u) = 8u;
        EF_U8(0x0015b7c8u) = 7u;
    }
    do {
        int32_t p18 = (int32_t)EF_U32(plane + 0x18u) >> 16;
        int32_t p1a = (int32_t)EF_U32(plane + 0x1au) >> 16;

        if (p1a > lo && p18 < hi) {
            int32_t p10 = (int32_t)EF_U32(plane + 0x10u) >> 16;
            int32_t p12 = (int32_t)EF_U32(plane + 0x12u) >> 16;
            int32_t p16 = (int32_t)EF_U32(plane + 0x16u) >> 16;
            int32_t p14 = (int32_t)EF_U32(plane + 0x14u) >> 16;
            uint32_t m1 = (uint32_t)(p10 > s0) | ((uint32_t)(p12 < s0) << 1) |
                          ((uint32_t)(p16 < s2) << 2) | ((uint32_t)(p14 > s2) << 3);
            uint32_t m2 = (uint32_t)(p10 > e0) | ((uint32_t)(p12 < e0) << 1) |
                          ((uint32_t)(p16 < e2) << 2) | ((uint32_t)(p14 > e2) << 3);

            if ((m1 & m2) == 0u) {
                uint32_t h28 = (uint32_t)((int32_t)EF_U32(plane + 0x28u) >> 16);
                uint32_t h2a = (uint32_t)((int32_t)EF_U32(plane + 0x2au) >> 16);
                uint32_t h2c = (uint32_t)((int32_t)EF_U32(plane + 0x2cu) >> 16);
                uint32_t h2e = (uint32_t)((int32_t)EF_U32(plane + 0x2eu) >> 16);
                uint32_t k = h2e << 15;
                uint32_t d1 = (uint32_t)s0 * h28 + (uint32_t)s1 * h2a + (uint32_t)s2 * h2c + k;
                uint32_t d2 = (uint32_t)e0 * h28 + (uint32_t)e1 * h2a + (uint32_t)e2 * h2c + k;

                if ((int32_t)(d1 ^ d2) < 0 &&
                    ray_hits_plane_cfde4(ef_guest_address(out), ef_guest_address(dir),
                                         ef_guest_address(org), plane) != 0u) {
                    int32_t dist = (int16_t)approx_distance3_16_b3830(
                        (int16_t)(out[0] - (int16_t)s0), (int16_t)(out[1] - (int16_t)s1),
                        (int16_t)((uint16_t)out[2] - (uint16_t)s2));

                    if (dist < best) {
                        best = dist;
                        EF_U32(0x004208f0u) = (uint32_t)out[0];
                        EF_U32(0x004208f4u) = (uint32_t)out[1];
                        EF_U32(0x004208f8u) = (uint32_t)out[2];
                    }
                }
            }
        }
        plane += 0x4au;
    } while (--count != 0u);
    return best != 0x7fffffff;
}

/* Original 0xe1e6c (1257 bytes). Word-wrap the NUL-terminated text TEXT for
 * font FONT into the line-node chain hanging off OBJ+0xc7 (each 0x12-byte node:
 * +0 x, +2 y, +4 char count, +6 text start, +0xa next, +0xe prev), handling
 * spaces, newlines (0xd) and tabs (9), then flag the object and redraw it. */
#define E1E6C_NEXT_NODE(node, obj)                                         \
    do {                                                                   \
        ef_addr32 next_ = EF_U32((node) + 0xau);                           \
        if (next_ != 0u) {                                                 \
            (node) = next_;                                                \
        } else {                                                           \
            next_ = alloc_zeroed_ab840(0x12u);                             \
            if (next_ == 0u)                                               \
                fatal_with_arg_e1948(obj);                                 \
            EF_U32((node) + 0xau) = next_;                                 \
            (node) = next_;                                                \
        }                                                                  \
    } while (0)

void wrap_text_lines_e1e6c(ef_addr32 obj, ef_addr32 text, uint8_t font)
{
    ef_addr32 node, old;
    uint16_t cdx, x0, xs, y, n, cnt9, savedX, savedN;
    int16_t maxX;
    ef_addr32 savedT;
    uint32_t t10, c;
    int32_t xv;

    if (obj == 0u || font >= 10u || EF_U8(0x00419adau + ((uint32_t)font << 11)) == 0u)
        return;
    t10 = (uint32_t)font * 10u;
    EF_U8(obj + 0xcbu) = (uint8_t)((EF_U8(obj + 0xcbu) & 0xe1u) | (uint8_t)(((uint32_t)font & 0xfu) * 2u));
    if (text == 0u) {
        EF_U8(obj + 0xcbu) = (uint8_t)(EF_U8(obj + 0xcbu) & 0xfeu);
        if (g_ui_state_byte_41f2e5 != 0u)
            return;
        redraw_item_a5ef8(EF_U8(obj + 0x10u));
        return;
    }
    node = EF_U32(obj + 0xc7u);
    if (node == 0u) {
        node = alloc_zeroed_ab840(0x12u);
        if (node == 0u)
            fatal_with_arg_e1948(obj);
        EF_U32(obj + 0xc7u) = node;
    }
    maxX = (int16_t)(EF_U16(obj + 0x65u) - EF_U16(obj + 0xd0u));
    x0 = EF_U16(obj + 0xd2u);
    cdx = x0;
    xs = x0;
    y = EF_U16(obj + 0xd4u);
    EF_U32(node + 6u) = text;
    EF_U16(node) = cdx;
    EF_U16(node + 2u) = y;
    n = 0u;
    cnt9 = 0u;
    savedT = 0u;
    savedX = 0u;
    savedN = 0u;
    if (EF_U8(text) == 0u)
        goto post;
main_loop:
    c = EF_U8(text);
    if (c == 0x20u) {
        cdx = (uint16_t)(cdx + EF_U8(0x001378d9u + t10));
        if ((int16_t)cdx < maxX) {
            text++;
            if (n == 0u) {
                EF_U16(node) = cdx;
                EF_U32(node + 6u) = text;
                goto check;
            }
            n++;
            goto check;
        }
        text++;
        goto check;
    }
    if (c == 0xdu) {
        if (n != 0u) {
            old = node;
            E1E6C_NEXT_NODE(node, obj);
            EF_U16(old + 4u) = n;
        }
        text++;
        n = 0u;
        cnt9 = 0u;
        EF_U16(node) = x0;
        y = (uint16_t)(y + EF_U8(0x001378dbu + t10));
        EF_U32(node + 6u) = text;
        xs = x0;
        cdx = x0;
        EF_U16(node + 2u) = y;
        goto check;
    }
    if (c == 9u) {
        if (cnt9 == 0u) {
            int32_t lim = (int32_t)(int16_t)EF_U16(obj + 0xd8u) + (int32_t)(int16_t)x0;

            if (lim > (int32_t)(int16_t)cdx)
                cdx = (uint16_t)(x0 + EF_U16(obj + 0xd8u));
        } else {
            int32_t tw = (int32_t)EF_U8(0x001378dcu + t10);
            int32_t q = ((int32_t)(int16_t)cdx - (int32_t)(int16_t)x0) / tw;

            cdx = (uint16_t)((q + 1) * tw + (int32_t)(int16_t)x0);
        }
        cnt9++;
        if ((int16_t)cdx >= maxX) {
            text++;
            goto check;
        }
        if (n == 0u) {
            text++;
            EF_U16(node) = cdx;
            EF_U32(node + 6u) = text;
            goto check;
        }
        old = node;
        EF_U16(node + 4u) = n;
        E1E6C_NEXT_NODE(node, obj);
        EF_U16(node) = cdx;
        text++;
        EF_U16(node + 2u) = y;
        n = 0u;
        EF_U32(node + 6u) = text;
        goto check;
    }
    if (EF_U8(0x004198d2u + ((uint32_t)font << 11) + c * 8u) == 0u) {
        if (EF_U8(text) != 0u) {
            text++;
            n++;
        }
        goto check;
    }
    savedX = cdx;
    savedT = text;
    savedN = n;
    if (EF_U8(text) == 0u)
        goto check;
inner:
    c = EF_U8(text);
    if (EF_U8(0x004198d2u + ((uint32_t)font << 11) + c * 8u) == 0u)
        goto check;
    cdx = (uint16_t)(cdx + EF_U8(0x004198d2u + ((uint32_t)font << 11) + c * 8u) +
                     EF_U8(0x001378dau + t10));
    if ((int16_t)cdx < maxX) {
        text++;
        n++;
        goto inner_tail;
    }
    if ((int32_t)(int16_t)savedX == (int32_t)xs) {
        EF_U16(node + 4u) = n;
        E1E6C_NEXT_NODE(node, obj);
        xv = (int32_t)(int16_t)x0;
        if ((int32_t)(int16_t)EF_U16(obj + 0xd6u) + xv < (int32_t)maxX - 0xc)
            xv += (int32_t)(int16_t)EF_U16(obj + 0xd6u);
        cdx = (uint16_t)xv;
        xs = (uint16_t)xv;
        y = (uint16_t)(y + EF_U8(0x001378dbu + t10));
        savedX = cdx;
        savedT = text;
        EF_U16(node) = cdx;
        EF_U16(node + 2u) = y;
        n = 0u;
        EF_U32(node + 6u) = text;
        savedN = 0u;
        if (EF_U8(text) != 0u)
            goto inner;
        goto check;
    }
    if (savedN != 0u) {
        old = node;
        EF_U16(node + 4u) = savedN;
        E1E6C_NEXT_NODE(node, obj);
        (void)old;
    }
    xv = (int32_t)(int16_t)x0;
    if ((int32_t)(int16_t)EF_U16(obj + 0xd6u) + xv < (int32_t)maxX - 0xc)
        xv += (int32_t)(int16_t)EF_U16(obj + 0xd6u);
    cdx = (uint16_t)xv;
    xs = (uint16_t)xv;
    y = (uint16_t)(y + EF_U8(0x001378dbu + t10));
    savedX = cdx;
    text = savedT;
    n = 0u;
    EF_U16(node + 2u) = y;
    EF_U16(node) = cdx;
    EF_U32(node + 6u) = text;
    savedN = 0u;
inner_tail:
    if (EF_U8(text) != 0u)
        goto inner;
check:
    if (EF_U8(text) != 0u)
        goto main_loop;
post:
    if (n != 0u) {
        old = node;
        EF_U16(node + 4u) = n;
        E1E6C_NEXT_NODE(node, obj);
        (void)old;
    }
    EF_U16(node) = 0u;
    EF_U16(node + 2u) = 0u;
    EF_U16(node + 4u) = 0u;
    EF_U8(obj + 0xcbu) = (uint8_t)(EF_U8(obj + 0xcbu) | 1u);
    old = EF_U32(obj + 0xc7u);
    node = EF_U32(old + 0xau);
    EF_U32(old + 0xeu) = 0u;
    while (node != 0u) {
        EF_U32(node + 0xeu) = old;
        old = node;
        node = EF_U32(node + 0xau);
    }
    if (g_ui_state_byte_41f2e5 != 0u)
        return;
    redraw_item_a5ef8(EF_U8(obj + 0x10u));
}

#define E52A4_S16(a) ((int16_t)EF_U16(a))
#define E52A4_X(v) ((uint32_t)(int32_t)(int16_t)(v))

/* Original 0xe52a4 (1417 bytes). Clip the pending screen rectangle at
 * 0x41ec08 (x, y, w, h words), then test it against every overlapping
 * window of the list after window ID's slot: fully covered -> returns 2,
 * partly covered windows get their border dirty rects added (and, with
 * RECORD set, the overlap rectangles are collected at 0x4339a0). Returns 1
 * when any overlap was found, else 0. */
uint8_t clip_against_windows_e52a4(uint32_t id, uint8_t record)
{
    uint16_t di;
    ef_addr32 win;
    int16_t rx, ry, rw, rh;
    int16_t px, py, pw, ph;
    int16_t g4, g6, g8, ga, bx, cx, dx;
    uint16_t lim_c, lim_8, lim_10;
    uint8_t slot;

    EF_U8(0x00433eaeu) = 0u;
    if (record != 0u) {
        EF_U16(0x00433eacu) = 0u;
        fill_bytes_b3fb0(0x004339a0u, 0u, 0x500u);
    }
    rx = E52A4_S16(0x0041ec08u);
    ry = E52A4_S16(0x0041ec0au);
    rw = E52A4_S16(0x0041ec0cu);
    rh = E52A4_S16(0x0041ec0eu);
    if ((int32_t)rw + rx <= 0 || (int32_t)ry + rh <= 0 ||
        (int32_t)rx >= (int32_t)g_video_width || (int32_t)ry >= (int32_t)g_video_height ||
        rw <= 0 || rh <= 0)
        return 2u;
    clip_rect_to_screen_e58a8();
    slot = (uint8_t)find_id_a4640((uint16_t)id);
    if (EF_U16(0x0041edaau + (uint32_t)slot * 2u) == 0u)
        return 0u;
    di = (uint16_t)((uint16_t)slot + 1u);
    EF_U32(0x00433ea0u) = 0u;
    if (di >= g_ui_state_word_41eed8)
        return EF_U8(0x00433eaeu);
    for (;;) {
        uint16_t entry = EF_U16(0x0041eda8u + (uint32_t)di * 2u);

        if (entry == 0u)
            break;
        win = EF_U32(0x0041edfcu + (uint32_t)entry * 4u);
        if (win == 0u)
            break;
        /* re-read the (possibly clipped) rectangle for every window */
        rx = E52A4_S16(0x0041ec08u);
        ry = E52A4_S16(0x0041ec0au);
        rw = E52A4_S16(0x0041ec0cu);
        rh = E52A4_S16(0x0041ec0eu);
        if (EF_U8(win + 0x10u) != (uint16_t)id) {
            px = E52A4_S16(win + 0x41u);
            py = E52A4_S16(win + 0x43u);
            pw = E52A4_S16(win + 0x45u);
            ph = E52A4_S16(win + 0x47u);
            if ((int32_t)px < (int32_t)rx + rw && (int32_t)py < (int32_t)ry + rh &&
                (int32_t)px + pw > (int32_t)rx && (int32_t)py + ph > (int32_t)ry) {
                g6 = (px > rx) ? px : rx;
                ga = (py > ry) ? py : ry;
                g4 = (int16_t)(((int32_t)px + pw < (int32_t)rx + rw) ? (int32_t)px + pw : (int32_t)rx + rw);
                g8 = (int16_t)(((int32_t)py + ph < (int32_t)ry + rh) ? (int32_t)py + ph : (int32_t)ry + rh);
                EF_U16(0x00433ea6u) = (uint16_t)g6;
                EF_U16(0x00433eaau) = (uint16_t)ga;
                EF_U16(0x00433ea4u) = (uint16_t)g4;
                EF_U16(0x00433ea8u) = (uint16_t)g8;
                lim_c = (uint16_t)(px + 2);
                cx = (int16_t)(py + 1);
                if (EF_U16(win + 0xc5u) != 0u) {
                    bx = (int16_t)(px + EF_U16(win + 0xc5u) + 4);
                    dx = (int16_t)(py + 0x11);
                } else {
                    bx = (int16_t)(px + pw);
                    dx = cx;
                }
                lim_8 = (uint16_t)(py + ph - 3);
                lim_10 = (uint16_t)(px + pw - 3);
                if (!(g4 > (int16_t)lim_c) && cx >= g8)
                    goto next;
                if (!(bx > g6) && dx >= g8)
                    goto next;
                if (!(g6 < (int16_t)lim_10) && ga >= (int16_t)lim_8)
                    goto next;
                if ((g6 > (int16_t)lim_c || cx < ga) && (bx > g4 || dx < ga) &&
                    ((int16_t)lim_10 > g4 || (int16_t)lim_8 > g8)) {
                    if (g6 == E52A4_S16(0x0041ec08u) && ga == E52A4_S16(0x0041ec0au) &&
                        (int32_t)(int16_t)(g4 - g6) == (int32_t)E52A4_S16(0x0041ec0cu) &&
                        (int32_t)(int16_t)(g8 - ga) == (int32_t)E52A4_S16(0x0041ec0eu))
                        return 2u;
                    if (record != 0u) {
                        uint32_t n = EF_U32(0x00433ea0u);
                        uint16_t cnt = (uint16_t)(EF_U16(0x00433eacu) + 1u);

                        EF_U16(0x004339a0u + n * 8u) = (uint16_t)g6;
                        EF_U16(0x004339a2u + n * 8u) = (uint16_t)ga;
                        EF_U16(0x004339a4u + n * 8u) = (uint16_t)(g4 - g6);
                        EF_U16(0x004339a6u + n * 8u) = (uint16_t)(g8 - ga);
                        EF_U32(0x00433ea0u) = n + 1u;
                        EF_U16(0x00433eacu) = cnt;
                    }
                    EF_U8(0x00433eaeu) = 1u;
                    goto next;
                }
                if (EF_U16(win + 0xc5u) != 0u) {
                    add_dirty_rect_e51c4(E52A4_X(px + 3), E52A4_X(py),
                                         E52A4_X(px + EF_U16(win + 0xc5u) + 4),
                                         E52A4_X(py + 3), record);
                    add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + 3),
                                         E52A4_X(px + 3 + EF_U16(win + 0xc5u) + 1),
                                         E52A4_X(py + 0x12), record);
                    add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + 0x12), E52A4_X(px + pw),
                                         E52A4_X(py + ph - 3), record);
                } else {
                    add_dirty_rect_e51c4(E52A4_X(px + 3), E52A4_X(py), E52A4_X(px + pw),
                                         E52A4_X(py + 3), record);
                    add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + 3), E52A4_X(px + pw),
                                         E52A4_X(py + ph - 3), record);
                }
                add_dirty_rect_e51c4(E52A4_X(px), E52A4_X(py + ph - 3), E52A4_X(px + pw - 3),
                                     E52A4_X(py + ph), record);
            }
        }
next:
        di++;
        if (di >= g_ui_state_word_41eed8)
            break;
    }
    return EF_U8(0x00433eaeu);
}

/* Original 0x91afc (259 bytes). Look for the highest 5-byte record (index
 * 0x27 down to 0) whose enable word is set and whose threshold exceeds the
 * dword at 0x214448; apply view angles (YAW, 0, PITCH) and rotation patch for
 * it, reset the angle words, call 0x9e0c4 with its value and flush the
 * queue. When no record qualifies fall back to 0xd86e0(YAW, PITCH). */
void select_view_angles_91afc(uint32_t yaw, uint32_t pitch)
{
    int16_t i;
    uint16_t id = (uint16_t)pitch;

    reset_view_c4105();
    for (i = 0x27; i >= 0; i--) {
        uint32_t rec = (uint32_t)((int32_t)i * 5);

        if (EF_U16(0x0042239bu + rec) == 0u)
            continue;
        if ((int32_t)(int16_t)EF_U16(0x00422398u + rec) <= (int32_t)g_scene_gate_limit)
            continue;
        {
            int32_t v = ((int16_t)yaw >= 0) ? -(int32_t)(int16_t)yaw : (int32_t)(int16_t)yaw;
            uint16_t a0 = id;
            int32_t a1 = (int32_t)yaw;

            v = (int16_t)v;
            if (v <= -0x4000) {
                a1 = (int32_t)(0x8000u - yaw);
                a0 = (uint16_t)(a0 - 0x8000u);
            }
            guest_fn_dc519_x((uint32_t)(int32_t)(int16_t)a0, (uint32_t)(int32_t)(int16_t)a1);
        }
        set_scene_angles((int16_t)yaw, 0, (int16_t)id);
        g_scene_input_triplet.x = 0u;
        g_scene_input_triplet.y = 0u;
        g_scene_input_triplet.z = 0u;
        g_scene_input_high.x = 0u;
        g_horizon_height = 0u;
        g_scene_input_high.z = 0u;
        guest_fn_9e0c4((int32_t)(int16_t)EF_U16(0x0042239bu + rec), 0u, 0u, 0u);
        guest_fn_c4167_x();
        reset_view_c4105();
        return;
    }
    guest_fn_d86e0_x((uint16_t)yaw, id);
}

/* Original 0x39744 (303 bytes). Centre the 3D view on the screen: set the
 * clip window around the screen centre, load the camera angles (A, B-0xc8
 * shifted, 11-bit C/D) into the renderer state, sample one pixel at the
 * centre via 0xc3f50, restore the full-screen clip window and return the
 * sampled byte. */
uint8_t centre_view_sample_39744(int16_t a, uint16_t d, int16_t b, uint16_t c)
{
    int32_t half_w, half_h, cx, cy;
    uint8_t sample;
    uint32_t v;

    d = (uint16_t)(d & 0x7ffu);
    c = (uint16_t)(c & 0x7ffu);
    copy_constants_c469b();
    half_w = (int32_t)g_video_width / 2;
    half_h = (int32_t)g_video_height / 2;
    cx = (int16_t)half_w;
    cy = (int16_t)half_h;
    reset_view_c4105();
    guest_fn_ce328_w((int32_t)(cx - 2), (int32_t)(cx + 2), (int32_t)(cy - 2), (int32_t)(cy + 2));
    set_params_and_run_c4654(0u, 0u, 0xc000u);
    g_scene_input_triplet.x = (uint32_t)(((uint32_t)d - 0x400u) << 16);
    g_scene_input_triplet.y = (uint32_t)(((int32_t)b - 0xc8) << 16);
    g_scene_input_triplet.z = (uint32_t)(((uint32_t)c - 0x400u) << 16);
    v = (uint32_t)g_scene_input_triplet.x;
    g_scene_input_high.x = (uint16_t)((int32_t)v >> 16);
    v = (uint32_t)g_scene_input_triplet.y;
    g_horizon_height = (uint16_t)((int32_t)v >> 16);
    v = (uint32_t)g_scene_input_triplet.z;
    g_scene_input_high.z = (uint16_t)((int32_t)v >> 16);
    guest_fn_9e0c4((int32_t)a, 0u, 0u, 0u);
    guest_fn_c4167_x();
    sample = (uint8_t)read_buffer_byte(cx, cy);
    guest_fn_ce328_w(0, (int32_t)g_video_width - 1, 0, (int32_t)g_video_height - 1);
    load_origin_and_run_c46bc();
    return sample;
}

/* Original 0xc630 (311 bytes). Fast-forward the simulation by the minutes
 * elapsed since the stored clock: for every elapsed step run the three
 * per-table update loops, then rebuild the derived state. */
void replay_elapsed_steps_c630(void)
{
    int32_t steps, step;
    int16_t i, count;
    int32_t secs;

    secs = clock_words_to_seconds(ef_guest_address(g_reference_clock));
    steps = (int32_t)g_campaign_start_minutes - secs / 60;
    if (steps > 0) {
        store_runtime_control_word(0x0bb8u);
        for (step = 0; (int16_t)step < steps; step++) {
            i = 0;
            if ((int16_t)(uint16_t)g_unit_count > 0) {
                do {
                    step_grid_cell_2e740((int32_t)i, 60.0, 1u);
                    i++;
                    if (i == 0xff) i++;
                } while (i < (int16_t)(uint16_t)g_unit_count);
            }
            i = 0;
            if ((int16_t)(uint16_t)g_map_row_count > 0) {
                do {
                    update_follower_37eac((int16_t)i, 60.0, 1u);
                    i++;
                    if (i == 0xff) i++;
                } while (i < (int16_t)(uint16_t)g_map_row_count);
            }
            i = 0;
            if ((int16_t)(uint16_t)g_table_slot_count > 0) {
                do {
                    update_table_slots_8f4c((uint32_t)(uint8_t)i);
                    count = (int16_t)(uint16_t)g_table_slot_count;
                    i++;
                } while (i < count);
            }
            i = 0;
            while (i < (int32_t)g_tracked_pair_count) {
                int32_t off = (int32_t)i * 5;
                int32_t v = (int16_t)EF_U16(g_tracked_pairs + (uint32_t)off + 1u);
                i++;
                update_tracked_pair_759c(v);
            }
            advance_clock_ticks_407c4(ef_guest_address(g_reference_clock), 0x0bb8);
        }
        store_runtime_control_word(0u);
    }
    guest_fn_d290_w();
    clear_word_tables_92f0();
    guest_fn_d68c_x();
}

/* Original 0x3d7b0 (338 bytes). Draw up to nine clipped line segments of a
 * 3D shape outline (record a, table d) in colour b. The original keeps the
 * clip results in an unaligned stack buffer; `loc` mirrors that frame. */
static int32_t loc_rd32_3d7b0(const uint8_t *loc, int off)
{
    uint32_t v = (uint32_t)loc[off] | ((uint32_t)loc[off + 1] << 8) |
                 ((uint32_t)loc[off + 2] << 16) | ((uint32_t)loc[off + 3] << 24);
    return (int32_t)v;
}

static void loc_wr32_3d7b0(uint8_t *loc, int off, uint32_t v)
{
    loc[off] = (uint8_t)v;
    loc[off + 1] = (uint8_t)(v >> 8);
    loc[off + 2] = (uint8_t)(v >> 16);
    loc[off + 3] = (uint8_t)(v >> 24);
}

void draw_outline_segments_3d7b0(uint8_t a, uint8_t d, uint16_t b)
{
    uint8_t loc[0x28];
    int16_t i;
    int w, h;

    for (w = 0; w < (int)sizeof(loc); w++) loc[w] = 0;
    h = (int)g_video_height;
    w = (int)g_video_width;
    guest_fn_ce328_w(0, w - 1, 0, h - 1);
    h = (int)g_video_height;
    w = (int)g_video_width;
    store_four_dwords_17cf9c(0u, (uint32_t)(w - 1), 0u, (uint32_t)(h - 1));
    for (i = 0; i < 9; i++) {
        uint32_t rec = g_route_roster + (uint32_t)a * 0x22u;
        uint32_t p = EF_U32(rec + 0x1au) + (uint32_t)d * 0x2au + (uint32_t)((int32_t)i * 4);
        int32_t t8, t12, x0, y0, e10, c0, cl;
        uint32_t p6;

        t8 = (int32_t)(EF_U32(rec + 8u) << 11);
        x0 = ((int32_t)EF_U32(p + 2u) >> 16) + t8;
        p6 = EF_U32(p + 6u);
        t12 = (int32_t)(EF_U32(rec + 0xcu) << 11);
        c0 = (int32_t)EF_U32(p);
        y0 = ((int32_t)EF_U32(p + 4u) >> 16) + t12;
        loc_wr32_3d7b0(loc, 8, 0u);
        loc_wr32_3d7b0(loc, 0xc, 0u);
        loc_wr32_3d7b0(loc, 0x14, (uint32_t)(y0 + 0x400));
        e10 = t8 + ((int32_t)p6 >> 16) + 0x400;
        cl = (c0 >> 16) + t12 + 0x400;
        loc_wr32_3d7b0(loc, 0x10, (uint32_t)e10);
        if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)cl,
                              (uint32_t)(loc_rd32_3d7b0(loc, 6) >> 16),
                              (uint32_t)(int32_t)(int16_t)(x0 + 0x400),
                              ef_guest_address(&loc[4])) == 0u)
            continue;
        if (project_fixedpoint_pair_from_stack((uint32_t)(loc_rd32_3d7b0(loc, 0x12) >> 16),
                              (uint32_t)(loc_rd32_3d7b0(loc, 0xa) >> 16),
                              (uint32_t)(loc_rd32_3d7b0(loc, 0xe) >> 16),
                              ef_guest_address(&loc[0])) == 0u)
            continue;
        guest_fn_c8ccc_x((uint32_t)(int32_t)(int16_t)(loc[2] | (loc[3] << 8)),
                         (uint32_t)(int32_t)(int16_t)(loc[0] | (loc[1] << 8)),
                         (uint32_t)(int32_t)(int16_t)(loc[6] | (loc[7] << 8)),
                         (uint32_t)(int32_t)(int16_t)(loc[4] | (loc[5] << 8)),
                         (uint32_t)(int32_t)(int16_t)b);
    }
}

/* Original 0x43df4 (338 bytes). Walk a node list and draw the map marker of
 * every type-0x11 node whose group flag (positive / zero / negative) matches,
 * using the cursor position of the matching panel as the framebuffer target. */
void draw_group_markers_43df4(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_U8(node + 0xau) == 0x11u) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 0xbu), head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = (int32_t)EF_U32(0x0013436du) >> 16;
                col = (int32_t)EF_U32(0x0013436bu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 0xbu), head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = (int32_t)EF_U32(0x00134376u) >> 16;
                col = (int32_t)EF_U32(0x00134374u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 0xbu), head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = (int32_t)EF_U32(0x00134376u) >> 16;
                col = (int32_t)EF_U32(0x00134374u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                ef_addr32 p13 = EF_U32(node + 0x13u);
                uint16_t dx = EF_U16(p13 + 8u);
                uint16_t cx = EF_U16(p13 + 0xcu);
                int32_t x = (int16_t)(uint16_t)(dx - 0xau);
                int32_t y = (int16_t)(uint16_t)(0x190u - cx - 0xau);

                guest_fn_ca620((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                if (EF_U16(0x0012656au) != 0u)
                    guest_fn_440f4_x(EF_U8(node + 0xbu), (uint32_t)x, (uint32_t)y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_U32(node + 4u);
    }
}

/* Original 0x43f48 (343 bytes). As 0x43df4 for type 0x18/0xd nodes: pick the
 * marker framebuffer position by the group's positive / negative / zero flag
 * and draw the marker for the node's second-level record. */
void draw_group_markers2_43f48(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        uint32_t type = EF_U8(node + 0xau);

        if (type == 0x18u || type == 0xdu) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 0xbu), head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = (int32_t)EF_U32(0x001342efu) >> 16;
                col = (int32_t)EF_U32(0x001342edu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 0xbu), head) != 0u &&
                       (uint16_t)g_map_show_russian != 0u) {
                row = (int32_t)EF_U32(0x001342e6u) >> 16;
                col = (int32_t)EF_U32(0x001342e4u) >> 16;
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 0xbu), head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = (int32_t)EF_U32(0x001342f8u) >> 16;
                col = (int32_t)EF_U32(0x001342f6u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                ef_addr32 p20 = EF_U32(EF_U32(node + 0x13u) + 0x20u);
                uint16_t cx = EF_U16(p20 + 0x1du);
                uint16_t bx = EF_U16(p20 + 0x19u);
                int32_t y = (int16_t)(uint16_t)(0x190u - cx - 0xau);
                int32_t x = (int16_t)(uint16_t)(bx - 0xau);

                guest_fn_ca620((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                if (EF_U16(0x0012656au) != 0u)
                    guest_fn_440f4_x(EF_U8(node + 0xbu), (uint32_t)x, (uint32_t)y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_U32(node + 4u);
    }
}

/* Original 0x441fc (450 bytes). Draw the map marker, cursor and count icon
 * for every type-0x31 node whose group flag matches. The count icon call
 * receives whatever 0xca620/0x440f4 left in ECX, so those two are called
 * through ECX-returning wrappers. */
void draw_group_markers3_441fc(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_U8(node + 0xbu) == 0x31u) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 9u), head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = (int32_t)EF_U32(0x001342d4u) >> 16;
                col = (int32_t)EF_U32(0x001342d2u) >> 16;
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 9u), head) != 0u &&
                       (uint16_t)g_map_show_russian != 0u) {
                row = (int32_t)EF_U32(0x001342cbu) >> 16;
                col = (int32_t)EF_U32(0x001342c9u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 9u), head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = (int32_t)EF_U32(0x001342ddu) >> 16;
                col = (int32_t)EF_U32(0x001342dbu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if ((uint16_t)guest_fn_bc7ec(node) != 0u || EF_U16(node + 0x36u) == 0u) {
                row = (int32_t)EF_U32(0x00134742u) >> 16;
                col = (int32_t)EF_U32(0x00134740u) >> 16;
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                uint16_t xs = EF_U16(node + 0x16u);
                uint16_t bx = EF_U16(node + 0x1au);
                uint16_t yv = (uint16_t)(0x190u - bx);
                int32_t y = (int16_t)(uint16_t)(0x190u - bx - 0xau);
                int32_t x = (int16_t)(uint16_t)(xs - 0xau);
                uint32_t ecx;

                ecx = guest_fn_ca620_e((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                blit_cursor_4d1ec((int16_t)xs, (int16_t)yv, node);
                if (EF_U16(0x0012656au) != 0u)
                    ecx = guest_fn_440f4_e(EF_U8(node + 9u), x, y, 0x14u, 0x1au, 0x280u);
                draw_count_icon_4d24c((uint32_t)(int32_t)(int16_t)xs, (uint32_t)(int32_t)(int16_t)yv, node, ecx);
            }
        }
        node = EF_U32(node + 4u);
    }
}

/* Original 0xbf81c (356 bytes). Walk the node list LIST and, for every
 * type-0x31 node with a pending state (+0x4e high word 1, +0x32 > 4) that
 * passes the mode-K filter (K = low byte of P8), build a slot record via
 * 0xfc0ec and run the 0xbdbf8 / 0xbe59c request pair for it; the record is
 * freed again. Returns the running 16-bit accumulator ACC. */
uint16_t process_pending_nodes_bf81c(uint16_t acc, ef_addr32 list, uint32_t p3, uint32_t p4,
                                     uint32_t p5, uint32_t p6, uint32_t p7, uint32_t p8, uint32_t p9)
{
    ef_addr32 node, rec;
    uint8_t k = (uint8_t)p8;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_U8(node + 0xcu) == 0x31u && ((int32_t)EF_U32(node + 0x4eu) >> 16) == 1 &&
            (int32_t)EF_U8(node + 0x32u) > 4) {
            uint16_t ok = 1;

            if (k < 0x10u) {
                if (k == 0xfu) {
                    if ((uint16_t)records_differ_bf9d4(node) == 0u)
                        ok = 0;
                }
            } else if (k == 0x10u) {
                if ((uint16_t)records_differ_bf980(node) == 0u)
                    ok = 0;
                else if (((int32_t)EF_U32(node + 0x4cu) >> 16) != 2)
                    ok = 0;
            } else if (k == 0x11u) {
                if (EF_U8(node + 0xbu) != 0u)
                    ok = 0;
                else if ((uint16_t)linked_records_differ(node) == 0u)
                    ok = 0;
            }
            if (ok != 0u && (uint16_t)find_node_matching_cc51c(EF_U8(node + 0xbu), p9, k) != 0u) {
                int32_t acc32;

                rec = create_slot_record_fc0ec(EF_U8(node + 0xbu), k);
                acc32 = (int16_t)acc;
                if ((uint16_t)fit_slot_record_bdbf8(rec, node, (int16_t)acc32, p6, p9) != 0u)
                    acc = create_request_mission_be59c(rec, 0u, 0u, node, (uint32_t)acc32, 0u, 1u, p4, p5, p7, p6, list, p3, 0u, p9);
                free_entry_array_b16c0(rec);
            }
        }
        node = EF_U32(node + 4u);
    }
    return acc;
}

/* Original 0xb0df4 (359 bytes). Pick a random free slot number (13 - v, v
 * drawn from the cursor row plus 0..2 and clamped to 0..9, never 7, 8 or
 * 10), mark that node of LIST and update its lookup tile, then for every
 * type-0x31/0x49 node of LIST set the state byte (+0xd) of the matching
 * entries of the list at *PTR: 7 when the negative group flag is set (and
 * the state is 0), otherwise count the positive-flag matches: state 0 for the
 * first 0x31 of them, 7 after that. */
void assign_slot_flags_b0df4(ef_addr32 ptr, ef_addr32 list, ef_addr32 head)
{
    ef_addr32 node, c, rec;
    int32_t v, d;
    uint16_t count;

    do {
        uint32_t r = half_word_9c960();

        v = (int32_t)g_combat_skill_level + (int32_t)(r & 0xffffu) % 3 - 1;
        if ((int16_t)v > 9) v = 9;
        if ((int16_t)v < 0) v = 0;
        d = (int16_t)(uint16_t)(13 - v);
    } while (d == 7 || d == 10 || d == 8);
    rec = list_nth(list, (uint32_t)d);
    EF_U8(rec + 9u) = 1;
    claim_map_cells_cb3c4((int32_t)EF_U32(rec + 0x16u), (int32_t)EF_U32(rec + 0x1au), EF_U8(rec + 9u), 0x00134d8au, 0x00137980u);
    lookup_tiles_cbc54(0x00134d8au, 0x00137988u);
    node = EF_U32(list);
    while (node != 0u) {
        uint32_t type = EF_U8(node + 0xbu);

        if (type == 0x31u || type == 0x49u) {
            for (c = EF_U32(EF_U32(ptr)); c != 0u; c = EF_U32(c + 4u)) {
                if (EF_U32(c + 0x3bu) == EF_U32(node + 0x16u) && EF_U32(c + 0x3fu) == EF_U32(node + 0x1au)) {
                    if ((uint16_t)group_flag_negative_cc1ac(EF_U8(c + 0xeu), EF_U8(node + 9u), head) != 0u &&
                        EF_U8(c + 0xdu) == 0u)
                        EF_U8(c + 0xdu) = 7;
                }
            }
            count = 0;
            for (c = EF_U32(EF_U32(ptr)); c != 0u; c = EF_U32(c + 4u)) {
                if (EF_U32(c + 0x3bu) == EF_U32(node + 0x16u) && EF_U32(c + 0x3fu) == EF_U32(node + 0x1au)) {
                    if ((uint16_t)group_flag_positive_cc22c(EF_U8(c + 0xeu), EF_U8(node + 9u), head) != 0u) {
                        if ((int16_t)count < 0x31) {
                            count++;
                            EF_U8(c + 0xdu) = 0;
                        } else {
                            EF_U8(c + 0xdu) = 7;
                        }
                    }
                }
            }
        }
        node = EF_U32(node + 4u);
    }
}

/* Original 0x43b14 (365 bytes). As 0x43f48 for type-0x16 nodes (group flag
 * read from the node's +0xb byte): pick the marker framebuffer position by
 * the group's positive / negative / zero flag and draw the marker for the
 * node's second-level record. */
void draw_group_markers4_43b14(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_U8(node + 0xau) == 0x16u) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 0xbu), head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = (int32_t)EF_U32(0x00134325u) >> 16;
                col = (int32_t)EF_U32(0x00134323u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 0xbu), head) != 0u &&
                       (uint16_t)g_map_show_russian != 0u) {
                row = (int32_t)EF_U32(0x0013431cu) >> 16;
                col = (int32_t)EF_U32(0x0013431au) >> 16;
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 0xbu), head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = (int32_t)EF_U32(0x0013432eu) >> 16;
                col = (int32_t)EF_U32(0x0013432cu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                ef_addr32 p20 = EF_U32(EF_U32(node + 0x13u) + 0x20u);
                uint16_t cx = EF_U16(p20 + 0x1du);
                uint16_t bx = EF_U16(p20 + 0x19u);
                int32_t y = (int16_t)(uint16_t)(0x190u - cx - 0xau);
                int32_t x = (int16_t)(uint16_t)(bx - 0xau);

                guest_fn_ca620((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                if (EF_U16(0x0012656au) != 0u)
                    guest_fn_440f4_x(EF_U8(node + 0xbu), (uint32_t)x, (uint32_t)y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_U32(node + 4u);
    }
}

/* Original 0xc0624 (377 bytes). For every node of LIST whose group flag (read
 * with GROUP/HEAD through 0xcc1ac) is negative and whose type byte (+0xa)
 * equals TYPE and whose record (+0x13) holds two values in 16..384, create a
 * slot record (0xfbad8; its selector byte is 9 for type 0xe, 0x17 for type
 * 0x16 and otherwise an untouched stack byte, modelled as 0), and if 0xbdd64
 * finds a match run the 0xbe59c request with it, replacing VALUE with its
 * result; the slot record is then freed (0xb16c0). Returns VALUE. */
uint16_t process_group_nodes_c0624(uint16_t value, uint8_t type, uint8_t group, ef_addr32 head,
                                   uint32_t p0, uint32_t p1, ef_addr32 list, uint32_t p3,
                                   uint32_t p4, uint32_t p5)
{
    ef_addr32 node = EF_U32(list);
    uint8_t sel = 0;

    while (node != 0u) {
        if ((uint16_t)group_flag_negative_cc1ac(group, EF_U8(node + 0xbu), head) != 0u &&
            EF_U8(node + 0xau) == type) {
            ef_addr32 p13 = EF_U32(node + 0x13u);
            int32_t a = (int32_t)EF_U32(p13 + 8u);
            int32_t b = (int32_t)EF_U32(p13 + 0xcu);

            if (a > 0xf && a < 0x181 && b > 0xf && b < 0x181) {
                int16_t count = 0;

                while (count < 1) {
                    ef_addr32 rec, hit;
                    int32_t val;

                    if (type == 0xeu)
                        sel = 9;
                    else if (type == 0x16u)
                        sel = 0x17;
                    rec = guest_fn_fbad8_x(0u, group, list, node, sel);
                    val = (int32_t)(int16_t)value;
                    hit = find_contact_bdd64(rec, p0, p1, (int32_t)a, (int32_t)b, (int16_t)val, p4, head, list);
                    if (hit != 0u)
                        value = create_request_mission_be59c(rec, 0u, node, hit, (uint32_t)val, 0u, 1u, list, p3, p5, p4, p0, p1, 0u, head);
                    free_entry_array_b16c0(rec);
                    count++;
                }
            }
        }
        node = EF_U32(node + 4u);
    }
    return value;
}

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
        if (g_world_grid_mode != 0u)
            send_packet_2b(id, 1, 0x64);
    }
    if ((EF_U8(obj + 0x24u) & 2u) != 0u) {
        EF_U16(obj + 0x22u) = 0;
        EF_U8(obj + 0x24u) = (uint8_t)(EF_U8(obj + 0x24u) & 0xfdu);
    }
    if (EF_U16(obj + 0x22u) == 0u && (EF_U8(obj + 0x24u) & 4u) == 0u) {
        if (g_world_grid_mode != 0u) {
            if ((uint32_t)g_world_grid_marker == (uint32_t)EF_U16(obj + 0x18u) ||
                ((int32_t)EF_U32(obj + 0x16u) >> 16) == 0xff)
                send_word_packet_2e((uint16_t)id);
        }
        EF_U16(obj + 0x22u) = 0x113u;
        if (object_uses_secondary_grid(id) != 0u && g_linked_session == 0u)
            EF_U16(obj + 0x18u) = 0xffu;
        report_tactical_object_action(obj);
        if ((uint16_t)g_watched_unit == (uint16_t)id) {
            if (g_linked_session == 0u)
                g_aid_reference_override = 1u;
            EF_U16(obj + 0x22u) = 0x2du;
            g_control_damping = 0;
            transform_by_attitude_74228(obj);
            record_scene_event(EF_U32(obj + 0x12u) == 0u ? 0x45 : 0x42);
        }
    }
    EF_U8(obj + 0x24u) = (uint8_t)(EF_U8(obj + 0x24u) | 4u);
}

/* Original 0x7ac74 (405 bytes). Walk a (0x12afd6)-square window of the
 * 400x400 two-plane tile map starting at the cell below MODE's plane source
 * (centre X/Y shifted down 11 bits, wrapped modulo 400) and draw every
 * non-empty cell (combined 16-bit tile != 0xffff) with 0x9e0c4, passing the
 * 12-bit-fraction cell position on each axis nudged by +/-0x1000 according to
 * the cell's side of the two position globals. S0 is the draw argument
 * (shifted into the high half of EBX). */
void draw_tile_window_7ac74(int32_t mode, int32_t x, uint32_t unused_ebx, int32_t y, uint32_t s0)
{
    int32_t a, b, half, edi, ebp;
    int16_t outer, inner, extent;
    uint32_t arg = s0 << 16;

    (void)unused_ebx;
    (void)select_plane_source(mode);
    half = (int32_t)EF_U32(0x0012afd4u) >> 0x11;
    a = (0x18f - (y >> 11)) - half;
    b = (x >> 11) - half;
    if (a < 0) a += 0x190;
    if (b < 0) b += 0x190;
    a %= 0x190;
    b %= 0x190;
    outer = 0;
    if ((int16_t)EF_U16(0x0012afd6u) <= 0)
        return;
    do {
        edi = (a + (int32_t)outer) % 0x190;
        inner = 0;
        if ((int16_t)EF_U16(0x0012afd6u) > 0) {
            ebp = (int32_t)((uint32_t)(((0x18f - edi) << 11) + 0x400) << 16);
            do {
                int32_t row = (b + (int32_t)inner) % 0x190;
                uint32_t off = (uint32_t)(row * 0x190);
                uint32_t hi = EF_U8(g_active_plane_high + off + (uint32_t)edi);
                uint32_t lo = EF_U8(g_active_plane_low + off + (uint32_t)edi);
                uint16_t tile = (uint16_t)((hi << 8) | lo);

                if (tile != 0xffffu) {
                    int32_t edx = (row << 11) + 0x400;
                    int32_t ecx, ex;

                    edx = (int32_t)((uint32_t)edx << 16);
                    ecx = (int32_t)(uint32_t)g_scene_input_triplet.x - edx;
                    ex = (ecx >= 0 ? 1 : -1) * 0x1000;
                    edx += ex;
                    ecx = (int32_t)(uint32_t)g_scene_input_triplet.z - ebp;
                    ex = (ecx >= 0 ? 1 : -1) * 0x1000;
                    ecx = ex + ebp;
                    guest_fn_9e0c4((int32_t)(int16_t)tile, (uint32_t)edx, arg, (uint32_t)ecx);
                }
                extent = (int16_t)EF_U16(0x0012afd6u);
                inner++;
            } while (inner < extent);
        }
        outer++;
    } while (outer < (int16_t)EF_U16(0x0012afd6u));
}

/* Original 0x79ff0 (420 bytes). Draw a centred ten-pixel-per-row text menu:
 * MENU holds a word count at +0 followed by 9-byte entries whose first dword
 * (+2) is the string pointer. Latch the full-screen clip, measure the widest
 * string, fill the ten 256-byte background rows at 0x1f77e0, fill in the box
 * rectangle words at 0x12afaa..0x12afb8 (doubled in 8 slots when 0x12b369 is
 * set), render the background through 0xc4b95 with block 0x12af98, draw each
 * string with 0x48c90 and flip the page. */
void draw_menu_box_79ff0(ef_addr32 menu)
{
    int16_t count, i, x0, n;
    int32_t edi;
    uint32_t edx = 0, v;
    ef_addr32 ptr;

    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    count = (int16_t)EF_U16(menu);
    if (count > 0) {
        i = 0;
        do {
            uint32_t len = guest_string_length(EF_U32(menu + 2u + (uint32_t)((int32_t)i * 9)));

            if ((int16_t)len > (int16_t)edx)
                edx = len;
            i++;
        } while (i < (int16_t)EF_U16(menu));
    }
    edi = ((0xc8 - 10 * (int32_t)(int16_t)EF_U16(menu)) >> 1) - 4;
    edx <<= 2;
    x0 = (int16_t)((0x140 - (int32_t)(int16_t)edx) >> 1);
    EF_U16(0x0012afb0u) = (uint16_t)(edi - 4);
    EF_U16(0x0012afacu) = (uint16_t)(edi - 4);
    v = (uint32_t)(edi + 4 + 10 * (int32_t)(int16_t)EF_U16(menu));
    EF_U16(0x0012afb8u) = (uint16_t)v;
    EF_U16(0x0012afb4u) = (uint16_t)v;
    EF_U16(0x0012afb6u) = (uint16_t)(x0 - 4);
    edx += (uint32_t)(int32_t)(x0 - 4);
    EF_U16(0x0012afaau) = (uint16_t)(x0 - 4);
    edx += 8u;
    EF_U16(0x0012afb2u) = (uint16_t)edx;
    EF_U16(0x0012afaeu) = (uint16_t)edx;
    ptr = 0x001f77e0u;
    n = 10;
    do {
        fill_bytes_b3fb0(ptr, 6u, 10u);
        n--;
        ptr += 0x100u;
    } while (n > 0);
    if (g_tactical_display_mode != 0u) {
        for (i = 0; i < 8; i++)
            EF_U16(0x0012afaau + 2u * (uint32_t)i) = (uint16_t)(EF_U16(0x0012afaau + 2u * (uint32_t)i) << 1);
    }
    edi += 2;
    g_renderer_texture_source = 0x001f77e0u;
    guest_fn_c4b95_x(0x0012af98u);
    count = (int16_t)EF_U16(menu);
    i = 0;
    if (count > 0) {
        do {
            g_tactical_text_shadow = 1;
            draw_shadowed_text_48c90(0xfu, (int32_t)x0, (int32_t)(int16_t)edi,
                                     EF_U32(menu + 2u + (uint32_t)((int32_t)i * 9)));
            i++;
            edi += 10;
        } while (i < (int16_t)EF_U16(menu));
    }
    cycle_page_dc280();
}

/* Original 0x7b3fc: draw a cross marker on the tile map cell (x, y). */
uint32_t draw_tile_cross_7b3fc(int32_t x, int32_t y)
{
	uint32_t esi = ((uint32_t)(2 * x + 1)) << 10;
	uint32_t edi = ((uint32_t)(2 * (0x18f - y) + 1)) << 10;
	uint32_t row;
	uint32_t tile;
	int32_t tile16;
	int32_t bx, by, a;

	if (x > 0x18f || x < 0 || y > 0x18f || y < 0)
		return 0;
	row = (uint32_t)(400 * x);
	tile = ((uint32_t)EF_U8(g_active_plane_high + row + (uint32_t)y) << 8) |
	       (uint32_t)EF_U8(g_active_plane_low + row + (uint32_t)y);
	if ((uint16_t)tile == 0xffffu)
		return 0;
	tile16 = (int16_t)(uint16_t)tile;
	if (g_tactical_highlight_unresolved == 1u) {
		store_bytes_46437d(0xe, 0x88);
		rotate_page_entries_e8368((uint32_t)tile16, esi, 0u, edi);
		store_bytes_46437d(0xf, 0x88);
		draw_entry_boxes_e8484(tile16, esi, 0u, edi);
	}
	if (hit_tile_shape_d0278(tile16, (int32_t)esi, 0, (int32_t)edi) == 0u)
		return 0;
	g_cursor_target_x = EF_U32(0x0042090cu) + esi;
	g_cursor_target_y = EF_U32(0x004208fcu);
	g_cursor_target_z = EF_U32(0x00420900u) + edi;
	if (g_tactical_highlight_unresolved == 1u) {
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = (int32_t)EF_U32(0x001f8ea6u) >> 16;
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx + 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx - 5), 0xffu, 0xfu);
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = (int32_t)EF_U32(0x001f8ea6u) >> 16;
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx - 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx + 5), 0xffu, 0xfu);
	}
	return 1;
}

/* Original 0x7b5d4: walk the tile cells crossed by the line (ax,ay)-(bx,by),
 * drawing each with 0x7b3fc until one draws (1) or the end cell is reached (0). */
uint32_t trace_line_cells_7b5d4(int32_t ax, int32_t ay, int32_t bx, int32_t by)
{
	int32_t dx = bx - ax, dy = by - ay;
	int32_t cx = ax >> 11, cy = ay >> 11;
	int32_t endx = bx >> 11, endy = by >> 11;
	int32_t ccy = 0x18f - cy;
	int32_t px = cx << 11, py = cy << 11;
	int32_t quad;
	int32_t flag;

	if (dx >= 0)
		quad = (dy > 0) ? 1 : 4;
	else
		quad = (dy > 0) ? 2 : 3;
	flag = abs_a28f2(dx) > abs_a28f2(dy);
	quad -= 1;
	for (;;) {
		int32_t pa, pb, qa, qb;

		if (draw_tile_cross_7b3fc(cx, ccy) != 0u)
			return 1;
		if (flag) {
			if (cx == endx)
				return 0;
		} else if (cy == endy) {
			return 0;
		}
		if ((uint32_t)quad > 3u)
			continue;
		pa = (px - ax) * dy;
		qa = (py - ay) * dx;
		pb = (px + 0x800 - ax) * dy;
		qb = (py + 0x800 - ay) * dx;
		switch (quad) {
		case 0:
			if (qb - pb > 0) { cx++; px += 0x800; }
			else { cy++; ccy--; py += 0x800; }
			break;
		case 1:
			if (qb - pa > 0) { cy++; ccy--; py += 0x800; }
			else { cx--; px -= 0x800; }
			break;
		case 2:
			if (qa - pa > 0) { cx--; px -= 0x800; }
			else { cy--; ccy++; py -= 0x800; }
			break;
		default:
			if (qa - pb > 0) { cy--; ccy++; py -= 0x800; }
			else { cx++; px += 0x800; }
			break;
		}
	}
}

/* Original 0x7b7d8: draw the marker line (endpoints at 0x420900..0x42091c) on the tile map. */
uint32_t draw_marker_line_7b7d8(void)
{
	int32_t l4, ebx, esi, edi;
	int32_t bx, by, a;
	int32_t neg4, neg8;

	if ((int32_t)(uint32_t)g_projectile_new_y < -0x465 && (int32_t)(uint32_t)g_projectile_old_y < -0x465)
		return 0;
	l4 = (int32_t)(uint32_t)g_projectile_new_x >> 11;
	ebx = 0x18f - ((int32_t)(uint32_t)g_projectile_new_z >> 11);
	esi = 0x18f - ((int32_t)(uint32_t)g_projectile_old_z >> 11);
	edi = (int32_t)(uint32_t)g_projectile_old_x >> 11;
	if (g_tactical_highlight_unresolved == 1u) {
		setup_rotation_args_16000c((uint32_t)((int32_t)EF_U32(0x0042091au) >> 16),
			(uint32_t)((int32_t)EF_U32(0x00420906u) >> 16),
			(uint32_t)((int32_t)EF_U32(0x00420912u) >> 16),
			(uint32_t)((int32_t)EF_U32(0x00420916u) >> 16),
			(uint32_t)((int32_t)EF_U32(0x00420902u) >> 16),
			(uint32_t)((int32_t)EF_U32(0x0042090eu) >> 16),
			0xffu, 0xeu);
		setup_rotation_args_16000c((uint32_t)(int32_t)(int16_t)((((0x18f - esi) * 2 + 1) << 10)),
			0u,
			(uint32_t)(int32_t)(int16_t)((edi * 2 + 1) << 10),
			(uint32_t)(int32_t)(int16_t)((((0x18f - ebx) * 2 + 1) << 10)),
			0u,
			(uint32_t)(int32_t)(int16_t)((l4 * 2 + 1) << 10),
			0xffu, 0xcu);
	}
	if (trace_line_cells_7b5d4((uint32_t)g_projectile_new_x, (uint32_t)g_projectile_new_z,
	                           (uint32_t)g_projectile_old_x, (uint32_t)g_projectile_old_z) != 0u)
		return 1;
	neg4 = (int32_t)(uint32_t)g_projectile_new_y < 0;
	neg8 = (int32_t)(uint32_t)g_projectile_old_y < 0;
	if (neg4 == neg8)
		return 0;
	g_cursor_target_y = 0u;
	interpolate_line_e85f0(0x001f8eb0u, 0x001f8ea8u);
	if (g_tactical_highlight_unresolved == 1u) {
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = (int32_t)EF_U32(0x001f8ea6u) >> 16;
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx + 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx - 5), 0xffu, 0xfu);
		bx = (int16_t)EF_U16(0x001f8eb0u);
		by = (int16_t)EF_U16(0x001f8eacu);
		a = (int32_t)EF_U32(0x001f8ea6u) >> 16;
		setup_rotation_args_16000c((uint32_t)a, (uint32_t)(int16_t)(by + 5),
			(uint32_t)(int16_t)(bx - 5), (uint32_t)a, (uint32_t)(int16_t)(by - 5),
			(uint32_t)(int16_t)(bx + 5), 0xffu, 0xfu);
	}
	return 1;
}

/* Original 0x759c: per-frame update of the tracked target object pair (low-level AI hit bookkeeping). */
void update_tracked_pair_759c(int32_t id)
{
	uint32_t p, base, obj, obj2;
	uint32_t slot;
	int32_t v;
	uint8_t q;

	if (g_tracked_pair_count == 0u)
		return;
	if ((uint16_t)g_unit_count == 0u)
		return;
	if (EF_U8(0x00121e54u) != 0u) {
		v = (int16_t)(uint16_t)g_unit_count;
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
	slot = EF_U8(p + 0x187u);
	if (slot == 0xffu)
		return;
	EF_U16(0x00197266u) = (uint16_t)id;
	base = g_tracked_pairs;
	EF_U16(base + slot * 5u + 3u) = (uint16_t)(EF_U16(base + slot * 5u + 3u) + 1u);
	{
		uint32_t e = base + (uint32_t)EF_U8(p + 0x187u) * 5u;
		if (!((int16_t)(uint16_t)g_unit_count > (int16_t)EF_U16(e + 3u)))
			EF_U16(e + 3u) = 0;
	}
	v = (int32_t)EF_U32(p + 0x26u) >> 16;
	base = g_world_grid_base;
	obj = (uint32_t)(v * 0xca) + base;
	if (obj == 0u)
		return;
	g_contact_player_cell = EF_U16(g_tracked_pairs + (uint32_t)EF_U8(p + 0x187u) * 5u + 3u);
	v = (int32_t)EF_U32(0x00197262u) >> 16;
	if (v == 0xff)
		return;
	obj2 = base + (uint32_t)(v * 0xca);
	if (obj2 == 0u)
		return;
	if (EF_U8(obj2 + 0x1au) == 0u)
		return;
	v = (int32_t)EF_U32(0x0019bb5cu) >> 16;
	if (v != 0xff) {
		uint32_t obj3 = base + (uint32_t)(v * 0xca);
		if (EF_U16(obj + 0x15u) == EF_U16(obj3 + 0x15u)) {
			EF_U32(0x00121e5cu) = 0u;
			EF_U32(0x00121e60u) = 0x3ff00000u;
		} else {
			EF_U32(0x00121e5cu) = 0u;
			EF_U32(0x00121e60u) = 0u;
		}
	}
	if (record_value_not_above_limit(obj2) == 0u) {
		EF_U8(obj2 + 0x21u) = 0;
		return;
	}
	guest_fn_73ec_x(obj, obj2);
}

/* Original 0x39548: classify the view sample at a fixed-point position and return a table value. */
int16_t classify_view_sample_39548(ef_addr32 p, int16_t d, int16_t m)
{
	int32_t x, z, cell;
	int16_t y16, t, si, di;
	uint16_t du = (uint16_t)d;

	if (m == 1) {
		if (d == 1)
			return (int16_t)EF_U16(0x00425bdeu);
		return -1;
	}
	x = (int32_t)EF_U32(p) >> 8;
	y16 = (int16_t)((int32_t)EF_U32(p + 4u) >> 8);
	z = (int32_t)EF_U32(p + 8u) >> 8;
	if (m == 3) {
		if (d == 1)
			return (int16_t)EF_U16(0x00425bdeu);
		update_proximity_39874((uint16_t)x, (uint32_t)(int32_t)y16, (uint16_t)z);
		return (int16_t)EF_U16(0x00425be6u);
	}
	cell = (int16_t)read_plane_cell((uint32_t)((int32_t)g_scene_metric_ref_packed >> 16),
	                               (int32_t)EF_U32(p) >> 19, (int32_t)EF_U32(p + 8u) >> 19);
	if (cell == -1)
		return -1;
	t = (int16_t)centre_view_sample_39744(cell, (uint16_t)x, (int32_t)y16, (uint16_t)z);
	si = -1;
	di = -1;
	if (t >= 0xb0 && t <= 0xdf)
		si = 3;
	if (t >= 0x20 && t <= 0x4f)
		si = 0;
	if (t >= 0x70 && t <= 0x8f)
		si = 2;
	if (du == 1u) {
		if (si == 0)
			di = (int16_t)EF_U16(0x00425beau);
		if (si == 3)
			di = (int16_t)EF_U16(0x00425beeu);
		if (si == 2)
			di = (int16_t)EF_U16(0x00425bd4u);
	} else if (du == 4u) {
		if (si == 0 || si == 3)
			di = (int16_t)(uint16_t)g_projectile_ground_event;
		if (si == 2)
			di = (int16_t)EF_U16(0x00425bdau);
	} else {
		if (si == 0) {
			di = (int16_t)EF_U16(0x00425becu);
			update_proximity_39874((uint16_t)x, (uint32_t)(int32_t)y16, (uint16_t)z);
		}
		if (si == 3) {
			di = (int16_t)EF_U16(0x00425bd6u);
			update_proximity_39874((uint16_t)x, (uint32_t)(int32_t)y16, (uint16_t)z);
		}
		if (si == 2)
			di = (int16_t)EF_U16(0x00425bd8u);
	}
	return di;
}

/* Original 0x3bd50: build the 37 per-angle sin/cos marker tables (8 words each). */
void init_angle_tables_3bd50(void)
{
	int32_t ang = (int32_t)0xfff70000u;
	int32_t i = 0;
	uint32_t lc = 0u, l14 = 0u;

	do {
		uint16_t out[2];
		uint32_t e = (uint32_t)i * 0x48u;
		uint32_t ecx, ptr, ebx;
		int32_t scale;

		load_sincos_dc7bc((uint32_t)(ang / 0x24) & 0xffffu);
		rotate_point_dc7e4(ef_guest_address(out), 0x1000, 0);
		EF_U16(0x001a23bau + e) = out[0];
		EF_U16(0x001a23b8u + e) = out[1];
		EF_U16(0x001a1952u + e) = out[0];
		EF_U16(0x001a1950u + e) = out[1];
		EF_U32(0x001a23bcu + e) = EF_U32(0x00126384u + lc);
		EF_U32(0x001a1954u + e) = EF_U32(0x00126384u + lc);
		ecx = ((uint32_t)ascii_stricmp_9d524(EF_U32(0x001a23bcu + e), 0x001835ecu) == 0u) ? 0x0012643cu : 0x0012641cu;
		scale = (int16_t)EF_U16(0x0012645cu + l14);
		ptr = EF_U32(0x00126384u + lc);
		for (ebx = e; ebx != e + 0x10u; ebx += 2u) {
			EF_U16(0x001a2378u + ebx) = (uint16_t)(((int32_t)(int16_t)EF_U16(ecx) * scale) / 100);
			ecx += 2u;
			EF_U16(0x001a2388u + ebx) = EF_U16(ecx);
			ecx += 2u;
			if (EF_U8(ptr) != 0x2du)
				EF_U16(0x001a2388u + ebx) = (uint16_t)(0u - EF_U16(0x001a2388u + ebx));
			EF_U16(0x001a2398u + ebx) = (uint16_t)(0u - EF_U16(0x001a2378u + ebx));
			EF_U16(0x001a23a8u + ebx) = EF_U16(0x001a2388u + ebx);
			EF_U16(0x001a1910u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a2378u + ebx) / 2);
			EF_U16(0x001a1920u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a2388u + ebx) / 2);
			EF_U16(0x001a1930u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a2398u + ebx) / 2);
			EF_U16(0x001a1940u + ebx) = (uint16_t)((int32_t)(int16_t)EF_U16(0x001a23a8u + ebx) / 2);
		}
		lc += 4u;
		l14 += 2u;
		i++;
		ang += 0x8000;
	} while (i <= 0x24);
}

/* Original 0x3bf44: draw the compass ladder strip (outline boxes and labels) for 7 table rows. */
void draw_compass_strip_3bf44(int16_t col, int16_t dy, int16_t ang)
{
	uint32_t tbl;
	int32_t q, first, last, i;
	uint32_t l44, l48;
	uint16_t l50[2];

	tbl = EF_U32(0x0012637cu + (uint32_t)g_tactical_display_mode * 4u);
	if (EF_U8(0x001a2de0u) == 0u)
		return;
	load_sincos_dc7bc((uint32_t)(uint16_t)(0 - (int32_t)ang));
	q = (0 - (int32_t)dy) / 0x38e;
	first = q + 15;
	last = q + 0x15;
	l44 = (uint32_t)(first * 72);
	l48 = tbl + l44;
	if (last < first)
		return;
	i = first;
	for (;;) {
		if (i >= 0 && i <= 0x24) {
			pair_word_dc5a9((int16_t)EF_U16(l48 + 0x42u), (int16_t)EF_U16(l48 + 0x40u),
			                ef_guest_address(l50));
			if (!(EF_U8(0x001a2de0u) == 2u && (i & 1) != 0)) {
				uint16_t o1[16], o2[16];
				uint32_t rec, name;
				int16_t di;
				int16_t c = col;

				for (di = 0; di < 8; di++) {
					rec = tbl + l44 + (uint32_t)di * 2u;
					rotate_point_dc7e4(ef_guest_address(&o1[2 * di]),
					                   (int16_t)EF_U16(rec), (int16_t)EF_U16(rec + 0x10u));
					o1[2 * di] = (uint16_t)(o1[2 * di] + l50[0]);
					o1[2 * di + 1] = (uint16_t)(o1[2 * di + 1] + l50[1]);
					rotate_point_dc7e4(ef_guest_address(&o2[2 * di]),
					                   (int16_t)EF_U16(rec + 0x20u), (int16_t)EF_U16(rec + 0x30u));
					o2[2 * di] = (uint16_t)(o2[2 * di] + l50[0]);
					o2[2 * di + 1] = (uint16_t)(o2[2 * di + 1] + l50[1]);
				}
				rec = tbl + l44;
				name = EF_U32(rec + 0x44u);
				if (EF_U8(name) == 0x2du) {
					for (di = 1; di < 8; di++) {
						if (di == 3)
							continue;
						renderer_viewport_five_c8ccc(o1[2 * di + 1], o1[2 * di], o1[2 * di - 1],
						                             o1[2 * di - 2], (uint16_t)c);
						renderer_viewport_five_c8ccc(o2[2 * di + 1], o2[2 * di], o2[2 * di - 1],
						                             o2[2 * di - 2], (uint16_t)c);
					}
				} else {
					renderer_viewport_five_c8ccc(o1[3], o1[2], o1[1], o1[0], (uint16_t)c);
					renderer_viewport_five_c8ccc(o1[15], o1[14], o1[3], o1[2], (uint16_t)c);
					renderer_viewport_five_c8ccc(o2[3], o2[2], o2[1], o2[0], (uint16_t)c);
					renderer_viewport_five_c8ccc(o2[15], o2[14], o2[3], o2[2], (uint16_t)c);
				}
				if ((uint32_t)ascii_stricmp_9d524(EF_U32(l48 + 0x44u), 0x001835ecu) != 0u) {
					uint32_t sh = g_tactical_display_mode & 31u;
					int32_t x = (int16_t)((2u << sh) + o1[0]);
					int32_t y = (int16_t)((0xfffffffeu << sh) + o1[1]);

					draw_formatted_text_mode_48bb0((uint8_t)col,
					                               (uint32_t)(1u - g_tactical_display_mode) & 0xffu,
					                               x, y, EF_U32(l48 + 0x44u));
				}
			}
		}
		l48 += 0x48u;
		l44 += 0x48u;
		i++;
		if (i > last)
			break;
	}
}

/* Original 0x84b8: refresh an object's best sub-entry. ESI is an extra
 * register input that is forwarded as ECX to the 0x46254 notification on the
 * "no free slot" paths. */
void assign_object_sub_entry_84b8(int16_t obj, uint32_t esi_in)
{
	uint32_t off = (uint32_t)((int32_t)obj * 0xca);
	uint32_t base = g_world_grid_base;
	uint8_t best, slot;
	uint32_t rec, ent;
	int i;

	best = find_min_metric_index_8184(base + off + 0x61u);
	base = g_world_grid_base;
	EF_U8(base + off + 0x5fu) = best;
	if (EF_U8(0x001285a1u + (uint32_t)EF_U8(base + off + 0x19u) * 0xe5u) != 0u) {
		for (i = 0; i < 6; i++)
			dispatch_unit_event_46254(0x899u, (int32_t)EF_S16(g_world_grid_base + (uint32_t)((int32_t)obj * 0xca) + 0x50u + (uint32_t)(2 * i)),
			               0x55u, 0u, 0u, 0u);
		return;
	}
	slot = find_free_slot_825c(best);
	if (slot == 0xfe) {
		dispatch_unit_event_46254(0x899u, (int32_t)EF_S16(g_world_grid_base + off + 0x50u), 0x57u, esi_in, 0xfeu, 0u);
		return;
	}
	if (slot == 0xff) {
		dispatch_unit_event_46254(0x899u, (int32_t)EF_S16(g_world_grid_base + off + 0x50u), 0x56u, esi_in, 0xffu, 0u);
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
		dispatch_unit_event_46254(0x899u, (int32_t)EF_S16(g_world_grid_base + (uint32_t)((int32_t)obj * 0xca) + 0x50u),
		               0x54u, (uint32_t)(int32_t)(int16_t)h, (uint32_t)slot, 0u);
	}
}

/* Original 0xafbc: scatter `count` random probes around (x, y) with spread
 * w (x) and s (y); when the probed 3x3 neighbourhood of the read_buffer_byte
 * map is all ones, spawn a record through 0xbefb8. */
void scatter_probe_afbc(int16_t x, int16_t y, int16_t count, int16_t w, int16_t s)
{
	int32_t i = 0;
	int16_t px = x, py = y;
	int32_t xs, ys, cy, sum, nx;

	if (count <= 0)
		return;
	do {
		int32_t r = (int32_t)(uint16_t)step_generator_a45b3();
		int32_t rem = r % (int32_t)w;
		int32_t half = ((int32_t)w - ((int32_t)w >> 31)) >> 1;

		px = (int16_t)(px + (rem - half));
		r = (int32_t)(uint16_t)step_generator_a45b3();
		rem = r % (int32_t)s;
		half = ((int32_t)s - ((int32_t)s >> 31)) >> 1;
		py = (int16_t)(py + (rem - half));
		xs = px;
		if (xs > 0x18b)
			px = 0x18b;
		else if (xs < 5)
			px = 5;
		ys = py;
		if (ys > 0x18b)
			py = 0x18b;
		else if (ys < 5)
			py = 5;
		nx = px;
		cy = 0x190 - (int32_t)py;
		sum = 0;
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)(cy + 1));
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)(cy + 1));
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)(cy + 1));
		if (sum == 9) {
			int32_t v = (int32_t)(int16_t)g_last_route_event;
			uint32_t rnd = guest_random_word();
			int32_t k = (int32_t)(uint16_t)rnd % 2 + 1;

			g_last_route_event = (uint16_t)spawn_event_record_befb8(
				0x00137960u, 0x00137964u, 0x00137988u, 0x00137980u,
				0x1du, 6u, 1u, 3u, 4u, (uint32_t)(int32_t)(int16_t)k,
				(uint32_t)nx, (uint32_t)(int32_t)py, 0u, (uint32_t)v);
		}
		i++;
	} while ((int16_t)i < count);
}

/* Original 0xbc38: fill the named dialog with the strings and numbers of the
 * 67-byte record `idx` of the table at 0x197668. */
void fill_record_dialog_bc38(ef_addr32 name, uint8_t idx)
{
	uint8_t buf[0x20];
	ef_addr32 dlg, buffer, child, rec;
	uint32_t off = (uint32_t)idx * 67u;

	buffer = lookup_id_b3f58((int32_t)(int16_t)take_pool_block_b3db0(0xe10u));
	draw_iff_to_buffer_c36b4(0x001808a4u, 0u, 0u, 0x3cu, 0x3cu, buffer);
	dlg = find_named_or_abort_a46cc(name);
	child = find_widget_checked_a78bc(dlg, 0x001808b0u);
	set_record_links_ca1c8(child, buffer, 0x3cu, 0x3cu, 0x3cu, 1u, 1u);
	child = find_widget_checked_a78bc(dlg, 0x001808b8u);
	rec = EF_U32(0x00197668u) + off;
	copy_string_9d749(ef_guest_address(buf), rec);
	guest_fn_9ca57(ef_guest_address(buf), 0x001808c0u);
	guest_fn_9ca57(ef_guest_address(buf), EF_U32(0x00197668u) + off + 0xcu);
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808c4u);
	show_widget_a7588(child, EF_U32(0x00197668u) + off + 0x18u);
	child = find_widget_checked_a78bc(dlg, 0x001808d0u);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(EF_U32(0x00197668u) + off + 0x3du));
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808d8u);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(EF_U32(0x00197668u) + off + 0x35u));
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808e4u);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(EF_U32(0x00197668u) + off + 0x37u));
	show_widget_a7588(child, ef_guest_address(buf));
	child = find_widget_checked_a78bc(dlg, 0x001808ecu);
	guest_fn_a4342_va(ef_guest_address(buf), 0x00180608u,
	                  (uint32_t)(int32_t)EF_S16(EF_U32(0x00197668u) + off + 0x39u));
	show_widget_a7588(child, ef_guest_address(buf));
}

/* Original 0xca5c: write the per-page entry listing to stream `fp`. */
void print_page_entries_ca5c(ef_addr32 fp)
{
	uint16_t i = 0;
	int32_t j;
	int16_t cnt;

	guest_fn_bc400(fp, 0x001809bcu);
	g_debrief_player_slot = 0;
	if ((int16_t)g_match_group_count <= 0)
		return;
	do {
		j = 0;
		while ((int16_t)j < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int16_t)i * 2u)) {
			uint32_t pg = (uint32_t)(int32_t)(int16_t)i;
			uint32_t j2 = (uint32_t)((int32_t)(int16_t)j * 2);
			int16_t k = (int16_t)EF_U16(0x001a52b0u + pg * 16u + j2);

			tally_unit_records_11560((int32_t)(int16_t)g_runtime_input_word_a, (int32_t)EF_S16(0x001a5280u + pg * 2u),
			                 (int32_t)k, 0x00197330u + j2, 0x00197300u + j2, 0x00197340u + j2,
			                 0x00197360u + j2, 0x00197350u + j2);
			guest_fn_bc400(fp, 0x001809d8u, (uint32_t)(int32_t)(int16_t)g_runtime_input_word_a,
			               (uint32_t)(int32_t)EF_S16(0x001a5280u + pg * 2u), (uint32_t)(int32_t)k);
			if (g_custom_player_mode == 1u) {
				cnt = (int16_t)g_debrief_player_slot;
				if (EF_U16(0x001a5290u + (uint32_t)((int32_t)cnt * 2)) != 0u) {
					int32_t v = (int32_t)EF_S16(0x001a5290u + (uint32_t)((int32_t)cnt * 2));

					guest_fn_bc400(fp, 0x00180a14u, (uint32_t)((v - 1) * 0x11 + 0x001a62f0));
				} else {
					guest_fn_bc400(fp, 0x001809fcu);
				}
			} else if (i == g_debrief_player_group && (int16_t)j == 0) {
				guest_fn_bc400(fp, 0x00180a20u);
			} else {
				guest_fn_bc400(fp, 0x001809fcu);
			}
			guest_fn_bc400(fp, 0x00180a30u,
			               EF_U32(0x00132dd0u + (uint32_t)((int32_t)EF_S16(0x00197310u + pg * 2u) * 4)));
			guest_fn_bc400(fp, 0x00180a48u,
			               EF_U32(0x00133338u + (uint32_t)((int32_t)EF_S16(0x00197320u + pg * 2u) * 4)));
			guest_fn_bc400(fp, 0x00180a60u, (uint32_t)(int32_t)EF_S16(0x00197330u + j2));
			guest_fn_bc400(fp, 0x00180a78u, (uint32_t)(int32_t)EF_S16(0x00197340u + j2));
			guest_fn_bc400(fp, 0x00180a90u, (uint32_t)(int32_t)EF_S16(0x00197360u + j2));
			if (EF_S16(0x00197350u + j2) == 1)
				guest_fn_bc400(fp, 0x00180aa8u);
			else
				guest_fn_bc400(fp, 0x00180accu);
			guest_fn_bc400(fp, 0x00180ae8u);
			g_debrief_player_slot = (uint16_t)(g_debrief_player_slot + 1u);
			j++;
		}
		i++;
	} while ((int16_t)i < (int16_t)g_match_group_count);
}

#ifndef EF_F64
#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#endif

/* Original 0x21e04: draw the marker box and its two labels for entry n of
 * the 10-byte table at 0x127a98. */
void draw_marker_box_21e04(int16_t n)
{
	uint32_t b = (uint32_t)((int32_t)n * 10);
	uint16_t w20 = EF_U16(0x00127a98u + b);
	int16_t w28 = (int16_t)EF_U16(0x00127a9cu + b);
	int16_t w2c, w1c, X1, d3v;
	int32_t c, d, e, h, d3, top, bottom;
	uint8_t t;

	w2c = (int16_t)(int32_t)guest_fn_9d72c_x((double)g_left_engine_running * (g_gauge_fraction * EF_F64(0x00181bb6u)));
	w1c = (int16_t)(int32_t)guest_fn_9d72c_x((double)g_right_engine_running * (g_gauge_fraction * EF_F64(0x00181bb6u)));
	d = (int16_t)EF_U16(0x00127a9au + b);
	c = (int16_t)EF_U16(0x00127a9eu + b);
	if ((int8_t)EF_U8(0x00127aa0u + b) != -1) {
		uint32_t r = get_text_slot_cd7f0((int32_t)(int8_t)EF_U8(0x00127aa0u + b));

		if (r == 0u)
			return;
		enter_scroll_mode_c39f0(r, 0x100u, 0xc0u);
	}
	e = (int16_t)w20;
	h = (int32_t)w28 >> 1;
	top = d - (c >> 1);
	bottom = d + (c >> 1);
	fill_rect_ceccc(3u, e - h, top, e + h, bottom);
	guest_fn_ce328_w(e - h, e + h, top, bottom);
	store_four_dwords_17cf9c((uint32_t)(e - h), (uint32_t)(e + h), (uint32_t)top, (uint32_t)bottom);
	d3 = d - (c >> 3);
	X1 = EF_S16(0x001237fau);
	d3v = (int16_t)(d3 - X1);
	draw_formatted_text_mode_48bb0(7u, 1u, (int32_t)(int16_t)((int32_t)w20 - 0x23 - (int32_t)EF_U16(0x001237fau)),
	                               (int32_t)d3v, 0x00181ba8u);
	t = (uint8_t)(int32_t)guest_fn_9d72c_x(g_player_afterburner);
	guest_fn_2065c_x((int32_t)w2c, (int32_t)t, (int32_t)(int16_t)((int32_t)w20 - 0x23), (int32_t)(int16_t)d3,
	                 (uint32_t)EF_U8(0x00127aa1u + b));
	X1 = EF_S16(0x001237fau);
	d3v = (int16_t)(d3 - X1);
	draw_formatted_text_mode_48bb0(7u, 1u, (int32_t)(int16_t)((int32_t)w20 + 0x23 - (int32_t)EF_U16(0x001237fau)),
	                               (int32_t)d3v, 0x00181bb0u);
	t = (uint8_t)(int32_t)guest_fn_9d72c_x(g_player_afterburner);
	guest_fn_2065c_x((int32_t)w1c, (int32_t)t, (int32_t)(int16_t)((int32_t)w20 + 0x23), (int32_t)(int16_t)d3,
	                 (uint32_t)EF_U8(0x00127aa1u + b));
	guest_fn_1ff0c_x((int32_t)EF_U8(0x00127aa1u + b), (int32_t)(int16_t)((int32_t)w20 - 0x28),
	                 (int32_t)(int16_t)((c >> 2) + d + 10));
	if (EF_U8(0x00127aa1u + b) != 0u)
		label_box_5fc80((uint32_t)(int32_t)n);
}

/* 0x2a1fc, 668 bytes. Fire one round of the weapon slot of unit `id`: advance the muzzle position by the page-row offset rotated by the unit's angles, spawn the projectile(s) through 0x87db8, and when the slot runs dry notify the unit. */
void fire_object_slot_2a1fc(int16_t id, uint8_t slot, uint32_t arg)
{
	int32_t m[9];
	int32_t pos[3];
	ef_addr32 mp = ef_guest_address(m);
	ef_addr32 obj, ent, row;
	int32_t cx, di, bx, k;
	int16_t n;
	int32_t lim;

	obj = lookup_filtered_indexed_object(id);
	if (obj == 0u || slot == 0x14u)
		return;
	ent = obj + (uint32_t)slot * 3u;
	if (EF_U16(ent + 0x19cu) == 0u)
		return;
	if ((EF_S32(ent + 0x198u) >> 24) == 1)
		EF_U8(obj + 0x26u) |= 0x20u;
	pos[0] = EF_S32(obj);
	pos[1] = EF_S32(obj + 4u);
	pos[2] = EF_S32(obj + 8u);
	row = page_row_85c90((int16_t)(EF_S32(obj + 0x1d4u) >> 24));
	cx = EF_S16(row);
	di = EF_S16(row + 2u);
	bx = EF_S16(row + 4u);
	init_bounds_d0b68(mp);
	update_scene_angle_first(mp, EF_U16(obj + 0xeu));
	update_scene_angle_second(mp, EF_U16(obj + 0xcu));
	update_scene_angle_third(mp, EF_U16(obj + 0x10u));
	pos[0] += (int32_t)((uint32_t)m[1] * (uint32_t)di + (uint32_t)m[0] * (uint32_t)cx + (uint32_t)m[2] * (uint32_t)bx) / 0x6900;
	pos[1] += (int32_t)((uint32_t)m[4] * (uint32_t)di + (uint32_t)m[3] * (uint32_t)cx + (uint32_t)m[5] * (uint32_t)bx) / 0x6900;
	pos[2] += (int32_t)((uint32_t)m[7] * (uint32_t)di + (uint32_t)m[6] * (uint32_t)cx + (uint32_t)m[8] * (uint32_t)bx) / 0x6900;
	k = EF_S32(ent + 0x198u) >> 24;
	if (k == 9 || k == 0x14) {
		n = 0;
		for (;;) {
			lim = EF_S32(ent + 0x19au) >> 16;
			if (lim >= 8)
				lim = 8;
			if ((int32_t)n >= lim)
				break;
			create_unit_87db8((uint32_t)pos[0], (uint32_t)pos[1], (uint32_t)pos[2], (uint32_t)(EF_S32(obj + 0xau) >> 16),
			                 (uint32_t)(EF_S32(obj + 0xcu) >> 16), 0u, (uint32_t)(EF_S32(obj + 0x12u) >> 16),
			                 (uint32_t)(EF_S32(ent + 0x198u) >> 24), arg, obj);
			n = (int16_t)(n + 1);
			EF_U16(ent + 0x19cu) = (uint16_t)(EF_U16(ent + 0x19cu) - 1u);
		}
	} else {
		create_unit_87db8((uint32_t)pos[0], (uint32_t)pos[1], (uint32_t)pos[2], (uint32_t)(EF_S32(obj + 0xau) >> 16),
		                 (uint32_t)(EF_S32(obj + 0xcu) >> 16), 0u, (uint32_t)(EF_S32(obj + 0x12u) >> 16),
		                 (uint32_t)k, arg, obj);
		EF_U16(ent + 0x19cu) = (uint16_t)(EF_U16(ent + 0x19cu) - 1u);
	}
	if (EF_U16(ent + 0x19cu) != 0u)
		return;
	k = EF_S32(ent + 0x198u) >> 24;
	if (k == 9 || k == 0x14)
		return;
	update_station_part_8f22c((int16_t)id, (uint8_t)slot);
	if (g_world_grid_mode != 0u)
		send_object_state_packet(id, slot);
}

/* 0x298f0, 491 bytes. Fire request for the selected weapon slot of unit `id`: refuse while the line-of-sight check fails, fire the slot, announce it and update the per-weapon-class counters. Returns 1 when the request was accepted. */
uint8_t object_fire_request_298f0(int16_t id, uint8_t slot)
{
	ef_addr32 obj, rec, ebxv;
	int32_t idx, s, j;

	obj = lookup_filtered_indexed_object(id);
	if (obj == 0u)
		return 0;
	if (EF_U8(obj + 0x16cu) == 6u) {
		ebxv = guest_lookup_object_8ffe8(EF_S32(obj + 0x168u) >> 16);
		if (request_los_66cd4((int16_t)(EF_S32(g_current_object + 0x168u) >> 16), g_current_object) != 0u)
			return 0;
	} else {
		ebxv = obj + 0x1e8u;
	}
	EF_U8(obj + 0x1d7u) = query_indexed_object_feature(id, slot);
	idx = EF_S32(obj + 0x1d4u) >> 24;
	if (idx == 0x14)
		return 0;
	if (weapon_usable_291fc(EF_U8(obj + 0x19bu + (uint32_t)idx * 3u)) == 0u)
		return 0;
	if ((EF_S32(obj + 0x1d4u) >> 24) < 0x13) {
		fire_object_slot_2a1fc(id, EF_U8(obj + 0x1d7u), ebxv);
		draw_object_entries_46168((uint32_t)(int32_t)id, 0x61u, 0u, 0u, 0u);
	}
	if ((EF_S32(obj + 0x1d4u) >> 24) == 0x13)
		fire_object_slot_2a1fc(id, EF_U8(obj + 0x1d7u), 0u);
	rec = g_world_grid_base + (uint32_t)(EF_S32(obj + 0x26u) >> 16) * 0xcau;
	idx = EF_S32(obj + 0x1d4u) >> 24;
	if (EF_U16(0x00125835u) == EF_U16(rec + 0x1cu) && g_frontend_connection_mode == 3u &&
	    (EF_S32(obj + 0x198u + (uint32_t)idx * 3u) >> 24) == 6 && EF_U8(rec + 0x1bu) == 0xbu) {
		for (s = 0; s < g_match_group_count; s++) {
			for (j = 0; j < EF_S16(0x001a53b0u + (uint32_t)s * 2u); j++) {
				if (EF_U16(obj + 0x47u) == EF_U16(0x001a52b0u + (uint32_t)s * 16u + (uint32_t)j * 2u))
					EF_U8(0x0019b960u + (uint32_t)j)++;
			}
		}
		if (g_custom_player_mode == 1u && g_device_event_mode == 0u)
			send_object_code_4a((int16_t)(EF_S32(obj + 0x45u) >> 16));
	}
	return 1;
}

/* 0x4bf1c, 516 bytes. Redraw the map layers: for the current map mode (word at 0x1a54f4) run the matching marker/hotspot drawers, then the group markers and the two sprite passes. `a` is the map record, `b` the node list head and `c` the group list. */
void draw_map_layers_4bf1c(uint32_t a, uint32_t b, uint32_t c)
{
	g_map_show_nato = 1u;
	g_map_show_neutral = 1u;
	g_map_show_russian = 1u;
	guest_fn_4c120_x(a, c);
	draw_map_nodes_4c3bc(a, b);
	g_map_show_neutral = 1u;
	g_map_show_russian = 1u;
	g_map_show_nato = 0u;
	if ((EF_S32(0x001a54f2u) >> 16) == 0x1d)
		draw_hotspots_447ec(a, b);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x4f)
		draw_hotspots_453f4(a, b);
	if ((uint16_t)g_target_type == 0u)
		draw_node_markers_44aec(a, b);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x13)
		draw_hotspots_4496c(a, b);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x26)
		draw_hotspots_44de8(a, b);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x49)
		draw_hotspots_45274(a, b);
	if ((EF_S32(0x001a54f2u) >> 16) == 0xf)
		draw_extent_markers_43c84(a, c);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x11)
		draw_group_markers_43df4(a, c);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x31)
		draw_group_markers3_441fc(a, b);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x39)
		draw_map_markers_4357c(a, c);
	if ((EF_S32(0x001a54f2u) >> 16) == 0xe)
		draw_extent_markers_43834(a, c);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x17)
		draw_extent_markers_439a4(a, c);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x16)
		draw_group_markers4_43b14(a, c);
	if ((EF_S32(0x001a54f2u) >> 16) == 0x10)
		draw_group_icons_433fc(a, c);
	g_map_show_neutral = 0u;
	g_map_show_nato = 1u;
	g_map_show_russian = 0u;
	draw_group_markers3_441fc(a, b);
	if (EF_U8(0x001a553au) != 0u)
		draw_group_icons_433fc(a, c);
	if (g_ui_alternate_message == 4u) {
		g_map_show_neutral = 0u;
		g_map_show_nato = 1u;
		g_map_show_russian = 0u;
		draw_group_markers3_441fc(a, b);
		if (EF_U8(0x001a553au) != 0u)
			draw_group_icons_433fc(a, c);
	}
	draw_sprite_4d114();
	draw_sprite_4d180();
}

/* 0x4c3bc, 593 bytes. Draw the position markers of the map nodes in the list at `list` (node +4 = next, +9 = group, +0xb = type 0 only, +0x16/+0x1a = screen x/y): an arc or circle in the current display mode (byte 0x1a559e) plus a heading line, its mirror, and a small cross. `a` is the map record forwarded to the group-flag tests. */
void draw_map_nodes_4c3bc(uint32_t a, ef_addr32 list)
{
	ef_addr32 node;
	uint8_t mode, code;
	int16_t w8, w10;
	uint16_t v;
	uint32_t i;
	int32_t t1, t2;

	mode = EF_U8(0x001a559eu);
	node = EF_U32(list);
	if (mode == 0u)
		return;
	for (; node != 0u; node = EF_U32(node + 4u)) {
		if (EF_U8(node + 0xbu) != 0u)
			continue;
		code = 0u;
		if (guest_fn_bc7ec(node) != 0u)
			continue;
		if ((uint16_t)group_flag_positive_cc22c(0u, EF_U8(node + 9u), a) != 0u && (uint16_t)g_map_show_nato != 0u)
			code = 3u;
		else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_U8(node + 9u), a) != 0u && (uint16_t)g_map_show_russian != 0u)
			code = 1u;
		else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_U8(node + 9u), a) != 0u && (uint16_t)g_map_show_neutral != 0u)
			code = 4u;
		if (code == 0u)
			continue;
		w8 = (int16_t)EF_U16(node + 0x16u);
		w10 = (int16_t)(0x190u - (uint32_t)EF_U16(node + 0x1au));
		v = (uint16_t)((uint32_t)EF_U16(0x00127b30u) + 0x32u + (uint32_t)((int32_t)w8 * (int32_t)w10));
		EF_U16(0x00127b30u) = (uint16_t)((uint32_t)EF_U16(0x00127b30u) + 0x32u);
		if (mode == 2u)
			draw_arc_scaled_c98f8(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10, v, 0x4000u + v, 0x32u);
		if (mode == 1u)
			draw_circle_scaled_c9680(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10, 0x32u);
		i = (uint32_t)(v >> 3);
		t1 = ((int32_t)EF_S16(0x00141e08u + i * 2u) * 0x32) >> 15;
		t2 = ((int32_t)EF_S16(0x00142e08u + i * 2u) * 0x32) >> 15;
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10,
		                       (uint32_t)(int32_t)(int16_t)(t2 + w8), (uint32_t)(int32_t)(int16_t)(t1 + w10));
		i = (uint32_t)((uint16_t)(v - 0x4000u) >> 3);
		t1 = ((int32_t)EF_S16(0x00141e08u + i * 2u) * 0x32) >> 15;
		t2 = ((int32_t)EF_S16(0x00142e08u + i * 2u) * 0x32) >> 15;
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10,
		                       (uint32_t)(int32_t)(int16_t)(t2 + w8), (uint32_t)(int32_t)(int16_t)(t1 + w10));
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)(int16_t)(w8 - 5), (uint32_t)(int32_t)w10,
		                       (uint32_t)(int32_t)(int16_t)(w8 + 5), (uint32_t)(int32_t)w10);
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)(int16_t)(w10 - 5),
		                       (uint32_t)(int32_t)w8, (uint32_t)(int32_t)(int16_t)(w10 + 5));
	}
}

/* 0x4e360, 602 bytes. Draw the route overlay: the closed polygon through the points stored at 0x1a559e/0x1a55d2 (types at 0x1a5672, terminated by 0x11) with the mode colour, then one 0xca620 stamp per leg endpoint (type 8, 5 or default) and one at each leg midpoint. */
void draw_route_overlay_4e360(void)
{
	int32_t i;
	uint32_t col;
	uint8_t type;
	uint32_t dest;
	int32_t ax, bx, cx, dx, mx, my;

	col = (g_map_mode == 2u || g_map_mode == 3u) ? 0xeu : 0u;
	i = 1;
	while (i < 0x1a) {
		if (EF_U8(0x001a5672u + (uint32_t)i) == 0x11u)
			break;
		draw_scaled_rect_c95ac(col & 0xffu, (uint32_t)(int32_t)EF_S16(0x001a55a0u + (uint32_t)i * 2u),
		                       (uint32_t)(int32_t)EF_S16(0x001a55d4u + (uint32_t)i * 2u),
		                       (uint32_t)(int32_t)EF_S16(0x001a55a2u + (uint32_t)i * 2u),
		                       (uint32_t)(int32_t)EF_S16(0x001a55d6u + (uint32_t)i * 2u));
		i++;
	}
	draw_scaled_rect_c95ac(col & 0xffu, (uint32_t)(int32_t)EF_S16(0x001a55a0u + (uint32_t)(int16_t)i * 2u),
	                       (uint32_t)(int32_t)EF_S16(0x001a55d4u + (uint32_t)(int16_t)i * 2u),
	                       (uint32_t)(int32_t)g_route_slot_x[0],
	                       (uint32_t)(int32_t)g_route_slot_y[0]);
	i = 1;
	while (i < 0x19) {
		type = EF_U8(0x001a5672u + (uint32_t)i);
		if (type == 0x11u)
			break;
		if (type == 8u) {
			dest = g_map_sprite_sheet + (uint32_t)((int32_t)(EF_S32(0x0013470cu) >> 16) * 0x280 + (EF_S32(0x0013470au) >> 16));
			guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(EF_S16(0x001a55a2u + (uint32_t)i * 2u) - 0xe),
			               (int32_t)(int16_t)(EF_S16(0x001a55d6u + (uint32_t)i * 2u) - 0xa), 0x1cu, 0x14u, 0x280u);
		} else if (type == 5u) {
			dest = g_map_sprite_sheet + (uint32_t)((int32_t)(EF_S32(0x00134739u) >> 16) * 0x280 + (EF_S32(0x00134737u) >> 16));
			guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(EF_S16(0x001a55a2u + (uint32_t)i * 2u) - 0xa),
			               (int32_t)(int16_t)(EF_S16(0x001a55d6u + (uint32_t)i * 2u) - 0xa), 0x15u, 0x15u, 0x280u);
		} else {
			dest = g_map_sprite_sheet + (uint32_t)((int32_t)(EF_S32(0x001345adu) >> 16) * 0x280 +
			                                       (EF_S32(0x001345abu) >> 16) + i * 0x14);
			guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(EF_S16(0x001a55a2u + (uint32_t)i * 2u) - 0xa),
			               (int32_t)(int16_t)(EF_S16(0x001a55d6u + (uint32_t)i * 2u) - 7), 0x14u, 0xdu, 0x280u);
		}
		ax = EF_S16(0x001a55a0u + (uint32_t)i * 2u);
		bx = EF_S16(0x001a55a2u + (uint32_t)i * 2u);
		cx = EF_S16(0x001a55d4u + (uint32_t)i * 2u);
		dx = EF_S16(0x001a55d6u + (uint32_t)i * 2u);
		mx = ax + (bx - ax) / 2;
		my = cx + (dx - cx) / 2;
		dest = g_map_sprite_sheet + (uint32_t)((int32_t)(EF_S32(0x00134703u) >> 16) * 0x280 + (EF_S32(0x00134701u) >> 16));
		guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(mx - 0xa), (int32_t)(int16_t)(my - 7), 0x14u, 0xdu, 0x280u);
		i++;
	}
}

/* Original 0x58d64 (437 bytes): reset the in-flight game state - latches,
 * object links, colour tables, limits and angle tables - then the scalar
 * defaults of the mission/HUD state; the mode limits and the 0xff pair probe
 * run last. */
void init_game_state_58d64(void)
{
	int16_t i;
	int theatre;

	reset_dialog_latches();
	reset_object_link_controls();
	reset_colour_tables_767f4();
	set_limit_768fc();
	init_angle_tables_3bd50();
	draw_label_entries_150d4();
	EF_U16(0x001f88f4u) = 0;
	EF_U16(0x001f88f2u) = 0x1c;
	EF_U16(0x001f88f6u) = 0xffff;
	EF_U16(0x001f88f8u) = 0xffff;
	EF_U16(0x00198460u) = 0xffff;
	EF_U16(0x0019845eu) = 0xffff;
	EF_U8(0x001f88fcu) = 2;
	EF_U16(0x0012d7b0u) = 0x96;
	EF_U16(0x0012d7aeu) = 0x96;
	EF_U16(0x00128156u) = 0x270f;
	EF_U8(0x00197de5u) = 0;
	EF_U8(0x00197de4u) = 0;
	theatre = EF_S32(0x001a5a82u) >> 16;
	EF_U16(0x00128154u) = 0xa;
	if (theatre == 1)
		EF_U8(0x00197de4u) = 1;
	EF_U16(0x00123770u) = 3;
	EF_U16(0x00123772u) = 2;
	g_key_bindings_ready = 0;
	EF_U8(0x00128168u) = 1;
	EF_U8(0x00128163u) = 0;
	EF_U32(0x00128164u) = 0;
	EF_U8(0x00128151u) = 1;
	EF_U8(0x0012289fu) = 0;
	EF_U16(0x0012b360u) = 0;
	EF_U8(0x0012854au) = 0;
	for (i = 0; i < 12; i++)
		EF_U8(0x00123764u + (uint32_t)i) = 2;
	theatre = EF_S32(0x001a5a82u) >> 16;
	EF_U16(0x0012815cu) = 2;
	if (theatre == 1) {
		EF_U16(0x0012815eu) = 2;
		EF_U16(0x00128160u) = 4;
	} else {
		EF_U16(0x0012815eu) = 0;
		EF_U16(0x00128160u) = 0;
	}
	g_follow_fixed_point[2] = 0;
	g_follow_fixed_point[1] = 0;
	g_follow_fixed_point[0] = 0;
	EF_U32(0x001258f8u) = 0;
	g_follow_fixed_point_active = 0;
	EF_U32(0x001228a4u) = 0;
	EF_U16(0x001a6cdeu) = 0;
	EF_U8(0x00128159u) = 0;
	EF_U8(0x00128152u) = 3;
	initialize_mode_limits();
	g_scene_transition_flags = 0;
	step_view_transition_913dc(0xff, 4);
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

/* Original 0x8cd78 (406 bytes): reposition object `id` (called with a unit
 * index in AX).  Skipped unless the object belongs to the local side (or has
 * the 0xff owner) and is not flagged 4.  For the local object it also resets
 * the working state and updates the per-side counters; then it snapshots the
 * object position, clears its link words and notifies the remote side. */
void reset_object_position_8cd78(int16_t id)
{
	uint32_t obj;
	int32_t x, y, z;
	uint32_t result;

	obj = lookup_filtered_indexed_object(id);
	if (obj == 0)
		return;
	if (EF_U16(obj + 0x18u) != (uint16_t)g_world_grid_marker && EF_S16(obj + 0x18u) != 0xff)
		return;
	if (EF_U8(obj + 0x24u) & 4u)
		return;
	if ((uint16_t)id == EF_U16(0x001f71ceu)) {
		uint32_t side;

		EF_U8(0x001a363au) = 1;
		reset_working_state_e76c8();
		side = g_world_grid_marker;
		g_right_engine_running = 0;
		g_left_engine_running = 0;
		if ((int32_t)side < 8 && g_linked_session != 0) {
			EF_U16(0x001a6378u + side * 2u) = (uint16_t)(EF_U16(0x001a6378u + side * 2u) + 1);
			if (g_kots_lock == 3)
				EF_U16(0x001a6398u + side * 2u) = (uint16_t)(EF_U16(0x001a6398u + side * 2u) - 8);
			else
				EF_U16(0x001a6398u + side * 2u) = (uint16_t)(EF_U16(0x001a6398u + side * 2u) - 4);
			send_owner_summary_56a4c();
			send_packet_2c(0, (uint8_t)g_world_grid_marker, 1, 0, 0);
		}
	}
	x = EF_S32(obj) >> 8;
	y = EF_S32(obj + 4u) >> 8;
	z = EF_S32(obj + 8u) >> 8;
	result = read_plane_cell(0, EF_S32(obj) >> 0x13, EF_S32(obj + 8u) >> 0x13);
	EF_U32(obj + 0x12u) = 0;
	EF_U8(0x001a3608u) = 1;
	EF_U32(obj + 0x91u) = 0;
	EF_U16(0x001a3615u) = (uint16_t)result;
	EF_U32(obj + 0x95u) = 0;
	EF_U8(obj + 0x26u) &= 0xf7u;
	EF_U32(0x001a3609u) = (uint32_t)x;
	EF_U32(0x001a360du) = (uint32_t)y;
	EF_U32(0x001a3611u) = (uint32_t)z;
	update_view_sound_7ef14();
	guest_fn_106b0_x(0xffffffffu, (uint32_t)x, (uint32_t)y, (uint32_t)z, 0);
	send_or_defer_748f4(id, 0, 0, 100);
	if (EF_U8(obj + 0x22fu) != 0)
		clear_panel_strip((int16_t)(EF_S32(obj + 0x20bu) >> 16));
}

/* Original 0x97dcc (412 bytes): play the data-file driven title sequence.
 * Nothing happens unless the file at 0x15b7e7 checks out.  The two records
 * read through 0xeac48 are pumped (0xeab44) until they finish, then the
 * file is opened again and the frames are shown at a 4-tick pace until the
 * key flag 0x41f833 or the frame callback 0xe3ad0 ends the loop. */
void show_title_sequence_97dcc(void)
{
	uint32_t ticks;
	uint32_t now;
	uint16_t pending;
	uint16_t toggle;
	uint8_t running;

	if (!check_data_file_e3b7c(0x0015b7e7u))
		return;
	reset_engine_e4264();
	set_black_palette_d65e8();
	EF_U32(0x00214564u) = 0x0012dce6u;
	EF_U32(0x00214568u) = 0x0012dceau;
	EF_U32(0x00214570u) = 0x0012dcecu;
	if ((uint16_t)guest_fn_eac48_x(5, 0x00214560u) == 0) {
		fade_palette_in_de580(0x00425c8cu);
		do {
			pending = (uint16_t)pump_records_eab44();
			call_e9a24_c386c();
			toggle_page_dc250();
		} while (pending != 0);
	}
	release_pending_handle_eae10();
	EF_U32(0x00214564u) = 0x0012dce0u;
	if ((uint16_t)guest_fn_eac48_x(5, 0x00214560u) == 0) {
		fade_palette_in_de580(0x00425c8cu);
		do {
			pending = (uint16_t)pump_records_eab44();
			call_e9a24_c386c();
			toggle_page_dc250();
		} while (pending != 0);
	}
	release_pending_handle_eae10();
	init_pattern_display_e4188();
	update_box_view_97d10(0, 0x13f, 0, 0xc7);
	update_view_scale_dc314();
	if (open_resource_file_e378c(0x0015b7e7u)) {
		clear_buffer_dc2c0();
		toggle_page_dc250();
		apply_palette_d663c(0x00425190u);
		toggle = 0;
		g_key_scancode = 0;
		ticks = sample_tick_counter();
		do {
			reset_view_c4105();
			running = reload_halfword_table_e3ad0();
			guest_fn_d86e0_x(EF_U16(0x001590a8u), EF_U16(0x001590b0u));
			toggle = (uint16_t)~toggle;
			guest_fn_c4167_x();
			if (toggle != 0)
				draw_pair_97d90(0x11c, 0, 0x0012fc24u);
			toggle_page_dc250();
			do {
				now = sample_tick_counter();
			} while ((int32_t)(now - ticks) < 4);
			ticks = now;
			if (g_key_scancode != 0)
				running = 0;
		} while (running != 0);
		release_saved_handle_e3b58();
	}
	reset_engine_e4264();
	init_pattern_display_e4188();
	update_view_scale_dc314();
}

/* Original 0xbed1c (415 bytes): walk the linked list at *list and, for every
 * node matching `kind`/`ctx` that is pending, create one record per table
 * entry (0xfbad8 / 0xbdd64) and, when a matching node exists, count it on the
 * node and hand it to 0xbe59c with a random pick in [0, n-2].  Returns the last
 * 0xbe59c result or `value` (six stack arguments, callee cleans up). */
uint16_t scan_list_bed1c(ef_addr32 list, uint16_t value, uint8_t kind, uint32_t ctx,
                         uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
	uint32_t cur;
	uint32_t table;

	cur = EF_U32(list);
	table = find_node_by_byte_b(kind, ctx);
	while (cur != 0) {
		if ((uint16_t)group_flag_negative_cc1ac(kind, EF_U8(cur + 9u), ctx) != 0 &&
		    (uint16_t)record_pending_becf8(cur) != 0 && table != 0) {
			int32_t i = 0;

			for (;;) {
				uint32_t tp = EF_U32(table + 0x18u) +
				              (uint32_t)((int32_t)(int16_t)scan_code_to_function_key_beb20(EF_U8(cur + 0xbu)) * 2);
				uint32_t esi;
				uint32_t ebp;
				int32_t i16;

				if ((int16_t)i >= EF_S16(tp))
					break;
				esi = guest_fn_fbad8_x(cur, kind, a2, 0, 0);
				i16 = (int32_t)(int16_t)value;
				ebp = find_contact_bdd64(esi, a0, a1, EF_U32(cur + 0x16u), EF_U32(cur + 0x1au),
				                       (int16_t)i16, a4, ctx, a2);
				if (ebp != 0 &&
				    (uint16_t)find_node_matching_cc51c(EF_U8(ebp + 0xbu), ctx, EF_U8(esi + 1u)) != 0) {
					int32_t n;
					int32_t pick;

					EF_U8(cur + 0x30u) = (uint8_t)(EF_U8(cur + 0x30u) + 1);
					n = EF_S32(ebp + 0x46u) >> 16;
					pick = (int32_t)(uint16_t)step_generator_a45b3() % (n - 1);
					value = create_request_mission_be59c(esi, cur, 0, ebp, (uint32_t)i16, 0, 1, a2, a3, a5, a4, a0, a1,
					                       (uint32_t)(int32_t)(int16_t)pick, ctx);
				}
				free_entry_array_b16c0(esi);
				i++;
			}
		}
		cur = EF_U32(cur + 4u);
	}
	return value;
}

/* Original 0x5c354 (449 bytes): like 0x5c7dc, refresh the map label of the
 * selected object (word 0x1a823e) while the range 0x197220 is within 0x2800:
 * latch the view, project the object, update it, draw the tactical cross when
 * the object has a link at +0x1c, print the 0x185fac label centred below the
 * point and, in multiplayer, bracket it with two crossing lines when flag
 * 0x40 of +0x26 is set. */
void refresh_selected_label_5c354(void)
{
	uint32_t a = (uint32_t)(EF_S32(0x001a6cf0u) >> 16);
	uint32_t b = (uint32_t)(EF_S32(0x001a6cf6u) >> 16);
	uint32_t c = (uint32_t)(EF_S32(0x001a6ceeu) >> 16);
	uint32_t d = (uint32_t)(EF_S32(0x001a6cf4u) >> 16);
	uint32_t obj;
	char text[12];
	int16_t pt[2];
	ef_addr32 textp = ef_guest_address(text);
	int32_t half;
	uint32_t shift;
	int32_t k;

	store_four_dwords_17cf9c(a, b, c, d);
	latch_values_ce328(a, b, c, d);
	if (EF_S32(0x00197220u) > 0x2800)
		return;
	if (EF_S16(0x001a823eu) < 0)
		return;
	obj = lookup_filtered_indexed_object((int16_t)(EF_S32(0x001a823cu) >> 16));
	if (obj == 0)
		return;
	if ((uint8_t)guest_fn_5ca88_ret_x(obj, ef_guest_address(pt)) == 0)
		return;
	draw_object_marker_5d520(pt[0], pt[1], obj);
	if (EF_U32(obj + 0x1cu) != 0)
		draw_tactical_cross(pt[0], pt[1]);
	guest_sprintf_a4342(textp, 0x00185facu, EF_U32(0x001971b0u));
	half = (int16_t)formatted_width_48da0(textp) >> 1;
	shift = g_tactical_display_mode;
	draw_formatted_text_mode_48bb0(g_tactical_marker_code, (1u - shift) & 0xffu,
	                               (int16_t)((int32_t)pt[0] - half),
	                               (int16_t)((((uint32_t)g_tactical_cross_radius + 2u) << shift) + (uint32_t)(int32_t)pt[1]),
	                               textp);
	if (g_linked_session == 0)
		return;
	if ((EF_U8(obj + 0x26u) & 0x40u) == 0)
		return;
	k = (int32_t)(0xau << g_tactical_display_mode);
	guest_fn_c8ccc_x((uint32_t)(pt[1] + k), (uint32_t)(pt[0] + k), (uint32_t)(pt[1] - k),
	                 (uint32_t)(pt[0] - k), g_tactical_marker_code);
	k = (int32_t)(0xau << g_tactical_display_mode);
	guest_fn_c8ccc_x((uint32_t)(pt[1] + k), (uint32_t)(pt[0] - k), (uint32_t)(pt[1] - k),
	                 (uint32_t)(pt[0] + k), g_tactical_marker_code);
}

/* Original 0x87700 (454 bytes): resolve the 0x91-byte record table text
 * references, then link the 0x8f-byte node pool into a free list. */
void init_record_tables_87700(void)
{
	int32_t i, base, rec, link;
	uint32_t p;
	uint16_t node;

	EF_U16(0x0020f192u) = (uint16_t)load_shape_de864(0x0018a420u);
	EF_U16(0x0020f19eu) = 0x06e0u;
	EF_U16(0x0012d7a8u) = 0u;
	EF_U32(0x0020f15cu) = 0u;
	i = 1;
	for (;;) {
		base = (int16_t)i;
		if (EF_U32(0x0012bc68u + (uint32_t)(base * 0x91)) == 0u)
			break;
		i++;
	}
	start_transfer_985b0(2u, 0x00132958u, 1u, (uint32_t)(base - 1));
	i = 1;
	for (;;) {
		rec = (int16_t)i * 0x91;
		if (EF_U32(0x0012bc68u + (uint32_t)rec) == 0u)
			break;
		update_progress_985f4(2u, (int32_t)(int16_t)i);
		EF_U16(0x0012bc8au + (uint32_t)rec) =
			(uint16_t)load_shape_de864(EF_U32(0x0012bc74u + (uint32_t)rec));
		EF_U16(0x0012bc92u + (uint32_t)rec) = 0u;
		EF_U16(0x0012bc90u + (uint32_t)rec) = 0u;
		EF_U16(0x0012bc8eu + (uint32_t)rec) = 0u;
		p = EF_U32(0x0012bc70u + (uint32_t)rec);
		EF_U16(0x0012bc88u + (uint32_t)rec) = 0u;
		if (p != 0u)
			EF_U16(0x0012bc88u + (uint32_t)rec) = (uint16_t)load_shape_de864(p);
		rec = (int16_t)i * 0x91;
		p = EF_U32(0x0012bc7cu + (uint32_t)rec);
		if (p != 0u)
			EF_U16(0x0012bc8eu + (uint32_t)rec) = (uint16_t)load_shape_de864(p);
		rec = (int16_t)i * 0x91;
		p = EF_U32(0x0012bc80u + (uint32_t)rec);
		if (p != 0u)
			EF_U16(0x0012bc90u + (uint32_t)rec) = (uint16_t)load_shape_de864(p);
		rec = (int16_t)i * 0x91;
		p = EF_U32(0x0012bc84u + (uint32_t)rec);
		if (p != 0u)
			EF_U16(0x0012bc92u + (uint32_t)rec) = (uint16_t)load_shape_de864(p);
		rec = (int16_t)i * 0x91;
		p = EF_U32(0x0012bc78u + (uint32_t)rec);
		i++;
		EF_U16(0x0012bc8cu + (uint32_t)rec) = (uint16_t)call_9de08_9ddfc(p);
	}
	g_ui_linked_list_sentinel = 0x001fd9fcu;
	g_ui_linked_list_head = 0x001fda8bu;
	g_ui_record_head = 0x001fd9fcu;
	EF_U32(0x001fda30u) = 0x001fd9fcu;
	EF_U32(0x001fda34u) = 0x001fd9fcu;
	EF_U32(0x001fdabfu) = 0x001fd9fcu;
	EF_U32(0x001fdac3u) = 0x001fd9fcu;
	link = 0;
	for (node = 2u; (int16_t)node < 0x1f4; node++) {
		uint32_t n = (uint32_t)((int32_t)(int16_t)node * 0x8f) + 0x001fd9fcu;
		EF_U32(n + 0x34u) = (uint32_t)link;
		EF_U16(n + 0x54u) = node;
		link = (int32_t)n;
	}
	EF_U16(0x0020f198u) = 0u;
	g_ui_record_cursor = (uint32_t)link;
}

/* Original 0x5e87c (485 bytes): draw the clipped polyline/box from the
 * 0x1a666a corner table, then the closing segments for entry n. */
void draw_corner_table_5e87c(int16_t count)
{
	int16_t n = count;
	int16_t i;
	uint32_t sh, x0, y0, color, idx;

	if (n > (int16_t)g_menu_ring_count)
		n = (int16_t)g_menu_ring_count;
	if (n == 0)
		return;
#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	for (i = 1; i < n; i++) {
		x0 = (uint32_t)HI(0x001a6cfau);
		color = g_tactical_marker_code;
		idx = (uint32_t)(int32_t)i * 4u;
		sh = g_tactical_display_mode & 31u;
		guest_fn_c8ccc_x(((uint32_t)HI(0x001a6670u + idx) << sh) + (uint32_t)HI(0x001a6cf8u),
		                 ((uint32_t)HI(0x001a666eu + idx) << sh) + x0,
		                 ((uint32_t)HI(0x001a666cu + idx) << sh) + (uint32_t)HI(0x001a6cf8u),
		                 ((uint32_t)HI(0x001a666au + idx) << sh) + x0,
		                 color);
	}
	idx = (uint32_t)(int32_t)n * 4u;
	color = g_tactical_marker_code;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a689cu + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a689au + idx) << sh) + x0,
	                 ((uint32_t)HI(0x001a6784u + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a6782u + idx) << sh) + x0,
	                 color);
	color = g_tactical_marker_code;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a68a0u) << sh) + y0,
	                 ((uint32_t)HI(0x001a689eu) << sh) + x0,
	                 ((uint32_t)HI(0x001a6788u) << sh) + y0,
	                 ((uint32_t)HI(0x001a6786u) << sh) + x0,
	                 color);
#undef HI
}

/* Original 0x5b080 (519 bytes): project the viewpoint offset, clamp it to the
 * latched clip box and draw the segment pairs of the 0x1281ae vertex table. */
void draw_offset_frame_5b080(void)
{
	int16_t buf[8];
	uint8_t mode;
	int16_t i;
	uint32_t sh, color, e1, e2, w0, w2;
	int16_t t;

#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	offset_project_86e44(ef_guest_address(buf));
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	mode = 0u;
	t = (int16_t)g_tactical_max_y;
	if (t < buf[1]) {
		buf[1] = (int16_t)((uint32_t)t - (3u << (g_tactical_display_mode & 31u)));
		mode = 2u;
	}
	if (HI(0x00128148u) < 0x1e && EF_U8(0x001a3632u) != 0u)
		mode = 6u;
	t = (int16_t)g_tactical_min_y;
	if (buf[1] < t) {
		buf[1] = (int16_t)((uint32_t)t + (5u << (g_tactical_display_mode & 31u)));
		mode = 2u;
	}
	for (i = 0; i < (int32_t)mode + 0xe; i = (int16_t)(i + 2)) {
		uint32_t pa, pb, pc, pd;
		color = g_tactical_marker_code;
		e1 = EF_U8(0x001281e0u + (uint32_t)(int32_t)i);
		sh = g_tactical_display_mode & 31u;
		w0 = (uint32_t)(int32_t)buf[0];
		w2 = (uint32_t)(int32_t)buf[1];
		e2 = EF_U8(0x001281e1u + (uint32_t)(int32_t)i);
		pa = ((uint32_t)HI(0x001281aeu + e1 * 4u) << sh) + w0;
		pb = ((uint32_t)HI(0x001281b0u + e1 * 4u) << sh) + w2;
		pc = ((uint32_t)HI(0x001281aeu + e2 * 4u) << sh) + w0;
		pd = ((uint32_t)HI(0x001281b0u + e2 * 4u) << sh) + w2;
		guest_fn_c8ccc_x(pd, pc, pb, pa, color);
		color = g_tactical_marker_code;
		e1 = EF_U8(0x001281e0u + (uint32_t)(int32_t)i);
		e2 = EF_U8(0x001281e1u + (uint32_t)(int32_t)i);
		sh = g_tactical_display_mode & 31u;
		pa = ((uint32_t)(-HI(0x001281aeu + e1 * 4u)) << sh) + w0;
		pb = ((uint32_t)HI(0x001281b0u + e1 * 4u) << sh) + w2;
		pc = ((uint32_t)(-HI(0x001281aeu + e2 * 4u)) << sh) + w0;
		pd = ((uint32_t)HI(0x001281b0u + e2 * 4u) << sh) + w2;
		guest_fn_c8ccc_x(pd, pc, pb, pa, color);
	}
#undef HI
}

#ifndef EF_F32
#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))
#endif

/* Original 0x5f698 (528 bytes): project the clamped view vector and draw the
 * four edges of a box around it. */
void draw_view_box_5f698(void)
{
	int16_t buf[8];
	double d, k, a, k2;
	int32_t bx, by, bz, x, y, z, e, s, w0, w1;
	uint32_t sh, color;

	sh = g_tactical_display_mode & 31u;
	e = (int32_t)(0xau << sh);
	s = (int32_t)(4u << sh);
	d = EF_F64(0x001a2f28u);
	if (abs_double_b427c(d) > EF_F64(0x0018601cu))
		d = sign_double_b42b0(d) * EF_F64(0x0018601cu);
	k = EF_F64(0x00186024u);
	bx = (int32_t)guest_fn_9d72c_x((double)g_player_eye_y * k);
	g_tactical_view_origin[0] = bx;
	by = (int32_t)guest_fn_9d72c_x((double)g_player_eye_z * k);
	g_tactical_view_origin[1] = by;
	bz = (int32_t)guest_fn_9d72c_x((double)g_player_eye_x * k);
	g_tactical_view_origin[2] = bz;
	a = g_saved_flight_angle_x;
	k2 = EF_F64(0x0018602cu);
	{
		double sn = sin_b45ac(a);
		double cs = cos_b45a2(a);
		x = bx + (int32_t)guest_fn_9d72c_x(sn * k2);
		y = by + (int32_t)guest_fn_9d72c_x(-tan_b45fa(d) * k2);
		z = bz + (int32_t)guest_fn_9d72c_x(cs * k2);
	}
	guest_fn_15c0ea_x((uint32_t)z << 8, (uint32_t)y << 8, (uint32_t)x << 8,
	                  ef_guest_address(buf));
#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
#undef HI
	e = (int16_t)e;
	s = (int16_t)s;
	w0 = buf[0];
	w1 = buf[1];
	color = g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)(w1 - s), (uint32_t)(w0 + e), (uint32_t)(w1 - s),
	                 (uint32_t)(w0 - e), color);
	color = g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)(w1 + s), (uint32_t)(w0 + e), (uint32_t)(w1 + s),
	                 (uint32_t)(w0 - e), color);
	color = g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)(w1 + s), (uint32_t)(w0 - e), (uint32_t)(w1 - s),
	                 (uint32_t)(w0 - e), color);
	color = g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)(w1 + s), (uint32_t)(w0 + e), (uint32_t)(w1 - s),
	                 (uint32_t)(w0 + e), color);
}

/* Original 0x5e664 (535 bytes): when the unit counter at 0x12814e is set,
 * draw the polyline/box from the 0x1a666a corner table (like 0x5e87c) and
 * advance the animation counters at 0x1a6cd0/0x1a6cd4. */
void animate_corner_table_5e664(void)
{
	int16_t i, n, a, b;
	uint32_t sh, x0, y0, color, idx;

	if (g_unit_counter == 0u)
		return;
#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	for (i = 1; i < (int16_t)g_menu_ring_shown; i++) {
		color = g_tactical_marker_code;
		idx = (uint32_t)(int32_t)i * 4u;
		sh = g_tactical_display_mode & 31u;
		x0 = (uint32_t)HI(0x001a6cfau);
		y0 = (uint32_t)HI(0x001a6cf8u);
		guest_fn_c8ccc_x(((uint32_t)HI(0x001a6670u + idx) << sh) + y0,
		                 ((uint32_t)HI(0x001a666eu + idx) << sh) + x0,
		                 ((uint32_t)HI(0x001a666cu + idx) << sh) + y0,
		                 ((uint32_t)HI(0x001a666au + idx) << sh) + x0,
		                 color);
	}
	n = (int16_t)g_menu_ring_shown;
	idx = (uint32_t)(int32_t)n * 4u;
	color = g_tactical_marker_code;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a689cu + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a689au + idx) << sh) + x0,
	                 ((uint32_t)HI(0x001a6784u + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a6782u + idx) << sh) + x0,
	                 color);
	color = g_tactical_marker_code;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a68a0u) << sh) + y0,
	                 ((uint32_t)HI(0x001a689eu) << sh) + x0,
	                 ((uint32_t)HI(0x001a6788u) << sh) + y0,
	                 ((uint32_t)HI(0x001a6786u) << sh) + x0,
	                 color);
#undef HI
	a = (int16_t)(g_menu_ring_cursor + g_simulation_tick_step);
	b = (int16_t)g_menu_ring_style;
	g_menu_ring_cursor = (uint16_t)a;
	if (a > b) {
		g_menu_ring_cursor = (uint16_t)(a - b);
		g_menu_ring_shown = (uint16_t)(g_menu_ring_shown - 1u);
		if (g_menu_ring_shown == 0u)
			reset_unit_counter();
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
	uint32_t rec, obj, cur, ah;
	int32_t id;

#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	(void)unused;
	if ((int16_t)(uint16_t)g_unit_count <= 0)
		return (uint8_t)cnt;
	o = 0;
	do {
		if ((int32_t)o != 0xff) {
			rec = g_world_grid_base + (uint32_t)((int32_t)o * 0xca);
			if (EF_U8(rec + 0x20u) == 1u) {
				for (j = 0; j < 6; j++) {
					rec = g_world_grid_base + (uint32_t)((int32_t)o * 0xca);
					id = HI(rec + 0x4eu + (uint32_t)((int32_t)j * 2));
					obj = lookup_filtered_indexed_object(id);
					cur = g_current_scene_node;
					if (obj == 0u)
						continue;
					if ((int32_t)abs_cf94a(EF_U32(obj) - p1) > 0x80000)
						continue;
					if ((int32_t)abs_cf94a(EF_U32(obj + 8u) - p3) > 0x80000)
						continue;
					ah = EF_U8(obj + 0x24u);
					if (ah & 4u)
						continue;
					if (ah & 8u)
						continue;
					if (obj == cur)
						continue;
					if ((uint16_t)g_tactical_full_picture != 0u && EF_U8(0x001a364au) != 0u &&
					    (uint16_t)o == g_runtime_input_word_b)
						continue;
					if (segment_hits_object_d0470(HI(obj + 0x1eu) , (int32_t)EF_U32(obj) >> 8,
					                   (int32_t)EF_U32(obj + 4u) >> 8,
					                   (int32_t)EF_U32(obj + 8u) >> 8) == 0u)
						continue;
					cnt++;
					if (cur != 0u)
						g_packet_2b_word = EF_U16(cur + 0x16u);
					rec = g_world_grid_base + (uint32_t)((int32_t)o * 0xca);
					hit_unit_with_round_8e940((int16_t)HI(rec + 0x4eu + (uint32_t)((int32_t)j * 2)),
					                          p0, (int32_t)p1, (int32_t)p2, (int32_t)p3);
					if (!(EF_U8(obj + 0x24u) & 4u))
						continue;
					if (cur == 0u)
						continue;
					if (cur != lookup_filtered_indexed_object(HI(cur + 0x14u)))
						continue;
					if ((uint16_t)g_watched_unit != EF_U16(cur + 0x16u))
						continue;
					if (g_world_grid_marker >= 8u)
						continue;
					if ((uint16_t)g_world_grid_marker == EF_U16(obj + 0x18u))
						continue;
					if (HI(obj + 0x16u) == 0xff)
						continue;
					if (g_kots_lock != 1u) {
						uint32_t b = g_world_grid_base + (uint32_t)(HI(obj + 0x26u) * 0xca);
						uint32_t d = g_world_grid_base + (uint32_t)(HI(cur + 0x26u) * 0xca);
						if (EF_U16(b + 0x15u) == EF_U16(d + 0x15u))
							continue;
					}
					EF_U16(0x001a6388u + (uint32_t)g_world_grid_marker * 2u) =
						(uint16_t)(EF_U16(0x001a6388u + (uint32_t)g_world_grid_marker * 2u) + 1u);
				}
			}
		}
		o++;
	} while (o < (int16_t)(uint16_t)g_unit_count);
#undef HI
	return (uint8_t)cnt;
}

/* Original 0xd7f0c (604 bytes): copy the clip rectangle words at 0x15baee..
 * to 0x15bb02.., run 0xd8170 on it and, when the clipped extent is positive,
 * build the one or two follow-up clip records at 0x15bb16/0x15bb2a. */
void build_clip_records_d7f0c(void)
{
	int32_t a, b;
#define W(a) EF_U16(a)
#define S16W(a) ((int32_t)(int16_t)EF_U16(a))
	W(0x0015bb02u) = W(0x0015baeeu);
	W(0x0015bb06u) = W(0x0015bafeu);
	W(0x0015bb08u) = W(0x0015bb00u);
	W(0x0015bb0au) = W(0x0015bafau);
	W(0x0015bb0cu) = W(0x0015bafcu);
	W(0x0015bb0eu) = W(0x0015baf6u);
	W(0x0015bb10u) = W(0x0015baf8u);
	W(0x0015bb12u) = W(0x0015baf2u);
	W(0x0015bb14u) = W(0x0015baf4u);
	render_terrain_quad(0x0015bb02u);
	a = S16W(0x0015bb08u);
	b = S16W(0x0015bb0cu);
	if (!(a > b))
		a = b;
	if ((int16_t)a <= 0)
		return;
	if (g_horizon_project_corners == 0x00d8528u) {
		W(0x0015bb18u) = 4u;
		W(0x0015bb16u) = W(0x0015bb02u);
		W(0x0015bb1au) = W(0x0015bb0au);
		W(0x0015bb1cu) = W(0x0015bb0cu);
		W(0x0015bb1eu) = W(0x0015bb06u);
		W(0x0015bb20u) = W(0x0015bb08u);
		a = S16W(0x0015bb1eu);
		b = (int32_t)g_view_clip_right;
		if (a < b)
			a = b;
		W(0x0015bb22u) = (uint16_t)a;
		a = S16W(0x0015bb20u);
		b = (int32_t)g_view_clip_top;
		if (a > b)
			a = b;
		W(0x0015bb24u) = (uint16_t)a;
		a = S16W(0x0015bb1au);
		b = (int32_t)g_view_clip_right;
		if (a < b)
			a = b;
		W(0x0015bb26u) = (uint16_t)a;
		a = S16W(0x0015bb1cu);
		b = (int32_t)g_view_clip_bottom;
		if (a > b)
			a = b;
		W(0x0015bb28u) = (uint16_t)a;
		render_terrain_quad(0x0015bb16u);
		return;
	}
	W(0x0015bb16u) = W(0x0015bb02u);
	W(0x0015bb1au) = W(0x0015bb0au);
	W(0x0015bb1cu) = W(0x0015bb0cu);
	W(0x0015bb1eu) = W(0x0015bb06u);
	W(0x0015bb18u) = 4u;
	W(0x0015bb20u) = W(0x0015bb08u);
	if (S16W(0x0015bb1eu) > 0)
		a = 0;
	else
		a = S16W(0x0015bb1eu);
	W(0x0015bb22u) = (uint16_t)a;
	a = S16W(0x0015bb20u);
	b = (int32_t)g_view_clip_bottom;
	if (a > b)
		a = b;
	W(0x0015bb24u) = (uint16_t)a;
	a = S16W(0x0015bb1au);
	b = (int32_t)g_view_clip_left;
	if (a > b)
		a = b;
	W(0x0015bb26u) = (uint16_t)a;
	a = S16W(0x0015bb1cu);
	b = (int32_t)g_view_clip_top;
	if (a > b)
		a = b;
	W(0x0015bb28u) = (uint16_t)a;
	if ((int16_t)W(0x0015bb1cu) > 0) {
		W(0x0015bb2au) = W(0x0015bdc4u);
		W(0x0015bb18u) = 5u;
		W(0x0015bb2cu) = W(0x0015bdc8u);
	}
	render_terrain_quad(0x0015bb16u);
#undef W
#undef S16W
}

#define HI(a) (((int32_t)EF_U32(a)) >> 16)

/* 0x5c518: tactical label/marker for the selected or tracked object. */
void draw_tactical_marker_5c518(void)
{
	uint8_t L[0x18];
	uint32_t lp = (uint32_t)(uintptr_t)L;
	ef_addr32 obj = 0;
	uint8_t mode;
	int32_t cl, k, t;
#define LS(o) (*(int16_t *)(L + (o)))
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	guest_fn_ce328_w(HI(0x001a6cf0u), HI(0x001a6cf6u), HI(0x001a6ceeu), HI(0x001a6cf4u));
	mode = g_cockpit_mode;
	if (mode < 3u)
		return;
	if (mode == 4u) {
		int32_t r = guest_fn_86f7c_b(1, lp + 0xcu, 4);
		LS(0x14) = (int16_t)r;
		if ((int16_t)r < 0)
			return;
		draw_cursor_ticks_5c9d4(lp + 0xcu, (uint32_t)(int32_t)(int16_t)r);
		return;
	}
	if (mode != 3u)
		return;
	if ((int32_t)EF_U32(0x00197220u) > 0x2800)
		return;
	if ((int16_t)EF_U16(0x001a823eu) < 0)
		return;
	obj = lookup_filtered_indexed_object(HI(0x001a823cu));
	if (obj == 0)
		return;
	compute_unit_distance_39cb4(lp + 0xcu, lp + 0x14u);
	if ((uint8_t)draw_trail_5c8e0(lp + 0xcu) == 0)
		return;
	draw_percent_ring_39a0c(lp + 0xcu, LS(0x14));
	if (guest_fn_5ca88_ret_x(obj, lp + 0x10u) == 0)
		return;
	draw_object_marker_5d520(LS(0x10), LS(0x12), obj);
	if (EF_U32(obj + 0x1cu) != 0)
		guest_fn_5dbc8_x(LS(0x10), LS(0x12));
	guest_fn_a4342_va(lp, 0x00185facu, EF_U32(0x001971b0u));
	{
		int32_t half = ((int16_t)guest_fn_48da0(lp)) >> 1;
		uint32_t shl;
		cl = g_tactical_display_mode & 31;
		shl = ((uint32_t)g_tactical_cross_radius + 2u) << cl;
		t = (int16_t)(shl + (uint32_t)(int32_t)LS(0x12));
		guest_fn_48bb0(g_tactical_marker_code, (uint32_t)((1 - cl) & 0xff),
		               (int16_t)((int32_t)LS(0x10) - half), t, lp);
	}
	if (g_linked_session != 0 && (EF_U8(obj + 0x26u) & 0x40u) != 0) {
		int32_t X = LS(0x10), Y = LS(0x12);
		uint32_t color = g_tactical_marker_code;
		cl = g_tactical_display_mode & 31;
		k = 0xa << cl;
		guest_fn_c8ccc_x((uint32_t)(Y + k), (uint32_t)(X + k), (uint32_t)(Y - k),
		                 (uint32_t)(X - k), color);
		color = g_tactical_marker_code;
		cl = g_tactical_display_mode & 31;
		k = 0xa << cl;
		guest_fn_c8ccc_x((uint32_t)(Y + k), (uint32_t)(X - k), (uint32_t)(Y - k),
		                 (uint32_t)(X + k), color);
	}
	if (LS(0x14) >= 0x64)
		return;
	{
		int32_t d = (int32_t)LS(0xc) - (int32_t)LS(0x10);
		if (d < 0)
			d = -d;
		if ((d >> (g_tactical_display_mode & 31)) >= 5)
			return;
		d = (int32_t)LS(0xe) - (int32_t)LS(0x12);
		if (d < 0)
			d = -d;
		if ((d >> (g_tactical_display_mode & 31)) >= 5)
			return;
	}
	{
		ef_addr32 rec = g_world_grid_base + (uint32_t)(((int32_t)EF_U32(obj + 0x26u)) >> 16) * 0xcau;
		if (g_info_target_id == EF_U16(rec + 0x15u))
			return;
		if (EF_U8(0x001a6d1du) == 0)
			return;
		update_trigger_hold_17754();
	}
#undef LS
}

/* 0x5df08: tactical range-bar for the tracked object (weapon range indicator). */
void draw_range_marker_5df08(void)
{
	uint32_t row = (uint32_t)g_tactical_layout_index * 15u;
	int32_t cl = g_tactical_display_mode & 31;
	int32_t A, B, di, esi, edi, c, P4, Lc, L8, den, q, num, e;
	ef_addr32 obj;
	int32_t sel, slot;
	A = (int16_t)((((int32_t)HI(0x00128172u + row) << cl) / 3) + HI(0x001a6cf8u));
	B = (int16_t)((((int32_t)HI(0x00128174u + row) << cl) / 3) + HI(0x001a6cf8u));
	di = ((((int32_t)HI(0x0012816eu + row)) / 2 - 10) << cl) + HI(0x001a6cfau);
	obj = lookup_filtered_indexed_object(HI(0x001f71c8u));
	if (obj == 0)
		return;
	sel = ((int32_t)EF_U32(obj + 0x1d4u)) >> 24;
	if (sel == 0x14)
		return;
	EF_U8(0x001a6d20u) = 0;
	slot = ((int32_t)EF_U32(obj + 0x198u + (uint32_t)(sel * 3))) >> 24;
	L8 = (int32_t)EF_U32(0x0012bca3u + (uint32_t)(slot * 145));
	P4 = (int32_t)(uint32_t)g_weapon_reach;
	Lc = (int32_t)EF_U32(0x00197240u);
	if (g_tactical_selected_object == 0)
		return;
	guest_fn_ce328_w((int16_t)di - 8, (int16_t)di + 8, A, B);
	if (L8 - Lc <= 0)
		return;
	EF_U32(0x001a6cc4u) = EF_U32(0x00197220u);
	obj = lookup_filtered_indexed_object(HI(0x001a823cu));
	if (obj != 0) {
		ef_addr32 rec = g_world_grid_base + (uint32_t)(((int32_t)EF_U32(obj + 0x26u)) >> 16) * 0xcau;
		if (g_info_target_id != EF_U16(rec + 0x15u) && Lc > (int32_t)EF_U32(0x001a6cc4u))
			EF_U8(0x001a6d20u) = 1;
	}
	esi = (int16_t)di;
	c = g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)B, (uint32_t)esi, (uint32_t)A, (uint32_t)esi, (uint32_t)c);
	c = g_tactical_marker_code;
	cl = g_tactical_display_mode & 31;
	e = 2 << cl;
	guest_fn_c8ccc_x((uint32_t)A, (uint32_t)(esi - e), (uint32_t)A, (uint32_t)esi, (uint32_t)c);
	c = g_tactical_marker_code;
	edi = B;
	num = (B - A);
	den = L8 - Lc;
	q = (num * P4) / den;
	cl = g_tactical_display_mode & 31;
	e = 2 << cl;
	guest_fn_c8ccc_x((uint32_t)(edi - q), (uint32_t)(esi - e), (uint32_t)(edi - q),
	                 (uint32_t)esi, (uint32_t)c);
	c = g_tactical_marker_code;
	cl = g_tactical_display_mode & 31;
	e = 2 << cl;
	guest_fn_c8ccc_x((uint32_t)edi, (uint32_t)(esi + e), (uint32_t)edi, (uint32_t)esi, (uint32_t)c);
	q = (num * (int32_t)EF_U32(0x001a6cc4u)) / den;
	edi -= q;
	if ((int16_t)edi < (int16_t)A)
		return;
	if ((int16_t)edi > (int16_t)B)
		return;
	c = g_tactical_marker_code;
	cl = g_tactical_display_mode & 31;
	edi = (int16_t)edi;
	e = 3 << cl;
	guest_fn_c8ccc_x((uint32_t)(edi + e), (uint32_t)(esi - e), (uint32_t)edi, (uint32_t)esi, (uint32_t)c);
	c = g_tactical_marker_code;
	cl = g_tactical_display_mode & 31;
	e = 3 << cl;
	guest_fn_c8ccc_x((uint32_t)(edi - e), (uint32_t)(esi - e), (uint32_t)edi, (uint32_t)esi, (uint32_t)c);
}

/* 0x5d1c4: tactical labels (letters) for tracked contacts plus the selected one. */
void draw_contact_labels_5d1c4(void)
{
	uint8_t L[0x24];
	uint32_t lp = (uint32_t)(uintptr_t)L;
	int16_t i;
	int16_t n;
	ef_addr32 obj;
#define LS(o) (*(int16_t *)(L + (o)))
	*(uint16_t *)(L + 0x18) = EF_U16(0x00058cb0u);
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	guest_fn_ce328_w(HI(0x001a6cf0u), HI(0x001a6cf6u), HI(0x001a6ceeu), HI(0x001a6cf4u));
	n = (int16_t)EF_U16(0x001a81d6u);
	if (n != 0) {
		for (i = 0; i < n;) {
			ef_addr32 ent = 0x001a7c00u + (uint32_t)((int32_t)i << 3);
			if (EF_U8(ent) == 1u) {
				obj = lookup_filtered_indexed_object(HI(ent));
				if (obj != 0 && guest_fn_5ca88_ret_x(obj, lp) != 0) {
					int32_t x, y, ex, half, ys, sh;
					int16_t xs;
					x = LS(0);
					y = LS(2);
					LS(0x14) = (int16_t)x;
					draw_dashed_tactical_marker_5d87c((int16_t)x, (int16_t)y, obj);
					ex = (int16_t)(((uint32_t)g_tactical_cross_radius + 2u) << (g_tactical_display_mode & 31));
					*(int32_t *)(L + 4) = x;
					draw_heading_marker_5de14((uint32_t)x, (uint32_t)y, (uint32_t)ex, obj);
					if (EF_U32(obj + 0x1cu) != 0)
						guest_fn_5dbc8_x(x, y);
					if (obj == g_tactical_cursor_lock && g_tactical_panel_mode == 1u)
						guest_fn_5d48c_w(x, y);
					L[0x18] = (uint8_t)((uint8_t)i + 0x41u);
					half = ((int16_t)guest_fn_48da0(lp + 0x18u)) >> 1;
					xs = (int16_t)(x - half);
					LS(0x14) = xs;
					sh = g_tactical_display_mode & 31;
					ys = (int16_t)y - ((g_tactical_display_mode != 0 ? 9 : 7) +
					                   (((int32_t)HI(0x001a6ce0u)) << sh));
					guest_fn_48bb0(g_tactical_marker_code, (uint32_t)((1 - sh) & 0xff),
					               xs, (int16_t)ys, lp + 0x18u);
				}
			}
			i = (int16_t)(i + 1);
			n = (int16_t)EF_U16(0x001a81d6u);
			if (!(i < n))
				break;
		}
	}
	if (HI(0x001a8236u) == -1)
		return;
	obj = lookup_filtered_indexed_object(HI(0x001a8236u));
	if (obj == 0)
		return;
	if (guest_fn_5ca88_ret_x(obj, lp) == 0)
		return;
	{
		int32_t x = LS(0), y = LS(2);
		draw_object_marker_5d520(x, y, obj);
		draw_heading_marker_5de14((uint32_t)x, (uint32_t)y,
		               (uint32_t)(int16_t)(((uint32_t)g_tactical_cross_radius + 2u) << (g_tactical_display_mode & 31)),
		               obj);
		if (EF_U32(obj + 0x1cu) != 0)
			guest_fn_5dbc8_x(x, y);
		if (active_unit_record_contains(HI(0x001a8236u)) == 0)
			return;
		if (obj != g_tactical_cursor_lock)
			return;
		if (g_tactical_panel_mode != 1u)
			return;
		guest_fn_5d48c_w(x, y);
	}
#undef LS
}

/* 0x6bee8: update the player's target/lock slot (+0x146) and copy the target's state. */
void update_player_target_6bee8(void)
{
	ef_addr32 P = g_current_object;
	ef_addr32 obj;
	uint32_t v;
	uint32_t si = 0;
#define RECB(o) (g_world_grid_base + (uint32_t)(((int32_t)EF_U32((o) + 0x26u)) >> 16) * 0xcau)
	if (EF_U8(P + 0x16cu) == 1u) {
		uint32_t cx = EF_U16(RECB(P) + 0x50u);
		if ((int32_t)cx != HI(0x001f71c6u))
			EF_U16(P + 0x146u) = (uint16_t)cx;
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
			uint32_t pr = EF_U8(RECB(P) + 0x15u);
			uint32_t orr = EF_U8(RECB(obj) + 0x15u);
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
#undef RECB
}

/* 0x73964: unit `a` is spotted by unit `b`; update the contact record or start the radio call. */
void report_contact_73964(int16_t a, int16_t b)
{
	ef_addr32 obj, q;
	uint16_t cx = (uint16_t)a;
	int32_t di = (int16_t)b;
#define RECB(o) (g_world_grid_base + (uint32_t)(((int32_t)EF_U32((o) + 0x26u)) >> 16) * 0xcau)
	obj = lookup_filtered_indexed_object((int16_t)a);
	if (obj == 0)
		return;
	q = lookup_scene_node((int16_t)b);
	if (q == 0)
		return;
	if (cx == (uint16_t)g_watched_unit) {
		uint32_t k = EF_U8(q + 0x3au);
		ef_addr32 rec;
		uint32_t t;
		add_to_rwr_65030(2u, di, EF_U8(0x00123810u + k * 164u) == 0 ? 3u : 4u);
		rec = RECB(obj);
		t = EF_U8(rec + 0x1bu);
		if (t == 0xbu) {
			uint16_t dx = EF_U16(rec + 0x50u);
			if (dx == cx) {
				EF_U16(rec + 0xb9u) = EF_U16(q + 0x38u);
				EF_U8(RECB(obj) + 0xbbu) = 1u;
				return;
			}
			dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, (int16_t)dx, 0x30u, (uint32_t)di, 0u, 0u);
			return;
		} else {
			int32_t u = (int16_t)find_linked_unit_2bb64(((int32_t)EF_U32(obj + 0x26u)) >> 16);
			int16_t si;
			int32_t d, r;
			if (u == 0xff)
				return;
			si = (int16_t)EF_U16(g_world_grid_base + (uint32_t)u * 0xcau + 0x50u);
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
			ef_addr32 rec = RECB(obj);
			if (EF_U8(rec + 0x1bu) == 0xbu) {
				uint16_t dx = EF_U16(rec + 0x50u);
				if (dx != cx) {
					dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, (int16_t)dx, 0x30u, (uint32_t)di, 0u, 0u);
					return;
				}
				if (EF_U8(rec + 0x1au) == 6u) {
					int32_t e = ((int32_t)EF_U32(rec + 0xb7u)) >> 16;
					if (e != 0xff && EF_U8(rec + 0xbbu) == 1u)
						return;
				}
				EF_U16(RECB(obj) + 0xb9u) = EF_U16(q + 0x38u);
				EF_U8(RECB(obj) + 0xbbu) = 1u;
				set_grid_link_state((int16_t)(((int32_t)EF_U32(obj + 0x26u)) >> 16), 6);
				return;
			}
		}
		{
			int32_t idx = ((int32_t)EF_U32(obj + 0x26u)) >> 16;
			int32_t u;
			int16_t bx;
			int32_t d, r;
			if (EF_U8(g_world_grid_base + (uint32_t)idx * 0xcau + 0x1bu) == 0xbu)
				return;
			u = (int16_t)find_linked_unit_2bb64(idx);
			if (u == 0xff)
				return;
			bx = (int16_t)EF_U16(g_world_grid_base + (uint32_t)u * 0xcau + 0x50u);
			d = 10000 / (int32_t)g_simulation_tick_step;
			r = (int32_t)(uint16_t)half_word_9c960() % (d + 1);
			if (r != 0) {
				if ((uint8_t)object_uses_secondary_grid(bx) != 0)
					return;
			}
			dispatch_unit_event_46254((uint32_t)(int32_t)(int16_t)cx, bx, 0x30u, (uint32_t)di, 0u, 0u);
		}
	}
#undef RECB
}
#undef HI

/* 0x75f00, 1065 bytes. Project the player position into the 8-bit plane,
 * probe the plane around it, fill the 17x17 row scratch table from the
 * footprint record at 0x425b20, walk the record list scaling its points into
 * a local table and hand it to the texture stream when in range, then set the
 * proximity marker bytes at 0x1f88fa/0x1f88ec. */
void compute_view_marker_75f00(void)
{
	uint8_t Lb[0x440];
	uint32_t L = (uint32_t)(uintptr_t)Lb;
	uint32_t s, rec, p;
	int32_t a, b, e, d;
	int32_t w74, w6c, w70, w64;
	int32_t n1, n2;
	int32_t di;
#define A16() ((int32_t)(int16_t)EF_U16(L + 0x54u))
#define B16() ((int32_t)(int16_t)EF_U16(L + 0x56u))
	guest_fn_ce328_w(0, (int32_t)g_video_width - 1, 0, (int32_t)g_video_height - 1);
	if (EF_U8(0x0012524cu) != 0u) {
		g_palette_flash_level = 0x28u;
		EF_U8(0x0012524cu) = 0u;
		return;
	}
	g_palette_flash_level = 0u;
	if (g_scene_gate_enabled != 0u) {
		if (((int32_t)g_scene_gate_target_packed >> 16) <= (int32_t)g_scene_gate_limit)
			return;
	}
	if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(uint16_t)(EF_U16(0x00214450u) - (uint16_t)g_heavenly_value3),
			      (uint32_t)(int32_t)(int16_t)(uint16_t)(EF_U16(0x00214448u) - (uint16_t)g_heavenly_value2),
			      (uint32_t)(((int32_t)EF_U32(0x0021444au)) >> 16), L + 0x54u) == 0u)
		return;
	if (g_scene_control_code == 0x2du)
		return;
	a = A16();
	b = B16();
	read_plane_pixel_dec4c(a, b);
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16() - (3 << s), B16());
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16() + (3 << s), B16());
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16(), B16() - (3 << s));
	s = g_tactical_display_mode & 31u;
	read_plane_pixel_dec4c(A16(), B16() + (3 << s));
	if (g_sun_flares != 0u && g_mission_difficulty > 1u && EF_U8(0x0021454au) != 0u) {
		w74 = (int32_t)EF_U32(L + 0x54u);
		w6c = (int32_t)EF_U32(L + 0x56u);
		d = ((int32_t)g_video_width >> 1) - A16();
		EF_U16(L + 0x60u) = (uint16_t)(d * 2);
		d = ((int32_t)g_video_height >> 1) - B16();
		rec = g_sun_flares;
		g_renderer_texture_source = 0x001f77e0u;
		EF_U16(L + 0x68u) = (uint16_t)(d * 2);
		{
			uint32_t dst = 0x001f77e0u;
			int32_t cnt = 0x11;
			do {
				guest_fn_b3fb0(dst, (uint32_t)(int32_t)(int8_t)EF_U8(rec), 0x11u);
				cnt--;
				dst += 0x100u;
			} while ((int16_t)cnt > 0);
		}
		while (rec != 0u) {
			int32_t sc = (int32_t)EF_U8(rec + 2u);
			int32_t n8;
			p = rec + 0x10u;
			w70 = ((int32_t)(int16_t)EF_U16(L + 0x60u) * sc) / 100;
			w64 = ((int32_t)(int16_t)EF_U16(L + 0x68u) * sc) / 100;
			n8 = (int32_t)(int8_t)EF_U8(rec + 1u);
			EF_U16(L) = (uint16_t)n8;
			for (di = 0; (int16_t)di < (int16_t)n8; di++) {
				int32_t i = (int16_t)di;
				int32_t o = i * 2;
				uint32_t sh = g_tactical_display_mode & 31u;
				int32_t q;
				q = (((int32_t)(int8_t)EF_U8(p + (uint32_t)o)) << 3) / (int32_t)EF_U8(rec + 3u);
				EF_U16(L + 2u + (uint32_t)i * 4u) = (uint16_t)(q + 8);
				q = (((int32_t)(int8_t)EF_U8(p + (uint32_t)o + 1u)) << 3) / (int32_t)EF_U8(rec + 3u);
				EF_U16(L + 4u + (uint32_t)i * 4u) = (uint16_t)(q + 8);
				e = (int32_t)(int8_t)EF_U8(p + (uint32_t)o);
				EF_U16(L + 2u + ((uint32_t)(n8 + i)) * 4u) =
					(uint16_t)(w70 + w74 + (e << sh));
				e = (int32_t)(int8_t)EF_U8(p + (uint32_t)o + 1u);
				EF_U16(L + 4u + ((uint32_t)(n8 + i)) * 4u) =
					(uint16_t)(w64 + w6c + (e << sh));
			}
			{
				int32_t x60 = (int32_t)(int16_t)EF_U16(L + 0x60u);
				int32_t v;
				s = g_tactical_display_mode & 31u;
				v = x60 >> s;
				if (v < 0) v = -v;
				if (v > (int32_t)(int16_t)EF_U16(rec + 4u)) {
					s = g_tactical_display_mode & 31u;
					v = x60 >> s;
					if (v < 0) v = -v;
					if (v < (int32_t)(int16_t)EF_U16(rec + 6u))
						guest_fn_c4b95_x(L);
				}
			}
			rec = EF_U32(rec + 0xcu);
		}
	}
	a = A16();
	if (a < (int32_t)g_view_clip_left || a > (int32_t)g_view_clip_right)
		return;
	b = B16();
	if (b < (int32_t)g_view_clip_top || b > (int32_t)g_view_clip_bottom)
		return;
	d = (int32_t)g_view_origin_x - a;
	if (d < 0) d = -d;
	EF_U16(L + 0x54u) = (uint16_t)(d >> (g_tactical_display_mode & 31u));
	d = (int32_t)g_view_origin_y - b;
	if (d < 0) d = -d;
	EF_U16(L + 0x56u) = (uint16_t)(d >> (g_tactical_display_mode & 31u));
	n2 = B16();
	n2 *= n2;
	n1 = A16();
	n1 *= n1;
	e = (int32_t)EF_U32(0x00425ba0u) >> 16;
	n1 += n2;
	if (n1 > e)
		return;
	d = (n1 * 5) * 8;
	d = d / e;
	g_cloud_marker_ticks = 2u;
	if (d == 0)
		d = 1;
	if (d > 0x28)
		d = 0x28;
	g_palette_flash_level = (uint8_t)(d + 0xa);
#undef A16
#undef B16
}

/* 0x5d520, 859 bytes. Draw the target box (and the diagonals when the
 * contact is the tracked one) around (a, b) with half-size from 0x1a6ce2,
 * then print the contact's name/label below it with a shadow. */
void draw_object_marker_5d520(int32_t a0, int32_t b0, ef_addr32 obj)
{
	int32_t a = (int16_t)a0, b = (int16_t)b0, S;
	int32_t xl, xr, yt, yb;
	uint32_t edi = 0u, esi = obj;
	S = (int16_t)(uint16_t)((uint32_t)g_tactical_cross_radius << (g_tactical_display_mode & 31u));
	xl = a - S;
	xr = a + S;
	yt = b - S;
	yb = b + S;
	guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xr, (uint32_t)yt, (uint32_t)xl, g_tactical_marker_code);
	guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xr, (uint32_t)yt, (uint32_t)xr, g_tactical_marker_code);
	guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xl, (uint32_t)yb, (uint32_t)xr, g_tactical_marker_code);
	guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xl, (uint32_t)yb, (uint32_t)xl, g_tactical_marker_code);
	if (esi != 0u) {
		if (EF_U16(esi + 0x1au) == 1u) {
			uint32_t t = EF_U32(esi + 0x34u);
			if (g_info_target_id == EF_U16(t + 0x1du)) {
				guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xr, (uint32_t)yt, (uint32_t)xl, g_tactical_marker_code);
				guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xr, (uint32_t)yb, (uint32_t)xl, g_tactical_marker_code);
			}
		} else {
			uint32_t r;
			draw_tactical_bearing_5dc20((int16_t)a, (int16_t)b, (int16_t)S, esi);
			r = g_world_grid_base + (uint32_t)(((int32_t)EF_U32(esi + 0x26u)) >> 16) * 0xcau;
			if (g_info_target_id == EF_U16(r + 0x15u)) {
				guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xr, (uint32_t)yt, (uint32_t)xl, g_tactical_marker_code);
				guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xr, (uint32_t)yb, (uint32_t)xl, g_tactical_marker_code);
			}
		}
	}
	if (EF_U16(0x001a6636u) == 0u || esi == 0u)
		return;
	{
		int32_t ix = (int32_t)(int16_t)EF_U16(esi + 0x18u);
		int32_t y1 = (int16_t)(2 * S + b + 1);
		int32_t y2 = (int16_t)(2 * S + b);
		int32_t w;
		if (ix < 8 && EF_U16(esi + 0x16u) == EF_U16(0x001a63b0u + (uint32_t)(ix * 2)))
			edi = (uint32_t)(ix * 17) + 0x001a62f0u;
		if (edi != 0u) {
			uint32_t rr;
			w = (int16_t)guest_fn_48da0(edi);
			guest_fn_48bb0(3u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
				       (int16_t)(a + 1 - (w >> 1)), y1, edi);
			rr = g_world_grid_base + (uint32_t)(((int32_t)EF_U32(esi + 0x26u)) >> 16) * 0xcau;
			if (g_kots_lock == 1u || EF_U16(rr + 0x15u) == 0u) {
				w = (int16_t)guest_fn_48da0(edi);
				guest_fn_48bb0(0xcu, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
					       (int16_t)(a - (w >> 1)), y2, edi);
			} else {
				w = (int16_t)guest_fn_48da0(edi);
				guest_fn_48bb0(2u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
					       (int16_t)(a - (w >> 1)), y2, edi);
			}
			return;
		}
		if ((uint16_t)g_watched_group != EF_U16(esi + 0x28u))
			return;
		if ((EF_U8(esi + 0x24u) & 4u) != 0u)
			return;
		esi += 0x2bu;
		if (esi == 0u)
			return;
		w = (int16_t)guest_fn_48da0(esi);
		guest_fn_48bb0(3u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
			       (int16_t)(a + 1 - (w >> 1)), y1, esi);
		w = (int16_t)guest_fn_48da0(esi);
		guest_fn_48bb0(2u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
			       (int16_t)(a - (w >> 1)), y2, esi);
	}
}

/* 0x7e2a8, 749 bytes. Refresh the flight-options screen: copy the option
 * byte groups, clamp the first value to the limit at 0x1357b0, format the five
 * slot labels, then show the widget for each selected option and open the
 * final page. */
void update_flight_options_widgets_7e2a8(void)
{
	char b1[16];
	char b2[0x74];
	uint32_t p1 = (uint32_t)(uintptr_t)b1, p2 = (uint32_t)(uintptr_t)b2;
	uint32_t esi, ecx = 0u, edx;
	int32_t i;
	uint32_t al, lim;
	esi = guest_fn_a46cc_x(0x00188034u);
	guest_fn_dc832_w(0x001f8fb4u, 0x001f8fbeu, 0xau);
	guest_fn_dc832_w(0x001f8ff4u, 0x001f8fe0u, 5u);
	guest_fn_dc832_w(0x001f8feau, 0x001f8fefu, 5u);
	guest_fn_dc832_w(0x001f8ff9u, 0x001f8fe5u, 5u);
	al = g_custom_slot_count[0];
	lim = (uint32_t)(int32_t)(int16_t)(uint16_t)g_dialog_active_index_count;
	if ((int32_t)al < (int32_t)lim)
		al = lim & 0xffu;
	g_custom_slot_count[0] = (uint8_t)al;
	for (i = 1; (int16_t)i <= 5; i++) {
		uint32_t sidx, pstr, label;
		int32_t ex;
		guest_fn_a4342_va(p1, 0x00188618u, (uint32_t)i);
		ecx = find_widget_checked_a78bc(esi, p1);
		if (ecx == 0u)
			continue;
		label = EF_U8(0x001f8fe9u + (uint32_t)i) != 0u ? 0x00188620u : 0x0018862cu;
		sidx = (uint32_t)(int32_t)(int16_t)EF_U16(0x001f8fb2u + (uint32_t)i * 2u);
		ex = (int32_t)(int16_t)EF_U16(0x0012afdcu + sidx * 2u);
		pstr = EF_U32(0x00132dd0u + (uint32_t)ex * 4u);
		guest_fn_a4342_va(p2, 0x0018860cu, (uint32_t)EF_U8(0x001f8ff3u + (uint32_t)i), pstr, label,
				  EF_U32(0x0012b028u + (uint32_t)EF_U8(0x001f8ff8u + (uint32_t)i) * 4u));
		show_widget_a7588(ecx, p2);
	}
	edx = 0u;
	al = g_sim_saved_terrain;
	if (al == 0u) edx = 0x00187f9cu;
	else if (al == 1u) edx = 0x001880c0u;
	else if (al == 2u) edx = 0x001880c8u;
	else if (al == 3u) edx = 0x001880d0u;
	else if (al == 4u) edx = 0x001880d8u;
	if (edx != 0u) ecx = find_widget_checked_a78bc(esi, edx);
	enable_widget_a72d8(ecx);
	edx = 0u;
	al = g_sim_saved_encounter;
	if (al == 0u) edx = 0x00187fb8u;
	else if (al == 1u) edx = 0x001880f4u;
	else if (al == 2u) edx = 0x00188100u;
	if (edx != 0u) ecx = find_widget_checked_a78bc(esi, edx);
	enable_widget_a72d8(ecx);
	edx = 0u;
	if (EF_U8(0x001f9000u) != 0u) edx = 0x00188048u;
	else if (EF_U8(0x001f9001u) != 0u) edx = 0x00187facu;
	else if (EF_U8(0x001f9002u) != 0u) edx = 0x00188054u;
	if (edx != 0u) ecx = find_widget_checked_a78bc(esi, edx);
	enable_widget_a72d8(ecx);
	edx = 0u;
	if (EF_U8(0x001f9003u) != 0u) edx = 0x00188064u;
	else if (EF_U8(0x001f9005u) != 0u) edx = 0x0018805cu;
	else if (EF_U8(0x001f8fffu) != 0u) edx = 0x00187fb0u;
	if (edx != 0u) ecx = find_widget_checked_a78bc(esi, edx);
	enable_widget_a72d8(ecx);
	edx = 0u;
	al = g_sim_saved_distance;
	if (al == 0x14u) edx = 0x001880e0u;
	else if (al == 0xau) edx = 0x001880e8u;
	else if (al == 4u) edx = 0x00187fa4u;
	else if (al == 2u) edx = 0x001880f0u;
	if (edx != 0u) ecx = find_widget_checked_a78bc(esi, edx);
	enable_widget_a72d8(ecx);
	edx = 0u;
	al = g_sim_saved_difficulty;
	if (al == 0u) edx = 0x00187ed0u;
	else if (al == 6u) edx = 0x0018863cu;
	else if (al == 9u) edx = 0x00187ed8u;
	if (edx != 0u) ecx = find_widget_checked_a78bc(esi, edx);
	enable_widget_a72d8(ecx);
	EF_U8(0x001f9004u) = 1u;
	ecx = find_widget_checked_a78bc(esi, 0x00187fc8u);
	enable_widget_a72d8(ecx);
	guest_fn_7e0a4(ecx);
}

/* 0xb97a4, 768 bytes. Build the per-slot records for a node found by
 * 0xb55f8: derive the slot size from two random picks into its tables, then
 * for each slot allocate its buffer, initialise the record and copy the
 * leading fields back out of the buffer. */
void build_slot_records_b97a4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg)
{
#define BASE() EF_U32(obj + 0x13u)
	uint32_t node, arr, pa, pb;
	int32_t ra, rb, r1, r2;
	uint16_t w20, j;
	node = guest_fn_b55f8(arg, edxin, ebxin, 0x49u);
	if (node == 0u)
		return;
	ra = (int16_t)guest_fn_b5580(node);
	rb = (int16_t)guest_fn_b5580(node);
	r1 = (int16_t)guest_fn_b55a4(EF_U32(node + 0x20u) + (uint32_t)(ra * 10));
	r2 = (int16_t)guest_fn_b55a4(EF_U32(node + 0x20u) + (uint32_t)(rb * 10));
	arr = EF_U32(node + 0x20u);
	pa = (uint32_t)(r1 * 6) + EF_U32(arr + (uint32_t)(ra * 10) + 6u);
	pb = (uint32_t)(r2 * 6) + EF_U32(arr + (uint32_t)(rb * 10) + 6u);
	w20 = (uint16_t)(EF_U16(pa) + EF_U16(pb) + 4u);
	for (j = 0; (int32_t)EF_U8(obj + 0x12u) > (int16_t)j; j++) {
		uint32_t rec = (uint32_t)((int32_t)(int16_t)j * 0x7c);
		int32_t w;
		uint32_t buf, e1, e2;
		EF_U16(BASE() + rec + 0x1cu) = w20;
		EF_U16(BASE() + rec + 0x1au) = 0u;
		EF_U16(BASE() + rec + 0x1eu) = 0u;
		w = (int16_t)w20;
		{
			uint32_t t = guest_fn_cc6c0_q((uint32_t)(w * 0x19), 0x0018eaecu, (uint32_t)(w * 0x19), (uint32_t)w);
			EF_U32(BASE() + rec + 0x20u) = t;
		}
		e1 = EF_U32(EF_U32(node + 0x20u) + (uint32_t)(rb * 10) + 6u) + (uint32_t)(r2 * 6);
		e2 = EF_U32(EF_U32(node + 0x20u) + (uint32_t)(ra * 10) + 6u) + (uint32_t)(r1 * 6);
		guest_fn_b8cf8_x(BASE() + rec, e2, e1, EF_U32(ebxin + 0x11u),
				 EF_U32(ebxin + 0x15u), (uint32_t)(((int32_t)EF_U32(ebxin + 0x1bu)) >> 16),
				 (uint32_t)(((int32_t)EF_U32(ebxin + 0x1du)) >> 16), 0u, EF_U8(obj + 9u), 0u);
		init_slot_record_b5640(BASE() + rec, edxin, (uint32_t)(int32_t)(int16_t)cxin, 0x10u, EF_U8(obj + 0x12u));
		guest_fn_b52bc_x(BASE() + rec, (uint32_t)(int32_t)(int16_t)(EF_U8(BASE() + rec + 2u) == 9u ? 0x19 : 0x23), 0u);
		guest_fn_b5800(BASE() + rec, edxin, EF_U8(obj + 0x12u));
		guest_fn_b570c(BASE() + rec, edxin, 2u);
		buf = EF_U32(BASE() + rec + 0x20u);
		guest_fn_b4e74((int16_t)EF_U16(buf + 0xeu), EF_U8(obj + 0xau), 0x10u, (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
		w = (int16_t)EF_U16(BASE() + rec + 0x1cu);
		buf = EF_U32(BASE() + rec + 0x20u);
		guest_fn_b4e74((int16_t)EF_U16(buf + (uint32_t)((w - 1) * 0x19) + 0xeu), EF_U8(obj + 0xau), 2u,
			       (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
		buf = EF_U32(BASE() + rec + 0x20u);
		EF_U32(BASE() + rec + 8u) = EF_U32(buf);
		buf = EF_U32(BASE() + rec + 0x20u);
		EF_U32(BASE() + rec + 0xcu) = EF_U32(buf + 4u);
		EF_U32(BASE() + rec + 0x10u) = 0u;
		buf = EF_U32(BASE() + rec + 0x20u);
		EF_U16(BASE() + rec + 0x14u) = EF_U16(buf + 8u);
		buf = EF_U32(BASE() + rec + 0x20u);
		EF_U16(BASE() + rec + 0x16u) = EF_U16(buf + 0xau);
		EF_U16(BASE() + rec + 0x18u) = 0u;
	}
#undef BASE
}

/* 0xb9aa4, 450 bytes. As 0xb97a4 for nodes with a single path table: the
 * slot size is twice the first path word plus three, the buffer is tagged
 * 0x18eb14, 0xb8cf8 gets the path for both ends and no source position, and
 * the leading fields are not copied back out of the buffer. */
void build_path_slot_records_b9aa4(uint32_t obj, uint32_t edxin, uint32_t ebxin, uint32_t cxin, uint32_t arg)
{
#define BASE() EF_U32(obj + 0x13u)
	uint32_t node;
	uint16_t size, j;
	node = guest_fn_b55f8(arg, edxin, ebxin, 0x49u);
	if (node == 0u)
		return;
	size = (uint16_t)(EF_U16(EF_U32(EF_U32(node + 0x20u) + 6u)) * 2u + 3u);
	for (j = 0; (int32_t)EF_U8(obj + 0x12u) > (int16_t)j; j++) {
		uint32_t rec = (uint32_t)((int32_t)(int16_t)j * 0x7c);
		uint32_t path, buf;
		int32_t w = (int16_t)size;
		EF_U16(BASE() + rec + 0x1cu) = size;
		EF_U16(BASE() + rec + 0x1au) = 0u;
		EF_U16(BASE() + rec + 0x1eu) = 0u;
		EF_U32(BASE() + rec + 0x20u) = guest_fn_cc6c0_q((uint32_t)(w * 0x19), 0x0018eb14u, (uint32_t)(w * 0x19), (uint32_t)w);
		path = EF_U32(EF_U32(node + 0x20u) + 6u);
		guest_fn_b8cf8_x(BASE() + rec, path, path, 0u, 0u, 0u, 0u, 0u, EF_U8(obj + 9u), 0u);
		init_slot_record_b5640(BASE() + rec, edxin, (uint32_t)(int32_t)(int16_t)cxin, 0x10u, EF_U8(obj + 0x12u));
		guest_fn_b52bc_x(BASE() + rec, (uint32_t)(int32_t)(int16_t)(EF_U8(BASE() + rec + 2u) == 9u ? 0x19 : 0x23), 0u);
		guest_fn_b5800(BASE() + rec, edxin, EF_U8(obj + 0x12u));
		guest_fn_b570c(BASE() + rec, edxin, 2u);
		buf = EF_U32(BASE() + rec + 0x20u);
		guest_fn_b4e74((int16_t)EF_U16(buf + 0xeu), EF_U8(obj + 0xau), 0x10u, (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
		w = (int16_t)EF_U16(BASE() + rec + 0x1cu);
		buf = EF_U32(BASE() + rec + 0x20u);
		guest_fn_b4e74((int16_t)EF_U16(buf + (uint32_t)((w - 1) * 0x19) + 0xeu), EF_U8(obj + 0xau), 2u,
			       (uint16_t)(int32_t)(int16_t)j,
			       (uint32_t)(((int32_t)EF_U32(obj + 0xeu)) >> 16), edxin);
	}
#undef BASE
}

/* 0x63d5c, 820 bytes. Render one entry of the 10-byte table at 0x127a98
 * (centre X/Y, half-extents Z/W, kind): clear the clip box, scan-convert
 * it with the saved camera (list head 0x20f15c or the defaults), then
 * restore the view; entries of kind 2 also call 0x5fc80. */
void render_table_entry_63d5c(uint32_t ax)
{
	int32_t idx = (int16_t)ax;
	uint32_t t = 0x00127a98u + (uint32_t)(idx * 10);
	int32_t x, y, hz, hw, loc0, loc4, loc8, head;
	int32_t zv = (int16_t)EF_U16(t + 4u);
	x = (int16_t)EF_U16(t);
	y = (int16_t)EF_U16(t + 2u);
	hz = zv >> 1;
	hw = ((int32_t)(int16_t)EF_U16(t + 6u)) >> 1;
	{
		uint32_t r = get_text_slot_cd7f0((int32_t)(int8_t)EF_U8(t + 8u));
		if (r == 0u)
			return;
		enter_scroll_mode_c39f0(r, 0x100u, 0xc0u);
	}
	fill_rect_ceccc(3u, (uint32_t)(x - hz), (uint32_t)(y - hw), (uint32_t)(x + hz), (uint32_t)(y + hw));
	guest_fn_ce328_w((uint32_t)(x - hz), (uint32_t)(x + hz), (uint32_t)(y - hw), (uint32_t)(y + hw));
	store_four_dwords_17cf9c((uint32_t)(x - hz), (uint32_t)(x + hz), (uint32_t)(y - hw), (uint32_t)(y + hw));
	fill_rect_ceccc(3u, (uint32_t)(x - hz), (uint32_t)(y - hw), (uint32_t)(x + hz), (uint32_t)(y + hw));
	if (EF_U8(t + 9u) != 0u) {
		head = (int32_t)EF_U32(0x0020f15cu);
		if (head != 0) {
			loc0 = (int32_t)EF_U32((uint32_t)head);
			loc4 = (int32_t)EF_U32((uint32_t)head + 4u);
			loc8 = (int32_t)EF_U32((uint32_t)head + 8u);
		} else {
			loc0 = (int32_t)(uint32_t)g_player_x;
			loc4 = (int32_t)(uint32_t)g_player_height;
			loc8 = (int32_t)(uint32_t)g_player_y;
		}
		reset_view_c4105();
		set_view_origin_dc21c((uint32_t)(y + hw), (uint32_t)(x + hz), (uint32_t)y, (uint32_t)x);
		guest_fn_dc71b_x((uint32_t)y, (uint32_t)(y + hw), (uint32_t)(y - hw), (uint32_t)(x + hz), (uint32_t)(x - hz));
		head = (int32_t)EF_U32(0x0020f15cu);
		if (head != 0) {
			uint32_t h = (uint32_t)head;
			g_scene_input_triplet.x = (uint32_t)loc0 << 8;
			g_scene_input_triplet.y = (uint32_t)loc4 << 8;
			g_scene_input_triplet.z = (uint32_t)loc8 << 8;
			g_scene_input_high.x = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.x) >> 16);
			g_horizon_height = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.y) >> 16);
			g_scene_input_high.z = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.z) >> 16);
			set_params_and_run_c4654((uint32_t)(-(int32_t)(int16_t)EF_U16(h + 0x10u)),
				       (uint32_t)(-(int32_t)(int16_t)EF_U16(h + 0xeu)),
				       (uint32_t)(-(int32_t)(int16_t)EF_U16(h + 0xcu)));
		} else {
			g_scene_input_triplet.x = (uint32_t)loc0 << 16;
			g_scene_input_triplet.y = (uint32_t)loc4 << 16;
			g_scene_input_triplet.z = (uint32_t)loc8 << 16;
			g_scene_input_high.x = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.x) >> 16);
			g_horizon_height = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.y) >> 16);
			g_scene_input_high.z = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.z) >> 16);
			set_params_and_run_c4654((uint32_t)(-(int32_t)(int16_t)(uint16_t)g_palette_index_y),
				       (uint32_t)(-(int32_t)(int16_t)(uint16_t)g_tactical_view_yaw),
				       (uint32_t)(-(int32_t)(int16_t)(uint16_t)g_palette_index_x));
		}
		guest_fn_dc334_s((uint32_t)-2, (uint32_t)-2);
		head = (int32_t)EF_U32(0x0020f15cu);
		if (head != 0) {
			uint32_t h = (uint32_t)head;
			guest_fn_d86e0_w((uint16_t)(-(int32_t)EF_U16(h + 0xcu)), (uint16_t)(-(int32_t)EF_U16(h + 0x10u)),
					 (uint32_t)loc4, (uint32_t)loc8);
			guest_fn_7ac74_w((uint32_t)(((int32_t)g_scene_metric_ref_packed) >> 16), (uint32_t)(loc0 >> 8),
					 (uint32_t)(loc4 >> 8), (uint32_t)(loc8 >> 8), 0u);
		} else {
			guest_fn_d86e0_w((uint16_t)(-(int32_t)(uint16_t)g_palette_index_x), (uint16_t)(-(int32_t)(uint16_t)g_palette_index_y),
					 (uint32_t)loc4, (uint32_t)loc8);
			guest_fn_7ac74_w((uint32_t)(((int32_t)g_scene_metric_ref_packed) >> 16), (uint32_t)loc0,
					 (uint32_t)loc4, (uint32_t)loc8, 0u);
		}
		draw_nearby_entries_87fe4();
		guest_fn_c4167_x();
		update_view_scale_dc314();
	}
	if (EF_U8(t + 9u) == 2u)
		label_box_5fc80((uint32_t)idx);
	leave_scroll_mode_c39ac();
}

/* 0x5f220, 871 bytes. Draw the interpolated corner boxes of the active
 * waypoint record when the camera is within ~6 units, then refresh the
 * tactical coordinate display. No arguments. */
void draw_waypoint_boxes_5f220(void)
{
	uint32_t k = g_tactical_layout_index;
	uint32_t e = 0x00128170u + k * 15u;
	int16_t w1c = (int16_t)EF_U16(e);
	int32_t m = (int16_t)EF_U16(e + 6u);
	int16_t w20 = (int16_t)((m * 3) / 6);
	int32_t s = (int16_t)EF_U16(0x001a6cceu);
	uint32_t p = g_route_roster + (uint32_t)(s * 34);
	uint32_t d1 = EF_U32(p + 8u) - (uint32_t)(((int32_t)(uint32_t)g_player_x) >> 11);
	uint32_t d2 = EF_U32(p + 0xcu) - (uint32_t)(((int32_t)(uint32_t)g_player_y) >> 11);
	int16_t i, j;
	if ((int32_t)(d1 * d1 + d2 * d2) > 0x24)
		return;
	guest_fn_ce328_w((uint32_t)(int32_t)(int16_t)g_tactical_min_x, (uint32_t)(int32_t)(int16_t)g_tactical_max_x,
			 (uint32_t)(int32_t)(int16_t)g_tactical_min_y, (uint32_t)(int32_t)(int16_t)g_tactical_max_y);
	store_four_dwords_17cf9c((uint32_t)(int32_t)(int16_t)g_tactical_min_x, (uint32_t)(int32_t)(int16_t)g_tactical_max_x,
		       (uint32_t)(int32_t)(int16_t)g_tactical_min_y, (uint32_t)(int32_t)(int16_t)g_tactical_max_y);
	if ((uint16_t)g_tactical_feature_count != 0u) {
		for (i = 0; (int32_t)i < 2 * (int32_t)(int16_t)(uint16_t)g_tactical_feature_count; i++) {
			for (j = 0; (int32_t)j < 6; j++) {
				uint32_t bp = 0x001a6b20u + (uint32_t)((int32_t)i * 42);
				int32_t jj = j;
				int32_t a, b, c;
				int16_t Lw[8];
				uint32_t lb = (uint32_t)(uintptr_t)Lw;
				int32_t t0 = (int32_t)EF_U32(bp + 0xcu);
				int32_t t1 = (int32_t)EF_U32(bp + 0x10u);
				int32_t t2 = (int32_t)EF_U32(bp + 0x14u);
				int32_t w18 = (int16_t)EF_U16(bp + 0x18u);
				int32_t w1a = (int16_t)EF_U16(bp + 0x1au);
				a = (int32_t)((uint32_t)(int32_t)(EF_U32(bp) - (uint32_t)t0) * (uint32_t)jj) / 5 + t0;
				b = (int32_t)((uint32_t)(int32_t)(EF_U32(bp + 4u) - (uint32_t)t1) * (uint32_t)jj) / 5 + t1;
				c = (int32_t)((uint32_t)(int32_t)(EF_U32(bp + 8u) - (uint32_t)t2) * (uint32_t)jj) / 5 + t2;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c - w1a), (uint32_t)(int32_t)(int16_t)(b - 10),
						      (uint32_t)(int32_t)(int16_t)(a - w18), lb + 12u) == 0u)
					continue;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c + w1a), (uint32_t)(int32_t)(int16_t)(b - 10),
						      (uint32_t)(int32_t)(int16_t)(a + w18), lb + 8u) == 0u)
					continue;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c - w1a), (uint32_t)(int32_t)(int16_t)(b + 10),
						      (uint32_t)(int32_t)(int16_t)(a - w18), lb + 4u) == 0u)
					continue;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c + w1a), (uint32_t)(int32_t)(int16_t)(b + 10),
						      (uint32_t)(int32_t)(int16_t)(a + w18), lb) == 0u)
					continue;
				if ((int8_t)(uint32_t)turn_direction_5f588(lb + 12u, lb + 8u, lb + 4u) != -1)
					continue;
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[5], (uint32_t)(int32_t)Lw[4], (uint32_t)(int32_t)Lw[7],
						 (uint32_t)(int32_t)Lw[6], g_tactical_marker_code);
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[1], (uint32_t)(int32_t)Lw[0], (uint32_t)(int32_t)Lw[3],
						 (uint32_t)(int32_t)Lw[2], g_tactical_marker_code);
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[3], (uint32_t)(int32_t)Lw[2], (uint32_t)(int32_t)Lw[7],
						 (uint32_t)(int32_t)Lw[6], g_tactical_marker_code);
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[1], (uint32_t)(int32_t)Lw[0], (uint32_t)(int32_t)Lw[5],
						 (uint32_t)(int32_t)Lw[4], g_tactical_marker_code);
			}
		}
	}
	guest_fn_59420_w((uint32_t)(int32_t)w1c, (uint32_t)(int32_t)w20, 0x00186014u);
	draw_tactical_gear_indicator_5c0cc();
}

/* 0x92290, 928 bytes. Choose the current view target (0x214454) -- the
 * indexed object's table entry, the entry matched through 0x1a6b2c, or the
 * result of select_target_object -- and when one exists turn its offset
 * from the camera position 0x214458 into the two inverted direction words
 * at 0x2143e4. EDX is the incoming word used when no indexed object is
 * found. */
#define SMUL(a, b) ((int32_t)((uint32_t)(int32_t)(a) * (uint32_t)(int32_t)(b)))
void select_view_target_92290(uint32_t edxin)
{
	uint16_t dx = (uint16_t)edxin;
	uint16_t di;
	uint32_t ecx, target = 0u;
	uint32_t mode;
	int go = 0;
	ecx = lookup_filtered_indexed_object((int32_t)(int16_t)(uint16_t)g_watched_unit);
	if (ecx != 0u) {
		int32_t b = (int8_t)EF_U8(ecx + 0x1d7u);
		if (b == 0x14)
			dx = 0u;
		else
			dx = (uint16_t)(int16_t)(int8_t)EF_U8(ecx + (uint32_t)(b * 3) + 0x19bu);
	}
	mode = g_cockpit_mode;
	di = EF_U16(0x001a6cfeu);
	if (mode != 2u) {
		uint32_t h = g_scene_control_code;
		if (h == 0x13u || h == 0x14u || h == 0x36u) {
			if (dx >= 6u && dx <= 8u) {
				target = g_tactical_selected_object;
			} else {
				EF_U16(0x001a6cfeu) = di;
				if (mode == 6u)
					target = g_tactical_selected_object;
				else
					target = select_target_object_92668();
			}
		} else {
			target = select_target_object_92668();
		}
		g_scene_target = target;
		if (target == 0u)
			goto done;
		go = 1;
	} else {
		int16_t k, best, cnt;
		uint32_t bs, p;
		if ((int16_t)di == -1) {
			g_scene_target = 0u;
			goto done;
		}
		if (ecx == 0u) {
			g_scene_target = 0u;
			return;
		}
		best = 0;
		for (k = 0;; k++) {
			p = g_route_roster + (uint32_t)((int32_t)(int16_t)di * 0x22);
			cnt = (int16_t)EF_U8(p + 0x13u);
			if (!(k < cnt))
				break;
			if (EF_U16(EF_U32(p + 0x16u) + (uint32_t)((int32_t)k * 0x38) + 0x20u) == EF_U16(ecx + 0x28u))
				best = k;
		}
		bs = (uint32_t)((int32_t)best * 0x2a);
		{
			int32_t e1 = (int16_t)(((int32_t)EF_U32(0x001a6b2cu + bs)) >> 11) - (((int32_t)EF_U32(ecx)) >> 19);
			int32_t e2 = (int16_t)(((int32_t)EF_U32(0x001a6b34u + bs)) >> 11) - (((int32_t)EF_U32(ecx + 8u)) >> 19);
			int32_t q1 = SMUL(e1, e1), q2 = SMUL(e2, e2);
			if ((int32_t)(int16_t)q1 + (int32_t)(int16_t)q2 > 4) {
				EF_U16(0x001a6cfeu) = di;
				g_scene_target = 0u;
				return;
			}
		}
		EF_U32(0x002140e8u) = EF_U32(0x001a6b2cu + bs) << 8;
		EF_U32(0x002140ecu) = 0u;
		EF_U16(0x001a6cfeu) = di;
		g_scene_target = 0x002140e8u;
		EF_U32(0x002140f0u) = EF_U32(0x001a6b34u + bs) << 8;
		go = 1;
	}
	if (go) {
		uint32_t q = g_scene_subject, r = g_scene_target;
		int32_t dxv = ((int32_t)(EF_U32(r) - EF_U32(q))) >> 8;
		int32_t dzv = ((int32_t)(EF_U32(r + 8u) - EF_U32(q + 8u))) >> 8;
		int32_t dyv = ((int32_t)(EF_U32(r + 4u) - EF_U32(q + 4u))) >> 8;
		uint32_t zero[3], v[3], out[1];
		int16_t w24, w26;
		zero[0] = zero[1] = zero[2] = 0u;
		out[0] = 0u;
		guest_fn_d0b68_q(0x002143c0u);
		update_scene_angle_first(0x002143c0u, EF_U16(q + 0xeu));
		guest_fn_d0dbc_q(0x002143c0u, EF_U16(q + 0xcu));
		guest_fn_d0fb8_q(0x002143c0u, EF_U16(q + 0x10u));
		v[0] = (uint32_t)((SMUL(dyv, (uint32_t)g_scene_subject_matrix[3]) >> 15) + (SMUL(dxv, (uint32_t)g_scene_subject_matrix[0]) >> 15)
				  + (SMUL(dzv, (uint32_t)g_scene_subject_matrix[6]) >> 15));
		v[1] = (uint32_t)((SMUL(dyv, (uint32_t)g_scene_subject_matrix[4]) >> 15) + (SMUL(dxv, (uint32_t)g_scene_subject_matrix[1]) >> 15)
				  + (SMUL(dzv, (uint32_t)g_scene_subject_matrix[7]) >> 15));
		v[2] = (uint32_t)((SMUL(dxv, (uint32_t)g_scene_subject_matrix[2]) >> 15) + (SMUL(dyv, (uint32_t)g_scene_subject_matrix[5]) >> 15)
				  + (SMUL(dzv, (uint32_t)g_scene_subject_matrix[8]) >> 15));
		direction_angles_dc91c((uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)v, (uint32_t)(uintptr_t)zero);
		w24 = (int16_t)(out[0] & 0xffffu);
		w26 = (int16_t)(out[0] >> 16);
		if (w24 > 0x1000)
			w24 = 0x1000;
		g_scene_direction_words[0] = (uint16_t)w24;
		g_scene_direction_words[1] = (uint16_t)w26;
		g_scene_direction_words[0] = (uint16_t)~w24;
		g_scene_direction_words[1] = (uint16_t)~w26;
	}
done:
	return;
}
#undef SMUL


/* Original 0x5a468: draw the target-designator marker (two rotated
 * triangles/boxes and an X) around the projected position of an object. */
#define LW(o) (*(int16_t *)(L + (o)))
#define LD(o) (*(uint32_t *)(L + (o)))
void draw_target_box_5a468(void)
{
	uint8_t L[0x28];
	uint32_t obj, idx, b, k, off, eax, ebx, ecx, esi, edx, edi, col;
	int32_t sh;

	obj = lookup_filtered_indexed_object((int32_t)g_grid_secondary_selector >> 16);
	if (obj == 0u)
		return;
	idx = (uint32_t)g_tactical_layout_index;
	b = (uint32_t)g_tactical_display_mode;
	sh = (int32_t)((1u - b) & 31u);
	ebx = (uint32_t)((EF_S32(0x001a6ceeu) >> 16) - ((EF_S32(0x00128172u + idx * 15u) >> 16) >> sh));
	guest_fn_ce328_w(EF_S32(0x001a6cf0u) >> 16, EF_S32(0x001a6cf6u) >> 16, (int32_t)ebx, EF_S32(0x001a6cf4u) >> 16);
	b = (uint32_t)g_tactical_display_mode;
	sh = (int32_t)((1u - b) & 31u);
	ebx = (uint32_t)((EF_S32(0x001a6ceeu) >> 16) - ((EF_S32(0x00128172u + idx * 15u) >> 16) >> sh));
	store_four_dwords_17cf9c((uint32_t)(EF_S32(0x001a6cf0u) >> 16), (uint32_t)(EF_S32(0x001a6cf6u) >> 16), ebx,
		       (uint32_t)(EF_S32(0x001a6cf4u) >> 16));
	eax = (uint32_t)((int32_t)EF_S32(0x0019bb5cu) >> 16) * 0xcau;
	guest_fn_84e3c_x((uint32_t)(uintptr_t)(L + 0x18), (uint32_t)((int32_t)g_grid_secondary_selector >> 16),
			 (uint32_t)EF_U8(g_world_grid_base + eax + 0x8eu));
	eax = (uint32_t)((int32_t)EF_U32(obj + 0x1d4u) >> 24);
	if ((int32_t)eax != 0x14)
		project_preview_record_873a4((int16_t)((int32_t)EF_U32(obj + 0x198u + eax * 3u) >> 24), (uint32_t)(uintptr_t)(L + 0x24));
	load_sincos_dc7bc((uint32_t)EF_U16(obj + 0x10u));
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x10), 0u,
		       (uint32_t)(int32_t)(int16_t)(uint16_t)(g_tactical_min_y - (uint16_t)LW(0x26)));
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x14), 0u,
		       (uint32_t)(int32_t)(int16_t)(uint16_t)(g_tactical_max_y - (uint16_t)LW(0x26)));
	col = (uint32_t)g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)((int32_t)LW(0x16) + LW(0x26)), (uint32_t)((int32_t)LW(0x24) + LW(0x14)),
			 (uint32_t)((int32_t)LW(0x12) + LW(0x26)), (uint32_t)((int32_t)LW(0x10) + LW(0x24)), col);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x10), (uint32_t)(int32_t)(int16_t)(0u - (3u << (b & 31u))), 0u);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x14), (uint32_t)(int32_t)(int16_t)(3u << (b & 31u)), 0u);
	col = (uint32_t)g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)((int32_t)LW(0x16) + LW(0x26)), (uint32_t)((int32_t)LW(0x24) + LW(0x14)),
			 (uint32_t)((int32_t)LW(0x12) + LW(0x26)), (uint32_t)((int32_t)LW(0x10) + LW(0x24)), col);
	{
		uint32_t r = guest_fn_7b16c_x(0u, LD(0x18), LD(0x1c));
		if (guest_fn_5cb1c_x((uint32_t)(uintptr_t)(L + 0x20), (int32_t)LD(0x18), (int32_t)(0u - r), (int32_t)LD(0x1c)) == 0u)
			return;
	}
	off = (uint32_t)(EF_U16(obj + 0x10u) >> 3) * 2u;
	if (EF_U16(0x00142e08u + off) == 0u)
		LW(0x10) = 0;
	else
		LW(0x10) = (int16_t)(((int32_t)LW(0x26) - (int32_t)LW(0x22)) * (int32_t)EF_S16(0x00141e08u + off)
				     / (int32_t)EF_S16(0x00142e08u + off));
	LW(0x00) = (int16_t)g_tactical_marker_code;
	LW(0x02) = 3;
	b = (uint32_t)g_tactical_display_mode;
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 4), 0u, (uint32_t)(int32_t)(int16_t)((uint32_t)-8 << (b & 31u)));
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 8), (uint32_t)(int32_t)(int16_t)(4u << (b & 31u)), 0u);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0xc), (uint32_t)(int32_t)(int16_t)((uint32_t)-4 << (b & 31u)), 0u);
	eax = LD(0x24) + LD(0x10);
	ebx = LD(4) + eax;
	ecx = LD(8) + eax;
	esi = LD(0xc) + eax;
	eax = LD(0x22);
	LW(4) = (int16_t)ebx;
	edi = LD(6) + eax;
	edx = LD(0xa) + eax;
	ebx = LD(0xe) + eax;
	col = (uint32_t)g_tactical_marker_code;
	LW(6) = (int16_t)edi;
	LW(8) = (int16_t)ecx;
	LW(0xa) = (int16_t)edx;
	LW(0xc) = (int16_t)esi;
	LW(0xe) = (int16_t)ebx;
	guest_fn_c8ccc_x((uint32_t)(int32_t)LW(0xa), (uint32_t)(int32_t)LW(8), (uint32_t)(int32_t)LW(6),
			 (uint32_t)(int32_t)LW(4), col);
	col = (uint32_t)g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)(int32_t)LW(0xe), (uint32_t)(int32_t)LW(0xc), (uint32_t)(int32_t)LW(0xa),
			 (uint32_t)(int32_t)LW(8), col);
	col = (uint32_t)g_tactical_marker_code;
	guest_fn_c8ccc_x((uint32_t)(int32_t)LW(6), (uint32_t)(int32_t)LW(4), (uint32_t)(int32_t)LW(0xe),
			 (uint32_t)(int32_t)LW(0xc), col);
	b = (uint32_t)g_tactical_display_mode;
	col = (uint32_t)g_tactical_marker_code;
	k = 5u << (b & 31u);
	{
		int32_t x = LW(0x20), y = LW(0x22);
		guest_fn_c8ccc_x((uint32_t)(y + (int32_t)k), (uint32_t)(x + (int32_t)k), (uint32_t)(y - (int32_t)k),
				 (uint32_t)(x - (int32_t)k), col);
		col = (uint32_t)g_tactical_marker_code;
		guest_fn_c8ccc_x((uint32_t)(y + (int32_t)k), (uint32_t)(x - (int32_t)k), (uint32_t)(y - (int32_t)k),
				 (uint32_t)(x + (int32_t)k), col);
	}
}
#undef LW
#undef LD

/* 0xbefb8, 1145 bytes. Spawn an event record of KIND s0 (0x1b/0x1c/0x1d; other kinds do nothing): allocate the 0x1b-byte record and its 0x7c-byte sub-record, fill both from the arguments and link the record into the list with bc570 (EAX/EDX/EBX = a/b/c). Kind 0x1c additionally builds a 0x19-byte position block whose Z span comes from the first 0xff entry of the node found by find_node_by_pair. Returns s9 + 1. */
uint32_t spawn_event_record_befb8(uint32_t a, uint32_t b, uint32_t c, uint32_t d,
	uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4,
	uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9)
{
	uint8_t kind = (uint8_t)s0;
	int16_t px = (int16_t)s6;
	int16_t py = (int16_t)s7;
	uint32_t rec;
	uint32_t sub;

	if (kind != 0x1bu && kind != 0x1cu && kind != 0x1du)
		return s9 + 1u;
	rec = guest_fn_cc6c0_x(0x1bu, 0x0018ec88u);
	EF_U8(rec + 9u) = (kind == 0x1bu) ? 0u : (kind == 0x1cu) ? 2u : 1u;
	EF_U8(rec + 0xau) = kind;
	EF_U8(rec + 0x12u) = 1u;
	EF_U8(rec + 0xbu) = (uint8_t)s2;
	EF_U16(rec + 0x10u) = (uint16_t)s9;
	EF_U8(rec + 0xcu) = 0u;
	EF_U8(rec + 0xdu) = 0u;
	EF_U16(rec + 0xeu) = (kind == 0x1bu) ? 0u : 0xffffu;
	sub = guest_fn_cc6c0_z(0x7cu, 0x0018eca0u, (uint32_t)EF_U8(rec + 0x12u));
	EF_U32(rec + 0x13u) = sub;
	fill_bytes_b3fb0(sub, 0u, 0x7cu);
	EF_U8(sub) = (uint8_t)s1;
	EF_U8(sub + 1u) = (uint8_t)s5;
	EF_U8(sub + 2u) = (uint8_t)s3;
	EF_U8(sub + 3u) = 0u;
	EF_U32(sub + 0x69u) = 0u;
	EF_U32(sub + 0x24u) = 0u;
	EF_U32(sub + 0x78u) = 0u;
	EF_U32(sub + 0x3bu) = 0u;
	EF_U32(sub + 0x51u) = 0u;
	EF_U32(sub + 0x74u) = 0u;
	if (kind == 0x1cu) {
		uint32_t x;
		uint32_t node;
		uint16_t found = 1u;

		EF_U16(sub + 0x1au) = 0u;
		EF_U16(sub + 0x1cu) = 1u;
		EF_U16(sub + 0x1eu) = 0u;
		x = guest_fn_cc6c0_z(0x19u, 0x0018ed24u, 0x19u);
		EF_U32(sub + 0x20u) = x;
		EF_U32(x) = (uint32_t)(int32_t)px;
		EF_U32(x + 4u) = (uint32_t)(int32_t)py;
		node = find_node_by_pair(px, py, c);
		if (node != 0u) {
			int16_t i = (int16_t)(EF_U16(node + 0x2au) - 1u);

			while (i >= 0 && found != 0u) {
				uint32_t entry = EF_U32(node + 0x2cu) + (uint32_t)((int32_t)i * 0x15);

				if (EF_U8(entry) == 0xffu) {
					EF_U16(x + 8u) = EF_U16(entry + 7u);
					EF_U16(x + 0xau) = EF_U16(entry + 9u);
					found = 0u;
				}
				i--;
			}
		}
		if (found != 0u) {
			EF_U16(x + 8u) = 0x64u;
			EF_U16(x + 0xau) = 0xff9cu;
		}
		EF_U16(x + 0xcu) = 0u;
		EF_U16(x + 0xeu) = 0u;
		EF_U16(x + 0x10u) = (uint16_t)g_campaign_hour;
		EF_U16(x + 0x12u) = (uint16_t)g_campaign_minute;
		EF_U16(x + 0x14u) = EF_U16(0x001379a4u);
		EF_U16(x + 0x16u) = 0u;
		EF_U8(x + 0x18u) = (uint8_t)(0xeu + ((uint16_t)node_has_negative_flag_cc468((uint8_t)s2, d) != 0u));
		EF_U32(sub + 8u) = EF_U32(x);
		EF_U32(sub + 0xcu) = EF_U32(x + 4u);
		EF_U16(sub + 0x14u) = EF_U16(x + 8u);
		EF_U16(sub + 0x16u) = EF_U16(x + 0xau);
		guest_fn_bc570_x(rec, a, b);
		return s9 + 1u;
	}
	if (kind == 0x1bu)
		init_event_record_bb324(sub + 0x55u, (uint32_t)EF_U8(sub), s4);
	build_waypoint_route_b5d8c(rec, (int16_t)px, (int16_t)py, (int16_t)s8);
	guest_fn_bc570_x(rec, a, b);
	return s9 + 1u;
}

/* Helper of 0x86110: count the entries of the 0x1a52b0 table (rows of 8 words, row lengths in words at 0x1a53b0, row count word 0x1a53c0) that equal word p+0x47 into the byte counter array at COUNTERS. */
static void count_matching_rows_86110(ef_addr32 p, ef_addr32 counters)
{
    int16_t i;
    int16_t j;
    for (i = 0; i < (int16_t)g_match_group_count; i++) {
        for (j = 0; j < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int32_t)i * 2u); j++) {
            if (EF_U16(0x001a52b0u + (uint32_t)(int32_t)i * 16u + (uint32_t)(int32_t)j * 2u) == EF_U16(p + 0x47u))
                EF_U8(counters + (uint32_t)(int32_t)j) = (uint8_t)(EF_U8(counters + (uint32_t)(int32_t)j) + 1u);
        }
    }
}

#define SLOT_86110(p) ((p) + (uint32_t)((int32_t)EF_U32((p) + 0x1d4u) >> 24) * 3u)
#define KIND_86110(p) ((int32_t)EF_U32(SLOT_86110(p) + 0x198u) >> 24)
#define ENT_86110(p) (g_world_grid_base + (uint32_t)(((int32_t)EF_U32((p) + 0x26u) >> 16) * 0xca))

/* 0x86110, 1476 bytes. Per-frame update of the player's object (looked up with 0x7489c): when it exists and the flags 0x122c5c/0x1a363a/0x127d42/0x132ac2 are clear and its weapon slot (+0x1d4 >> 24) is not 0x14, find the muzzle position (page row 0x85c90 rotated by the angle words at +0xc/+0xe/+0x10, scaled by 1/0x6900 and added to the position); if the slot's ammo word (+0x19c + 3*slot) is positive create a unit there (0x87db8), report it (0x8f22c, 0x56f0c), use up a round and for kind 1 adjust the ammo and word 0x20f19e. When the target entry matches 0x125835 and state 0x125846 is 3, count hits per kind in 0x19b960/0x19b96c/0x19b966 and send object codes 4a/4b/4c. With the ammo gone pick the next slot (0x8600c, 0x85f78, 0x8bf00); finally 0x86720. */
void update_player_weapon_86110(void)
{
    ef_addr32 p;
    ef_addr32 r;
    ef_addr32 ent;
    int32_t m[9];
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t a;
    int32_t b;
    int32_t c;
    int32_t idx;
    int32_t kind;
    uint32_t t;
    if (g_local_paused != 0u)
        return;
    p = lookup_filtered_indexed_object((int32_t)g_grid_secondary_selector >> 16);
    if (p == 0u || EF_U8(0x001a363au) != 0u || EF_U8(0x00127d42u) != 0u || g_campaign_ended != 0u)
        return;
    idx = (int32_t)EF_U32(p + 0x1d4u) >> 24;
    if (idx == 0x14) {
        sum_slot_weights_86720();
        return;
    }
    x = (int32_t)EF_U32(p);
    y = (int32_t)EF_U32(p + 4u);
    z = (int32_t)EF_U32(p + 8u);
    r = page_row_85c90((int16_t)idx);
    c = (int16_t)EF_U16(r);
    b = (int16_t)EF_U16(r + 2u);
    a = (int16_t)EF_U16(r + 4u);
    init_bounds_d0b68(ef_guest_address(m));
    update_scene_angle_first(ef_guest_address(m), EF_U16(p + 0xeu));
    update_scene_angle_second(ef_guest_address(m), EF_U16(p + 0xcu));
    update_scene_angle_third(ef_guest_address(m), EF_U16(p + 0x10u));
    x += (int32_t)((uint32_t)m[1] * (uint32_t)b + (uint32_t)m[0] * (uint32_t)c + (uint32_t)m[2] * (uint32_t)a) / 0x6900;
    y += (int32_t)((uint32_t)m[4] * (uint32_t)b + (uint32_t)m[3] * (uint32_t)c + (uint32_t)m[5] * (uint32_t)a) / 0x6900;
    z += (int32_t)((uint32_t)m[7] * (uint32_t)b + (uint32_t)m[6] * (uint32_t)c + (uint32_t)m[8] * (uint32_t)a) / 0x6900;
    if ((int16_t)EF_U16(SLOT_86110(p) + 0x19cu) > 0) {
        create_unit_87db8((uint32_t)x, (uint32_t)y, (uint32_t)z,
                         (uint32_t)((int32_t)EF_U32(p + 0xau) >> 16),
                         (uint32_t)((int32_t)EF_U32(p + 0xcu) >> 16),
                         (uint32_t)((int32_t)EF_U32(p + 0xeu) >> 16),
                         EF_U32(0x001a5be4u), (uint32_t)KIND_86110(p),
                         g_tactical_cursor_lock, p);
        kind = KIND_86110(p);
        if (kind != 9 && kind != 0x14) {
            update_station_part_8f22c((int16_t)((int32_t)g_grid_secondary_selector >> 16), EF_U8(p + 0x1d7u));
            if (g_world_grid_mode != 0u)
                guest_fn_56f0c_x((int32_t)g_grid_secondary_selector >> 16, EF_U8(p + 0x1d7u));
        }
        if (EF_U8(0x0012b368u) == 0u)
            EF_U16(SLOT_86110(p) + 0x19cu) = (uint16_t)(EF_U16(SLOT_86110(p) + 0x19cu) - 1u);
        if (KIND_86110(p) == 1) {
            EF_U8(p + 0x26u) = (uint8_t)(EF_U8(p + 0x26u) | 0x20u);
            if (g_linked_session == 0u) {
                EF_U16(SLOT_86110(p) + 0x19cu) = (uint16_t)(EF_U16(SLOT_86110(p) + 0x19cu) - 9u);
                if ((int16_t)EF_U16(SLOT_86110(p) + 0x19cu) < 0)
                    EF_U16(SLOT_86110(p) + 0x19cu) = 0u;
            }
            EF_U16(0x0020f19eu) = EF_U16(SLOT_86110(p) + 0x19cu);
        }
        ent = ENT_86110(p);
        if (EF_U16(0x00125835u) == EF_U16(ent + 0x1cu) && g_frontend_connection_mode == 3u) {
            if (KIND_86110(p) == 6 && EF_U8(ent + 0x1bu) == 0xbu) {
                count_matching_rows_86110(p, 0x0019b960u);
                if (g_custom_player_mode == 1u && g_device_event_mode == 0u)
                    send_object_code_4a((int16_t)((int32_t)EF_U32(p + 0x45u) >> 16));
            }
            ent = ENT_86110(p);
            kind = KIND_86110(p);
            if ((EF_U8(ent + 0x1bu) == 9u || EF_U8(ent + 0x1bu) == 0u || EF_U8(ent + 0x1bu) == 0xdu) &&
                kind >= 2 && kind <= 5) {
                count_matching_rows_86110(p, 0x0019b96cu);
                if (g_custom_player_mode == 1u && g_device_event_mode == 0u)
                    send_object_code_4b((int16_t)((int32_t)EF_U32(p + 0x45u) >> 16));
            }
            ent = ENT_86110(p);
            if (EF_U8(ent + 0x1bu) == 7u && KIND_86110(p) == 8) {
                count_matching_rows_86110(p, 0x0019b966u);
                if (g_custom_player_mode == 1u && g_device_event_mode == 0u)
                    send_object_code_4c((int16_t)((int32_t)EF_U32(p + 0x45u) >> 16));
            }
        }
    }
    if (EF_U16(SLOT_86110(p) + 0x19cu) == 0u) {
        kind = KIND_86110(p);
        t = find_next_slot_8600c(EF_U8(0x0012bc94u + (uint32_t)kind * 0x91u));
        if ((int16_t)t == 0x14) {
            kind = KIND_86110(p);
            t = next_matching_slot_85f78(EF_U8(0x0012bc94u + (uint32_t)kind * 0x91u));
        }
        EF_U16(0x00198424u) = 1u;
        if ((int16_t)t != 0x14)
            set_secondary_object_byte((uint8_t)t);
    }
    sum_slot_weights_86720();
}

/* Original 0x5b2f0: heads-up-display heading tape (compass scale). */
void draw_heading_tape_5b2f0(void)
{
    char buf[16];
    int s = g_tactical_display_mode;
    int di = (int16_t)g_tactical_min_y;
    int cx = (int32_t)EF_U32(0x001a6cfau) >> 16;
    uint32_t col = g_tactical_marker_code;
    int w32 = 0x20 << s;
    int a = (int)(((int32_t)(uint16_t)g_tactical_view_yaw * 3600) >> 16);
    int b = (int)(((int32_t)(uint16_t)g_info_heading * 3600) >> 16);
    int off, esi_b, x, i, t, wd, sx, v, found = 0;
    int w, k, X, n;

    store_four_dwords_17cf9c((uint32_t)(cx - w32), (uint32_t)(cx + w32), (uint32_t)di, (uint32_t)(di + 0xf));
    guest_fn_ce328_w(cx - w32, cx + w32, di, di + 0xf);

    off = (int16_t)(-(((a % 100) * 24) / 100));
    a = a / 100 - 2;
    if (a < 0)
        a += 0x24;
    esi_b = ((b % 100) * 24) / 100;
    b = b / 100;
    if (b == 0)
        b = 0x24;

    g_tactical_pending_line.color = (uint16_t)col;
    g_tactical_pending_line.x0 = g_tactical_coordinate_offset_x;
    g_tactical_pending_line.y0 = (uint16_t)((s ? 0xb : 8) + di);
    g_tactical_pending_line.x1 = g_tactical_coordinate_offset_x;
    g_tactical_pending_line.y1 = (uint16_t)((s ? 0xf : 0xa) + di);
    forward_record_cf78c();

    x = off + esi_b - 0x30;
    for (i = 0; (int16_t)i < 4; i++) {
        t = a ? (int16_t)a : 0x24;
        guest_fn_a4342_va(ef_guest_address(buf), 0x00185f00u, t);
        v = ((i - 2) * 0x18 + off) << s;
        wd = (int16_t)formatted_text_width_48c34((uint8_t)(1 - s), ef_guest_address(buf));
        sx = (int16_t)(cx - (wd >> 1) + v);
        guest_fn_48bb0(col, (uint8_t)(1 - s), (int16_t)sx, (int16_t)di, ef_guest_address(buf));
        sx = (int16_t)sx + (0x18 >> (1 - s));
        fill_rect_clipped_cec00((int32_t)col, (int16_t)sx, di + 3 + (s != 0), (int16_t)sx + s + 1, di + (s ? 6 : 3));
        sx = (x << s) + g_tactical_coordinate_offset_x;
        if (t == b && i != 0) {
            X = (int16_t)sx;
            w = 2 << s;
            k = s ? 9 : 6;
            guest_fn_c8ccc_x(di + (s ? 14 : 9), X - w, di + k, X - w, col);
            guest_fn_c8ccc_x(di + (s ? 14 : 9), X + w, di + k, X + w, col);
            guest_fn_c8ccc_x(di + k, X + w, di + k, X - w, col);
            found = 1;
        }
        a++;
        if (a > 0x23)
            a = 0;
        x += 0x18;
    }
    if (found)
        return;
    n = s ? 3 : 1;
    if ((uint16_t)((uint16_t)g_tactical_view_yaw - (uint16_t)g_info_heading) < 0x8000u) {
        X = cx - w32;
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 9 : 6), X + n, col);
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 0xd : 8), X + n, col);
    } else {
        X = cx + w32;
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 9 : 6), X - n, col);
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 0xd : 8), X - n, col);
    }
}

/* Store-type records loaded above: 0x91 bytes each from 0x12bc68, with the
 * main shape handle at +0x22 and alternative shapes at +0x26, +0x28 and
 * +0x2a (zero when absent). */
#define STORE_TYPE_RECORD(type) (0x0012bc68u + (uint32_t)((int32_t)(type) * 0x91))

/* 0x8f07c, 377 bytes: show the stores of UNIT on its 20 pylons. Unless the
 * unit is hidden (+0x24 bit 3), every pylon is first cleared to -1 and then,
 * if it is loaded (count word +0x19c) with a real store (type byte +0x19b
 * not 0, 1 or 0x14), set to that store's shape. Pylons 8-12 prefer the
 * alternative shapes (8-9 the first, 10-11 the second, 12 the third) and
 * pylons beyond 12 stay empty, except on units flagged +0xe9, which always
 * use the main shape. Nothing is written while tactical actions are
 * disabled. The pylon selection was a CS-prefixed jump table. */
void set_pylon_shapes_8f07c(ef_addr32 unit)
{
	int16_t i;

	if (unit == 0 || (EF_U8(unit + 0x24u) & 8u) != 0)
		return;
	for (i = 0; i < 20; ++i) {
		ef_addr32 pylon = unit + (uint32_t)(i * 3);
		int32_t type;
		ef_addr32 store;
		uint16_t shape;

		if (g_tactical_action_enabled != 0)
			set_page_word_e7c50(EF_S16(unit + 0x20u), 0xffffu, i);
		if (EF_U16(pylon + 0x19cu) == 0)
			continue;
		type = (int8_t)EF_U8(pylon + 0x19bu);
		if (type == 0 || type == 1 || type == 0x14 || g_tactical_action_enabled == 0)
			continue;
		store = STORE_TYPE_RECORD(type);
		shape = EF_U16(store + 0x22u);
		if (EF_U8(unit + 0xe9u) == 0) {
			switch (i) {
			case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
				break;
			case 8: case 9:
				if (EF_U16(store + 0x26u) != 0)
					shape = EF_U16(store + 0x26u);
				break;
			case 10: case 11:
				if (EF_U16(store + 0x28u) != 0)
					shape = EF_U16(store + 0x28u);
				break;
			case 12:
				if (EF_U16(store + 0x2au) != 0)
					shape = EF_U16(store + 0x2au);
				break;
			default:
				continue;
			}
		}
		set_page_word_e7c50(EF_S16(unit + 0x20u), shape, i);
	}
}

/* Line (X0, Y0)-(X1, Y1) in COLOUR; 0xc8ccc takes its five words in reverse. */
static void draw_marker_line_640b8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t colour)
{
    renderer_viewport_five_c8ccc((uint16_t)y1, (uint16_t)x1, (uint16_t)y0, (uint16_t)x0, colour);
}

/* 0x640b8, 388 bytes. Draw the map marker of KIND at (X, Y): kinds 1 and 3
 * a 3x3 box (colour 2, 0xc), kind 2 two short horizontal bars 3 pixels above
 * and below (colour 2), kinds 8 and 9 a plus of radius 2 (colour 2, 0xc),
 * kinds 4/5, 6/7 and all others a 2x2 box (colour 0xd, 0xe, 0xf). A LABEL
 * other than 0 and 0xff is printed as a number to the right ("%hd"). */
void draw_map_marker_640b8(int16_t x, int16_t y, uint16_t kind, uint8_t label)
{
    switch (kind) {
    case 1:
        fill_rect_clipped_cec00(0x2u, x - 1, y - 1, x + 1, y + 1);
        break;
    case 2:
        draw_marker_line_640b8(x - 1, y - 3, x + 1, y - 3, 0x2u);
        draw_marker_line_640b8(x - 1, y + 3, x + 1, y + 3, 0x2u);
        break;
    case 3:
        fill_rect_clipped_cec00(0xcu, x - 1, y - 1, x + 1, y + 1);
        break;
    case 4:
    case 5:
        fill_rect_clipped_cec00(0xdu, x, y, x + 1, y + 1);
        break;
    case 6:
    case 7:
        fill_rect_clipped_cec00(0xeu, x, y, x + 1, y + 1);
        break;
    case 8:
        draw_marker_line_640b8(x, y - 2, x, y + 2, 0x2u);
        draw_marker_line_640b8(x - 2, y, x + 2, y, 0x2u);
        break;
    case 9:
        draw_marker_line_640b8(x, y - 2, x, y + 2, 0xcu);
        draw_marker_line_640b8(x - 2, y, x + 2, y, 0xcu);
        break;
    default:
        fill_rect_clipped_cec00(0xfu, x, y, x + 1, y + 1);
        break;
    }
    if (label != 0 && label != 0xffu)
        draw_formatted_text_mode_48bb0(0xfu, 1u, (int16_t)(x + 3), (int16_t)(y - 2), 0x001860a8u, (uint32_t)label);
}

/* Group records built by 0xc1438: a 0x1b-byte header with COUNT (+0x12)
 * 0x7c-byte slot entries at the pointer +0x13. */
#define GROUP_COUNT(g)       EF_U8((g) + 0x12u)
#define GROUP_ENTRY(g, i)    (EF_U32((g) + 0x13u) + (uint32_t)(int32_t)(i) * 0x7cu)
#define GROUP_SLOT_KIND      0x001a57c5u /* bytes per slot */
#define GROUP_SLOT_COUNT     0x001a5536u /* bytes per slot */
#define GROUP_SLOT_TYPE      0x001a57b1u /* bytes per slot */
#define GROUP_SLOT_ROWS      0x001a57b5u /* four row indices per slot */
#define GROUP_SELECTED_OBJ   0x001a550au /* pointer */

static void copy_bytes_c1438(ef_addr32 dst, ef_addr32 src, uint32_t count)
{
    while (count--)
        EF_U8(dst++) = EF_U8(src++);
}

/* 0xc1438, 1284 bytes, two stack arguments (callee pops): build the group
 * record for the selected object (pointer 0x1a550a) with one entry per
 * slot 0..(byte 0x1a5535)-1, insert it into the list LIST/TAIL and return
 * ID + 1. Each entry takes its kind, count and type from the slot tables,
 * the first route point, its object records (0xb9c68), and, depending on
 * the selected map entry (0x1a54f6) and the slot type, a name copy, the
 * entry's 0x15-byte rows or a target lookup (0xbe438); then the event
 * record at +0x55 is set up and the matching list entries are collected. */
uint32_t build_group_record_c1438(ef_addr32 list, ef_addr32 tail, ef_addr32 collect_list,
                                  ef_addr32 nearest_list, uint32_t mask, uint32_t id)
{
    ef_addr32 group = guest_fn_cc6c0_x(0x1bu, 0x0018ed58u);
    ef_addr32 entry;
    ef_addr32 sel;
    ef_addr32 target;
    uint8_t type;
    uint8_t cls;
    int16_t i;
    int16_t j;

    g_campaign_launch_group = group;
    EF_U8(group + 0x09u) = 0;
    EF_U8(group + 0x0au) = (uint8_t)g_target_type;
    EF_U8(group + 0x0bu) = 0;
    EF_U8(group + 0x0cu) = 0;
    EF_U8(group + 0x0du) = 0;
    EF_U16(group + 0x0eu) = EF_U16(EF_U32(GROUP_SELECTED_OBJ) + 0x09u);
    EF_U16(group + 0x10u) = (uint16_t)id;
    EF_U16(group + 0x17u) = (uint16_t)list_has_matching_node(list, 0, 0x0fu);
    EF_U16(group + 0x19u) = (uint16_t)list_has_matching_node(list, 0, 0x11u);
    GROUP_COUNT(group) = g_campaign_launch_group_count;
    EF_U32(group + 0x13u) = guest_fn_cc6c0_x((uint32_t)GROUP_COUNT(group) * 0x7cu, 0x0018ed6cu);

    for (i = 0; i < (int16_t)GROUP_COUNT(group); ++i) {
        entry = GROUP_ENTRY(group, i);
        type = EF_U8(GROUP_SLOT_TYPE + i);
        EF_U8(entry) = EF_U8(GROUP_SLOT_KIND + i);
        EF_U8(entry + 1u) = EF_U8(GROUP_SLOT_COUNT + i);
        EF_U8(entry + 2u) = type;
        if (g_assignment_target_record != 0u && EF_U8(entry + 2u) == 2u)
            EF_U8(entry + 2u) = 3;
        EF_U8(entry + 0x03u) = 0;
        EF_U32(entry + 0x04u) = 0;
        EF_U32(entry + 0x08u) = (uint16_t)g_route_slot_x[0];
        EF_U32(entry + 0x0cu) = (uint16_t)g_route_slot_y[0];
        EF_U32(entry + 0x10u) = 0;
        EF_U16(entry + 0x14u) = 0;
        EF_U16(entry + 0x16u) = 0;
        EF_U16(entry + 0x18u) = 0;
        EF_U16(entry + 0x1au) = 1;
        EF_U16(entry + 0x1cu) = EF_U8(0x001a55a0u);
        EF_U16(entry + 0x1eu) = 0;
        EF_U32(entry + 0x20u) = build_object_records_b9c68(type, EF_U8(entry + 2u), (uint8_t)i);
        fill_slots_from_nearest_b686c(group, EF_U32(GROUP_SELECTED_OBJ), nearest_list, mask);

        sel = g_assignment_selected_record;
        entry = GROUP_ENTRY(group, i);
        type = EF_U8(GROUP_SLOT_TYPE + i);
        cls = 4;
        if (sel != 0u) {
            switch (type) {
            case 0:
                EF_U32(entry + 0x3bu) = strdup_fc354(EF_U32(sel + 0x0cu));
                entry = GROUP_ENTRY(group, i);
                EF_U32(entry + 0x51u) = 0;
                EF_U32(entry + 0x74u) = 0;
                break;
            case 1:
                EF_U8(entry + 0x3au) = EF_U8(sel + 0x0bu);
                EF_U32(entry + 0x3bu) = strdup_fc354(EF_U32(sel + 0x0cu));
                entry = GROUP_ENTRY(group, i);
                copy_bytes_c1438(entry + 0x3fu, g_assignment_selected_record + 0x16u, 18u);
                EF_U32(entry + 0x51u) = 0;
                EF_U32(entry + 0x74u) = 0;
                EF_U8(entry + 0x6du) = 2;
                sel = g_assignment_selected_record;
                target = find_target_be438(EF_U32(sel + 0x16u), EF_U32(sel + 0x1au), list);
                entry = GROUP_ENTRY(group, i);
                EF_U16(entry + 0x6eu) = target != 0u ? EF_U16(target + 0x10u) : 0u;
                EF_U16(entry + 0x70u) = 0;
                cls = 6;
                break;
            case 2:
                EF_U8(entry + 0x3au) = EF_U8(sel + 0x0bu);
                EF_U32(entry + 0x3bu) = strdup_fc354(EF_U32(sel + 0x0cu));
                entry = GROUP_ENTRY(group, i);
                copy_bytes_c1438(entry + 0x3fu, g_assignment_selected_record + 0x16u, 18u);
                EF_U32(entry + 0x51u) = guest_fn_cc6c0_z((uint32_t)EF_U8(entry + 1u) * 0x15u, 0x0018ed80u,
                                                         EF_U8(entry + 1u));
                for (j = 0;; ++j) {
                    entry = GROUP_ENTRY(group, i);
                    if (j >= (int16_t)EF_U8(entry + 1u))
                        break;
                    copy_bytes_c1438(EF_U32(entry + 0x51u) + (uint32_t)(int32_t)j * 0x15u,
                                     EF_U32(g_assignment_selected_record + 0x2cu)
                                         + (uint32_t)EF_U8(GROUP_SLOT_ROWS + (uint32_t)(int32_t)i * 4u + (uint32_t)(int32_t)j) * 0x15u,
                                     0x15u);
                }
                cls = map_code_ba0e4(EF_U8(EF_U32(entry + 0x51u)));
                break;
            default:
                break;
            }
        } else {
            target = g_assignment_target_record;
            EF_U8(entry + 0x6du) = EF_U8(target + 0x09u);
            EF_U16(entry + 0x6eu) = EF_U16(target + 0x10u);
            EF_U16(entry + 0x70u) = 0;
            EF_U32(entry + 0x3bu) = 0;
            EF_U32(entry + 0x51u) = 0;
            EF_U32(entry + 0x74u) = 0;
            if (type == 0x0bu && EF_U8(target + 0x09u) == 1u)
                cls = 5;
        }

        entry = GROUP_ENTRY(group, i);
        init_event_record_bb324(entry + 0x55u, EF_U8(entry), cls);
        entry = GROUP_ENTRY(group, i);
        EF_U16(entry + 0x72u) = EF_U8(entry + 1u);
        if (EF_U8(entry + 2u) != 0u
            && (g_assignment_selected_record != 0u || EF_U8(entry + 2u) == 0x0bu))
            classify_object_b4ee0(entry);
        collect_list_entries_c193c(GROUP_ENTRY(group, i), collect_list,
                                   EF_U32(EF_U32(GROUP_SELECTED_OBJ) + 0x11u),
                                   EF_U32(EF_U32(GROUP_SELECTED_OBJ) + 0x15u));
    }
    list_insert_head(group, list, tail);
    g_reference_mirror[2] = EF_U8(0x001a57a1u);
    EF_U16(0x00125835u) = EF_U16(group + 0x10u);
    g_reference_mirror[3] = EF_U8(0x001a5791u);
    return id + 1u;
}
