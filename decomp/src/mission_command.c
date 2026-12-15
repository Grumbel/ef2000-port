/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"

/* Guest addresses of the option words and their flag bytes. */
typedef struct mission_option {
    ef_addr32 name;
    ef_addr32 flag;
} mission_option;

static const mission_option mission_options[] = {
    {0x00183a04u, 0x001a361cu}, /* enrol */
    {0x00183a0cu, 0x001a3624u}, /* vscore */
    {0x00183a14u, 0x001a3626u}, /* sscore */
    {0x00183a1cu, 0x001a3619u}, /* slog */
    {0x00183a24u, 0x001a361au}, /* rlog */
    {0x00183a2cu, 0x001a361du}, /* spos */
    {0x00183a34u, 0x001a3621u}, /* strain */
    {0x00183a3cu, 0x001a3622u}, /* gui */
    {0x00183a40u, 0x001a3617u}, /* cg */
    {0x00183a44u, 0x001a3620u}, /* missname */
    {0x00183a50u, 0x001a361fu}, /* loadsfx */
    {0x00183a58u, 0x001a3618u}, /* playmidi */
};

#define OPTION_NAME(option) ((option).name)
#define OPTION_FLAG(option) EF_U8((option).flag)
#define OPTION_IS_GUI(option) ((option).flag == 0x001a3622u)
/* Guest storage of the named globals whose address the code passes on. */
#define GUEST_ADDRESS(object) EF_NATIVE_ADDR_##object
#define EF_NATIVE_ADDR_g_config_file_name 0x00125828u
#define EF_NATIVE_ADDR_g_mission_level_directory 0x00183a74u
#define EF_NATIVE_ADDR_g_mission_level_name 0x001a58dcu
#define EF_NATIVE_ADDR_g_mission_outcome_key 0x001839fcu
#define EF_NATIVE_ADDR_g_mission_status_key 0x0018397cu
#define EF_NATIVE_ADDR_g_no_mouse_message 0x00183a7cu
#define EF_NATIVE_ADDR_g_quick_flag_default 0x0018acb0u
#define EF_NATIVE_ADDR_g_quick_flag_enabled 0x00183a70u
#define EF_NATIVE_ADDR_g_quick_flag_env_key 0x00183a64u
#define EF_NATIVE_ADDR_level_path (native_menu_frame() + 0xf00u)
#else
typedef struct mission_option {
    const char *name;
    uint8_t *flag;
} mission_option;

static const mission_option mission_options[] = {
    {g_option_enrol, &g_command_enrol},
    {g_option_vscore, &g_command_vscore},
    {g_option_sscore, &g_command_sscore},
    {g_option_slog, &g_command_save_log},
    {g_option_rlog, &g_command_read_log},
    {g_option_spos, &g_command_save_position},
    {g_option_strain, &g_command_save_training},
    {g_option_gui, &g_command_gui},
    {g_option_cg, &g_command_campaign},
    {g_option_missname, &g_command_mission_name},
    {g_option_loadsfx, &g_command_load_effects},
    {g_option_playmidi, &g_command_play_midi},
};

#define GUEST_ADDRESS(pointer) ((ef_addr32)(uintptr_t)(pointer))
#define OPTION_NAME(option) GUEST_ADDRESS((option).name)
#define OPTION_FLAG(option) (*(option).flag)
#define OPTION_IS_GUI(option) ((option).flag == &g_command_gui)
#endif

#ifndef EF_DECOMP_NATIVE
static void run_initialized_mission(void)
{
#ifndef EF_DECOMP_NATIVE
    char level_path[100];
#endif
    ef_addr32 path = GUEST_ADDRESS(level_path);
    ef_addr32 status, outcome;

    build_default_path_9c980(path);
    strcat_9ca57(path, GUEST_ADDRESS(g_mission_level_directory));
    strcat_9ca57(path, GUEST_ADDRESS(g_mission_level_name));
    if ((uint16_t)mouse_button_count_cdf60() == 0)
        guest_callptr1_x(g_gui_error_hook, GUEST_ADDRESS(g_no_mouse_message));

    load_settings_39254();
    if (g_mission_ended) {
        reset_engine_e4264();
        return;
    }

    setup_level_3cfc0(path);
    install_handlers_8f9e8();
    setup_mission_world_49228();
    set_mode_85cf8();
    rebuild_slot_mask_58028();
    register_handler_7a38c();
    reset_loop_state_1d318();
    install_callback_53ecc();
    alloc_buffers_7b3c8();
    g_key_scancode = 0;
    switch_display_mode_d1e50(g_tactical_display_mode ? 2 : 1);
    mission_loop_3dd30();

    if (g_campaign_ended && !g_flight_exited_early) {
        status = lookup_key_a7ec4(GUEST_ADDRESS(g_mission_status_key));
        outcome = lookup_key_a7ec4(GUEST_ADDRESS(g_mission_outcome_key));
        EF_U32(outcome) = g_mission_success ? 2 : 3;
        EF_U32(status) = 2;
    }

    copy_dword_20f420_to_132ad4();
    reset_sound_state_7a454();
    nop_54008();
    reset_menu_80120();
    reset_sound_state_984b4();
    reset_mode_98280();
    if (g_ui_status_flag_c) {
        uint8_t slot = 2;
        if (g_watched_unit != 255) {
            ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
            if (!(EF_U8(unit + 0x24) & 0x10))
                slot = 3;
        }
        select_sound_slot_98050(slot);
    }

    if (g_environment_view_flags & 1)
        collapse_screen_1e480(0, 0);
    else
        collapse_screen_1e480(1, 31);

    if (g_key_binding_reset_word) {
        if (g_mission_recording_open) {
            finish_resource_file_e3444();
            g_mission_recording_open = 0;
        }
        reset_engine_e4264();
        init_pattern_display_e4188();
        show_title_sequence_97dcc();
    }
    reset_engine_e4264();
    if (!g_tactical_display_mode)
        switch_display_mode_d1e50(2);
    if (g_frontend_connection_mode == 1)
        g_linked_session = 0;
}

