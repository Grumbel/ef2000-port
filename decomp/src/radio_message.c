/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/object_relation.h"
#include "ef_structs/tactical_records.h"
#include "ef_structs/world_grid.h"

typedef struct EF_PACKED radio_message {
    int16_t code;
    int16_t sender;
    uint32_t sequence;
    int32_t first;
    int32_t second;
    int32_t third;
} radio_message;

typedef struct EF_PACKED radio_phrase {
    ef_addr32 text;
    uint8_t reserved[3];
} radio_phrase;

EF_STATIC_ASSERT(radio_message_size, sizeof(radio_message) == 20);
EF_STATIC_ASSERT(radio_message_second_offset, offsetof(radio_message, second) == 12);
EF_STATIC_ASSERT(radio_phrase_size, sizeof(radio_phrase) == 7);

#ifndef EF_DECOMP_NATIVE
extern radio_message g_radio_message;
#endif
#ifndef EF_DECOMP_NATIVE
extern radio_phrase g_radio_phrases[];
#endif

#define ADDRESS(pointer) (ef_guest_address(pointer))
#define MESSAGE_TEXT ADDRESS(g_radio_message_text)
#define MESSAGE_PART ADDRESS(g_radio_message_part)

enum {
    RADIO_NO_CALLSIGN = 255,
    RADIO_TOWER_CALLSIGN = 0x899,
};

static ef_addr32 radio_grid_cell(int32_t index)
{
    return g_world_grid_base + (uint32_t)index * sizeof(ef_world_grid_cell);
}

static int16_t radio_unit_row(ef_addr32 unit)
{
    return EF_S16(unit + offsetof(ef_object_relation_fields, grid_index));
}

static const ef_route_roster_entry *radio_roster(int32_t index)
{
    return ef_guest_memory_ptr(g_route_roster + (uint32_t)index * sizeof(ef_route_roster_entry));
}

static ef_addr32 queue_phrase(ef_addr32 speech, ef_addr32 queue)
{
    return reserve_entries_81394(0, speech, queue);
}

static ef_addr32 queue_number(int32_t value, ef_addr32 queue)
{
    return queue_phrase(spell_number_45dd4(value), queue);
}

static void append_part(void)
{
    strcat_9ca57(MESSAGE_TEXT, MESSAGE_PART);
}

static void append_phrase(ef_addr32 text)
{
    copy_string_9d749(MESSAGE_PART, text);
    append_part();
}

static ef_addr32 append_grid_name(int32_t row, ef_addr32 voices, ef_addr32 queue)
{
    append_phrase(radio_grid_cell(row) + 1);
    return queue_phrase(voices + (uint32_t)(row % 8) * 8, queue);
}

static ef_addr32 append_radio_prefix(int16_t code, int16_t sender, ef_addr32 unit,
                                     ef_addr32 queue)
{
    if (sender == RADIO_NO_CALLSIGN) {
        g_radio_message_text[0] = g_radio_no_callsign[0];
    } else {
        ef_addr32 callsign;
        if (sender == RADIO_TOWER_CALLSIGN) {
            uint8_t index = EF_U8(radio_grid_cell(g_active_grid_index) +
                                  offsetof(ef_world_grid_cell, heading_entry));
            copy_string_9d749(MESSAGE_TEXT, radio_roster(index)->callsign);
            uppercase_string(MESSAGE_TEXT);
            index = EF_U8(radio_grid_cell(g_active_grid_index) +
                          offsetof(ef_world_grid_cell, heading_entry));
            callsign = radio_roster(index)->callsign_speech;
        } else {
            build_unit_name_7548c(MESSAGE_TEXT, (uint32_t)(int32_t)sender);
            callsign = unit_slot_value_7556c(sender);
        }
        queue = queue_phrase(callsign, queue);
        strcat_9ca57(MESSAGE_TEXT, ADDRESS(g_radio_callsign_separator));
    }

    switch (code) {
    case 0x0b:
    case 0x0c:
    case 0x0d:
    case 0x41:
    case 0x52:
        queue = append_grid_name(radio_unit_row(unit), ADDRESS(g_radio_unit_row_speech), queue);
        break;
    case 0x4e:
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_tower_text));
        append_part();
        queue = queue_phrase(ADDRESS(g_radio_tower_speech), queue);
        /* Fall through to the active row's name. */
    case 0x4d:
    case 0x4f:
        queue = append_grid_name(g_active_grid_index, ADDRESS(g_radio_active_row_speech), queue);
        break;
    case 0x5b:
    case 0x5c:
    case 0x5d:
    case 0x5e:
        build_unit_name_7548c(MESSAGE_PART, (uint32_t)(int32_t)sender);
        append_part();
        break;
    }
    append_phrase(g_radio_phrases[code].text);
    return queue_phrase(g_radio_code_speech + (uint32_t)code * 8, queue);
}

