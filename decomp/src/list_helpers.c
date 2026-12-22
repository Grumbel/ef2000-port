/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Linked-list, record-free and classification helpers, 0xaa1e4..0xbec84. */

/* Append node to the doubly linked list whose head word is at head_addr (links at +0/+4). */
static void append_list_node(ef_addr32 head_addr, ef_addr32 node)
{
    ef_addr32 head = EF_U32(head_addr);

    if (head == 0) {
        EF_U32(node) = head;
        EF_U32(head_addr) = node;
        EF_U32(node + 4u) = head;
    } else {
        ef_addr32 tail = head;

        if (EF_U32(head) != 0) {
            do
                tail = EF_U32(tail);
            while (EF_U32(tail) != 0);
        }
        EF_U32(tail) = node;
        EF_U32(node) = 0;
        EF_U32(node + 4u) = tail;
    }
}

/* 0xaa1e4, 66 bytes. */
void append_node_aa1e4(ef_addr32 node)
{
    g_parser_variable_count = (uint16_t)((uint16_t)g_parser_variable_count + 1u);
    append_list_node(0x004191fcu, node);
}

/* 0xaa228, 69 bytes. Append a child (links at +1/+5) to the list of the current owner. */
void append_child_aa228(ef_addr32 node)
{
    ef_addr32 owner = EF_U32(0x004191f8u);
    ef_addr32 first;

    EF_U16(owner + 0xcu) = (uint16_t)(EF_U16(owner + 0xcu) + 1u);
    first = EF_U32(owner + 8u);
    if (first == 0) {
        EF_U32(owner + 8u) = node;
        EF_U32(node + 1u) = first;
        EF_U32(node + 5u) = first;
    } else {
        ef_addr32 tail = first;

        if (EF_U32(first + 1u) != 0) {
            do
                tail = EF_U32(tail + 1u);
            while (EF_U32(tail + 1u) != 0);
        }
        EF_U32(tail + 1u) = node;
        EF_U32(node + 1u) = 0;
        EF_U32(node + 5u) = tail;
    }
}

/* 0xaa270, 66 bytes. */
void append_node_aa270(ef_addr32 node)
{
    g_parser_group_count = (uint16_t)(g_parser_group_count + 1u);
    append_list_node(0x00419200u, node);
}

/* 0xaa2b4, 68 bytes. Resolve the (parent index, child index) pair of node to the child pointer. */
void resolve_child_aa2b4(ef_addr32 node)
{
    ef_addr32 p = g_parser_group_head;
    uint32_t i;

    for (i = 0; i < EF_U8(node + 0xbu); i++)
        p = EF_U32(p);
    p = EF_U32(p + 8u);
    for (i = 0; i < EF_U8(node + 0xcu); i++)
        p = EF_U32(p + 1u);
    EF_U32(node + 0xdu) = p;
}

/* 0xb0404, 68 bytes. Advance the 16-bit counters at 0x13799c..0x1379a2. */
void advance_counters_b0404(void)
{
    int32_t a = g_campaign_hour;
    int32_t b;
    int32_t next = a < 0x10 ? a + 8 : 0;

    g_campaign_hour = (uint16_t)next;
    b = g_campaign_day;
    if ((uint16_t)next == 0)
        b++;
    g_campaign_day = (uint16_t)b;
    g_campaign_minute = 0;
}

/* 0xb16c0, 64 bytes. Free a record with 10-byte entries (count at +5, array at +6). */
void free_entry_array_b16c0(ef_addr32 record)
{
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(record + 5u); i++) {
        ef_addr32 sub = EF_U32(EF_U32(record + 6u) + (uint32_t)(int32_t)i * 10u + 4u);

        if (sub != 0)
            guest_fn_cc768(sub);
    }
    guest_fn_cc768(EF_U32(record + 6u));
    guest_fn_cc768(record);
}

/* 0xb1700, 64 bytes. As above with count at +4 and array at +5. */
void free_entry_array_b1700(ef_addr32 record)
{
    int16_t i;

    for (i = 0; i < (int16_t)EF_U8(record + 4u); i++) {
        ef_addr32 sub = EF_U32(EF_U32(record + 5u) + (uint32_t)(int32_t)i * 10u + 4u);

        if (sub != 0)
            guest_fn_cc768(sub);
    }
    guest_fn_cc768(EF_U32(record + 5u));
    guest_fn_cc768(record);
}