#endif

static void launch_mission(void)
{
#ifdef EF_DECOMP_NATIVE
    /* The native build stops before mission setup (0x52164). */
    native_menu_boundary(0x00052164u);
#else
    ef_addr32 quick_flag = getenv_9c858(GUEST_ADDRESS(g_quick_flag_env_key));
    if (!quick_flag)
        quick_flag = GUEST_ADDRESS(g_quick_flag_default);
    if (quick_flag) {
        quick_flag = getenv_9c858(GUEST_ADDRESS(g_quick_flag_env_key));
        if (!quick_flag)
            quick_flag = GUEST_ADDRESS(g_quick_flag_default);
    } else {
        quick_flag = GUEST_ADDRESS(g_quick_flag_enabled);
    }
    g_quick_mission_flag = parse_int(quick_flag);

    init_pattern_display_e4188();
    reset_flight_state_54010();
    if (load_mission_init_52164())
        run_initialized_mission();
    else
        reset_engine_e4264();
#endif
}

/* 0x3ea0c, 1425 bytes. EAX counts command words, EDX points to guest argv. */
void handle_mission_command(int32_t count, ef_addr32 args)
{
    unsigned i;
    lookup_key_a7ec4(GUEST_ADDRESS(g_mission_outcome_key));

    g_numeric_mission_argument = 0;
    for (i = 0; i < sizeof(mission_options) / sizeof(mission_options[0]); ++i)
        OPTION_FLAG(mission_options[i]) = 0;
    g_mission_ended = 0;
    g_mission_dispatch_context = 0;

    while (count > 1) {
        ef_addr32 arg;
        uint8_t first, type;
        int stop_parsing = 0;

        args += sizeof(ef_addr32);
        arg = EF_U32(args);
        first = EF_U8(arg);
        type = g_character_class_table[(uint8_t)(first + 1)];
        if (type & 0x20) {
            g_numeric_mission_argument = (int16_t)parse_int(arg);
            g_mission_argument_value = (int16_t)parse_int(EF_U32(args));
        } else if (first == '%') {
            g_mission_argument_value = EF_S16(lookup_key_a7ec4(arg + 1));
        } else if (type & 0xe0) {
            for (i = 0; i < sizeof(mission_options) / sizeof(mission_options[0]); ++i) {
                if (guest_strcmp(EF_U32(args), OPTION_NAME(mission_options[i])) == 0) {
                    OPTION_FLAG(mission_options[i]) = 1;
                    stop_parsing = OPTION_IS_GUI(mission_options[i]);
                    break;
                }
            }
        }
        --count;
        if (stop_parsing)
            break;
    }

    if (!g_mission_dispatch_context)
        g_mission_dispatch_context = g_default_mission_dispatch_context;

    if (g_command_enrol) {
        check_data_files_284ec();
    } else if (g_command_save_log) {
        write_save_header_285b8();
    } else if (g_command_read_log) {
        read_save_header_2863c();
    } else if (g_command_save_position) {
        open_named_file_28744();
    } else if (g_command_save_training) {
        write_marker_file_286c0();
    } else if (g_command_gui) {
        dispatch_named_handler_84cfc((int16_t)(count - 1), args + sizeof(ef_addr32));
    } else if (g_command_campaign) {
        return;
    } else if (g_command_mission_name) {
        copy_string_9d749(GUEST_ADDRESS(g_config_file_name), EF_U32(args + sizeof(ef_addr32)));
    } else if (g_command_load_effects) {
        if (g_mode_input_enabled_b)
            init_sound_bank_81230();
        if (g_mode_input_enabled_a)
            init_sound_bank_80058();
    } else if (g_command_play_midi) {
        if (g_ui_status_flag_c)
            select_sound_slot_98050(0);
    } else {
        launch_mission();
    }
}
