/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Setting up a flight level: CD check, state reset and the scenery load. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define DIAGNOSTIC 0x00132a74u   /* fatal message hook */
#define FILE_EXISTS 0x00132ab4u  /* EAX path -> nonzero if present */
#define DETAIL_MODE 0x0015b7e4u  /* byte */
#define RENDER_FLAGS 0x00159130u /* byte */
#define OPTIONS 0x00425bc4u      /* word of option bits */
#define VIEW_X0 0x0015bdc0u
#define VIEW_X1 0x0015bdc4u
#define VIEW_Y0 0x0015bdc8u
#define VIEW_Y1 0x0015bdccu

/* 0x3cfc0, 840 bytes. Check that check.cd is on the data path, reset the
 * mission state (0x8f5f4, 0x58d64, many flags and counters), set the render
 * flags for the detail mode, read the "REDO" and "corrtype" settings, run
 * the table initialisers, set the clip window and view origin from
 * 0x15bdc0..0x15bdcc and load the scenery stream SCENERY (and, when
 * 0x425bc8 is set, the one at 0x425490 for the altitude data). Failures
 * report through the diagnostic hook. */
void setup_level_3cfc0(ef_addr32 scenery)
{
    char path[0x50];
    int16_t result;

    build_default_path_9c980(ef_guest_address(path));
    strcat_9ca57(ef_guest_address(path), 0x00183808u /* "\\check.cd" */);
    if (guest_callptr_eax_ret_x(EF_U32(FILE_EXISTS), ef_guest_address(path)) == 0u)
        guest_callptr1_x(EF_U32(DIAGNOSTIC), 0x00132884u /* "Datenset nicht gefunden. ..." */);
    reset_ui_record_pool();
    init_game_state_58d64();
    store_runtime_control_word(0u);

    switch (EF_U8(DETAIL_MODE)) {
    case 0:
        EF_U8(RENDER_FLAGS) |= 0x44u;
        break;
    case 1:
        EF_U8(RENDER_FLAGS) |= 0x40u;
        EF_U8(RENDER_FLAGS) &= 0xfbu;
        break;
    case 2:
        EF_U8(RENDER_FLAGS) &= 0xbbu;
        break;
    }

    EF_U8(0x001a364au) = 0;
    EF_U8(0x001a6d1du) = 1;
    EF_U8(0x001a3645u) = 1;
    g_aid_reference_override = 0;
    EF_U8(0x001a364eu) = 0;
    g_follow_target_override = 0;
    EF_U16(0x001a35e8u) = 1;
    EF_U8(0x001a3644u) = 0;
    EF_U16(0x00126520u) = 0;
    EF_U32(0x001228a4u) = 0;
    g_campaign_ended = 0;
    g_key_scancode = 0;
    g_control_failure_kick = 0;
    EF_U8(0x00121ec2u) = 0;
    EF_U8(0x00121ec3u) = 0;
    EF_U8(0x00121ec4u) = 0;
    EF_U8(0x0012651eu) = 0;
    g_base_contact = 0;
    g_base_contact_latched = 0;
    EF_U16(0x0012b054u) = 0;
    g_arcade_mission_won = 0;
    g_war_track_count = 0;
    EF_U8(0x001f9012u) = 0;
    g_scoreboard_team_points[1] = 0;
    EF_U8(0x001264e1u) = 0;
    EF_U16(0x001a35f0u) = 0;
    EF_U8(0x00121ec1u) = 1;
    EF_U16(0x001a6636u) = 1;
    g_scoreboard_team_points[0] = 0;
    EF_U8(0x001a8246u) = 1;
    g_player_landed = 0;
    EF_U32(lookup_key_a7ec4(0x00183814u /* "REDO" */)) = 0;
    load_halfword_1fcaec();
    EF_S32(0x0015b7c0u) = -0x4000;
    EF_U32(0x0015b7c4u) = 0;
    g_mission_success = 0;
    if ((EF_U8(OPTIONS) & 0x08u) != 0u || (EF_U8(OPTIONS) & 0x10u) != 0u || (EF_U8(OPTIONS) & 0x04u) != 0u ||
        ((EF_U8(OPTIONS) & 0x02u) != 0u && (EF_U8(OPTIONS) & 0x40u) != 0u)) {
        EF_U32(0x0015b7c4u) = 0x4000;
        fill_random_table_685ac();
    }
    init_record_tables_87700();
    fill_random_table_685ac();
    init_chain_28830();
    reset_handler_1d420();
    init_entries_2a720();
    nop_80d88();
    reset_scene_angle_state_919d4();
    if ((EF_U8(OPTIONS) & 0x04u) != 0u)
        EF_U16(0x0012651au) = EF_U16(lookup_key_a7ec4(0x0018381cu /* "corrtype" */));
    else
        EF_U16(0x0012651au) = 0;

    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    store_four_dwords_17cf9c(EF_U32(VIEW_X0), EF_U32(VIEW_X1), EF_U32(VIEW_Y0), EF_U32(VIEW_Y1));
    set_view_origin_dc21c(EF_U32(VIEW_Y1), EF_U32(VIEW_X1),
                          (uint32_t)((EF_S32(VIEW_Y0) + EF_S32(VIEW_Y1)) / 2),
                          (uint32_t)((EF_S32(VIEW_X0) + EF_S32(VIEW_X1)) / 2));
    select_handlers_9cfdc(0u);
    result = (int16_t)load_scenery_stream_7ab00(scenery);
    EF_U16(0x001a35fau) = (uint16_t)result;
    if (result < 0)
        guest_callptr1_x(EF_U32(DIAGNOSTIC), 0x00183828u /* "SetupLevel failure !" */);
    if ((uint16_t)g_scene_gate_enabled != 0u) {
        result = (int16_t)load_scenery_stream_7ab00(0x00425490u);
        g_ceiling_scenery = (uint16_t)result;
        if (result < 0)
            guest_callptr1_x(EF_U32(DIAGNOSTIC), 0x00183840u /* "SetupLevel failure altitude !" */);
    }
    reset_ui_state_8bd58(0x001a58b4u, 0x001a5a1cu);
    init_entries_90a70();
    if (EF_U8(0x001a5aa0u) != 0u)
        resolve_entry_cells_3ce70();
    probe_cursor_cell_3cd9c();
    fill_random_pairs_81868();
    fill_random_offsets();
    select_handlers_9cfdc(EF_U32(0x0012ddb0u));
}
