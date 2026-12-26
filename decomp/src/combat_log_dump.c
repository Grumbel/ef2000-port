/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The statistics of the losses and their text file. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* The place of SIDE in the statistics: 0 for NATO and its friends, 1 for a
 * neutral side, 2 for an enemy, -1 for none of them. */
static int summary_side(uint32_t side)
{
    if ((uint16_t)side_is_friendly(EF_SIDE_NATO, side, ef_guest_address(&g_campaign_sides)) != 0u)
        return 0;
    if ((uint16_t)side_is_hostile(EF_SIDE_NATO, side, ef_guest_address(&g_campaign_sides)) != 0u)
        return 2;
    if ((uint16_t)side_is_neutral(EF_SIDE_NATO, side, ef_guest_address(&g_campaign_sides)) != 0u)
        return 1;
    return -1;
}

/* Clear the losses of the three sides of one type. */
#define CLEAR_LOSSES(losses) fill_bytes_b3fb0(ef_guest_address(losses), 0u, 6u)

/* 0x9a348, 400 bytes. Clear the statistics of the losses. */
void clear_loss_statistics(void)
{
	g_loss_totals[0] = 0u;
	g_loss_totals[1] = 0u;
	g_loss_totals[2] = 0u;
	fill_bytes_b3fb0(ef_guest_address(g_losses_by_kind), 0u, sizeof(uint16_t [3][4]));
	CLEAR_LOSSES(g_lost_fighters);
	CLEAR_LOSSES(g_lost_bombers);
	CLEAR_LOSSES(g_lost_transport_planes);
	CLEAR_LOSSES(g_lost_helicopters);
	CLEAR_LOSSES(g_lost_tankers);
	CLEAR_LOSSES(g_lost_awacs);
	CLEAR_LOSSES(g_lost_air_defences);
	CLEAR_LOSSES(g_lost_transporters);
	CLEAR_LOSSES(g_lost_tanks);
	CLEAR_LOSSES(g_lost_supply_ships);
	CLEAR_LOSSES(g_lost_carriers);
	CLEAR_LOSSES(g_lost_battleships);
	CLEAR_LOSSES(g_destroyed_ewr_sites);
	CLEAR_LOSSES(g_destroyed_choke_points);
	CLEAR_LOSSES(g_destroyed_political_sites);
	CLEAR_LOSSES(g_destroyed_oil_rigs);
	CLEAR_LOSSES(g_destroyed_airfields);
	CLEAR_LOSSES(g_destroyed_ports);
	CLEAR_LOSSES(g_destroyed_dams);
	g_plane_history_count = 0;
	g_ground_history_count = 0;
	g_tally_history_count = 0;
	g_area_history_count = 0;
}

/* 0x9a544, 221 bytes. Create the next numbered file "sum<n>.txt" and write its
 * title, the day and the time to it. Returns the stream. */
uint32_t open_loss_report(void)
{
    uint8_t frame[0x24];
    uint32_t f = (uint32_t)(uintptr_t)frame;
    int16_t n = (int16_t)EF_U16(0x0012dda8u);
    uint32_t h;
    uint32_t i;
    for (i = 0u; i < 20u; i++)
        frame[i] = EF_U8(0x00098bd0u + i);
    for (i = 0u; i < 5u; i++)
        frame[0x14u + i] = EF_U8(0x00098be4u + i);
    EF_U16(0x0012dda8u) = (uint16_t)(n + 1);
    signed_to_digits_cbd0f(n, f + 0x1cu, 10u);
    strcat_9ca57(f, f + 0x1cu);
    strcat_9ca57(f, f + 0x14u);
    h = guest_fn_bc36a_w(f, 0x0018b0f0u);
    if (h == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018b0f4u);
    stream_printf_bc400(h, EF_LOCALIZED(0x00131754u));
    stream_printf_bc400(h, EF_LOCALIZED(0x0013177fu));
    stream_printf_bc400(h, EF_LOCALIZED(0x00131792u), g_campaign_day + 1);
    stream_printf_bc400(h, 0x0018b114u, g_campaign_hour, g_campaign_minute, g_campaign_second);
    return h;
}

/* 0x9ab6c, 280 bytes. Write the number of losses of each side to STREAM, in all and
 * by kind. */
