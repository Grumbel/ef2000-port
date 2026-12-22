/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Mission-file commands 0x51180-0x520b0, run by dispatch_command_50f54
 * through the command table at 0x127b34. Each command reads its
 * arguments with next_token_50d04 into the current word (0x1a5968) and
 * stores them in the mission state. Errors go to the message hook at
 * 0x132a74. Times are in 1/54 s ticks. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

#define g_message_hook       EF_U32(0x00132a74u)

#define WORD                 0x001a5968u  /* current script word */
#define LINE                 0x001a5986u  /* current script line */

#define TICKS_PER_SECOND     54

/* Stored and current file names. */
#define WAY_NAME             0x001a58b4u
#define STORED_WAY_NAME      0x001a594au
#define WORLD_NAME           0x001a58dcu
#define STORED_WORLD_NAME    0x001a590eu
#define TYPE_NAME            0x001a58c8u
#define STORED_TYPE_NAME     0x001a592cu
#define g_way_stored         EF_U8(0x00127d03u)
#define g_world_stored       EF_U8(0x00127d02u)
#define g_type_stored        EF_U8(0x00127d01u)

#define g_world_theatre      EF_U8(0x001a5a9cu)
#define g_start_landed       EF_U8(0x001a5a9du)
#define g_start_speed        EF_U32(0x0015b7c4u)

/* "storelastpos 1|2" and "storestart" positions, x/height/y. */
#define LAST_POSITION_1      0x001a5898u
#define LAST_POSITION_2      0x001a588cu
#define g_last_position_1_set EF_U8(0x00127d04u)
#define g_last_position_2_set EF_U8(0x00127d05u)
#define STORED_START         0x001a5880u

#define START_ANGLES         0x00127d3cu  /* three words */
#define STORED_ANGLES        0x001a5908u  /* three words */

/* Static shapes: 50 entries of 16 bytes. */
#define SHAPES               0x0019bc10u
#define g_shape_count        EF_S16(0x0019bf74u)
#define MAX_SHAPES           50

#define g_plane_index        EF_S16(0x001a5a84u)
#define g_target_count       EF_S16(0x001a5a86u)
#define TARGETS              0x0012b25cu  /* 26-byte entries */
#define TARGET_SIZE          26
#define MAX_TARGETS          9

/* Completion condition. */
#define g_complete_kind      EF_U8(0x001a5a90u)
#define g_complete_value     EF_U32(0x001a5a91u)
#define g_complete_text      EF_U32(0x001a5a95u)

/* Semaphore commands: 16 entries of 11 bytes. */
#define g_semaphore_count    EF_U8(0x001a5aa0u)
#define SEMAPHORES           0x001a57d0u
#define SEMAPHORE_SIZE       11
#define MAX_SEMAPHORE        15
#define g_global_semaphores  EF_U16(0x00159130u)

#define MAX_FLAK_AREAS       5

/* Timed messages: 10 entries of 9 bytes. */
#define g_message_count      EF_U8(0x001a5aa1u)
#define MESSAGES             0x001a5a28u
#define MESSAGE_SIZE         9
#define MAX_MESSAGES         10

#define TEXT_END             0x00185300u  /* "END_TEXT\r\n" */
#define TEXT_BUFFER_SIZE     200

enum {
    COMPLETE_ENEMY = 0,
    COMPLETE_ALLIED = 1,
    COMPLETE_ALL_TARGETS = 2,
    COMPLETE_TIMER = 3,
    COMPLETE_EMOBILE = 4,
    COMPLETE_PROTECT = 5
};

enum {
    THEATRE_SOMALIA = 0,
    THEATRE_COLUMBIA = 1,
    THEATRE_LIBYA = 2,
    THEATRE_YUGOSLAVIA = 3,
    THEATRE_SEAWORLD = 4
};

static void report(ef_addr32 message)
{
    guest_callptr1_x(g_message_hook, message);
}

static void report_word(ef_addr32 format)
{
    guest_callptr2_x(g_message_hook, format, WORD);
}

static void report_line(ef_addr32 format)
{
    guest_callptr2_x(g_message_hook, format, g_text_line_count);
}

