/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/campaign_nodes.h"

#define CONFLICT_FILE    0x0018ddf8u
#define TARGET_FILE      0x0018de04u
#define NAVIGATION_FILE  0x0018de10u
#define CAMPAIGN_FILE    0x0018de1cu
#define MISSION_FILE     0x0018de28u

#define CAMPAIGN_NODE_ORDER_COUNT 24

#define GUEST_ADDRESS(value) (ef_guest_address(&(value)))

static void clear_campaign_lists(void)
{
    g_campaign_bases.head = 0;
    g_campaign_bases.tail = 0;
    g_campaign_groups.head = 0;
    g_campaign_groups.tail = 0;
    g_campaign_mobiles.head = 0;
    g_campaign_mobiles.tail = 0;
    g_campaign_sides.head = 0;
    g_campaign_sides.tail = 0;
    g_campaign_targets.head = 0;
    g_campaign_targets.tail = 0;
}

static void sort_campaign_targets(void)
{
    sort_nodes_by_order_e6848(GUEST_ADDRESS(g_campaign_node_order),
                              CAMPAIGN_NODE_ORDER_COUNT,
                              GUEST_ADDRESS(g_campaign_targets.head), EF_TARGET_AIRFIELD);
}

static void load_campaign_node_files(uint8_t load_profile)
{
    open_resource_by_name_ad440(TARGET_FILE, GUEST_ADDRESS(g_campaign_targets.head));
    sort_campaign_targets();
    adjust_list_e6818(GUEST_ADDRESS(g_campaign_targets.head));
    load_group_records_fecc(GUEST_ADDRESS(g_campaign_navigation_count),
                            GUEST_ADDRESS(g_campaign_navigation.head), NAVIGATION_FILE);
    load_campaign_variables_1001c(&g_campaign_target_count,
                                 GUEST_ADDRESS(g_campaign_targets.head),
                                 &g_campaign_mobile_count,
                                 GUEST_ADDRESS(g_campaign_mobiles.head),
                                 GUEST_ADDRESS(g_campaign_mobiles.tail),
                                 GUEST_ADDRESS(g_campaign_sides.head),
                                 GUEST_ADDRESS(g_campaign_sides.tail),
                                 g_campaign_territory,
                                 GUEST_ADDRESS(g_campaign_input_filename), load_profile);
}

static void init_campaign_grid(void)
{
    init_ground_nodes(GUEST_ADDRESS(g_campaign_targets.head),
                                GUEST_ADDRESS(g_campaign_grid_template),
                                GUEST_ADDRESS(g_campaign_territory));
}

static void reset_campaign_entries(void)
{
    reset_list_entries_ca874(GUEST_ADDRESS(g_campaign_mobiles.head),
                             GUEST_ADDRESS(g_campaign_groups.head));
}

static void build_campaign_ports(void)
{
    g_campaign_port_index = (int16_t)instantiate_list_records_bd2f4(
        GUEST_ADDRESS(g_campaign_targets.head), GUEST_ADDRESS(g_campaign_mobiles.head),
        GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail),
        GUEST_ADDRESS(g_campaign_sides.head));
    g_campaign_port_index = add_virtual_ports_f90ac(
        GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail),
        GUEST_ADDRESS(g_campaign_mobiles.head), (int16_t)g_campaign_port_index);
}

static void claim_campaign_cells(uint8_t group)
{
    ef_addr32 address = find_group_node_b4aec(
        GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail),
        group, GUEST_ADDRESS(g_campaign_sides.head));
    const ef_campaign_base *base = EF_BASE(address);

    claim_map_cells_cb3c4((int32_t)base->position.x, (int32_t)base->position.y, base->side,
                         GUEST_ADDRESS(g_campaign_territory), GUEST_ADDRESS(g_campaign_sides.head));
    lookup_tiles_cbc54(GUEST_ADDRESS(g_campaign_territory), GUEST_ADDRESS(g_campaign_targets.head));
}

static void update_campaign_port_groups(void)
{
    update_group_weights(GUEST_ADDRESS(g_campaign_bases.head),
                               GUEST_ADDRESS(g_campaign_sides.head));
    classify_entries_b059c(GUEST_ADDRESS(g_campaign_bases.head),
                           GUEST_ADDRESS(g_campaign_sides.head),
                           GUEST_ADDRESS(g_campaign_navigation.head));
}

static void rebuild_defence_sites(void)
{
    free_kind2_nodes_ca838(GUEST_ADDRESS(g_campaign_mobiles.head),
                           GUEST_ADDRESS(g_campaign_mobiles.tail));
    create_defence_sites_afc5c(GUEST_ADDRESS(g_campaign_mobiles.head),
                               GUEST_ADDRESS(g_campaign_mobiles.tail),
                               GUEST_ADDRESS(g_campaign_targets.head));
}