void write_loss_totals(uint32_t stream)
{
    stream_printf_bc400(stream, EF_LOCALIZED(0x0013179bu));
    stream_printf_bc400(stream, EF_LOCALIZED(0x001317b8u), (int16_t)g_loss_totals[0]);
    stream_printf_bc400(stream, EF_LOCALIZED(0x001317cau), (int16_t)g_loss_totals[1]);
    stream_printf_bc400(stream, EF_LOCALIZED(0x001317e0u), (int16_t)g_loss_totals[2]);
    stream_printf_bc400(stream, EF_LOCALIZED(0x0013180cu));
    stream_printf_bc400(stream, EF_LOCALIZED(0x001317f9u), (int16_t)g_losses_by_kind[0][0], (int16_t)g_losses_by_kind[1][0], (int16_t)g_losses_by_kind[2][0]);
    stream_printf_bc400(stream, EF_LOCALIZED(0x00131823u), (int16_t)g_losses_by_kind[0][1], (int16_t)g_losses_by_kind[1][1], (int16_t)g_losses_by_kind[2][1]);
    stream_printf_bc400(stream, EF_LOCALIZED(0x00131835u), (int16_t)g_losses_by_kind[0][2], (int16_t)g_losses_by_kind[1][2], (int16_t)g_losses_by_kind[2][2]);
    stream_printf_bc400(stream, EF_LOCALIZED(0x00131846u), (int16_t)g_losses_by_kind[0][3], (int16_t)g_losses_by_kind[1][3], (int16_t)g_losses_by_kind[2][3]);
    stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9ac84, 448 bytes. Write the lost aircraft of each side by type to STREAM. */
void write_plane_losses(ef_addr32 stream)
{
	stream_printf_bc400(stream, EF_LOCALIZED(0x0013185cu));
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131871u));
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131894u), (uint32_t)(int16_t)g_lost_fighters[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001318abu), (uint32_t)(int16_t)g_lost_fighters[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001318c5u), (uint32_t)(int16_t)g_lost_fighters[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001318deu), (uint32_t)(int16_t)g_lost_bombers[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001318f0u), (uint32_t)(int16_t)g_lost_bombers[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131905u), (uint32_t)(int16_t)g_lost_bombers[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131919u), (uint32_t)(int16_t)g_lost_transport_planes[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131930u), (uint32_t)(int16_t)g_lost_transport_planes[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x0013194au), (uint32_t)(int16_t)g_lost_transport_planes[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131963u), (uint32_t)(int16_t)g_lost_tankers[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x0013197cu), (uint32_t)(int16_t)g_lost_tankers[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131998u), (uint32_t)(int16_t)g_lost_tankers[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001319b3u), (uint32_t)(int16_t)g_lost_awacs[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001319c4u), (uint32_t)(int16_t)g_lost_awacs[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x001319d8u), (uint32_t)(int16_t)g_lost_awacs[2]);
	stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9ae44, 517 bytes. Write the lost ground units and ships of each side by type to
 * STREAM. */
