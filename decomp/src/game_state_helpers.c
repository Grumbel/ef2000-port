/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Game-state helpers from the low code range (0xb04..0x1d3c4). */

/* 0xb04, 72 bytes. */
void init_far_stub_b04(void)
{
    uint32_t block;
    uint32_t selector;
    ef_addr32 stub;
    EF_U32(0x00120d24u) = guest_fn_a60();
    EF_U32(0x0019613cu) = guest_fn_510(6);
    selector = guest_fn_604_x(EF_U32(0x0019613cu));
    block = EF_U32(0x00120d24u);
    guest_fn_a9c(block, selector);
    stub = EF_U32(0x0019613cu);
    EF_U8(stub) = 0x9au;
    EF_U8(stub + 5u) = 0xcfu;
    guest_fn_9c3cf(0xad8u);
}

/* 0xd08, 93 bytes. Select a record address by kind. */
ef_addr32 record_for_kind(int32_t kind)
{
    switch (kind) {
    case 0: return 0x0017f1c8u;
    case 6: return 0x0017f1d4u;
    case 9: return 0x0017f1e4u;
    case 10: return 0x0017f200u;
    case 11: return 0x0017f20cu;
    case 12: return 0x0017f220u;
    case 13: return 0x0017f22cu;
    case 14: return 0x0017f248u;
    default: return 0x0017f254u;
    }
}

/* 0x1ef8, 108 bytes. Every second call pick a byte from tables 0x1961f8 (stride 51) or 0x196191 (stride 52)
 * and store 0xf60 of it in byte 0x197086. */
void tick_selector_1ef8(void)
{
    uint32_t index;
    uint32_t value;
    g_aid_tick_divider = (uint8_t)(g_aid_tick_divider + 1u);
    if (g_aid_tick_divider < 2u)
        return;
    index = g_aid_rule_set;
    g_aid_tick_divider = 0;
    if (index != 0xffu) {
        value = EF_U8(0x001961f8u + index * 51u);
    } else {
        value = EF_U8(0x00196191u + (uint32_t)g_aid_alternative_set * 52u);
    }
    g_aid_rule_row = (uint8_t)random_modulo(value & 0xffu);
}

/* 0x3cf0, 129 bytes. Reset the selection state from the record at dword 0x197061. */
void reset_selection_3cf0(void)
{
    ef_addr32 record;
    g_aid_selector_ticks = 0;
    g_aid_subject_kind = 1;
    g_aid_reset_pending = 0;
    record = g_aid_player;
    g_aid_subject = record;
    copy_string_9d749(0x00196ffbu, EF_U32(0x00132d34u + (uint32_t)EF_U8(record + 0xe9u) * 4u));
    g_aid_selector_interval = 0x12c;
    g_aid_object_kind = 0;
    g_aid_object = 0;
    g_aid_rule = 0xffu;
    EF_U8(0x0019702du) = EF_U8(0x0017f5f8u);
    set_general_view_2fbc4(0x0017f630u);
}

/* 0x4bf8, 87 bytes. */
void select_entry_4bf8(void)
{
    int32_t index;
    ef_addr32 slot;
    guest_fn_e710();
    index = g_arcade_mission - 1;
    copy_string_9d749(0x00125828u, (uint32_t)index * 76u + g_difficulty_row_pool + 0x3au);
    guest_fn_45a4();
    slot = lookup_key_a7ec4(0x0017f6ccu);
    EF_U32(slot) = g_marker_selection_value;
    guest_fn_aca88();
}

/* 0x5f60, 120 bytes. Initialisation sequence. */
void init_sequence_5f60(void)
{
    fill_sine_table_5f944();
    initialize_runtime_probe_latch();
    reinitialize_runtime_slots();
    init_free_list_64fa4();
    reset_target_state_65960();
    reset_menu_page_5f634();
    reset_scroll_state_1f960();
    load_resource_1f0c8();
    notify_selected_object();
    g_pilot_aids_enabled = 1;
    g_tactical_overlay_enabled = 0;
    set_indicator_5f8d4(1);
    g_cockpit_mode_initialized = 0;
    clear_command_state_6bf4();
    update_flag_6b1c();
    copy_pending_name_6b50();
    refresh_all_event_slots();
    draw_label_entries_150d4();
    g_info_percent = 0;
    g_watched_unit_matches_grid = 0;
}

