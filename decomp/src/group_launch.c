/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Leaving the campaign map for the selected group's mission (0xb1e0). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define CAMPAIGN_FREE_FLIGHT EF_U8(0x00125849u)
#define CAMPAIGN_SAVE_KEPT   EF_U8(0x00125935u)  /* nonzero: keep the old config name */
#define SKIP_TALLIES         EF_U8(0x00127da9u)

#define GROUP_LIST           0x00137960u  /* g_group_list_head */
#define CAMPAIGN_LISTS       0x00137958u
#define CAMPAIGN_NODES       0x00137970u
#define CAMPAIGN_NODE_STORE  0x001379bcu
#define CAMPAIGN_NODE_COUNT  0x001379a8u
#define CAMPAIGN_DAY         EF_S16(0x0013799eu)
#define CLOCK_HOURS          EF_S16(0x001379a0u)
#define CLOCK_MINUTES        EF_S16(0x001379a2u)

#define SAVE_NAME            0x00180818u  /* 12 bytes, copied to g_config_file_name */
#define SAVE_TOKEN           0x00180824u
#define BRIEFING_SCREEN      0x0018082cu

#define MISSION_START_MINUTES EF_U32(0x0019766cu)
#define SLOT_WIDTHS          0x00197310u  /* 8 words */
#define SLOT_HEIGHTS         0x00197320u  /* 8 words */
#define DEFAULT_WIDTH        0x28
#define DEFAULT_HEIGHT       0x0e

#define GROUP_NEXT           0x04u
#define GROUP_MEMBER_COUNT   0x12u  /* byte */
#define GROUP_MEMBERS        0x13u  /* pointer to 0x7c-byte member records */
#define MEMBER_SIZE          0x7c
#define MEMBER_WIDTH         0x00u  /* byte */
#define MEMBER_HEIGHT        0x02u  /* byte */
#define MEMBER_ROUTE         0x20u  /* pointer to 25-byte waypoints */
#define WAYPOINT_SIZE        0x19
#define WAYPOINT_KIND        0x18u
#define WAYPOINT_FIXED       8u

#define MAP_MARKER_COUNT     0x1cu  /* int16 */
#define MAP_MARKERS          0x20u

static ef_addr32 member_waypoint(ef_addr32 group, int16_t member, int16_t index)
{
    return EF_U32(EF_U32(group + GROUP_MEMBERS) + (int32_t)member * MEMBER_SIZE + MEMBER_ROUTE) +
           (uint32_t)((int32_t)index * WAYPOINT_SIZE);
}

static ef_addr32 map_marker(int16_t index)
{
    return EF_U32(g_current_map_record + MAP_MARKERS) + (uint32_t)((int32_t)index * WAYPOINT_SIZE);
}

/* Copy the map's marker positions into the route of every member of
 * GROUP, keeping waypoints of the fixed kind. */
static void copy_map_route(ef_addr32 group)
{
    int16_t member, index;

    for (member = 0; member < (int16_t)EF_U8(group + GROUP_MEMBER_COUNT); member++) {
        for (index = 0; index < EF_S16(g_current_map_record + MAP_MARKER_COUNT); index++) {
            if (EF_U8(member_waypoint(group, member, index) + WAYPOINT_KIND) == WAYPOINT_FIXED)
                continue;
            EF_U32(member_waypoint(group, member, index)) = EF_U32(map_marker(index));
            EF_U32(member_waypoint(group, member, index) + 4u) = EF_U32(map_marker(index) + 4u);
        }
    }
}

/* 0xb1e0, 866 bytes. Unless the world grid marker is set, or outside free
 * flight no group is selected or its window is closed: make the selected
 * group and member the mission's, rebuild the map markers outside free
 * flight, save the campaign with the clock (0xb3168) and adopt the save
 * name unless it is kept, switch to the briefing screen and reset the map
 * state. The mission starts at the clock time plus eight hours, in
 * minutes. The selected group's members then size the 8 slots (default
 * 40x14), taking the map's route first outside free flight, and six
 * 6-byte state blocks are cleared. */
