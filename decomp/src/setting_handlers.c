/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* What happens after the settings parser (0xe882c) has stored a value:
 * the lines of EF2000.CFG, the two sound lists and COMMS.CFG. A handler
 * whose line has several fields scans the stored text again. Fields that
 * are missing read as 0 here; the original used whatever was on the stack. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_config.h"
#endif

enum {
    MAXIMUM_VOLUME = 127,
    MODEL_DETAIL_MASK = 3,
    SPEECH_SAMPLE_RATE = 22050,
    SPEECH_VOLUME = 127,
    MAXIMUM_NETWORK_SEGMENTS = 4,
    LAST_SERIAL_PORT = 3,
    PALETTE_FLASH_IDLE = 50
};

#define TWO_WORDS_FORMAT   0x00188b94u /* "%hd,%hd" */
#define JOYSTICK_FORMAT    0x00188b9cu /* ten "%d", then "%hd" */
#define REALISM_FORMAT     0x00188bc0u /* seven "%d" */
#define JOYSCALE_FORMAT    0x00188bf8u /* "%f" */
#define NUMBER_FORMAT      0x00188c24u /* "%d" */
#define EFFECT_FORMAT      0x001887b0u /* six "%d" */
#define EMPTY_EFFECT_NAME  0x0018878cu
#define EMPTY_SPEECH_NAME  0x00188910u
#define NO_EFFECT_MEMORY   0x00188774u
#define NO_SPEECH_MEMORY   0x001888f0u
#define BAD_EFFECT_LINE    0x001887c4u
#define TOO_MANY_SPEECHES  0x00188914u
#define TOO_MANY_SEGMENTS  0x00191638u

static uint8_t clamp_volume(int16_t volume)
{
    if (volume > MAXIMUM_VOLUME)
        return MAXIMUM_VOLUME;
    return volume < 0 ? 0 : (uint8_t)volume;
}

/* 0x1c548, 40 bytes. Is VALUE within TOLERANCE of the stick position? */
uint32_t stick_is_near(int16_t value, int16_t tolerance)
{
    int32_t position = g_stick_position_y;

    return (int32_t)value + tolerance > position && (int32_t)value - tolerance < position;
}

/* 0x7ff60, 96 bytes. SfxNum: room for the effects and an empty last one. */
void allocate_effect_samples(void)
{
    uint32_t count = g_effect_sample_total;

    g_effect_sample_limit = (int32_t)count;
    g_effect_samples = allocate_cleared(count + 1u, 4u);
    if (g_effect_samples == 0u)
        guest_callptr1_x(g_gui_error_hook, NO_EFFECT_MEMORY);
    EF_U32(g_effect_samples + count * 4u) =
        create_sample(EMPTY_EFFECT_NAME, 0u, 0u, 0u, 0u, 0u, 0u);
}

/* 0x7ffc0, 152 bytes. SfxType: a file name and six numbers, the fifth of
 * which selects how far the effect carries. */
void add_effect_sample(void)
{
    ef_addr32 line = ef_guest_address(g_effect_sample_line);
    ef_addr32 comma = find_assignment_e874b(line, ',');
    char name[sizeof(g_effect_sample_line)];
    int32_t field[6] = { 0, 0, 0, 0, 0, 0 };

    EF_U8(comma) = 0;
    copy_string_9d749(ef_guest_address(name), line);
    if (guest_fn_df26f_x(comma + 1u, EFFECT_FORMAT, &field[0], &field[1], &field[2], &field[3],
                         &field[4], &field[5]) != 6)
        guest_callptr1_x(g_gui_error_hook, BAD_EFFECT_LINE);
    append_effect_sample(ef_guest_address(name), (uint32_t)field[0], (uint32_t)field[1],
                       (uint32_t)field[2], (uint32_t)field[3], g_effect_distances[field[4]],
                       (uint32_t)field[5]);
}

/* 0x81170, 96 bytes. The same for the speech list. */
void allocate_speech_samples(void)
{
    uint32_t count = g_speech_sample_total;

    g_speech_sample_limit = count;
    g_speech_sample_table = allocate_cleared(count + 1u, 4u);
    if (g_speech_sample_table == 0u)
        guest_callptr1_x(g_gui_error_hook, NO_SPEECH_MEMORY);
    EF_U32(g_speech_sample_table + count * 4u) =
        create_sample(EMPTY_SPEECH_NAME, 0u, 0u, 0u, 0u, 0u, 0u);
}