/* 0xb17d4, 61 bytes. Free a record with 0x7c-byte objects (count at +0x12, array at +0x13). */
void free_object_array_b17d4(ef_addr32 record)
{
    int16_t i;
    ef_addr32 array;

    for (i = 0; i < (int16_t)EF_U8(record + 0x12u); i++)
        free_object_b1740(EF_U32(record + 0x13u) + (uint32_t)(int32_t)i * 0x7cu);
    array = EF_U32(record + 0x13u);
    if (array != 0)
        guest_fn_cc768(array);
    guest_fn_cc768(record);
}

/* 0xb3d74, 57 bytes. */
void update_ring_b3d74(void)
{
    uint32_t count = EF_U32(0x00146e2cu);
    uint32_t size = (uint32_t)g_stack_pool_handle_limit;

    g_stack_pool_remaining = g_stack_pool_capacity;
    count += size;
    g_stack_pool_handle_count = 0;
    if ((int32_t)(size + count) > 0xfffa)
        count = 0x101;
    EF_U32(0x00146e2cu) = count;
}

/* 0xba40c, 56 bytes. Fill an 8-byte table depending on mode (3 selects the flat variant). */
void fill_level_table_ba40c(ef_addr32 table, uint8_t mode)
{
    if (mode == 3) {
        EF_U8(table) = 0x10;
        EF_U8(table + 1u) = 0x10;
        EF_U8(table + 2u) = 0x10;
        EF_U8(table + 3u) = 0x10;
    } else {
        EF_U8(table) = 4;
        EF_U8(table + 1u) = 4;
        EF_U8(table + 2u) = 3;
        EF_U8(table + 3u) = 3;
    }
    EF_U8(table + 4u) = 3;
    EF_U8(table + 5u) = 3;
    EF_U8(table + 6u) = 2;
    EF_U8(table + 7u) = 2;
}

/* 0xbc594, 59 bytes. Unlink node from a list whose head slot is *head_a (edx) / *head_b (ebx). */
void unlink_node_bc594(ef_addr32 node, ef_addr32 head_a, ef_addr32 head_b)
{
    ef_addr32 next = EF_U32(node);
    ef_addr32 prev;

    if (next != 0) {
        EF_U32(next + 4u) = EF_U32(node + 4u);
    } else {
        next = EF_U32(node + 4u);
        EF_U32(head_a) = next;
        if (next != 0)
            EF_U32(next) = 0;
    }
    prev = EF_U32(node + 4u);
    if (prev != 0) {
        EF_U32(prev) = EF_U32(node);
        return;
    }
    next = EF_U32(node);
    EF_U32(head_b) = next;
    if (next != 0)
        EF_U32(next + 4u) = prev;
}

/* 0xbcbc0, 54 bytes. Is the kind one of 8, 0xe, 0xf, 0x11, 0x13, 0x16, 0x17, 0x1a? */
uint32_t is_kind_bcbc0(uint32_t kind)
{
    kind &= 0xffu;
    return kind == 0x16 || kind == 0x17 || kind == 0xe || kind == 0xf ||
           kind == 0x11 || kind == 8 || kind == 0x13 || kind == 0x1a;
}

/* 0xbd344, 61 bytes. Is there a kind-0x10 entry in the list matching the id at ref+9? */
uint32_t find_kind10_bd344(ef_addr32 ref, ef_addr32 list)
{
    ef_addr32 p;

    for (p = EF_U32(list); p != 0; p = EF_U32(p + 4u)) {
        if (EF_U8(p + 0xau) == 0x10 && EF_U16(p + 0xeu) == EF_U16(ref + 9u) &&
            EF_U16(EF_U32(p + 0x13u) + 0x1eu) == 0)
            return 1;
    }
    return 0;
}

/* 0xbec84, 59 bytes. */
uint32_t is_active_bec84(ef_addr32 object)
{
    uint32_t id;

    if (EF_U8(object + 0x14u) >= 4u)
        return 0;
    if ((int32_t)EF_U8(object + 5u) <= 0x32)
        return 0;
    if (EF_U8(object + 6u) == 0)
        return 0;
    id = EF_U8(object);
    return id != 0xffu && id != 0xfeu;
}

/* 0xab8b0, 17 bytes. Latch the pool global (0xc382c) into 0x41ec14; all registers but EAX preserved. */
void latch_c382c(void)
{
    EF_U32(0x0041ec14u) = get_global_c382c();
}