/* 0x6acc, 78 bytes. Category of an object from the byte at +0xe9: 1 (<=0xf), 2 (0x10..0x15), 3 (0x20..0x21), 4 (0x22..0x24). */
uint8_t object_category(ef_addr32 object)
{
    uint32_t type;
    if (object == 0)
        return 0;
    type = EF_U8(object + 0xe9u);
    if (type <= 0x0fu)
        return 1;
    if (type >= 0x10u && type <= 0x15u)
        return 2;
    if (type >= 0x20u && type <= 0x21u)
        return 3;
    if (type >= 0x22u && type <= 0x24u)
        return 4;
    return 0;
}

/* 0x6e18, 89 bytes. */
void reset_slots_6e18(void)
{
    uint8_t count = g_tracked_pair_capacity;
    uint8_t i;
    g_tracked_pair_count = 0;
    EF_U8(0x00121e54u) = 1;
    alloc_zero_5x_6df0(count);
    count = g_tracked_pair_capacity;
    for (i = 0; i < count; ++i) {
        ef_addr32 slot = g_tracked_pairs + (uint32_t)i * 5u;
        EF_U16(slot + 1u) = 0xffu;
        EF_U16(slot + 3u) = 0;
    }
    g_tracked_pair_capacity = count;
}

/* 0x90c0, 83 bytes. */
void update_unit_90c0(int16_t index)
{
    ef_flight_group *record;
    uint32_t type;
    if ((uint8_t)grid_is_current_or_external(index) != 0)
        g_time_skip_blocked = 1;
    record = EF_FLIGHT_GROUP(index);
    type = (uint32_t)record->aircraft * 0xe5u;
    if (EF_U8(0x001285a1u + type) != 0) {
        run_unit_slots_8f9c((int32_t)index);
        return;
    }
    assign_table_slot_8fe4((int32_t)index, record->base);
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
    guest_fn_e810();
    guest_fn_e89c();
    EF_U8(record) = (uint8_t)read_parser_integer();
    EF_U8(record + 1u) = (uint8_t)read_parser_integer();
    EF_U8(record + 2u) = (uint8_t)read_parser_integer();
    EF_U8(record + 3u) = (uint8_t)read_parser_enum_19_names();
    EF_U8(record + 4u) = (uint8_t)read_parser_enum_30_names();
    EF_U16(record + 5u) = (uint16_t)read_parser_integer();
    EF_U16(record + 7u) = (uint16_t)read_parser_integer();
    return 1;
}