static int word_is(ef_addr32 text)
{
    return (uint32_t)guest_strcmp(text, WORD) == 0;
}

static int32_t next_long(void)
{
    next_token_50d04();
    return parse_int_cc76d(WORD);
}

static int32_t next_int(void)
{
    next_token_50d04();
    return (int32_t)parse_int(WORD);
}

static void next_lower_word(void)
{
    next_token_50d04();
    transform_string_1a5968();
}

/* "storeway <file>": keep one waypoint file name for a later "overway". */
void store_way_51180(void)
{
    if (g_way_stored != 0)
        report(0x001851d8u);  /* "Can only store 1 WAY file" */
    g_way_stored = 1;
    next_token_50d04();
    copy_string_9d749(STORED_WAY_NAME, WORD);
}

/* "overway [<file>]": use the stored waypoint file, else the argument. */
void over_way_511b8(void)
{
    if (g_way_stored != 0) {
        copy_string_9d749(WAY_NAME, STORED_WAY_NAME);
        g_way_stored = 0;
    } else {
        next_token_50d04();
        copy_string_9d749(WAY_NAME, WORD);
    }
    g_mission_sections |= 0x01;
}

/* "way <file>" */
void way_511f8(void)
{
    next_token_50d04();
    copy_string_9d749(WAY_NAME, WORD);
    g_mission_sections |= 0x01;
}

/* "sprite_num <n>" */
void sprite_num_51218(void)
{
    EF_U16(0x001fcaf0u) = (uint16_t)next_int();
}

/* "storeworld <file>" */
void store_world_51230(void)
{
    if (g_world_stored != 0)
        report(0x00185204u);  /* "Can only store 1 WORLD file" */
    g_world_stored = 1;
    next_token_50d04();
    copy_string_9d749(STORED_WORLD_NAME, WORD);
}

/* "overworld [<file>]" */
void over_world_51268(void)
{
    if (g_world_stored != 0) {
        copy_string_9d749(WORLD_NAME, STORED_WORLD_NAME);
        g_world_stored = 0;
    } else {
        next_token_50d04();
        copy_string_9d749(WORLD_NAME, WORD);
    }
    g_mission_sections |= 0x02;
}

/* "world <name>": the name also selects the theatre. */
void world_512a8(void)
{
    next_token_50d04();
    copy_string_9d749(WORLD_NAME, WORD);
    if ((uint32_t)guest_strcmp(WORLD_NAME, 0x00185230u) == 0)  /* "columbia" */
        g_world_theatre = THEATRE_COLUMBIA;
    if ((uint32_t)guest_strcmp(WORLD_NAME, 0x0018523cu) == 0)  /* "somalia" */
        g_world_theatre = THEATRE_SOMALIA;
    if ((uint32_t)guest_strcmp(WORLD_NAME, 0x00185244u) == 0)  /* "libya" */
        g_world_theatre = THEATRE_LIBYA;
    if ((uint32_t)guest_strcmp(WORLD_NAME, 0x0018524cu) == 0)  /* "yugoslav" */
        g_world_theatre = THEATRE_YUGOSLAVIA;
    if ((uint32_t)guest_strcmp(WORLD_NAME, 0x00185258u) == 0)  /* "yugoslavia" */
        g_world_theatre = THEATRE_YUGOSLAVIA;
    if ((uint32_t)guest_strcmp(WORLD_NAME, 0x00185264u) == 0)  /* "seaworld" */
        g_world_theatre = THEATRE_SEAWORLD;
    g_mission_sections |= 0x02;
}

/* Append a static shape: <shape> <x> <y> <z> <heading in degrees>.
 * Positions are in whole map units when shifted is set. */