/* 0xab8c4, 28 bytes. Rewind the UI pool cursor 0x137270 to its base 0x13726c and clear the pool (byte size 0x41ecd4). */
void clear_pool_ab8c4(void)
{
    ef_addr32 base = EF_U32(0x0013726cu);

    EF_U32(0x00137270u) = base;
    fill_bytes_b3fb0(base, 0u, EF_U32(0x0041ecd4u));
}

/* 0xab8e0, 38 bytes. Take SIZE bytes from the arena as the UI pool: base and cursor 0x13726c/0x137270, size 0x41ecd4, end 0x137274; then clear it. */
void init_pool_ab8e0(uint32_t size)
{
    ef_addr32 base = arena_take_e29e8(size);

    EF_U32(0x0013726cu) = base;
    EF_U32(0x00137270u) = base;
    EF_U32(0x0041ecd4u) = size;
    EF_U32(0x00137274u) = base + size;
    clear_pool_ab8c4();
}

/* 0xac980, 32 bytes. Store the view rectangle words 0x137950..0x137956 (EAX, EDX, EBX, ECX) and tail-call the cursor clamp 0xac7f0. */
void set_view_words_and_update(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    EF_U16(0x00137950u) = a;
    EF_U16(0x00137952u) = b;
    EF_U16(0x00137954u) = c;
    EF_U16(0x00137956u) = d;
    clamp_cursor_ac7f0();
}

/* 0xac9e8, 42 bytes. Set the view rectangle to the whole screen (low words of the screen width 0x15b744 and height 0x15b748) and clear the view record 0x41ec18. */
void reset_view_ac9e8(void)
{
    set_view_words_and_update(0u, 0u, EF_U16(0x0015b744u), EF_U16(0x0015b748u));
    EF_U32(0x0041ec18u) = 0u;
}

/* 0xaca88, 12 bytes. Clear the named-entry enable word 0x41eeda. */
void clear_word_41eeda(void)
{
    g_named_entry_enabled = 0u;
}

/* 0xaca94, 41 bytes. Set the named-entry enable word 0x41eeda; without a selected video mode (0x41eedc), clear 0x41eede and select the default one. */
void set_word_41eeda(void)
{
    uint16_t selected = g_selected_named_entry;

    g_named_entry_enabled = 1u;
    if (selected == 0u) {
        g_default_entry_override = 0u;
        select_default_video_aca14();
    }
}

/* 0xb1a10, 42 bytes. Release *SLOT through 0xcc768 when it is set, then
 * clear it and the dwords 0x1379a8 and 0x1379b0. */
void release_pointer_b1a10(ef_addr32 slot)
{
    if (EF_U32(slot) != 0)
        guest_fn_cc768(EF_U32(slot));
    EF_U32(slot) = 0;
    EF_U32(0x001379a8u) = 0;
    g_record_pool_active_count = 0;
}

/* 0xb1a3c, 42 bytes. As 0xb1a10, clearing the dwords 0x1379ac and 0x1379b4. */
void release_pointer_b1a3c(ef_addr32 slot)
{
    if (EF_U32(slot) != 0)
        guest_fn_cc768(EF_U32(slot));
    EF_U32(slot) = 0;
    g_completion_entry_limit = 0;
    g_completion_entry_count = 0;
}

/* 0xa7bb0, 11 bytes. Dword 0x4191c4 = 0xb3f50(). */
void latch_b3f50(void)
{
    EF_U32(0x004191c4u) = get_global_b3f50();
}

/* 0xa7bd4, 19 bytes. Byte 0x1371fc = 1, byte 0x1371ee = 0. */
void set_latches_1371fc(void)
{
    EF_U8(0x001371fcu) = 1;
    g_menu_presentation_disabled = 0;
}

/* 0xa7df4, 41 bytes. Copy 100 dwords from 0x418e38 to 0x418fc8. */
void save_table_418e38(void)
{
    int16_t i;
    for (i = 0; i < 100; ++i)
        EF_U32(0x00418fc8u + (uint32_t)i * 4u) = EF_U32(0x00418e38u + (uint32_t)i * 4u);
}

/* 0xa7e20, 41 bytes. Copy 100 dwords from 0x418fc8 back to 0x418e38. */
void restore_table_418e38(void)
{
    int16_t i;
    for (i = 0; i < 100; ++i)
        EF_U32(0x00418e38u + (uint32_t)i * 4u) = EF_U32(0x00418fc8u + (uint32_t)i * 4u);
}