static void append_bearing(int32_t bearing)
{
    guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_degrees_format), bearing);
    append_part();
}

static void append_distance(int32_t distance)
{
    guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_distance_format), distance);
    append_part();
}

static void append_grid_report(ef_addr32 queue)
{
    if (g_radio_message.first >= 20) {
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_space));
        append_part();
        append_phrase(g_radio_grid_tens[g_radio_message.first / 10]);
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_space));
        append_part();
        append_phrase(g_radio_grid_units[g_radio_message.first % 10]);
    } else {
        append_phrase(g_radio_grid_units[g_radio_message.first]);
    }
    queue = queue_number(g_radio_message.first, queue);
    if (!grid_has_cross_object_relation(g_active_grid_index)) {
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_business));
        append_part();
        queue_phrase(g_radio_business_speech, queue);
    }
    guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_exclamation));
    append_part();
}

static void append_radio_details(int16_t code, int16_t sender, ef_addr32 queue)
{
    int32_t speed, heading;
    ef_addr32 name;

    switch (code) {
    case 0x23:
        append_grid_report(queue);
        break;
    case 0x2c:
        if (sender == g_watched_unit)
            break;
        /* Fall through to the full contact vector. */
    case 0x38:
    case 0x3c:
    case 0x63:
        append_bearing(g_radio_message.first);
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_range_altitude_format),
                           g_radio_message.second, g_radio_message.third);
        append_part();
        queue = queue_number(g_radio_message.first, queue);
        queue = queue_phrase(g_radio_degrees_speech, queue);
        queue = queue_number(g_radio_message.second, queue);
        queue = queue_phrase(g_radio_altitude_speech, queue);
        queue_number(g_radio_message.third, queue);
        break;
    case 0x2d:
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_clock_number_format),
                           g_radio_message.first);
        append_part();
        strcat_9ca57(MESSAGE_TEXT, ADDRESS(g_radio_clock_suffix));
        queue_phrase(g_radio_clock_speech, queue);
        if (g_radio_message.second == 0)
            strcat_9ca57(MESSAGE_TEXT, ADDRESS(g_radio_clock_high));
        if (g_radio_message.second == 2)
            strcat_9ca57(MESSAGE_TEXT, ADDRESS(g_radio_clock_low));
        break;
    case 0x39:
        guest_sprintf_a4342(MESSAGE_PART, radio_roster(g_radio_message.first)->callsign);
        append_part();
        break;
    case 0x3a:
        append_bearing(g_radio_message.second);
        queue = queue_number(g_radio_message.second, queue);
        queue = queue_phrase(g_radio_degrees_speech, queue);
        append_distance(g_radio_message.third);
        queue = queue_number(g_radio_message.third, queue);
        queue_phrase(ADDRESS(g_radio_distance_speech), queue);
        break;
    case 0x3b:
    case 0x3f:
        strcat_9ca57(MESSAGE_TEXT, ADDRESS(g_radio_group_at));
        strcat_9ca57(MESSAGE_TEXT, radio_grid_cell(g_radio_message.first) + 1);
        queue_phrase(ADDRESS(g_radio_active_row_speech) +
                     (uint32_t)(g_radio_message.first % 8) * 8, queue);
        break;
    case 0x4d:
    case 0x54:
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_number_format), g_radio_message.first);
        append_part();
        queue_number(g_radio_message.first, queue);
        break;
    case 0x4f:
        speed = (uint16_t)half_word_9c960() % 10;
        heading = (uint16_t)half_word_9c960() % 360;
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_speed_format), speed);
        append_part();
        append_bearing(heading);
        queue = queue_number(speed, queue);
        queue = queue_phrase(g_radio_speed_speech, queue);
        queue = queue_number(heading, queue);
        queue_phrase(g_radio_degrees_speech, queue);
        break;
    case 0x64:
        append_bearing(g_radio_message.second);
        append_distance(g_radio_message.third);
        queue = queue_number(g_radio_message.second, queue);
        queue = queue_phrase(g_radio_degrees_speech, queue);
        queue = queue_number(g_radio_message.third, queue);
        queue_phrase(ADDRESS(g_radio_distance_speech), queue);
        break;
    case 0x6f:
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_three_values_format),
                           g_radio_message.first, g_radio_message.second, g_radio_message.third);
        append_part();
        break;
    case 0x7d:
    case 0x7e:
        if (code == 0x7d)
            name = g_radio_aircraft_names[g_radio_message.first];
        else if (g_radio_message.first < 27)
            name = g_radio_ground_names[g_radio_message.first];
        else
            name = g_radio_ground_names_extended[g_radio_message.first];
        guest_sprintf_a4342(MESSAGE_PART, ADDRESS(g_radio_score_format), name, g_radio_message.second);
        append_part();
        break;
    }
}