static void add_shape(int shifted)
{
    uint32_t shape;
    int32_t x, y, z, heading;
    ef_addr32 entry;

    if (g_shape_count >= MAX_SHAPES) {
        report(0x00185270u);  /* "NonMob list overflow" */
        return;
    }
    next_token_50d04();
    shape = call_9de08_9ddfc(WORD);
    x = next_long();
    y = next_long();
    z = next_long();
    heading = next_long();
    entry = SHAPES + (uint32_t)((int32_t)g_shape_count * 16);
    EF_U16(entry + 0x0eu) = (uint16_t)shape;
    if (shifted) {
        EF_U32(entry + 0x0u) = (uint32_t)x << 16;
        EF_U32(entry + 0x4u) = (uint32_t)y << 16;
        EF_U32(entry + 0x8u) = (uint32_t)z << 16;
    } else {
        EF_U32(entry + 0x0u) = (uint32_t)x;
        EF_U32(entry + 0x4u) = (uint32_t)y;
        EF_U32(entry + 0x8u) = (uint32_t)z;
    }
    EF_U16(entry + 0x0cu) = (uint16_t)((int32_t)((uint32_t)heading << 16) / 360);
    g_shape_count++;
}

/* "addshape <shape> <x> <y> <z> <heading>" */
void add_shape_51364(void)
{
    add_shape(1);
}

/* "xaddshape <shape> <x> <y> <z> <heading>" with exact positions. */
void add_exact_shape_51440(void)
{
    add_shape(0);
}

/* "storetype <file>" */
void store_type_51514(void)
{
    if (g_type_stored != 0)
        report(0x00185288u);  /* "Can only store 1 world TYPE" */
    g_type_stored = 1;
    next_token_50d04();
    copy_string_9d749(STORED_TYPE_NAME, WORD);
}

/* "overtype [<file>]" */
void over_type_5154c(void)
{
    if (g_type_stored != 0) {
        copy_string_9d749(TYPE_NAME, STORED_TYPE_NAME);
        g_type_stored = 0;
    } else {
        next_token_50d04();
        copy_string_9d749(TYPE_NAME, WORD);
    }
    g_mission_sections |= 0x04;
}

/* "type <file>" */
void type_5158c(void)
{
    next_token_50d04();
    copy_string_9d749(TYPE_NAME, WORD);
    g_mission_sections |= 0x04;
}

/* "start <x> <height>|landed <y>" */
void start_515ac(void)
{
    g_player_x = next_long();
    next_lower_word();
    if (word_is(0x001852b4u))  /* "landed" */
        g_start_landed = 1;
    else
        g_player_height = parse_int_cc76d(WORD);
    g_player_y = next_long();
    g_start_speed = 100;
    g_mission_sections |= 0x08;
}

static void restore_position(ef_addr32 position)
{
    g_player_x = (int32_t)EF_U32(position + 0u);
    g_player_height = (int32_t)EF_U32(position + 4u);
    g_player_y = (int32_t)EF_U32(position + 8u);
    g_mission_sections |= 0x08;
}

/* "overstart 1|2 <start arguments>": start at the stored last position,
 * or parse a "start" when none is stored. */
void over_start_51628(void)
{
    next_token_50d04();
    if (word_is(0x001852bcu)) {  /* "1" */
        if (g_last_position_1_set != 0) {
            restore_position(LAST_POSITION_1);
            g_last_position_1_set = 0;
            return;
        }
    } else if (word_is(0x001852c0u)) {  /* "2" */
        if (g_last_position_2_set != 0) {
            restore_position(LAST_POSITION_2);
            g_last_position_2_set = 0;
            return;
        }
    } else {
        report_word(0x001852c4u);  /* "Unknown stored position '%s' in OVERSTART." */
        return;
    }
    start_515ac();
}

/* "plane <n>": pick the player aircraft's two type words. */
void plane_516fc(void)
{
    int32_t plane = next_int();

    EF_U32(0x001a58f8u) = EF_U32(0x00127ce4u + (uint32_t)plane * 4u);
    EF_U32(0x001a58fcu) = EF_U32(0x00127cf0u + (uint32_t)plane * 4u);
    g_plane_index = (int16_t)(plane - 1);
}

/* "weapons <n>": the argument is read but the setting is always cleared. */
void weapons_51740(void)
{
    next_token_50d04();
    EF_U8(0x001a5aa2u) = 0;
}

/* Collect the following script lines up to "END_TEXT" into a new arena
 * string and return it. */