/* 0xa944c, 28 bytes. Decrement word 0x4194ac; dword 0x4191dc = table
 * 0x418e38[signed high word of dword 0x4194aa]. */
void pop_table_entry_4191dc(void)
{
    g_script_return_count = (uint16_t)((uint16_t)g_script_return_count - 1u);
    g_script_current_instruction = EF_U32(0x00418e38u + (uint32_t)((EF_S32(0x004194aau) >> 16) * 4));
}

/* 0xa9468, 40 bytes. Random 16-bit value times signed SI, divided by 65536
 * rounding toward zero (the SBB sequence). */
int32_t random_scaled(int16_t scale)
{
    int32_t product = (int32_t)((uint32_t)guest_read_selector_word() * (uint32_t)(int32_t)scale);
    return product / 65536;
}

/* 0xa98d0, 48 bytes. Latch several words and dwords after 0xa7bb0. */
void save_state_a98d0(void)
{
    latch_b3f50();
    EF_U16(0x004194beu) = g_parser_group_count;
    EF_U32(0x004191f4u) = g_parser_group_head;
    EF_U32(0x004191e0u) = EF_U32(0x004191f8u);
    EF_U32(0x004191e8u) = g_script_current_instruction;
}

/* 0xa9900, 43 bytes. Reverse of 0xa98d0 (without the 0xa7bb0 call). */
void restore_state_a9900(void)
{
    g_parser_group_count = EF_U16(0x004194beu);
    g_parser_group_head = EF_U32(0x004191f4u);
    EF_U32(0x004191f8u) = EF_U32(0x004191e0u);
    g_script_current_instruction = EF_U32(0x004191e8u);
}

/* 0xa9990, 47 bytes. Load the live words from a second saved set, then
 * tail-call 0xb3f50. */
uint32_t restore_state_a9990(void)
{
    g_parser_group_count = EF_U16(0x004194bcu);
    g_parser_group_head = EF_U32(0x004191d8u);
    EF_U32(0x004191f8u) = EF_U32(0x004191e4u);
    g_script_current_instruction = EF_U32(0x004191f0u);
    return get_global_b3f50();
}

/* 0xa9bbc, 17 bytes. When byte 0x1371ff is zero clear byte 0x1371ee. */
void clear_latch_if_idle(void)
{
    if (g_parser_state_1371ff == 0)
        g_menu_presentation_disabled = 0;
}

/* 0xa9bd0, 25 bytes. Byte 0x137200 = 1 when 0x1371ff is set, else byte 0x1371f8 = 1. */
void request_by_state(void)
{
    if (g_parser_state_1371ff != 0)
        g_parser_state_137200 = 1;
    else
        EF_U8(0x001371f8u) = 1;
}

/* 0xa9bec, 16 bytes. Clear byte 0x1371ee, then show the splash picture
 * NAME (EAX passes through to 0xf41dc). */
void clear_latch_and_notify(ef_addr32 name)
{
    g_menu_presentation_disabled = 0;
    show_splash_picture_f41dc(name);
}

/* 0xab0b0, 42 bytes. Two 0xa7a1c(EAX, ...) stack calls with record fields. */
void emit_record_pair_ab0b0(ef_addr32 target, ef_addr32 record)
{
    guest_fn_a7a1c(target, 2, record + 0xau);
    guest_fn_a7a1c(target, (uint32_t)(EF_S32(record + 6u) >> 16), EF_U32(record + 0xeu));
}

/* 0xab260, 42 bytes. As 0xab0b0 through 0xa79d4. */
void emit_record_pair_ab260(ef_addr32 target, ef_addr32 record)
{
    guest_fn_a79d4(target, 2, record + 0xau);
    guest_fn_a79d4(target, (uint32_t)(EF_S32(record + 6u) >> 16), EF_U32(record + 0xeu));
}

/* 0xb03e8, 26 bytes. Clear three words 0x13799e, 0x1379a0 and 0x1379a2. */
void clear_words_13799e(void)
{
    g_campaign_day = 0;
    g_campaign_hour = 0;
    g_campaign_minute = 0;
}

