/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* The statistics count what the side g_loss_side has lost: 0 NATO and its
 * friends, 1 the neutral sides, 2 the enemy. */

/* 0x9aa78, 182 bytes. Count a destroyed target area of TYPE. The caller also
 * passes the combat result in EAX, which is not used. */
void count_destroyed_area(int16_t type)
{
    int16_t side = g_loss_side;

    switch (type) {
    case EF_TARGET_EWR_SITE:
        g_destroyed_ewr_sites[side]++;
        break;
    case EF_TARGET_CHOKE_POINT:
        g_destroyed_choke_points[side]++;
        break;
    case EF_TARGET_POLITICAL_INDUSTRIAL:
        g_destroyed_political_sites[side]++;
        break;
    case EF_TARGET_POL_TYPE:
        g_destroyed_oil_rigs[side]++;
        break;
    case EF_TARGET_AIRFIELD:
        g_destroyed_airfields[side]++;
        break;
    case EF_TARGET_PORT:
        g_destroyed_ports[side]++;
        break;
    case EF_TARGET_DAM:
        g_destroyed_dams[side]++;
        break;
    }
    /* The original writes it back, which matters when the counter overlaps
     * it. */
    g_loss_side = side;
}

/* 0x9a8b4, 228 bytes. Count the lost aircraft of the combat result at RESULT.
 * TYPE is used when the result names no unit. */
void count_lost_plane(ef_addr32 result, uint32_t type)
{
    int32_t unit = EF_RESULT_AT(result, 0)->target_unit;
    int16_t side;

    if (unit != -1)
        type = EF_MOBILE(guest_fn_c1b8c_w(unit, ef_guest_address(&g_campaign_mobiles)))->type;
    type &= 0xff;
    if (type == 0xff)
        return;
    side = g_loss_side;
    if ((uint16_t)guest_fn_cc584_w(type) != 0)
        g_lost_fighters[side]++;
    else if ((uint16_t)guest_fn_cc5fc_w(type) != 0)
        g_lost_bombers[side]++;
    else if ((uint16_t)guest_fn_cc628_w(type) != 0)
        g_lost_transport_planes[side]++;
    else if ((uint16_t)guest_fn_cc654_w(type) != 0)
        g_lost_other_planes[side]++;
    else if ((uint16_t)guest_fn_cc67c_w(type) != 0)
        g_lost_tankers[side]++;
    else if ((uint16_t)guest_fn_cc694_w(type) != 0 || (uint16_t)guest_fn_cc6ac_w(type) != 0)
        g_lost_awacs[side]++;
}

/* 0x9a998, 224 bytes. Count the lost ship or ground unit of the combat result
 * at RESULT. */
void count_lost_surface_unit(ef_addr32 result)
{
    uint32_t type = EF_MOBILE(guest_fn_c1b8c_w(EF_RESULT_AT(result, 0)->target_unit,
        ef_guest_address(&g_campaign_mobiles)))->type;
    int16_t side = g_loss_side;

    if (EF_RESULT_AT(result, 0)->target_kind == EF_RESULT_GROUND) {
        if (guest_fn_41e24_w(type) != 0)
            g_lost_air_defences[side]++;
        else if (guest_fn_41f00_w(type) != 0)
            g_lost_tanks[side]++;
        else if (guest_fn_41ea0_w(type) != 0)
            g_lost_transporters[side]++;
    } else {
        if (guest_fn_41df4_w(type) != 0)
            g_lost_supply_ships[side]++;
        else if (guest_fn_41ec8_w(type) != 0)
            g_lost_battleships[side]++;
        else if (guest_fn_41e84_w(type) != 0)
            g_lost_carriers[side]++;
    }
}