ef_addr32 read_text_51758(void)
{
    char text[TEXT_BUFFER_SIZE];
    ef_addr32 buffer = ef_guest_address(text);
    ef_addr32 copy;

    text[0] = 0;
    for (;;) {
        copy_next_text_line();
        if ((uint32_t)guest_strcmp(LINE, TEXT_END) == 0)
            break;
        strcat_9ca57(buffer, LINE);
    }
    copy = arena_take_e29e8(strlen_ds(buffer) + 1u);
    copy_string_9d749(copy, buffer);
    return copy;
}

/* "complete <kind> [<what> <value>] [text ... END_TEXT]" */
void complete_517b0(void)
{
    next_lower_word();
    if (word_is(0x0018530cu)) {  /* "enemy" */
        next_token_50d04();
        g_complete_kind = COMPLETE_ENEMY;
        g_complete_value = (uint32_t)next_long();
    } else if (word_is(0x00185314u)) {  /* "allied" */
        next_token_50d04();
        g_complete_kind = COMPLETE_ALLIED;
        g_complete_value = (uint32_t)next_long();
    } else if (word_is(0x0018531cu)) {  /* "all_targets" */
        g_complete_kind = COMPLETE_ALL_TARGETS;
    } else if (word_is(0x00184fe0u)) {  /* "timer" */
        g_complete_kind = COMPLETE_TIMER;
        next_token_50d04();
        g_complete_value = (uint32_t)(next_long() * TICKS_PER_SECOND);
    } else if (word_is(0x00185328u)) {  /* "emobile" */
        next_token_50d04();
        g_complete_kind = COMPLETE_EMOBILE;
        g_complete_value = (uint32_t)next_long();
    } else if (word_is(0x00185330u)) {  /* "protect" */
        next_token_50d04();
        g_complete_kind = COMPLETE_PROTECT;
        g_complete_value = (uint32_t)(next_long() * TICKS_PER_SECOND);
    } else {
        report_word(0x00185338u);  /* "Unknown complete parameter '%s'." */
    }
    next_lower_word();
    if (word_is(0x00185368u))  /* "text" */
        g_complete_text = read_text_51758();
    else
        g_complete_text = 0;
}

static void store_last_position(ef_addr32 position)
{
    EF_U32(position + 0u) = (uint32_t)g_player_x;
    EF_U32(position + 4u) = (uint32_t)(g_player_height - 100);
    EF_U32(position + 8u) = (uint32_t)g_player_y;
}

/* "storelastpos 1|2": keep the start position, 100 units higher. */
void store_last_position_51958(void)
{
    next_token_50d04();
    if (word_is(0x001852bcu)) {  /* "1" */
        store_last_position(LAST_POSITION_1);
        g_last_position_1_set = 1;
    } else if (word_is(0x001852c0u)) {  /* "2" */
        g_last_position_2_set = 1;
        store_last_position(LAST_POSITION_2);
    } else {
        report_word(0x00185370u);  /* "Unknown parameter in STORELASTPOS" */
    }
}

/* "angles <a> <b> <c>" */
void angles_519f0(void)
{
    EF_U16(START_ANGLES + 0u) = (uint16_t)next_int();
    EF_U16(START_ANGLES + 2u) = (uint16_t)next_int();
    EF_U16(START_ANGLES + 4u) = (uint16_t)next_int();
}

/* Convert a speed to the flight model's units. */
void set_start_speed_53248(int16_t speed)
{
    EF_F32(0x00127d88u) = (float)speed * EF_F32(0x00185b2cu) * EF_F32(0x00185b30u) *
                          EF_F32(0x00185b34u);
}

/* "speed <n>" */
void speed_51a30(void)
{
    set_start_speed_53248((int16_t)next_int());
}

/* "setidnum <n>" */
void set_id_number_51a48(void)
{
    EF_U16(0x001a5a8cu) = (uint16_t)next_int();
}

/* "setmobileid <n>" */
void set_mobile_id_51a60(void)
{
    EF_U16(0x001a5a8au) = (uint16_t)next_int();
}