/* 0xeefc, 94 bytes. */
uint32_t read_record_eefc(ef_addr32 record)
{
    guest_fn_e810();
    guest_fn_e89c();
    guest_fn_e89c();
    EF_U8(record) = (uint8_t)read_parser_enum_106_names();
    EF_U32(record + 1u) = duplicate_parser_token();
    EF_U16(record + 7u) = (uint16_t)read_parser_integer();
    EF_U16(record + 9u) = (uint16_t)read_parser_integer();
    EF_U16(record + 0xbu) = (uint16_t)read_parser_integer();
    EF_U16(record + 0xdu) = (uint16_t)read_parser_integer();
    EF_U16(record + 0xfu) = (uint16_t)read_parser_integer();
    EF_U16(record + 0x11u) = (uint16_t)read_parser_integer();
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

/* 0x117d4, 75 bytes. Is there an entry (0x2c bytes each, count word +4, array dword +0xa) with byte 0 clear
 * and byte +0x2b not 100? */
uint8_t has_free_entry_117d4(void)
{
    ef_addr32 table = g_current_mission;
    uint8_t result = 0;
    if (table == 0)
        return 0;
    {
        int16_t i;
        for (i = 0; i < (int16_t)EF_U16(table + 4u); ++i) {
            ef_addr32 entry = EF_U32(table + 0xau) + (uint32_t)(int32_t)i * 0x2cu;
            if (EF_U8(entry) == 0 && EF_U8(entry + 0x2bu) != 100u) {
                result = 1;
                break;
            }
        }
    }
    g_current_mission = table;
    return result;
}

/* 0x12ec8, 80 bytes. Mirror byte 0x123790 with the flag at 0x121fb4 + 29*index. */
void sync_flag_12ec8(void)
{
#if defined(__WATCOMC__)
    int32_t index = *(volatile const int32_t *)(uintptr_t)0x0012287eu >> 16;
    volatile uint8_t *record = (volatile uint8_t *)(uintptr_t)
        (0x00121fb4u + (uint32_t)index * 29u);
    volatile uint8_t *mirror = (volatile uint8_t *)(uintptr_t)0x00123790u;
    if (*(volatile const uint8_t *)(uintptr_t)0x00122882u == 0) {
        *mirror = *record;
    } else {
        *mirror = 1;
        *record = 1;
    }
#else
    int32_t index = (int16_t)g_current_button;
    uint32_t address = 0x00121fb4u + (uint32_t)index * 29u;
    if (g_runtime_reinitializing_slots == 0) {
        g_left_display_enabled = EF_U8(address);
    } else {
        g_left_display_enabled = 1;
        EF_U8(address) = 1;
    }
#endif
}

/* 0x169b4, 79 bytes. */
uint32_t unit_in_state_169b4(int32_t index)
{
    uint8_t state = EF_FLIGHT_GROUP(index)->mission;
    if ((uint16_t)unit_active_16984(index) == 0)
        return 0;
    if (state == EF_FLIGHT_MISSION_PATROL)
        return 1;
    return state == EF_FLIGHT_MISSION_SCRAMBLE || state == EF_FLIGHT_MISSION_ESCORT || state == EF_FLIGHT_MISSION_SEARCH_AND_DESTROY || state == EF_FLIGHT_MISSION_WILD_WEASEL || state == EF_FLIGHT_MISSION_ECM_ESCORT || state == EF_FLIGHT_MISSION_HUNT_SUPPORT;
}

/* 0x16ab4, 87 bytes. Active record whose kind byte +0x1c is one of a fixed set. */
uint32_t record_kind_matches_16ab4(uint32_t index)
{
    ef_addr32 record = g_ground_sites + index * 69u;
    uint8_t kind;
    if (EF_U8(record + 0x13u) == 0)
        return 0;
    kind = EF_U8(record + 0x1cu);
    if (kind == 8 || kind == 0x0e || kind == 0x11 || kind == 0x16 || kind == 0x17 || kind == 0x1a)
        return 1;
    return kind >= 0x21 && kind <= 0x25;
}

/* 0x17480, 71 bytes. */
uint32_t cell_blocked_17480(uint32_t index, int32_t x)
{
    int32_t row = EF_FLIGHT_GROUP(index)->allegiance;
    int32_t column = (int16_t)g_side_relation_count;
    int8_t cell = (int8_t)EF_U8(g_side_relations + (uint32_t)(column * row + x));
    if (cell > 0)
        return 0;
    return (uint8_t)unit_kind_allows_174f8(index) != 0;
}

/* 0x1cd90, 85 bytes. Adjust word 0x12b366 by the key flags and clamp it to 0x5a..0x7f. */
void adjust_level_1cd90(void)
{
    int16_t value = (int16_t)EF_U16(0x0012b366u);
    if (g_keyboard_held_keys[21] != 0) {
        ++value;
        g_vision_tint_changed = 1;
    }
    if (g_keyboard_held_keys[22] != 0) {
        --value;
        g_vision_tint_changed = 1;
    }
    if (value > 0x7f)
        value = 0x7f;
    if (value < 0x5a)
        value = 0x5a;
    EF_U16(0x0012b366u) = (uint16_t)value;
}

/* 0x1d3c4, 79 bytes. */
void select_tables_1d3c4(uint16_t code)
{
    uint32_t first = 0;
    uint32_t second = 0;
    if (code == 0x30) {
        first = 0x0001a1d8u;
        second = 0x0001d3b0u;
    } else if (code == 0x46) {
        first = 0x0001a1e4u;
        second = 0x0001d3bcu;
    } else if (code == 0x47) {
        first = 0x0001a1f0u;
        second = 0x0001d3acu;
    }
    g_modifier_f5_handler = second;
    g_modifier_f1_handler = first;
}

typedef struct EF_PACKED ef_aid_reference_record {
    int32_t x;
    uint8_t reserved[4];
    int32_t y;
} ef_aid_reference_record;

typedef struct EF_PACKED ef_aid_weapon_record {
    uint8_t reserved_00[0x18];
    uint8_t kind;
    uint8_t reserved_19[0x29];
    uint8_t target_switch_enabled;
} ef_aid_weapon_record;

EF_STATIC_ASSERT(aid_reference_y_off, offsetof(ef_aid_reference_record, y) == 8);
EF_STATIC_ASSERT(aid_weapon_kind_off, offsetof(ef_aid_weapon_record, kind) == 0x18);
EF_STATIC_ASSERT(aid_weapon_switch_off, offsetof(ef_aid_weapon_record, target_switch_enabled) == 0x42);

#ifdef __WATCOMC__
static int32_t truncate_aid_coordinate(double value);
#pragma aux truncate_aid_coordinate = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_aid_coordinate(double value)
{
    if (!(value >= -2147483648.0 && value < 2147483648.0))
        return (-2147483647 - 1);
    return (int32_t)value;
}
#endif

static void retarget_aid_weapon(void)
{
    const ef_aid_weapon_record *weapon = ef_guest_memory_ptr(g_aid_weapon);

    if (g_aid_weapon == 0 || g_aid_target_switch_blocked != 0)
        return;

    if (weapon->kind != 0x20 && weapon->kind != 0x1f && weapon->kind != 1 &&
        weapon->target_switch_enabled == 0)
        return;

    /* ORIGINAL BUG: the situation guard can never equal both 3 and 4. */
    if (g_aid_weapon == g_aid_subject) {
        g_aid_weapon = g_aid_target;
        g_aid_subject = g_aid_target;
        g_aid_subject_kind = 3;
    }
    if (g_aid_weapon == g_aid_object) {
        g_aid_weapon = g_aid_target;
        g_aid_object = g_aid_target;
        g_aid_object_kind = 3;
    }
}

/* 0x1cd8, 543 bytes. Advance the aid clocks and refresh the selection when due. */
void update_aid_selection_1cd8(void)
{
    uint16_t ticks = g_simulation_tick_step;

    if (g_player_lost != 0 && g_network_game == 0) {
        const ef_aid_reference_record *player = ef_guest_memory_ptr(g_aid_player);

        g_player_position[1] = (double)(truncate_aid_coordinate(
            player->x * g_aid_reference_scale) >> 8);
        g_player_position[2] = 0.0;
        g_player_position[0] = (double)(truncate_aid_coordinate(
            player->y * g_aid_reference_scale) >> 8);
    }

    g_camera_view_subject = g_aid_subject;
    g_aid_camera_object = g_aid_object;
    if (g_time_acceleration_on != 0)
        ticks /= 5;
    if (g_aid_group_timer_hold == 0)
        g_aid_group_ticks = (uint16_t)(g_aid_group_ticks + ticks);
    g_aid_selector_ticks = (uint16_t)(g_aid_selector_ticks + ticks);
    retarget_aid_weapon();

    if (g_aid_group_ticks >= g_aid_group_interval) {
        select_aid_group_2e04();
        select_active_entry_1f64();
        select_aid_message_20ec();
        if (g_aid_reset_pending != 0)
            reset_selection_3cf0();
    } else if (g_aid_selector_ticks > g_aid_selector_interval) {
        g_aid_selection_changes += refresh_selection_3d74();
        g_aid_selection_changes += update_aid_situation_3668();
        if (g_aid_selection_changes == 0) {
            tick_selector_1ef8();
        } else {
            select_active_entry_1f64();
            select_aid_message_20ec();
            g_aid_selection_changes = 0;
        }
        select_aid_message_20ec();
    }
}
