/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Jump-table code mappers. */

/* 0x3aa8, 61 bytes. Map a code (1-based) to a constant via a jump table (codes outside the range give 26). */
uint8_t map_code_3aa8(uint32_t code)
{
    switch ((uint8_t)(code - 1u)) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 4: return 3;
    case 5: return 4;
    case 6: return 5;
    case 7: return 6;
    case 8: return 7;
    case 9: return 8;
    case 10: return 9;
    case 13: return 10;
    case 14: return 11;
    case 15: return 12;
    default: return 26;
    }
}

/* 0x3b1c, 59 bytes. Map a code to a constant via a jump table (codes outside the range give 26). */
uint8_t map_code_3b1c(uint32_t code)
{
    switch ((uint8_t)(code)) {
    case 0: return 13;
    case 1: return 14;
    case 2: return 15;
    case 3: return 16;
    case 4: return 17;
    case 5: return 18;
    case 6: return 19;
    case 7: return 20;
    case 8: return 21;
    case 9: return 22;
    case 10: return 23;
    case 11: return 24;
    case 12: return 25;
    default: return 26;
    }
}

/* 0x74448, 53 bytes. Map a code to a constant via a jump table (codes outside the range give 1). */
uint32_t map_code_74448(uint32_t code)
{
    switch ((uint8_t)(code)) {
    case 1: return 2;
    case 17: return 2;
    case 18: return 2;
    case 19: return 4;
    case 20: return 2;
    case 21: return 2;
    case 24: return 6;
    case 25: return 2;
    case 26: return 10;
    case 27: return 4;
    case 28: return 2;
    case 29: return 4;
    case 30: return 10;
    case 31: return 2;
    case 32: return 3;
    case 33: return 3;
    case 34: return 6;
    case 35: return 6;
    case 36: return 4;
    default: return 1;
    }
}