/* 0x811d0, 95 bytes. Speech samples share one rate and volume. */
void add_speech_sample(void)
{
    uint32_t entry;

    if (g_speech_sample_count == g_speech_sample_limit)
        guest_callptr1_x(g_gui_error_hook, TOO_MANY_SPEECHES);
    entry = create_sample(ef_guest_address(g_speech_sample_name), 1u, 1u, SPEECH_SAMPLE_RATE,
                               SPEECH_VOLUME, 1u, 0u);
    EF_U32(g_speech_sample_table + g_speech_sample_count * 4u) = entry;
    g_speech_sample_count++;
}

/* 0x826f0, 31 bytes. SPEECH. */
void apply_speech_setting(void)
{
    uint8_t enabled = parse_int(ef_guest_address(g_setting_text)) != 0;

    g_speech_available = enabled;
    g_options_speech_enabled = enabled;
}

/* 0x82710, 16 bytes. CONTROL. */
void apply_control_setting(void)
{
    g_flight_control_mode = g_tactical_indicator_source;
    g_chosen_control_mode = g_tactical_indicator_source;
}

/* 0x8280c, 8 bytes. MODEL. */
void apply_model_setting(void)
{
    g_model_detail &= MODEL_DETAIL_MASK;
}

/* 0x82814, 136 bytes. SOUNDFX: on or off, volume. */
void apply_effects_setting(void)
{
    int16_t enabled = 0;
    int16_t volume = 0;

    guest_fn_df26f_x(ef_guest_address(g_setting_text), TWO_WORDS_FORMAT, &enabled, &volume);
    g_effects_volume = clamp_volume(volume);
    g_effects_available = (uint8_t)enabled;
    g_options_sfx_enabled = (uint8_t)enabled;
    g_effects_detail = (uint8_t)enabled != 0 ? (int8_t)enabled : -1;
    if (g_effects_detail > 1)
        g_effects_detail = 1;
}

/* 0x8289c, 90 bytes. MUSIC: mode, volume. */
void apply_music_setting(void)
{
    int16_t mode = 0;
    int16_t volume = 0;

    guest_fn_df26f_x(ef_guest_address(g_setting_text), TWO_WORDS_FORMAT, &mode, &volume);
    g_music_available = (uint8_t)mode;
    g_music_volume = clamp_volume(volume);
}

/* 0x828f8, 423 bytes. JOYSTICK: sample limit, centre and span of both
 * axes, three limits of the throttle and its centre, rudder centre. */
void apply_joystick_setting(void)
{
    ef_gameport_cursor_calibration *stick = &g_gameport_cursor_calibration;
    int32_t limit = 0, x = 0, x_span = 0, y = 0, y_span = 0;
    int32_t throttle_a = 0, throttle_b = 0;
    int32_t low = 0, high = 0, centre = 0;
    int32_t dead_zone;
    int16_t saved;

    guest_fn_df26f_x(ef_guest_address(g_setting_text), JOYSTICK_FORMAT, &limit, &x, &x_span, &y,
                     &y_span, &throttle_a, &throttle_b, &low, &high, &centre,
                     &g_stick_saved_position);
    g_gameport_sample_limit = limit != 0 ? (uint32_t)limit : 1u;
    g_stick_centre_x = x;
    stick->x_center = (int16_t)x;
    g_stick_centre_y = y;
    stick->y_center = (int16_t)y;
    stick->x_span = (int16_t)(x_span > 1 ? x_span : 1);
    stick->y_span = (int16_t)(y_span > 1 ? y_span : 1);
    dead_zone = stick->x_span * 2 / 100;
    g_stick_dead_zone_x = (int16_t)(dead_zone >= 1 ? dead_zone : 1);
    dead_zone = stick->y_span * 2 / 100;
    g_stick_dead_zone_y = (int16_t)(dead_zone >= 1 ? dead_zone : 1);
    g_throttle_axis_low = (int16_t)(throttle_b < throttle_a ? throttle_b : throttle_a);
    g_throttle_axis_high = (int16_t)(throttle_b > throttle_a ? throttle_b : throttle_a);
    g_rudder_axis_span = (int16_t)(centre - low < high - centre ? centre - low : high - centre);
    g_rudder_setting_centre = centre;
    g_rudder_axis_centre = (int16_t)centre;

    guest_callptr0_x(g_input_poll_hook);
    saved = g_stick_saved_position;
    if ((uint16_t)stick_is_near(saved, (int16_t)(saved / 11)) != 0u)
        g_stick_saved_position = (int16_t)g_stick_position_y;
}