static void initialize_conflict_nodes(void)
{
    g_campaign_selected_side = EF_SIDE_NONE;
    g_campaign_goal_one = 0;
    g_campaign_goal_two = 0;
    g_campaign_clock_aux = 0;
    clear_campaign_lists();
    g_combat_results = 0;
    g_completion_entries = 0;
    memcpy_dc832(GUEST_ADDRESS(g_campaign_input_filename), CONFLICT_FILE, 12);
    load_campaign_node_files(0);
    clear_campaign_clock();
    randomize_orientation_b038c();
    init_campaign_grid();
    g_campaign_team_slots = 6;
    reset_campaign_entries();
    assign_slot_flags_b0df4(GUEST_ADDRESS(g_campaign_mobiles.head),
                           GUEST_ADDRESS(g_campaign_targets.head),
                           GUEST_ADDRESS(g_campaign_sides.head));
    build_campaign_ports();
    claim_campaign_cells(EF_SIDE_RUSSIAN);
    rebuild_defence_sites();
    update_group_weights(GUEST_ADDRESS(g_campaign_bases.head),
                               GUEST_ADDRESS(g_campaign_sides.head));
    copy_ids_of_colocated_records_be3f4(GUEST_ADDRESS(g_campaign_mobiles.head),
                                       GUEST_ADDRESS(g_campaign_bases.head));
    classify_entries_b059c(GUEST_ADDRESS(g_campaign_bases.head),
                           GUEST_ADDRESS(g_campaign_sides.head),
                           GUEST_ADDRESS(g_campaign_navigation.head));
    g_campaign_conflict = 0;
}

static void advance_campaign_nodes(void)
{
    shuffle_words_b0cfc(GUEST_ADDRESS(g_campaign_node_order), CAMPAIGN_NODE_ORDER_COUNT,
                       EF_TARGET_AIRFIELD, 10);
    sort_campaign_targets();
    recharge_sub_entries_cac4c(GUEST_ADDRESS(g_campaign_targets.head));
    clear_indexed_subentry_flags_cb614(GUEST_ADDRESS(g_campaign_targets.head),
                                      g_combat_results, g_combat_result_count);
    apply_campaign_record_events_cafc8(GUEST_ADDRESS(g_campaign_mobiles.head),
                                       g_combat_results, g_combat_result_count);
    refresh_node_blocks_caea0(GUEST_ADDRESS(g_campaign_mobiles.head),
                              g_completion_entries, (int16_t)g_completion_entry_count);
    g_campaign_selected_side = (int16_t)move_side_record_c0b04(
        GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail),
        GUEST_ADDRESS(g_campaign_mobiles.head), GUEST_ADDRESS(g_campaign_targets.head),
        GUEST_ADDRESS(g_campaign_sides.head), GUEST_ADDRESS(g_campaign_groups.head), 6);
    if (g_campaign_selected_side == EF_SIDE_NONE) {
        restore_side_relations(GUEST_ADDRESS(g_campaign_sides.head));
        turn_attacked_sides_hostile(GUEST_ADDRESS(g_campaign_sides.head),
                              GUEST_ADDRESS(g_campaign_mobiles.head),
                              GUEST_ADDRESS(g_campaign_targets.head),
                              g_combat_results, g_combat_result_count);
        ally_nato_with_sweden(GUEST_ADDRESS(g_campaign_sides.head),
                                GUEST_ADDRESS(g_campaign_bases.head));
    }
}

static void initialize_campaign_nodes(void)
{
    if (g_campaign_load_mode != 0) {
        clear_campaign_lists();
        load_campaign_node_files((uint8_t)g_campaign_load_mode);
        reset_campaign_entries();
        init_campaign_grid();
        g_campaign_load_mode = 0;
    } else {
        advance_campaign_nodes();
    }

    if (g_campaign_bases.head != 0) {
        free_list_b1974(GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail));
        g_campaign_bases.tail = 0;
        g_campaign_bases.head = 0;
    }
    build_campaign_ports();
    if (g_campaign_selected_side != EF_SIDE_NONE)
        claim_campaign_cells((uint8_t)g_campaign_selected_side);
    mark_records_by_map_cell_cb55c(GUEST_ADDRESS(g_campaign_mobiles.head),
                                   GUEST_ADDRESS(g_campaign_territory),
                                   GUEST_ADDRESS(g_campaign_sides.head));
    copy_ids_of_colocated_records_be3f4(GUEST_ADDRESS(g_campaign_mobiles.head),
                                       GUEST_ADDRESS(g_campaign_bases.head));
    update_campaign_port_groups();
}