/* 0xba0e4, 43 bytes. The kind of load for a target (EF_TARGET_...). */
uint8_t load_kind_for_target(uint32_t target)
{
    switch ((uint8_t)target) {
    case EF_TARGET_GLOBES: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_DISHES: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_DIRECTIONAL_RADAR: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_CONTROL_BUILDING: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_HQ_BUILDING: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_COMMAND_VEHICLE: return EF_LOAD_ROCKETS;
    case EF_TARGET_COMMAND_BUNKER: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_COMMS_BUILDING: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_GLOBE_ARRAY: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_ACCESS_ROAD: return EF_LOAD_RUNWAY;
    case EF_TARGET_HARDENED_WAREHOUSE: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_CAMOUFLAGED_WAREHOUSE: return EF_LOAD_BOMBS;
    case EF_TARGET_SMALL_WAREHOUSE: return EF_LOAD_BOMBS;
    case EF_TARGET_LARGE_WAREHOUSE: return EF_LOAD_BOMBS;
    case EF_TARGET_MUNITIONS_BUILDING: return EF_LOAD_BOMBS;
    case EF_TARGET_STACKED_CONTAINERS: return EF_LOAD_BOMBS;
    case EF_TARGET_ROAD_RAIL_BRIDGE: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_ROAD_BRIDGE: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_RAIL_BRIDGE: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_ROAD_TUNNEL: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_RAIL_TUNNEL: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_BRIDGING_VEHICLES: return EF_LOAD_ROCKETS;
    case EF_TARGET_ROAD_JUNCTION: return EF_LOAD_RUNWAY;
    case EF_TARGET_RAIL_CROSSING: return EF_LOAD_BOMBS;
    case EF_TARGET_SHELTERED_TERMINUS: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_TILE_ROOF_BUILDING: return EF_LOAD_BOMBS;
    case EF_TARGET_MULTI_STOREY_OFFICES: return EF_LOAD_BOMBS;
    case EF_TARGET_SMALL_FACTORY: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_LARGE_FACTORY: return EF_LOAD_BOMBS;
    case EF_TARGET_POWER_STATION_TOWERS: return EF_LOAD_BOMBS;
    case EF_TARGET_FACTORY_CHIMNEYS: return EF_LOAD_BOMBS;
    case EF_TARGET_TOWN_BUILDING: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_CITY_BUILDING: return EF_LOAD_BOMBS;
    case EF_TARGET_OIL_REFINERY: return EF_LOAD_BOMBS;
    case EF_TARGET_OIL_CONTAINERS: return EF_LOAD_BOMBS;
    case EF_TARGET_PUMPING_STATION: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_OILRIGS: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_CYLINDRICAL_VESSELS: return EF_LOAD_BOMBS;
    case EF_TARGET_CONNECTING_PIPE: return EF_LOAD_BOMBS;
    case EF_TARGET_NUCLEAR_POWER_BUILDING: return EF_LOAD_BOMBS;
    case EF_TARGET_COOLING_TOWER: return EF_LOAD_BOMBS;
    case EF_TARGET_MINERAL_BURN_BUILDING: return EF_LOAD_BOMBS;
    case EF_TARGET_HAS2: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_HANGAR8: return EF_LOAD_BOMBS;
    case EF_TARGET_HANGAR4: return EF_LOAD_BOMBS;
    case EF_TARGET_CONTROL_TOWER: return EF_LOAD_BOMBS;
    case EF_TARGET_APRON: return EF_LOAD_RUNWAY;
    case EF_TARGET_RUNWAY: return EF_LOAD_RUNWAY;
    case EF_TARGET_DISPERSED: return EF_LOAD_BOMBS;
    case EF_TARGET_SA_6: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_SA_11: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_PATRIOT: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_RAPIER: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_MARCONI_S723: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_MARCONI_S373: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_M_163_VULCAN: return EF_LOAD_ANTI_RADAR;
    case EF_TARGET_ZSU_23_4_SHILKA: return EF_LOAD_ROCKETS;
    case EF_TARGET_T80: return EF_LOAD_ROCKETS;
    case EF_TARGET_BRIDGING_VEHICLE: return EF_LOAD_ROCKETS;
    case EF_TARGET_MOBILE_BRIDGE: return EF_LOAD_ROCKETS;
    case EF_TARGET_FORTIFIED_MARINER: return EF_LOAD_BOMBS;
    case EF_TARGET_QUAY: return EF_LOAD_BOMBS;
    case EF_TARGET_POL_PLATFORM: return EF_LOAD_BOMBS;
    case EF_TARGET_DOCKSIDE_CRANE: return EF_LOAD_BOMBS;
    case EF_TARGET_DRY_DOCK: return EF_LOAD_BOMBS;
    case EF_TARGET_DAM_SLUICE_CONTROL: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_DAM_GENERATION_PLANT: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_TENT: return EF_LOAD_BOMBS;
    case EF_TARGET_POLITICAL_BUILDING: return EF_LOAD_GUIDED_BOMBS;
    case EF_TARGET_HOSPITAL: return EF_LOAD_BOMBS;
    case EF_TARGET_CHURCH: return EF_LOAD_BOMBS;
    case EF_TARGET_TRUCK: return EF_LOAD_ROCKETS;
    case EF_TARGET_BMP_1: return EF_LOAD_ROCKETS;
    case EF_TARGET_CHALLENGER: return EF_LOAD_ROCKETS;
    case EF_TARGET_D_30: return EF_LOAD_ROCKETS;
    case EF_TARGET_M198: return EF_LOAD_ROCKETS;
    case EF_TARGET_MLRS: return EF_LOAD_ROCKETS;
    case EF_TARGET_M110: return EF_LOAD_ROCKETS;
    case EF_TARGET_M1973: return EF_LOAD_ROCKETS;
    case EF_TARGET_RM70: return EF_LOAD_ROCKETS;
    case EF_TARGET_ROLAND: return EF_LOAD_ROCKETS;
    case EF_TARGET_WARRIOR: return EF_LOAD_ROCKETS;
    case EF_TARGET_AWACS_TYPE: return EF_LOAD_AIR;
    case EF_TARGET_JSTARS_TYPE: return EF_LOAD_AIR;
    case EF_TARGET_REFUELLER_TYPE: return EF_LOAD_AIR;
    case EF_TARGET_AA_TYPE: return EF_LOAD_AIR;
    case EF_TARGET_NAVY_GROUP: return EF_LOAD_SEA;
    default: return EF_LOAD_STANDARD;
    }
}