/* "countdown <seconds>" */
void countdown_51a78(void)
{
    EF_U32(0x001a35acu) = (uint32_t)(next_long() * TICKS_PER_SECOND);
}

/* "targ <n> <x> <y> [countdown <seconds>] [text ... END_TEXT]": targets
 * are numbered in order from 1. */
void target_51aa0(void)
{
    ef_addr32 entry;

    if (g_target_count == MAX_TARGETS)
        report(0x001853a8u);  /* "Max number of targets exceeded." */
    if ((int32_t)g_target_count != (int32_t)(int16_t)next_int() - 1)
        report(0x001853d8u);  /* "Targets are not in order." */
    entry = TARGETS + (uint32_t)((int32_t)g_target_count * TARGET_SIZE);
    EF_U32(entry + 0x00u) = ((uint32_t)next_long() << 11) + 0x400u;
    entry = TARGETS + (uint32_t)((int32_t)g_target_count * TARGET_SIZE);
    EF_U32(entry + 0x08u) = ((uint32_t)next_long() << 11) + 0x400u;
    EF_U32(entry + 0x04u) = 0;
    EF_U32(entry + 0x12u) = 0xffffffffu;
    EF_U16(entry + 0x0cu) = 0xfffeu;
    next_lower_word();
    if (word_is(0x00185014u)) {  /* "countdown" */
        int32_t countdown = next_long() * TICKS_PER_SECOND;

        entry = TARGETS + (uint32_t)((int32_t)g_target_count * TARGET_SIZE);
        EF_U32(entry + 0x12u) = (uint32_t)countdown;
        next_lower_word();
    }
    if (word_is(0x00185368u)) {  /* "text" */
        ef_addr32 text = read_text_51758();

        entry = TARGETS + (uint32_t)((int32_t)g_target_count * TARGET_SIZE);
        EF_U32(entry + 0x16u) = text;
    } else {
        entry = TARGETS + (uint32_t)((int32_t)g_target_count * TARGET_SIZE);
        EF_U32(entry + 0x16u) = 0;
    }
    g_target_count++;
}

/* "storestart <x> <height> <y>" */
void store_start_51c48(void)
{
    EF_U32(STORED_START + 0u) = (uint32_t)next_long();
    EF_U32(STORED_START + 4u) = (uint32_t)next_long();
    EF_U32(STORED_START + 8u) = (uint32_t)next_long();
}

/* "storeangles <a> <b> <c>" */
void store_angles_51c88(void)
{
    EF_U16(STORED_ANGLES + 0u) = (uint16_t)next_int();
    EF_U16(STORED_ANGLES + 2u) = (uint16_t)next_int();
    EF_U16(STORED_ANGLES + 4u) = (uint16_t)next_int();
}

/* "restorestart" */
void restore_start_51cc8(void)
{
    restore_position(STORED_START);
}

/* "restoreangles" */
void restore_angles_51cf0(void)
{
    EF_U16(START_ANGLES + 0u) = EF_U16(STORED_ANGLES + 0u);
    EF_U16(START_ANGLES + 2u) = EF_U16(STORED_ANGLES + 2u);
    EF_U16(START_ANGLES + 4u) = EF_U16(STORED_ANGLES + 4u);
}

/* "timer <n>" */
void timer_51d18(void)
{
    EF_U32(0x001a58a8u) = (uint32_t)next_long();
}

static ef_addr32 semaphore_entry(void)
{
    return SEMAPHORES + (uint32_t)g_semaphore_count * SEMAPHORE_SIZE;
}

/* "setbob [time <seconds>] <a> <b> <c>" */
void set_bob_semaphore_51d30(void)
{
    if (g_semaphore_count > MAX_SEMAPHORE)
        report(0x00185404u);  /* "Can only have 16 bobsem commands" */
    next_lower_word();
    if (word_is(0x0018544cu)) {  /* "time" */
        int32_t time = next_long() * TICKS_PER_SECOND;

        EF_U32(semaphore_entry() + 3u) = (uint32_t)time;
        next_token_50d04();
    } else {
        EF_U32(semaphore_entry() + 3u) = 0;
    }
    {
        uint8_t value = (uint8_t)parse_int(WORD);
        EF_U8(semaphore_entry() + 0u) = value;
    }
    {
        uint8_t value = (uint8_t)next_int();
        EF_U8(semaphore_entry() + 1u) = value;
    }
    {
        uint8_t value = (uint8_t)next_int();
        ef_addr32 entry = semaphore_entry();

        EF_U8(entry + 2u) = value;
        EF_U8(entry + 9u) = 0;
        EF_U8(entry + 10u) = 0;
    }
    g_semaphore_count++;
}

