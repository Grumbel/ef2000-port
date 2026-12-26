/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Loading and choosing the sound banks. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x7feb0, 69 bytes. Start the sample player and switch the effects on.
 * Without a player effects and speech become unavailable and the settings
 * are written. */
void start_sound_effects(void)
{
    EF_U32(0x0015bac8u) = EF_LOCALIZED(0x001327d8u);
    if (guest_fn_d6e58_w() != 0) {
        g_effects_available = 0;
        g_speech_available = 0;
        guest_fn_82e40_w();
        return;
    }
    g_page_script_points_hook = 0x0007fcdcu;
    switch_sound_effects(1);
    guest_fn_80120_w();
}

/* 0x80058, 192 bytes. Load the effect samples listed in samples\sfxlist.txt,
 * once, and register their release hook. */
void load_effect_samples(void)
{
    uint8_t path[0x84];
    ef_addr32 buf = ef_guest_address(path);

    if (EF_U32(0x0012b074u) != 0)
        return;
    init_arena_e29a0();
    build_default_path_9c980(buf);
    guest_fn_9ca57(buf, 0x001887e4u);
    guest_fn_9ca57(buf, 0x001887f0u);
    switch (guest_fn_e94ec(buf, 0) & 0xffu) {
    case 1:
        guest_report_parser_enum_error(0x001887fcu, buf, 0);
        break;
    case 2:
        guest_report_parser_enum_error(0x0018881cu, buf, 0);
        break;
    default:
        break;
    }
    guest_fn_e93dc(0x0012b0d0u, 1);
    release_buffer_e9574();
    if (g_effect_sample_count != (uint32_t)g_effect_sample_limit)
        ui_report_missing_record(0x00188840u);
    guest_fn_d6f90(g_effect_samples);
    EF_U32(0x0012b074u) = 1;
    guest_fn_9c3cf(0x0007fef8u);
}

/* 0x81230, 214 bytes. Load the speech samples listed in
 * samples\speechls.txt, once, create their voice and register their release
 * hook. */
void load_speech_samples(void)
{
    uint8_t path[0x84];
    ef_addr32 buf = ef_guest_address(path);

    if (EF_U32(0x0012b108u) != 0)
        return;
    init_arena_e29a0();
    build_default_path_9c980(buf);
    guest_fn_9ca57(buf, 0x00188934u);
    guest_fn_9ca57(buf, 0x00188940u);
    switch (guest_fn_e94ec(buf, 0) & 0xffu) {
    case 1:
        guest_report_parser_enum_error(0x00188950u, buf, 0);
        break;
    case 2:
        guest_report_parser_enum_error(0x00188970u, buf, 0);
        break;
    default:
        break;
    }
    guest_fn_e93dc(0x0012b228u, 1);
    release_buffer_e9574();
    guest_fn_d6f90(g_speech_sample_table);
    EF_U32(0x0012b108u) = 1;
    EF_U32(0x0012b114u) = guest_fn_d7764_7(0x00188910u, 1, 1, 0x5622u, 0x7fu, 1, 0);
    set_sample_length(EF_U32(0x0012b114u), 0x32000u);
    load_sample_file(EF_U32(0x0012b114u));
    guest_fn_9c3cf(0x0008115cu);
}

/* 0x81354, 63 bytes. Find the 8-byte table entry whose name equals key; return its payload address or 0. */
ef_addr32 find_named_entry_81354(ef_addr32 key)
{
    uint32_t offset;

    for (offset = 0; (int32_t)offset < 0x80; offset += 8) {
        if (compare_strings_e5c03(EF_U32(0x0012b1a8u + offset), key, 2) == 0)
            return 0x0012b1a8u + offset + 4u;
    }
    return 0;
}

/* 0x815b4, 64 bytes. Find the 8-byte entry whose two words match those at pointer. */
ef_addr32 find_entry_815b4(ef_addr32 key)
{
    uint32_t i;

    if (g_speech_on == 0)
        return 0;
    for (i = 0; (int32_t)i < 0x40; i += 8u) {
        if (EF_U16(key) == EF_U16(0x0012b16au + i) && EF_U16(key + 2u) == EF_U16(0x0012b168u + i))
            return 0x0012b168u + i + 4u;
    }
    return 0;
}

/* 0x98280, 31 bytes. Stop the active tune and choose none. */
void deselect_tune(void)
{
    stop_tune(g_active_tune);
    g_tune_selected = 0;
    g_active_tune = 4;
}

/* 0x982a0, 50 bytes. Take the music mode from the settings and, when the CD
 * drive answers or there is no music, install its two handlers. */
void start_cd_music(void)
{
    uint8_t value = g_music_available;

    g_music_mode = value;
    if (value == 0 || (guest_fn_ddbe0() & 0xffu) != 0u) {
        EF_U32(0x0012dd04u) = 0xde578u;
        EF_U32(0x0012dd08u) = 0xde57cu;
    }
}

/* 0x980e8, 76 bytes. Stop tune SLOT (0..3) when music is available; report
 * "Invalid tune number" above 4. */
void stop_tune(uint8_t slot)
{
    if (g_music_available != 0) {
        if (slot < 4)
            stop_midi_sequence(g_tune_records + (uint32_t)slot * 13u);
        if (slot > 4)
            guest_fatal_arg(0x0018ad0cu, slot);
    }
}

/* 0x7eebc, 8 bytes. Whether the sound effects are switched on. */
uint32_t sound_effects_are_on(void)
{
    return g_sound_effects_on;
}

/* 0x810ec, 8 bytes. Whether speech is switched on. */
uint32_t speech_is_on(void)
{
    return g_speech_on;
}

/* 0x9ab30, 57 bytes. Write the war summary to a text file: the losses, the
 * results of the pilots and all combat results. */
void save_war_summary(void)
{
    ef_addr32 stream = open_loss_report();

    write_loss_totals(stream);
    write_plane_losses(stream);
    write_surface_unit_losses(stream);
    write_area_losses(stream);
    guest_fn_ca5c_w(stream);
    write_combat_log(stream);
    open_list_node_bc421(stream);
}

/* 0x815f4. Forward all three playback arguments when speech is enabled. */
uint32_t play_voice_if_enabled_815f4(uint8_t channel, ef_addr32 sample, uint32_t length)
{
    if (g_speech_on != 0)
        return play_speech_sample(channel, sample, length);
    return 0;
}

/* 0x98000, 19 bytes. When music is available load its files (0xd5f0c).
 * Otherwise EAX is left as the caller's. */
void load_music(void)
{
    if (g_music_available != 0)
        guest_forward_value(g_tune_records);
}

/* 0x982d4, 43 bytes. When the music comes from CD and none is playing, play
 * from the track in word 0x12dcf8. */
void restart_cd_music(void)
{
    if (g_music_mode == 2 && g_music_available != 0 && g_cd_audio_playing == 0)
        guest_fn_de3b4(EF_S16(0x0012dcf8u));
}

/* 0x984b4, 39 bytes. Stop the CD audio when music comes from the CD and
 * forget the playing track. */
void stop_cd_music(void)
{
    if (g_music_available == 2)
        cd_stop_audio();
    g_cd_playing_track = 0xffffffffu;
    EF_U8(0x0012dd00u) = 1;
}