/* 0xbbdc4, 106 bytes. Map an index through the mapper chosen by kind (0..3: 0xbbbe4, 0xbbb34, 0xbbae4, 0xbbd8c) and look the result up in the 11-byte rows at 0x134087; kinds above 3 give 0. */
uint32_t lookup_mapped_code_bbdc4(uint32_t kind, uint32_t index, uint32_t row)
{
    uint8_t r;
    switch ((uint8_t)kind) {
    case 0: r = map_code_flag_bbbe4((uint8_t)index); break;
    case 1: r = map_code_5_6_bbb34((uint8_t)index); break;
    case 2: r = map_code_9_10_bbae4((uint8_t)index); break;
    case 3: r = map_code_class_bbd8c((uint8_t)index); break;
    default: return 0u;
    }
    return EF_U8(0x00134087u + (row & 0xffu) * 11u + r);
}

/* 0xbbf1c, 447 bytes. Roll the chance for a code 1..36: true when a random
 * word modulo MODULUS is below BELOW. Codes 28..32 and codes outside 1..36
 * never succeed and draw no random number. */
uint32_t roll_code_chance_bbf1c(uint8_t code)
{
    static const uint8_t chance[36][2] = {
        { 10, 4 }, { 10, 6 }, { 10, 2 }, { 10, 2 }, { 10, 4 }, { 10, 2 },
        { 10, 2 }, { 10, 9 }, { 10, 9 }, { 10, 9 }, { 10, 9 }, { 10, 7 },
        { 10, 9 }, { 10, 8 }, { 10, 9 }, { 10, 5 }, { 10, 5 }, { 10, 5 },
        { 10, 5 }, { 10, 5 }, { 10, 5 }, { 10, 5 }, { 10, 5 }, { 10, 5 },
        { 10, 5 }, { 10, 5 }, { 100, 2 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
        { 0, 0 }, { 0, 0 }, { 100, 4 }, { 100, 6 }, { 100, 6 }, { 100, 6 }
    };
    uint8_t index = (uint8_t)(code - 1u);

    if (index >= 36u || chance[index][0] == 0)
        return 0;
    return (uint32_t)((uint16_t)step_generator_a45b3() % chance[index][0]) < chance[index][1] ? 1u : 0u;
}

/* 0xbb7c0, 693 bytes. Code for the record at REC from its kind (byte 0,
 * 0..0x24) and a class 1..7: for record types 2 and 10 (byte 2) the class
 * is load_kind_for_target of the byte at the pointer +0x51, type 1 has class 6
 * and every other type class 4. Unlisted kinds and classes give 0. */
uint32_t record_class_code_bb7c0(ef_addr32 rec)
{
    static const uint8_t code[37][7] = {
        { 0x20, 0x1e, 0x20, 0x1c, 0x1d, 0x1e, 0x1e }, /* 0 */
        { 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a }, /* 1 */
        { 0x19, 0x1a, 0x19, 0x19, 0x18, 0x1a, 0x1b }, /* 2 */
        { 0x1d, 0x1c, 0x1d, 0x1c, 0x1a, 0x1d, 0x1d }, /* 3 */
        { 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c }, /* 4 */
        { 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c }, /* 5 */
        { 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a }, /* 6 */
        { 0x1b, 0x1b, 0x1b, 0x1a, 0x1a, 0x1a, 0x1b }, /* 7 */
        { 0x1b, 0x1b, 0x1b, 0x1a, 0x18, 0x1a, 0x1b }, /* 8 */
        { 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c }, /* 9 */
        { 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c }, /* 10 */
        { 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c }, /* 11 */
        { 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x16 }, /* 12 */
        { 0x1a, 0x1a, 0x1a, 0x1a, 0x00, 0x1a, 0x18 }, /* 13 */
        { 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a }, /* 14 */
        { 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c }, /* 15 */
        { 0x16, 0x1c, 0x16, 0x16, 0x1c, 0x1c, 0x1c }, /* 16 */
        { 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00 }, /* 17 */
        { 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a }, /* 18 */
        { 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00 }, /* 19 */
        { 0x1c, 0x16, 0x1c, 0x1c, 0x16, 0x16, 0x1c }, /* 20 */
        { 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a }, /* 21 */
        { 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e }, /* 22 */
        { 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e }, /* 23 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 24 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 25 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 26 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 27 */
        { 0x00, 0x1e, 0x00, 0x1e, 0x00, 0x00, 0x00 }, /* 28 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 29 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 30 */
        { 0x00, 0x1e, 0x00, 0x1e, 0x00, 0x00, 0x00 }, /* 31 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 32 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 33 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 34 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* 35 */
        { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } /* 36 */
    };
    uint8_t type = EF_U8(rec + 2u);
    uint8_t kind = EF_U8(rec);
    uint8_t cls;

    if (type == 2u || type == 10u)
        cls = load_kind_for_target(EF_U8(EF_U32(rec + 0x51u)));
    else if (type == 1u)
        cls = 6u;
    else
        cls = 4u;
    if (kind > 0x24u || (uint8_t)(cls - 1u) > 6u)
        return 0;
    return code[kind][cls - 1u];
}

/* 0xbbae4, 26 bytes. Map a code 0..26 to 9 or 10 (0 when out of range). */
uint8_t map_code_9_10_bbae4(uint8_t code)
{
    static const uint8_t table[27] = { 10, 10, 9, 9, 9, 10, 10, 10, 9, 9, 9, 10, 9, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9, 9, 9 };

    return code > 0x1a ? 0 : table[code];
}

/* 0xbbb34, 26 bytes. Map a code 0..12 to 5 or 6 (0 when out of range). */
uint8_t map_code_5_6_bbb34(uint8_t code)
{
    return code > 0xc ? 0 : (code >= 11 ? 6 : 5);
}

/* 0xbbbe4, 23 bytes. Map a code 0..36 to a flag. */
uint8_t map_code_flag_bbbe4(uint8_t code)
{
    static const uint8_t table[37] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0 };

    return code > 0x24 ? 0 : table[code];
}

