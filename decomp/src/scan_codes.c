/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Classes of keyboard scan codes. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xbeb20, 353 bytes. Map a keyboard scan code to the 1..23 index of the matching function key, 0 for none. */
uint32_t scan_code_to_function_key_beb20(uint8_t code)
{
    switch (code) {
    case EF_TARGET_AIR_DEFENSE: return 1;
    case EF_TARGET_PORT: return 2;
    case EF_TARGET_OIL_AND_SUPPLY_DUMP: return 3;
    case EF_TARGET_POL_TYPE: return 4;
    case EF_TARGET_SUPPLY_DUMP: return 5;
    case EF_TARGET_CHOKE_POINT: return 6;
    case EF_TARGET_C4_TYPE: return 7;
    case EF_TARGET_POWER_STATION: return 8;
    case EF_TARGET_ARTILLERY_UNIT: return 9;
    case EF_TARGET_GROUND_FORCE: return 10;
    case EF_TARGET_TROOPS: return 11;
    case EF_TARGET_ECM_FORCE: return 12;
    case EF_TARGET_DAM: return 13;
    case EF_TARGET_POLITICAL_INDUSTRIAL: return 14;
    case EF_TARGET_EWR_SITE: return 15;
    case EF_TARGET_TRIPLE_A: return 16;
    case EF_TARGET_SAM_SITE: return 17;
    case EF_TARGET_SUPPLY_UNIT: return 18;
    case EF_TARGET_AWACS_TYPE: return 19;
    case EF_TARGET_JSTARS_TYPE: return 20;
    case EF_TARGET_REFUELLER_TYPE: return 21;
    case EF_TARGET_AA_TYPE: return 22;
    case EF_TARGET_NAVY_GROUP: return 23;
    default: return 0;
    }
}

/* 0xcbd30, 451 bytes. Weight for a scan code (0 when unmapped); the original is a binary decision tree. */
uint8_t scan_code_weight_cbd30(uint8_t code)
{
    static const uint8_t ranges[][3] = {
        {EF_TARGET_GLOBES, EF_TARGET_GLOBES, 95},
        {EF_TARGET_DISHES, EF_TARGET_CONTROL_BUILDING, 100},
        {EF_TARGET_HQ_BUILDING, EF_TARGET_HQ_BUILDING, 100},
        {EF_TARGET_COMMAND_VEHICLE, EF_TARGET_COMMAND_VEHICLE, 85},
        {EF_TARGET_COMMAND_BUNKER, EF_TARGET_COMMS_BUILDING, 90},
        {EF_TARGET_GLOBE_ARRAY, EF_TARGET_GLOBE_ARRAY, 100},
        {EF_TARGET_ACCESS_ROAD, EF_TARGET_HARDENED_WAREHOUSE, 95},
        {EF_TARGET_CAMOUFLAGED_WAREHOUSE, EF_TARGET_CAMOUFLAGED_WAREHOUSE, 50},
        {EF_TARGET_SMALL_WAREHOUSE, EF_TARGET_SMALL_WAREHOUSE, 40},
        {EF_TARGET_LARGE_WAREHOUSE, EF_TARGET_LARGE_WAREHOUSE, 50},
        {EF_TARGET_MUNITIONS_BUILDING, EF_TARGET_MUNITIONS_BUILDING, 100},
        {EF_TARGET_STACKED_CONTAINERS, EF_TARGET_STACKED_CONTAINERS, 50},
        {EF_TARGET_ROAD_RAIL_BRIDGE, EF_TARGET_RAIL_TUNNEL, 100},
        {EF_TARGET_BRIDGING_VEHICLES, EF_TARGET_RAIL_CROSSING, 95},
        {EF_TARGET_SHELTERED_TERMINUS, EF_TARGET_SHELTERED_TERMINUS, 50},
        {EF_TARGET_TILE_ROOF_BUILDING, EF_TARGET_TILE_ROOF_BUILDING, 40},
        {EF_TARGET_MULTI_STOREY_OFFICES, EF_TARGET_MULTI_STOREY_OFFICES, 95},
        {EF_TARGET_SMALL_FACTORY, EF_TARGET_SMALL_FACTORY, 40},
        {EF_TARGET_LARGE_FACTORY, EF_TARGET_LARGE_FACTORY, 95},
        {EF_TARGET_POWER_STATION_TOWERS, EF_TARGET_POWER_STATION_TOWERS, 50},
        {EF_TARGET_FACTORY_CHIMNEYS, EF_TARGET_CITY_BUILDING, 40},
        {EF_TARGET_OIL_REFINERY, EF_TARGET_OIL_REFINERY, 95},
        {EF_TARGET_OIL_CONTAINERS, EF_TARGET_OIL_CONTAINERS, 60},
        {EF_TARGET_PUMPING_STATION, EF_TARGET_OILRIGS, 100},
        {EF_TARGET_CYLINDRICAL_VESSELS, EF_TARGET_CONNECTING_PIPE, 40},
        {EF_TARGET_NUCLEAR_POWER_BUILDING, EF_TARGET_NUCLEAR_POWER_BUILDING, 100},
        {EF_TARGET_COOLING_TOWER, EF_TARGET_COOLING_TOWER, 85},
        {EF_TARGET_MINERAL_BURN_BUILDING, EF_TARGET_MINERAL_BURN_BUILDING, 50},
        {EF_TARGET_HAS2, EF_TARGET_HAS2, 90},
        {EF_TARGET_HANGAR8, EF_TARGET_HANGAR8, 95},
        {EF_TARGET_HANGAR4, EF_TARGET_HANGAR4, 90},
        {EF_TARGET_CONTROL_TOWER, EF_TARGET_CONTROL_TOWER, 100},
        {EF_TARGET_APRON, EF_TARGET_APRON, 95},
        {EF_TARGET_RUNWAY, EF_TARGET_RUNWAY, 100},
        {EF_TARGET_SA_6, EF_TARGET_ZSU_23_4_SHILKA, 95},
        {EF_TARGET_T80, EF_TARGET_T80, 85},
        {EF_TARGET_BRIDGING_VEHICLE, EF_TARGET_BRIDGING_VEHICLE, 95},
        {EF_TARGET_FORTIFIED_MARINER, EF_TARGET_FORTIFIED_MARINER, 40},
        {EF_TARGET_QUAY, EF_TARGET_DOCKSIDE_CRANE, 100},
        {EF_TARGET_DRY_DOCK, EF_TARGET_DRY_DOCK, 60},
        {EF_TARGET_DAM_SLUICE_CONTROL, EF_TARGET_DAM_GENERATION_PLANT, 60},
        {EF_TARGET_POLITICAL_BUILDING, EF_TARGET_POLITICAL_BUILDING, 50},
        {EF_TARGET_TRUCK, EF_TARGET_BMP_1, 60},
        {EF_TARGET_CHALLENGER, EF_TARGET_WARRIOR, 85},
        {EF_TARGET_AWACS_TYPE, EF_TARGET_JSTARS_TYPE, 100},
        {EF_TARGET_AA_TYPE, EF_TARGET_AA_TYPE, 100},
    };
    uint32_t i;

    for (i = 0; i < sizeof(ranges) / sizeof(ranges[0]); i++) {
        if (code >= ranges[i][0] && code <= ranges[i][1])
            return ranges[i][2];
    }
    return 0;
}