/* "setglob time <seconds> <bit>" queues a global semaphore bit;
 * "setglob <bit>" sets it now. */
void set_global_semaphore_51e6c(void)
{
    next_lower_word();
    if (word_is(0x0018544cu)) {  /* "time" */
        int32_t time;
        uint8_t bit;
        ef_addr32 entry;

        if (g_semaphore_count > MAX_SEMAPHORE)
            report(0x00185454u);  /* "Can only have 16 bob/global sem commands!" */
        time = next_long() * TICKS_PER_SECOND;
        EF_U32(semaphore_entry() + 3u) = (uint32_t)time;
        bit = (uint8_t)next_int();
        entry = semaphore_entry();
        EF_U8(entry + 10u) = 1;
        EF_U8(entry + 0u) = (uint8_t)(1u << (bit & 31u));
        g_semaphore_count++;
    } else {
        uint8_t bit = (uint8_t)parse_int(WORD);

        g_global_semaphores |= (uint16_t)(1u << (bit & 31u));
    }
}

/* "worldexit" */
void world_exit_51f58(void)
{
    EF_U8(0x001a5a9fu) = 1;
}

/* "default_weapons" */
void default_weapons_51f60(void)
{
    EF_U8(0x001a5a9eu) = 1;
}

/* "flak <x0> <y0> <x1> <y1>": add a flak area to the table at
 * g_secondary_parser_text. */
void flak_51f68(void)
{
    int32_t value;

    if (g_burst_zone_count >= MAX_FLAK_AREAS)
        report_line(0x00185490u);  /* "Number of flak areas exceeded on line %i" */
    value = next_long();
    EF_U32(g_secondary_parser_text + (uint32_t)((int32_t)g_burst_zone_count * 16)) = (uint32_t)value;
    value = next_long();
    EF_U32(g_secondary_parser_text + (uint32_t)((int32_t)g_burst_zone_count * 16) + 4u) = (uint32_t)value;
    value = next_long();
    EF_U32(g_secondary_parser_text + (uint32_t)((int32_t)g_burst_zone_count * 16) + 8u) = (uint32_t)value;
    value = next_long();
    EF_U32(g_secondary_parser_text + (uint32_t)((int32_t)g_burst_zone_count * 16) + 12u) = (uint32_t)value;
    g_burst_zone_count++;
}

/* "message <seconds> <text lines> END_TEXT" */
void message_5202c(void)
{
    int32_t time;
    ef_addr32 text;
    ef_addr32 entry;

    if (g_message_count == MAX_MESSAGES)
        report_line(0x001854c8u);  /* "Too many mesages already (line %i)" */
    time = next_long() * TICKS_PER_SECOND;
    EF_U32(MESSAGES + (uint32_t)g_message_count * MESSAGE_SIZE) = (uint32_t)time;
    text = read_text_51758();
    entry = MESSAGES + (uint32_t)g_message_count * MESSAGE_SIZE;
    EF_U32(entry + 4u) = text;
    EF_U8(entry + 8u) = 0;
    g_message_count++;
}

/* "settime <hours> <minutes> <seconds>" */
void set_time_520b0(void)
{
    EF_U32(0x001a5900u) = (uint32_t)(next_long() * 60 * 60 * TICKS_PER_SECOND);
    EF_U32(0x001a5900u) += (uint32_t)(next_long() * 60 * TICKS_PER_SECOND);
    EF_U32(0x001a5900u) += (uint32_t)(next_long() * TICKS_PER_SECOND);
}

/* "setcruise": accepted and ignored. */
void set_cruise_52160(void)
{
}