/* 0xbbd8c, 37 bytes. Map a code 1..100 to a class 0..8 (0 when out of range). */
uint8_t map_code_class_bbd8c(uint8_t code)
{
    static const uint8_t table[100] = {
        7, 7, 7, 2, 0, 2, 3, 4, 2, 7, 0, 8, 4, 2, 2, 2, 2, 2, 0, 2,
        2, 2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 2, 2, 2, 2, 0, 2, 2,
        2, 2, 0, 2, 2, 2, 2, 2, 0, 4, 2, 2, 2, 8, 8, 2, 0, 7, 7, 7,
        7, 7, 7, 7, 3, 3, 3, 0, 0, 0, 0, 3, 0, 2, 2, 2, 3, 2, 0, 2,
        2, 2, 2, 2, 2, 0, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
    };
    uint8_t idx = (uint8_t)(code - 1);

    return idx > 0x63 ? 0 : table[idx];
}

/* 0xbcb50, 111 bytes. */
uint32_t code_in_set_bcb50(uint32_t code)
{
    code &= 0xffu;
    if (code >= 0x3a && code <= 0x41)
        return 1;
    if (code == 1 || code == 2 || code == 3)
        return 1;
    return code >= 0x5f && code <= 0x64;
}

/* 0xbcbc0, 54 bytes. Is the kind one of 8, 0xe, 0xf, 0x11, 0x13, 0x16, 0x17, 0x1a? */
uint32_t is_kind_bcbc0(uint32_t kind)
{
    kind &= 0xffu;
    return kind == 0x16 || kind == 0x17 || kind == 0xe || kind == 0xf ||
           kind == 0x11 || kind == 8 || kind == 0x13 || kind == 0x1a;
}