void launch_group_mission_b1e0(void)
{
    ef_addr32 group;
    int16_t index;
    uint8_t skip_tallies;

    if (g_world_grid_marker != 0u)
        return;
    if (CAMPAIGN_FREE_FLIGHT == 0u && (g_target_group_index == -1 || g_target_window_open == 0))
        return;

    g_runtime_input_word_a = g_target_group_index;
    g_debrief_player_group = g_target_member_index;
    EF_U16(0x00121e88u) = EF_U16(0x00121e8au);
    g_debrief_performance_pending = 1;
    EF_U16(0x00121e92u) = EF_U16(0x00121e90u);
    if (CAMPAIGN_FREE_FLIGHT == 0u && g_world_grid_marker == 0u) {
        guest_fn_ab74();
        build_marker_rects_f918(GROUP_LIST);
    }
    release_pointer_b1a10(CAMPAIGN_NODE_STORE);
    EF_U32(CAMPAIGN_NODE_STORE) = allocate_weighted_node_records(CAMPAIGN_NODES, CAMPAIGN_NODE_COUNT);
    clear_word_41eeda();
    refresh_all_widgets_a4c84();
    dump_lists_to_file_b3168(SAVE_NAME, GROUP_LIST, CAMPAIGN_NODES, CAMPAIGN_LISTS,
                             (uint32_t)(int32_t)EF_S16(0x0041f320u), (uint32_t)(int32_t)CAMPAIGN_DAY,
                             (uint32_t)(int32_t)CLOCK_HOURS, (uint32_t)(int32_t)CLOCK_MINUTES,
                             (uint32_t)(int32_t)g_campaign_orientation_kind);
    copy_last_token_abe44(SAVE_TOKEN);
    if (CAMPAIGN_SAVE_KEPT == 0u) {
        EF_U32(0x00125828u) = EF_U32(SAVE_NAME);
        EF_U32(0x0012582cu) = EF_U32(SAVE_NAME + 4u);
        EF_U32(0x00125830u) = EF_U32(SAVE_NAME + 8u);
    }

    g_ui_reset_flag = 0;
    g_sim_session_active = 1;
    set_pending_name_ac7a8(BRIEFING_SCREEN);
    g_runtime_input_byte_c = 1;
    EF_U16(0x00126552u) = 0;
    EF_U8(0x00121e94u) = 0;
    g_player_landed = 0;
    g_target_view_mode = 0;
    g_campaign_target_refresh_mode = 0;
    g_route_target_slot = 0xffffu;
    g_campaign_map_filename[0] = 0;
    g_tactical_action_enabled = 1;
    g_sim_scenario_texture = 0;
    g_map_sprite_sheet = 0;
    if (g_war_events != 0u)
        tail_jump_c3f80(g_war_events);
    skip_tallies = SKIP_TALLIES;
    MISSION_START_MINUTES = (uint32_t)(CLOCK_MINUTES + CLOCK_HOURS * 60 + 8 * 60);
    g_war_events = 0;
    g_debrief_first_slot = 0;
    if (skip_tallies == 0u || g_world_grid_marker == 0u)
        count_side_tallies_9b668();

    for (index = 0; index < 8; index++) {
        EF_U16(SLOT_HEIGHTS + 2u * (uint32_t)index) = DEFAULT_HEIGHT;
        EF_U16(SLOT_WIDTHS + 2u * (uint32_t)index) = DEFAULT_WIDTH;
    }
    group = g_group_list_head;
    for (index = 0; group != 0u && index < g_target_group_index; index++)
        group = EF_U32(group + GROUP_NEXT);
    if (group == 0u)
        return;
    if (CAMPAIGN_FREE_FLIGHT == 0u)
        copy_map_route(group);
    for (index = 0; index < (int16_t)EF_U8(group + GROUP_MEMBER_COUNT); index++) {
        ef_addr32 member = (uint32_t)((int32_t)index * MEMBER_SIZE);

        EF_U16(SLOT_HEIGHTS + 2u * (uint32_t)index) = EF_U8(EF_U32(group + GROUP_MEMBERS) + member + MEMBER_HEIGHT);
        EF_U16(SLOT_WIDTHS + 2u * (uint32_t)index) = EF_U8(EF_U32(group + GROUP_MEMBERS) + member + MEMBER_WIDTH);
    }
    fill_bytes_b3fb0(0x0019767eu, 0, 6);
    fill_bytes_b3fb0(0x00197684u, 0, 6);
    fill_bytes_b3fb0(0x00197678u, 0, 6);
    fill_bytes_b3fb0(0x0019b960u, 0, 6);
    fill_bytes_b3fb0(0x0019b96cu, 0, 6);
    fill_bytes_b3fb0(0x0019b966u, 0, 6);
}
