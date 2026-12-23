/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* X-32 guest addresses, not pointers into the host process. */
enum {
    parser_cursor = 0x00121ea8,
    parser_error_context = 0x00121eac,
    parser_input = 0x001976b0,
    parser_token = 0x00197abe,
    parser_enum_table = 0x00132f5c,
    parser_active_buffer = 0x001379c4
};

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

static uint16_t read16(ef_addr32 address)
{
    return (uint16_t)((uint16_t)read8(address) | ((uint16_t)read8(address + 1u) << 8));
}

static ef_addr32 read32(ef_addr32 address)
{
    return (ef_addr32)read16(address) | ((ef_addr32)read16(address + 2u) << 16);
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

static void write16(ef_addr32 address, uint16_t value)
{
    write8(address, (uint8_t)value);
    write8(address + 1u, (uint8_t)(value >> 8));
}

static void write32(ef_addr32 address, ef_addr32 value)
{
    write16(address, (uint16_t)value);
    write16(address + 2u, (uint16_t)(value >> 16));
}

/* 0xe710: release an optional +0x0a child, then the root; re-read the
 * root after the first callback because the original does so. */
void release_parser_buffers(void)
{
    ef_addr32 root = read32(parser_active_buffer);
    if (root == 0) { return; }
    ef_addr32 child = read32(root + 0x0au);
    if (child != 0) { guest_release_parser_buffer(child); }
    guest_release_parser_buffer(read32(parser_active_buffer));
    write32(parser_active_buffer, 0);
}

/* 0xe7dc: copies the initializer byte (not necessarily a NUL) into
 * the first input and token slots, zeroing the counters and cursor. */
void initialize_parser_records(void)
{
    uint8_t initializer = read8(0x00180c08);
    write32(0x00121eb4, 0);
    write32(0x00121eb0, 0);
    write32(parser_error_context, 0);
    write8(parser_input, initializer);
    write8(parser_token, initializer);
    write16(parser_cursor, 0);
}

/* 0xe89c: skip spaces/tabs, read a quoted or comma/whitespace-delimited
 * token, then write NUL and the low-16-bit input cursor. Only 80 source
 * bytes fit; a truncated token deliberately leaves the cursor mid-token.
 * All non-EAX general registers are preserved, including the caller's ECX
 * output pointer during mission configuration loading. */
uint32_t read_parser_token(void)
{
    uint16_t cursor = read16(parser_cursor);
    uint32_t count = 0;
    uint8_t ch;
    while ((ch = read8(parser_input + (uint32_t)(int16_t)cursor)) == ' ' || ch == '\t') {
        ++cursor;
    }
    if (ch == '"') {
        ++cursor;
        for (;;) {
            ch = read8(parser_input + (uint32_t)(int16_t)cursor);
            if (ch == '"' || ch == 0 || count >= 0x50u) { break; }
            write8(parser_token + count++, ch);
            ++cursor;
        }
        if (read8(parser_input + (uint32_t)(int16_t)cursor) == '"') { ++cursor; }
    } else {
        for (;;) {
            ch = read8(parser_input + (uint32_t)(int16_t)cursor);
            if (ch == ' ' || ch == '\t' || ch == 0 || ch == ',' || count >= 0x50u) {
                break;
            }
            write8(parser_token + count++, ch);
            ++cursor;
        }
    }
    write8(parser_token + count, 0);
    write16(parser_cursor, cursor);
    return count;
}

/* 0xe980: decimal/float conversion remains an original guest dependency. */
uint32_t read_parser_decimal(void)
{
    read_parser_token();
    return guest_convert_parser_decimal(parser_token);
}

/* 0xe95c: a missing token yields -1; otherwise the original integer
 * conversion is a tail jump and owns the return value. */
int32_t read_parser_integer(void)
{
    read_parser_token();
    if (guest_string_length(parser_token) == 0) { return -1; }
    return guest_convert_parser_integer(parser_token);
}

/* 0xe990: allocate strlen+1 bytes via the game's indirect allocator,
 * then copy the token into the resulting guest buffer. */
ef_addr32 duplicate_parser_token(void)
{
    read_parser_token();
    uint32_t bytes = guest_string_length(parser_token) + 1u;
    ef_addr32 result = guest_allocate_parser_text(bytes, parser_token);
    guest_string_copy(result, parser_token);
    return result;
}

/* 0xe9bc: 11 enum names, compare-zero means found. On exhaustion,
 * call the original indirect diagnostic with the three source arguments. */
uint32_t read_parser_enum(void)
{
    read_parser_token();
    for (uint32_t i = 0; i < 11u; ++i) {
        if (guest_compare_parser_token(parser_token, read32(parser_enum_table + i * 4u)) == 0) {
            return i;
        }
    }
    guest_report_parser_enum_error(0x00180c48, parser_token, read32(parser_error_context));
    return 0;
}

/* 0xee5c: skip the record label, then three guest decimal conversions and three integer
 * conversions, with word truncation at +0x0c/+0x0e/+0x10. */
uint32_t read_parser_six_field_record(ef_addr32 destination)
{
    read_parser_token();
    write32(destination, read_parser_decimal());
    write32(destination + 4u, read_parser_decimal());
    write32(destination + 8u, read_parser_decimal());
    write16(destination + 0x0cu, (uint16_t)read_parser_integer());
    write16(destination + 0x0eu, (uint16_t)read_parser_integer());
    write16(destination + 0x10u, (uint16_t)read_parser_integer());
    return 1;
}

/* 0xed80, 137 bytes. Read one record from the input stream into the 0x1c-byte record at dest. */
uint32_t read_record_ed80(ef_addr32 dest)
{
    ef_mission_waypoint *waypoint = ef_guest_memory_ptr(dest);

    guest_fn_e810();
    guest_fn_e89c();
    guest_fn_e89c();
    waypoint->x = read_parser_decimal();
    waypoint->y = read_parser_decimal();
    waypoint->height = (int16_t)read_parser_decimal();
    waypoint->offset_x = (int16_t)read_parser_integer();
    waypoint->offset_y = (int16_t)read_parser_integer();
    waypoint->action = (uint8_t)read_parser_enum_19_names();
    waypoint->hour = (int16_t)read_parser_integer();
    waypoint->minute = (int16_t)read_parser_integer();
    waypoint->second = (int16_t)read_parser_integer();
    if (waypoint->height > 1000)
        waypoint->height = (int16_t)(waypoint->height / 100);
    return 1;
}

/* 0xef5c, 58 bytes. Fill four dwords with 21-bit values scaled by 2^11. */
uint32_t fill_random_ef5c(ef_addr32 destination)
{
    guest_fn_e810();
    EF_U32(destination) = (uint32_t)read_parser_integer() << 11;
    EF_U32(destination + 4u) = (uint32_t)read_parser_integer() << 11;
    EF_U32(destination + 8u) = (uint32_t)read_parser_integer() << 11;
    EF_U32(destination + 0xcu) = (uint32_t)read_parser_integer() << 11;
    return 1;
}

/* 0xf038, 83 bytes. Read a count and that many 17-byte parser records. */
uint32_t read_record_list_f038(ef_addr32 list)
{
    int16_t count;
    int16_t i = 0;

    read_parser_line();
    read_parser_token();
    count = (int16_t)read_parser_integer();
    EF_U16(list) = (uint16_t)count;
    EF_U32(list + 2u) = guest_allocate_parser_text((uint32_t)((int32_t)count * 17), 0);
    if ((int16_t)EF_U16(list) > 0) {
        do {
            ef_addr32 entry = EF_U32(list + 2u) + (uint32_t)((int32_t)i * 0x11);

            i++;
            guest_fn_efe8(entry);
        } while (i < (int16_t)EF_U16(list));
    }
    return 1;
}

/* 0xf08c, 95 bytes. Read a count and that many 6-byte groups of 17-byte parser records. */
uint32_t read_group_list_f08c(ef_addr32 list)
{
    int16_t count;
    int16_t i = 0;

    read_parser_line();
    read_parser_token();
    read_parser_token();
    count = (int16_t)read_parser_integer();
    EF_U16(list + 1u) = (uint16_t)count;
    EF_U32(list + 3u) = guest_allocate_parser_text((uint32_t)((int32_t)count * 6), 0);
    if ((int16_t)EF_U16(list + 1u) > 0) {
        do {
            ef_addr32 entry = EF_U32(list + 3u) + (uint32_t)((int32_t)i * 6);

            i++;
            read_record_list_f038(entry);
        } while (i < (int16_t)EF_U16(list + 1u));
    }
    return 1;
}

/* 0xf198, 199 bytes. Read a 14-byte header and its list of 44-byte records. */
uint32_t read_header_list_f198(void)
{
    ef_addr32 header;
    int16_t i = 0;

    read_parser_line();
    read_parser_token();
    header = guest_allocate_parser_text(0xe, 0);
    g_current_mission = header;
    EF_U16(g_current_mission) = (uint16_t)read_parser_integer();
    EF_U16(g_current_mission + 2u) = (uint16_t)read_parser_integer();
    EF_U16(g_current_mission + 4u) = (uint16_t)read_parser_integer();
    EF_U16(g_current_mission + 6u) = (uint16_t)read_parser_integer();
    header = g_current_mission;
    EF_U16(header + 8u) = (uint16_t)read_parser_integer();
    if ((int16_t)EF_U16(header + 4u) > 0) {
        int32_t count = (int32_t)EF_U32(header + 2u) >> 16;

        EF_U32(g_current_mission + 0xau) = guest_allocate_parser_text((uint32_t)(count * 44), 0);
    } else {
        EF_U32(header + 0xau) = 0;
    }
    while (i < (int16_t)EF_U16(g_current_mission + 4u)) {
        ef_addr32 entry = EF_U32(g_current_mission + 0xau) + (uint32_t)((int32_t)i * 0x2c);

        i++;
        read_record_f13c(entry);
    }
    return 1;
}

/* 0x105a4, 141 bytes. Read four numbers from a parser file into the given words. */
uint32_t read_four_words_105a4(ef_addr32 first, ef_addr32 second, ef_addr32 third, ef_addr32 fourth,
                               ef_addr32 stack_name)
{
    if (guest_callptr_eax_ret_x(g_resource_size_hook, stack_name) == 0)
        guest_fatal_arg(0x00181594u, stack_name);
    g_campaign_variable_handle = guest_fn_9ccb8(stack_name);
    if (g_campaign_variable_handle == 0xffffffffu)
        guest_fatal_arg(0x001815c0u, stack_name);
    initialize_parser_records();
    guest_fn_e810();
    guest_fn_e810();
    guest_fn_e89c();
    EF_U16(first) = (uint16_t)read_parser_integer();
    EF_U16(second) = (uint16_t)read_parser_integer();
    EF_U16(third) = (uint16_t)read_parser_integer();
    EF_U16(fourth) = (uint16_t)read_parser_integer();
    guest_fn_9ce84(g_campaign_variable_handle);
    return 1;
}

/* 0xe764, 15 bytes. Allocate a zeroed block, using cfg_read as its failure
 * diagnostic. The allocator takes two caller-cleaned stack arguments. */
ef_addr32 log_alloc_e764(uint32_t a)
{
    return guest_fn_cc6c0_x(a, 0x00180bfcu);
}

/* 0xe774, 104 bytes. Read one character from the 0x100-byte buffer at
 * 0x197b0f, refilling it from the open parser file; carriage returns are
 * skipped and 0x1a (end of file) becomes 0. */
uint8_t read_buffered_char(void)
{
    uint32_t position = g_parser_input_offset;
    uint8_t c;
    for (;;) {
        if ((int32_t)position >= (int32_t)g_parser_input_length) {
            uint32_t got;
            g_parser_input_offset = 0;
            got = guest_fn_9cde8(0x00197b0fu, 0x100u, g_campaign_variable_handle);
            position = g_parser_input_offset;
            g_parser_input_length = got;
            if (got == 0)
                EF_U8(0x00197b0fu) = 0;
        }
        c = EF_U8(0x00197b0fu + position);
        ++position;
        if (c != 0x0d)
            break;
    }
    if (c == 0x1a)
        c = 0;
    g_parser_input_offset = position;
    return c;
}

/* 0xee0c, 77 bytes. Read a record through the 0xe95c byte/word readers. */
uint32_t read_record_ee0c(ef_addr32 record)
{
    ef_campaign_slot *slot = ef_guest_memory_ptr(record);

    guest_fn_e810();
    guest_fn_e89c();
    slot->day = (uint8_t)read_parser_integer();
    slot->hour = (uint8_t)read_parser_integer();
    slot->minute = (uint8_t)read_parser_integer();
    slot->action = (uint8_t)read_parser_enum_19_names();
    slot->mission_type = (uint8_t)read_parser_enum_30_names();
    slot->mission = (int16_t)read_parser_integer();
    slot->flight = (int16_t)read_parser_integer();
    return 1;
}

/* 0xeefc, 94 bytes. */
uint32_t read_record_eefc(ef_addr32 record)
{
    guest_fn_e810();
    guest_fn_e89c();
    guest_fn_e89c();
    EF_PART(record)->kind = (uint8_t)read_parser_enum_106_names();
    EF_PART(record)->name = duplicate_parser_token();
    EF_PART(record)->x = (uint16_t)read_parser_integer();
    EF_PART(record)->y = (uint16_t)read_parser_integer();
    EF_PART(record)->height = (uint16_t)read_parser_integer();
    EF_PART(record)->reserved_d = (uint16_t)read_parser_integer();
    EF_PART(record)->reserved_f = (uint16_t)read_parser_integer();
    EF_PART(record)->heading = (uint16_t)read_parser_integer();
    return 1;
}

/* 0xefe8, 79 bytes. */
uint32_t read_record_efe8(ef_addr32 record)
{
    guest_fn_e810();
    guest_fn_e89c();
    EF_U32(record) = read_parser_decimal();
    EF_U32(record + 4u) = read_parser_decimal();
    EF_U16(record + 8u) = (uint16_t)read_parser_integer();
    EF_U16(record + 0xau) = (uint16_t)read_parser_integer();
    EF_U16(record + 0xcu) = (uint16_t)read_parser_integer();
    EF_U16(record + 0xeu) = (uint16_t)read_parser_integer();
    EF_U8(record + 0x10u) = (uint8_t)parse_enum_ef98();
    return 1;
}

/* 0xf13c, 91 bytes. */
void read_record_f13c(ef_addr32 record)
{
    guest_fn_e810();
    guest_fn_e89c();
    EF_U8(record) = (uint8_t)parse_enum_f0ec();
    if (EF_U8(record) == 4) {
        int16_t i;
        for (i = 0; i < 0x15; ++i)
            EF_U16(record + (uint32_t)(int32_t)i * 2u + 1u) = (uint16_t)read_parser_integer();
    } else {
        EF_U16(record + 1u) = (uint16_t)read_parser_integer();
        EF_U16(record + 3u) = (uint16_t)read_parser_integer();
        EF_U16(record + 5u) = (uint16_t)read_parser_integer();
    }
    EF_U8(record + 0x2bu) = 0;
}