void write_surface_unit_losses(ef_addr32 stream)
{
	stream_printf_bc400(stream, EF_LOCALIZED(0x001319ebu));
	stream_printf_bc400(stream, EF_LOCALIZED(0x001319fdu), (uint32_t)(int16_t)g_lost_air_defences[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131a14u), (uint32_t)(int16_t)g_lost_air_defences[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131a2du), (uint32_t)(int16_t)g_lost_air_defences[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131a46u), (uint32_t)(int16_t)g_lost_transporters[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131a5du), (uint32_t)(int16_t)g_lost_transporters[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131a77u), (uint32_t)(int16_t)g_lost_transporters[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131a90u), (uint32_t)(int16_t)g_lost_tanks[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131aa3u), (uint32_t)(int16_t)g_lost_tanks[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131ab9u), (uint32_t)(int16_t)g_lost_tanks[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131aceu), (uint32_t)(int16_t)g_lost_supply_ships[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131aedu), (uint32_t)(int16_t)g_lost_supply_ships[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131b0fu), (uint32_t)(int16_t)g_lost_supply_ships[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131b30u), (uint32_t)(int16_t)g_lost_carriers[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131b4au), (uint32_t)(int16_t)g_lost_carriers[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131b66u), (uint32_t)(int16_t)g_lost_carriers[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131b82u), (uint32_t)(int16_t)g_lost_battleships[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131b9eu), (uint32_t)(int16_t)g_lost_battleships[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131bbdu), (uint32_t)(int16_t)g_lost_battleships[2]);
	stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9b04c, 600 bytes. Write the destroyed target areas of each side by type to
 * STREAM. */
void write_area_losses(ef_addr32 stream)
{
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131bdbu));
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131bf6u), (uint32_t)(int16_t)g_destroyed_ewr_sites[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131c11u), (uint32_t)(int16_t)g_destroyed_ewr_sites[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131c2fu), (uint32_t)(int16_t)g_destroyed_ewr_sites[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131c4cu), (uint32_t)(int16_t)g_destroyed_choke_points[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131c67u), (uint32_t)(int16_t)g_destroyed_choke_points[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131c85u), (uint32_t)(int16_t)g_destroyed_choke_points[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131ca2u), (uint32_t)(int16_t)g_destroyed_political_sites[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131cbcu), (uint32_t)(int16_t)g_destroyed_political_sites[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131cd9u), (uint32_t)(int16_t)g_destroyed_political_sites[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131cf5u), (uint32_t)(int16_t)g_destroyed_oil_rigs[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d0eu), (uint32_t)(int16_t)g_destroyed_oil_rigs[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d2au), (uint32_t)(int16_t)g_destroyed_oil_rigs[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d45u), (uint32_t)(int16_t)g_destroyed_airfields[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d5bu), (uint32_t)(int16_t)g_destroyed_airfields[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d72u), (uint32_t)(int16_t)g_destroyed_airfields[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d88u), (uint32_t)(int16_t)g_destroyed_ports[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131d99u), (uint32_t)(int16_t)g_destroyed_ports[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131dadu), (uint32_t)(int16_t)g_destroyed_ports[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131dc0u), (uint32_t)(int16_t)g_destroyed_dams[0]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131dd1u), (uint32_t)(int16_t)g_destroyed_dams[1]);
	stream_printf_bc400(stream, EF_LOCALIZED(0x00131de5u), (uint32_t)(int16_t)g_destroyed_dams[2]);
	stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9b668, 278 bytes. Count the units of each kind that NATO and its friends,
 * the neutral sides and the enemy have before the event. */
void count_units_by_side(void)
{
    ef_addr32 address;

    fill_bytes_b3fb0(ef_guest_address(g_units_left), 0u, sizeof(uint16_t [4][3]));
    fill_bytes_b3fb0(ef_guest_address(g_units_before), 0u, sizeof(uint16_t [4][3]));
    for (address = g_campaign_mobiles.head; address != 0u; address = EF_MOBILE(address)->next) {
        const ef_campaign_mobile *unit = EF_MOBILE(address);
        int side;

        if (unit->status != EF_STATUS_OK && unit->status != EF_STATUS_CRIPPLED &&
            unit->status != EF_STATUS_DISABLED && unit->status != EF_STATUS_DAMAGED)
            continue;
        side = summary_side(unit->side);
        if (side < 0)
            continue;
        g_units_left[unit->kind][side]++;
        g_units_before[unit->kind][side]++;
    }
}

/* 0x9b780, 287 bytes. Take the units that the combat results destroyed off
 * g_units_left. */
void subtract_lost_units(void)
{
    int16_t i;

    for (i = 0; (int32_t)i < (int32_t)g_combat_result_count; i++) {
        const ef_combat_result *result = EF_COMBAT_RESULT(i);
        ef_addr32 address;

        if (result->outcome != EF_STATUS_DEAD)
            continue;
        for (address = g_campaign_mobiles.head; address != 0u; address = EF_MOBILE(address)->next) {
            const ef_campaign_mobile *unit = EF_MOBILE(address);
            int side;

            if (unit->number != (uint16_t)result->target_unit)
                continue;
            side = summary_side(unit->side);
            if (side >= 0)
                g_units_left[result->target_kind][side]--;
            break;
        }
    }
}

/* 0x9a4d8, 108 bytes. Clear the histories and the statistics of the losses. */
void clear_war_statistics(void)
{
    guest_fn_b3fb0(ef_guest_address(g_total_loss_history), 0, 0x78);
    guest_fn_b3fb0(ef_guest_address(g_plane_loss_history), 0, 0x78);
    guest_fn_b3fb0(ef_guest_address(g_ground_loss_history), 0, 0x78);
    guest_fn_b3fb0(ef_guest_address(g_area_loss_history), 0, 0x78);
    g_plane_history_count = 0;
    g_ground_history_count = 0;
    g_tally_history_count = 0;
    g_area_history_count = 0;
    clear_loss_statistics();
}