/* 0xbcec0, 87 bytes. */
uint32_t code_pair_matches_bcec0(uint8_t value, uint8_t code)
{
    if (code == 0x31)
        return value == 0 || value == 2;
    if (code == 0x49)
        return value == 1 || value == 2;
    if (code == 0x0b)
        return value == 2;
    return 0;
}

/* 0xcbef4, 12 bytes. AL if it is 1..4, else 0. */
uint8_t code_if_one_to_four(uint8_t code)
{
    if (code < 1 || code > 4)
        return 0;
    return code;
}

/* 0xcc584, 119 bytes. A fighter or ground attack aircraft. */
uint32_t plane_is_fighter(uint8_t type)
{
    return type <= EF_PLANE_MIG31 || type == EF_PLANE_A10 || type == EF_PLANE_SU25;
}

/* 0xcc5fc, 44 bytes. A bomber. */
uint32_t plane_is_bomber(uint8_t type)
{
    return type >= EF_PLANE_F117 && type <= EF_PLANE_SU34;
}

/* 0xcc628, 44 bytes. A transport aircraft or helicopter. */
uint32_t plane_is_transport(uint8_t type)
{
    return type == EF_PLANE_C130 || type == EF_PLANE_C17 || type == EF_PLANE_AN225
        || type == EF_PLANE_IL76 || type == EF_PLANE_MI26 || type == EF_PLANE_CH47;
}

/* 0xcc654, 39 bytes. A helicopter, or the C130. */
uint32_t plane_is_helicopter(uint8_t type)
{
    return type == EF_PLANE_C130 || type == EF_PLANE_AH1 || type == EF_PLANE_CH47
        || type == EF_PLANE_MI26 || type == EF_PLANE_MI24;
}

/* 0xcc67c, 24 bytes. A tanker. */
uint32_t plane_is_tanker(uint8_t type)
{
    return type == EF_PLANE_R767 || type == EF_PLANE_IL78M;
}

/* 0xcc694, 24 bytes. An AWACS. */
uint32_t plane_is_awacs(uint8_t type)
{
    return type == EF_PLANE_E767 || type == EF_PLANE_A50;
}

/* 0xcc6ac, 17 bytes. A JSTARS. */
uint32_t plane_is_jstars(uint8_t type)
{
    return type == EF_PLANE_J767;
}

/* 0xcc7e8, 52 bytes. DL in {0x16, 0x17, 0x0e, 0x11, 0x13} and AL is 2. */
uint32_t pair_matches_cc7e8(uint8_t value, uint8_t kind)
{
    if (kind == 0x16 || kind == 0x17 || kind == 0x0e || kind == 0x11 || kind == 0x13)
        return value == 2;
    return 0;
}

/* 0xcc81c, 34 bytes. DL is 8 or 0x1a and AL is 2. */
uint32_t pair_matches_cc81c(uint8_t value, uint8_t kind)
{
    if (kind == 8 || kind == 0x1a)
        return value == 2;
    return 0;
}

/* 0xcc894, 74 bytes. */
uint32_t pick_variant_cc894(uint8_t code)
{
    if (code == EF_TARGET_AIRFIELD || code == EF_TARGET_PORT)
        return 3;
    if (code == EF_TARGET_SUPPLY_DUMP || code == EF_TARGET_OIL_AND_SUPPLY_DUMP)
        return 2;
    return ((step_generator_a45b3() & 0xffffu) % 2u) + 1u;
}