/* 0x77c90, 2997 bytes. Build and draw the latest cockpit radio message. */
void update_radio_message(void)
{
    ef_addr32 unit, watched;
    int16_t sender, code;
    uint32_t language;

    if (g_linked_session || g_campaign_ended || g_flight_finished)
        return;

    sender = g_radio_message.sender;
    unit = lookup_filtered_indexed_object(sender);
    if (sender != RADIO_TOWER_CALLSIGN) {
        if (!unit) {
            copy_and_sync_scene_marker();
            return;
        }
        watched = lookup_filtered_indexed_object(g_watched_unit);
        if (!watched || !EF_S16(radio_grid_cell(radio_unit_row(unit)) +
                               offsetof(ef_world_grid_cell, locator_packed) + 2) ||
            (EF_U8(unit + offsetof(ef_object_relation_fields, flags)) & 0x0c) ||
            (EF_U8(watched + offsetof(ef_object_relation_fields, flags)) & 0x04)) {
            copy_and_sync_scene_marker();
            return;
        }
    }

    code = g_radio_message.code;
    if (code < 1 || code > 0x84) {
        copy_and_sync_scene_marker();
        return;
    }
    if (code >= 0x66 && code <= 0x6e) {
        set_timer_77c28();
        copy_and_sync_scene_marker();
        return;
    }
    if (code == 0x5e && sender == g_watched_unit && !device_state_is_2(12)) {
        advance_ticks_48020();
        return;
    }

    if (!device_state_is_4(11) && g_radio_message.sequence != g_radio_previous_sequence) {
        ef_addr32 queue;

        language = classify_entry_48ae8(sender, code);
        if (language != g_radio_language) {
            g_radio_language = language;
            select_language_tables_45bfc((uint8_t)language);
        }
        g_radio_previous_sequence = g_radio_message.sequence;
        g_radio_message_part[0] = 0;
        g_radio_message_text[0] = 0;
        queue = prepare_block_81308();
        if (sender != RADIO_NO_CALLSIGN && sender != RADIO_TOWER_CALLSIGN && !unit)
            return;
        queue = append_radio_prefix(code, sender, unit, queue);
        append_radio_details(code, sender, queue);

        if (g_radio_message_text[0] && !g_control_damping)
            play_queued_speech_81448();
    }

    g_tactical_text_shadow = 1;
    uppercase_string(MESSAGE_TEXT);
    if (strlen_ds(MESSAGE_TEXT))
        copy_string_9d749(ADDRESS(g_radio_previous_text), MESSAGE_TEXT);
    draw_shadowed_text_48c90(15, 10, 10, MESSAGE_TEXT);
}