static void rebuild_campaign_missions(void)
{
    int16_t next_id = (int16_t)list_count(GUEST_ADDRESS(g_campaign_groups.head));

    rebuild_defence_sites();
    /* The original 0xcc7d0 forwards this signed ID to 0xcc90c. */
    next_id = (int16_t)request_slot_groups_cc90c(
        next_id, GUEST_ADDRESS(g_campaign_groups.head), GUEST_ADDRESS(g_campaign_groups.tail),
        GUEST_ADDRESS(g_campaign_mobiles.head), GUEST_ADDRESS(g_campaign_targets.head),
        GUEST_ADDRESS(g_campaign_sides.head));
    if ((g_campaign_day & 1) == 0) {
        next_id = request_site_pair_missions(
            next_id, GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail),
            GUEST_ADDRESS(g_campaign_groups.head), GUEST_ADDRESS(g_campaign_groups.tail),
            GUEST_ADDRESS(g_campaign_mobiles.head), GUEST_ADDRESS(g_campaign_navigation.head),
            GUEST_ADDRESS(g_campaign_sides.head));
    }
    g_last_route_event = run_node_passes_bc610(
        next_id, GUEST_ADDRESS(g_campaign_bases.head), GUEST_ADDRESS(g_campaign_bases.tail),
        GUEST_ADDRESS(g_campaign_groups.head), GUEST_ADDRESS(g_campaign_groups.tail),
        GUEST_ADDRESS(g_campaign_mobiles.head), GUEST_ADDRESS(g_campaign_navigation.head),
        GUEST_ADDRESS(g_campaign_targets.head), GUEST_ADDRESS(g_campaign_sides.head));
    copy_matching_fields_cabe8(GUEST_ADDRESS(g_campaign_bases.head),
                               GUEST_ADDRESS(g_campaign_targets.head));
    link_matching_entries_be320(GUEST_ADDRESS(g_campaign_groups.head),
                                GUEST_ADDRESS(g_campaign_mobiles.head));
    update_columns_b0238(GUEST_ADDRESS(g_campaign_groups.head), 6);
    dump_state_b3084(CAMPAIGN_FILE, GUEST_ADDRESS(g_campaign_targets.head),
                     GUEST_ADDRESS(g_campaign_mobiles.head), GUEST_ADDRESS(g_campaign_sides.head),
                     GUEST_ADDRESS(g_campaign_territory), g_campaign_day,
                     g_campaign_hour, g_campaign_minute, g_campaign_orientation_kind,
                     g_campaign_orientation_spread, g_campaign_orientation_heading);
    dump_lists_to_file_b3168(MISSION_FILE, GUEST_ADDRESS(g_campaign_groups.head),
                             GUEST_ADDRESS(g_campaign_mobiles.head), GUEST_ADDRESS(g_campaign_bases.head),
                             g_campaign_port_index, 0, 0, g_campaign_minute, g_campaign_orientation_kind);
    release_pointer_1379c8();
    g_side_relations = build_side_relation_table(
        GUEST_ADDRESS(g_side_relation_count), GUEST_ADDRESS(g_campaign_sides.head));
}

/* 0xb0f5c, 1888 bytes. Rebuild the node lists for a conflict, a loaded
 * campaign or the next turn. Evaluate the campaign goals before building
 * the next set of missions. */
uint32_t initialize_global_node_state(void)
{
    g_campaign_node_scratch = guest_alloc_fmt_cc6c0(0x78, 0);
    if (g_campaign_conflict != 0)
        initialize_conflict_nodes();
    else
        initialize_campaign_nodes();

    if (first_goal_met_b0c34(0, GUEST_ADDRESS(g_campaign_sides.head),
                            GUEST_ADDRESS(g_campaign_bases.head),
                            GUEST_ADDRESS(g_campaign_mobiles.head),
                            GUEST_ADDRESS(g_campaign_targets.head)) != 0)
        g_campaign_goal_one = 1;
    else if (second_goal_met_b0c9c(0, GUEST_ADDRESS(g_campaign_sides.head),
                                  GUEST_ADDRESS(g_campaign_bases.head),
                                  GUEST_ADDRESS(g_campaign_mobiles.head)) != 0)
        g_campaign_goal_two = 1;
    else
        rebuild_campaign_missions();

    if (g_campaign_node_scratch != 0)
        free_checked(g_campaign_node_scratch);
    g_campaign_node_scratch = 0;
    return 0;
}

/* 0xcc7d0, 23 bytes. Forward two stack arguments to cc90c with the 16-bit register argument sign-extended. */
void forward_word_args_cc7d0(int16_t a, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, uint32_t s1)
{
    guest_fn_cc90c_x((int32_t)a, u1, u2, u3, s0, s1);
}