/* 0xa60, 57 bytes. First key code with a pending request, else the default 0x3f. */
uint32_t find_pending_key_a60(void)
{
    uint32_t code;

    for (code = 0x80; code < 0xd0; code++)
        if (request_returns_cf_a00(code) != 0)
            return code;
    for (code = 0x60; code < 0x67; code++)
        if (request_returns_cf_a00(code) != 0)
            return code;
    return 0x3f;
}

/* 0xcc8e0, 3 bytes. Returns the ESC scan code. */
uint8_t return_esc_cc8e0(void)
{
    return 0x1b;
}

/* 0xfaa30, 202 bytes. Map a scan code to a key class, 0 if unmapped. */
uint8_t scan_code_class_faa30(uint8_t code)
{
    switch (code) {
    case EF_TARGET_EWR_SITE:
    case EF_TARGET_AIR_DEFENSE:
    case EF_TARGET_ECM_FORCE:
    case EF_TARGET_TRIPLE_A:
    case EF_TARGET_SAM_SITE:
        return 7;
    case EF_TARGET_C4_TYPE:
    case EF_TARGET_SUPPLY_DUMP:
    case EF_TARGET_CHOKE_POINT:
    case EF_TARGET_POLITICAL_INDUSTRIAL:
    case EF_TARGET_POL_TYPE:
    case EF_TARGET_POWER_STATION:
    case EF_TARGET_PORT:
    case EF_TARGET_DAM:
    case EF_TARGET_OIL_AND_SUPPLY_DUMP:
    case EF_TARGET_SUPPLY_UNIT:
        return 0xa;
    case EF_TARGET_AIRFIELD:
        return 6;
    case EF_TARGET_ARTILLERY_UNIT:
    case EF_TARGET_GROUND_FORCE:
    case EF_TARGET_TROOPS:
        return 0xb;
    case EF_TARGET_AWACS_TYPE:
        return 5;
    case EF_TARGET_JSTARS_TYPE:
        return 0x12;
    case EF_TARGET_REFUELLER_TYPE:
        return 0x13;
    case EF_TARGET_AA_TYPE:
    case EF_TARGET_NAVY_GROUP:
        return 9;
    default:
        return 0;
    }
}