/* 0x82aa0, 203 bytes. REALISM: seven switches. Without the first, the
 * effects of high g on the pilot end at once. */
void apply_realism_setting(void)
{
    int32_t option[7] = { 0, 0, 0, 0, 0, 0, 0 };

    guest_fn_df26f_x(ef_guest_address(g_setting_text), REALISM_FORMAT, &option[0], &option[1],
                     &option[2], &option[3], &option[4], &option[5], &option[6]);
    g_ground_effects_enabled = (uint8_t)option[0];
    g_realism_option_2 = (uint8_t)option[1];
    g_realism_option_3 = (uint8_t)option[2];
    g_gear_damage_enabled = (uint8_t)option[3];
    g_realism_option_5 = (uint8_t)option[4];
    g_realism_option_6 = (uint8_t)option[5];
    g_auto_level_enabled = (uint8_t)option[6];
    if ((uint8_t)option[0] == 0u) {
        g_palette_flash_level = PALETTE_FLASH_IDLE;
        g_vision_fade_mode = 0;
        g_g_stress = 0.0f;
        g_vision_fade[1] = 0;
        g_vision_fade[0] = 0;
    }
}

/* 0x82bbc, 24 bytes. JOYSCALE. */
void apply_joyscale_setting(void)
{
    guest_fn_df26f_x(ef_guest_address(g_setting_text), JOYSCALE_FORMAT, &g_joystick_scale);
}

/* 0x82c34, 183 bytes. VRHELMET: 0 none, 1 the first kind, then four modes
 * each of the second and third. */
void apply_vrhelmet_setting(void)
{
    uint32_t choice = 0;
    uint16_t hardware = 0;
    uint16_t mode = 0;

    guest_fn_df26f_x(ef_guest_address(g_setting_text), NUMBER_FORMAT, &choice);
    if (choice == 1u) {
        hardware = 1;
    } else if (choice >= 2u && choice <= 5u) {
        hardware = 2;
        mode = (uint16_t)(choice - 1u);
    } else if (choice >= 6u && choice <= 9u) {
        hardware = 3;
        mode = (uint16_t)(choice - 5u);
    }
    g_vrhelmet_mode = mode;
    g_tactcom_hardware_mode = hardware;
}

/* 0xe0a48, 28 bytes. Port in COMMS.CFG counts from 1. */
void apply_serial_port_setting(void)
{
    uint8_t port = (uint8_t)(g_serial_port_index - 1u);

    g_serial_port_index = port > LAST_SERIAL_PORT ? 0 : port;
}

/* 0xec120, 63 bytes. Loop and Seg in COMMS.CFG: one more network segment. */
void add_network_segment(void)
{
    uint8_t count;

    if (g_network_segment_count >= MAXIMUM_NETWORK_SEGMENTS)
        guest_callptr2_x(g_gui_error_hook, TOO_MANY_SEGMENTS, MAXIMUM_NETWORK_SEGMENTS);
    count = g_network_segment_count;
    g_menu_name_values[count] = g_cfg_value;
    g_network_segment_count = (uint8_t)(count + 1u);
}

/* 0x84c84, 120 bytes. Play the queued message strings, then wait for a key. */
void play_queued_messages_84c84(void)
{
    guest_fn_ac7c0_w();
    guest_fn_ac0e0_w();
    if (g_queued_message_count == 0) {
        guest_fn_ac408_w(0x00189b5cu);
    } else {
        for (;;) {
            uint16_t n = (uint16_t)(g_queued_message_count - 1);
            g_queued_message_count = n;
            if (n == 0xffff)
                break;
            guest_fn_ac408_w(EF_U32(g_queued_messages));
            g_queued_messages += 4;
        }
    }
    do {
        EF_U32(0x0012b4c8u) = guest_fn_ac5f8_w(1);
    } while (EF_U32(0x0012b4c8u) == 0);
    guest_fn_ac7c0_w();
}