/* 0xb1814, 41 bytes. Free each node of the list at *head via 0xb17d4, then clear *head and *tail. */
void free_list_b1814(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b17d4(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb188c, 41 bytes. As 0xb1814 through 0xb1840. */
void free_list_b188c(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b1840(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb1974, 41 bytes. As 0xb1814 through 0xb1918. */
void free_list_b1974(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b1918(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb19e4, 41 bytes. As 0xb1814 through 0xb19a0. */
void free_list_b19e4(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b19a0(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb1ae4, 41 bytes. As 0xb1814 through 0xb1a68. */
void free_list_b1ae4(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 node = EF_U32(head);
    while (node != 0) {
        ef_addr32 next = EF_U32(node + 4u);
        guest_fn_b1a68(node);
        node = next;
    }
    EF_U32(head) = 0;
    EF_U32(tail) = 0;
}

/* 0xb2e64, 50 bytes. Count the 9-byte entries (pointer +0x4a, count word
 * +0x48) whose byte +3 is nonzero. */
uint32_t count_active_entries(ef_addr32 record)
{
    uint32_t count = 0;
    int16_t i = 0;
    if (EF_S16(record + 0x48u) > 0) {
        ef_addr32 entries = EF_U32(record + 0x4au);
        do {
            if (EF_U8(entries + (uint32_t)((int32_t)i * 9) + 3u) != 0)
                ++count;
            ++i;
        } while (i < EF_S16(record + 0x48u));
    }
    return count;
}

/* 0xb33ac, 22 bytes. Store the time (0xa4574) in 0x41f354 and return its ctime text. */
uint32_t latch_and_forward_b33ac(void)
{
    EF_U32(0x0041f354u) = guest_fn_a4574(0);
    return ctime_f9ecd(0x0041f354u);
}

/* 0xb4e48, 43 bytes. First index >= AX with a zero byte +3 in the 9-byte
 * entry table of EDX, or -1. */
int32_t find_free_entry(int16_t start, ef_addr32 record)
{
    int16_t i = start;
    if (i < EF_S16(record + 0x48u)) {
        ef_addr32 entries = EF_U32(record + 0x4au);
        do {
            if (EF_U8(entries + (uint32_t)((int32_t)i * 9) + 3u) == 0)
                return (int32_t)i;
            ++i;
        } while (i < EF_S16(record + 0x48u));
    }
    return -1;
}

/* 0xb549c, 49 bytes. q = AX / 8 truncated; 60 when q <= 0 else 60 / q. */
int32_t divisor_for_rate(int16_t rate)
{
    int16_t q = (int16_t)((int32_t)rate / 8);
    if (q <= 0)
        return 0x3c;
    return 0x3c / (int32_t)q;
}

/* 0xb5580, 34 bytes. Random 16-bit value modulo the signed high word of dword +0x1c. */
int32_t random_modulo_high_word(ef_addr32 record)
{
    int32_t modulus = EF_S32(record + 0x1cu) >> 16;
    return (int32_t)guest_read_selector_word() % modulus;
}

/* 0xb43f4, 47 bytes. Cross product EDX x EBX into EAX (three doubles each). */
void cross_product_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    const double *va = (const double *)ef_guest_memory_ptr(a);
    const double *vb = (const double *)ef_guest_memory_ptr(b);
    double *vo = (double *)ef_guest_memory_ptr(out);
    vo[0] = va[1] * vb[2] - va[2] * vb[1];
    vo[1] = va[2] * vb[0] - va[0] * vb[2];
    vo[2] = va[0] * vb[1] - va[1] * vb[0];
}

/* 0xb44d0, 25 bytes. out = a + b for three doubles (EDX + EBX into EAX). */
void add_vectors_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    const double *va = (const double *)ef_guest_memory_ptr(a);
    const double *vb = (const double *)ef_guest_memory_ptr(b);
    double *vo = (double *)ef_guest_memory_ptr(out);
    vo[0] = va[0] + vb[0];
    vo[1] = va[1] + vb[1];
    vo[2] = va[2] + vb[2];
}

/* 0xb44ec, 25 bytes. out = a - b for three doubles (EDX - EBX into EAX). */
void sub_vectors_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    const double *va = (const double *)ef_guest_memory_ptr(a);
    const double *vb = (const double *)ef_guest_memory_ptr(b);
    double *vo = (double *)ef_guest_memory_ptr(out);
    vo[0] = va[0] - vb[0];
    vo[1] = va[1] - vb[1];
    vo[2] = va[2] - vb[2];
}
