/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Jump-table dispatchers. */

/* 0x8c988, 103 bytes. Report a tactical action for a record whose mode word (+0x45) selects one of nine action codes. */
void notify_record_action_8c988(ef_addr32 rec)
{
    uint32_t sel;
    if (EF_U16(rec + 0x20u) == 0u)
        return;
    switch (EF_U16(rec + 0x45u)) {
    case 0: sel = EF_U8(EF_LOCALIZED(0x00130b9cu)); break;
    case 1: sel = 0x1bu; break;
    case 2: case 3: case 4: case 5: sel = 0x1eu; break;
    case 6: sel = 0x20u; break;
    case 7: sel = 0x1fu; break;
    case 8: sel = 0x1du; break;
    default: return;
    }
    notify_tactical_action((int32_t)EF_S16(rec + 0x20u), sel);
}

/* 0xcc51c, 103 bytes. Whether SIDE plans missions of MISSION_TYPE. Patrols,
 * supply and defence are always allowed (JSTARS patrols to NATO only), close
 * air support needs a stance of 1 to 3, all others EF_STANCE_ATTACK. */
uint32_t side_plans_mission_type(uint32_t side, uint32_t sides, uint32_t mission_type)
{
    uint32_t node = EF_U32(sides);
    uint8_t type = (uint8_t)mission_type;

    while (node != 0u) {
        if (EF_SIDE(node)->side == (uint16_t)side && type <= EF_MISSION_FERRY) {
            uint8_t stance;

            switch (type) {
            case EF_MISSION_NONE:
            case EF_MISSION_INTC:
            case EF_MISSION_CAP:
            case EF_MISSION_RESCAP:
            case EF_MISSION_LAND_SUPPLY:
            case EF_MISSION_SEA_SUPPLY:
            case EF_MISSION_AWACS_PATROL:
            case EF_MISSION_AIR_DEFENSE:
            case EF_MISSION_CARRIER:
            case EF_MISSION_FERRY:
                return 1u;
            case EF_MISSION_JSTARS_PATROL:
                return (uint16_t)side == EF_SIDE_NATO;
            case EF_MISSION_CAS:
                stance = EF_SIDE(node)->stance;
                if (stance == 0u)
                    return 0u;
                if (stance <= 3u)
                    return 1u;
                break;
            default:
                stance = EF_SIDE(node)->stance;
                if (stance < EF_STANCE_ATTACK)
                    return 0u;
                if (stance == EF_STANCE_ATTACK)
                    return 1u;
                if (stance == 3u)
                    return 0u;
                break;
            }
        }
        node = EF_SIDE(node)->next;
    }
    return 0u;
}