/* 0x84cfc, 151 bytes. Run the handler whose name matches the first argument of the list. */
void dispatch_named_handler_84cfc(int16_t count, ef_addr32 args)
{
    uint16_t i = 0;

    if (count == 0)
        ui_report_missing_record(0x00189b80u);
    g_queued_message_count = (uint16_t)count;
    g_queued_messages = args;
    for (;;) {
        uint32_t offset = (uint32_t)i << 3;

        if (guest_string_length(EF_U32(0x0012bc14u + offset)) == 0) {
            guest_fatal_arg(0x00189bb8u, EF_U32(args));
            return;
        }
        if ((uint32_t)ascii_stricmp_9d524(EF_U32(0x0012bc14u + offset), EF_U32(g_queued_messages)) == 0) {
            g_queued_messages = g_queued_messages + 4u;
            g_queued_message_count = (uint16_t)(g_queued_message_count - 1u);
            guest_callptr0_x(EF_U32(0x0012bc18u + offset));
            return;
        }
        i++;
    }
}

/* 0xda190, 36 bytes. Select the table entry matching a name, store the key and run its handler. */
void run_named_handler_da190(ef_addr32 table, ef_addr32 name)
{
    EF_U32(table + 0x1c0u) = name;
    while ((uint32_t)guest_strcmp(EF_U32(table), name) != 0)
        table += 8u;
    guest_callptr0_x(EF_U32(table + 4u));
}

/* 0x39254, 168 bytes. Load the numeric settings from their key names. */
void load_settings_39254(void)
{
    EF_U32(lookup_key_a7ec4(0x00183510u)) = 0;
    EF_U16(0x001a3600u) = (uint16_t)guest_fn_9ddfc_n(EF_U32(0x001a58f8u));
    if (g_start_landed != 0)
        g_player_height = 0xfffffffdu;
    EF_U8(0x0012afbdu) = 0;
    EF_U8(0x0012afbcu) = 0;
    EF_U16(0x001a35f8u) = (uint16_t)guest_fn_9ddfc_n(0x00183518u);
    EF_U16(0x001a17aeu) = (uint16_t)guest_fn_9ddfc_n(0x0018351cu);
    EF_U16(0x001a17acu) = (uint16_t)guest_fn_9ddfc_n(0x00183524u);
    EF_U16(0x001a17b6u) = (uint16_t)guest_fn_9ddfc_n(0x0018352cu);
    EF_U16(0x0019f30au) = (uint16_t)guest_fn_9ddfc_n(0x00183534u);
    guest_fn_68a28_w();
    if (g_mission_ended == 0)
        guest_fn_39204_w();
}

/* 0x81110, 74 bytes. Start the sample player for speech, end all samples
 * and, when speech is off, switch it on without the cockpit warnings.
 * Without a player effects and speech become unavailable and the settings
 * are written. */
void start_speech(void)
{
    EF_U32(0x0015bac8u) = EF_LOCALIZED(0x001327d8u);
    if (guest_fn_d6e58_w() != 0) {
        g_effects_available = 0;
        g_speech_available = 0;
        guest_fn_82e40_w();
        return;
    }
    guest_fn_7fe8c_w();
    if (g_speech_on == 0) {
        guest_fn_810d0_w(1);
        guest_fn_810f4_w(0);
    }
}

/* 0x82cec, 183 bytes. Apply the saved options and refresh the display flags. */
void apply_options_82cec(void)
{
    guest_fn_9cfdc_w(EF_U32(0x0012ddb0u));
    EF_U8(0x001371efu) = EF_U8(0x0012ddb4u);
    guest_fn_d6694();
    g_stick_centre_x = g_gameport_cursor_calibration.x_center;
    g_stick_centre_y = g_gameport_cursor_calibration.y_center;
    if ((uint8_t)guest_fn_e94ec(g_settings_file_name, 0) == 0) {
        guest_fn_e93dc_r(0x0012b370u, 0);
        release_buffer_e9574();
    }
    g_gameport_control = 0x3000;
    if (g_joystick_flags & 2)
        g_gameport_control = 0xb000;
    if (g_joystick_flags & 0x10)
        EF_U8(0x0015bab1u) |= 0x80;
    if (g_joystick_flags & 4)
        EF_U8(0x0015bab1u) |= 0x40;
    guest_fn_30214_w();
    guest_fn_2ff44_w();
    guest_fn_f80_w();
}
