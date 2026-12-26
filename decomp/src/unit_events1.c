/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Unit event notifications. */

static void unit_event_common(ef_addr32 unit, uint32_t arg, uint32_t kind, uint32_t code)
{
    if (unit == 0u)
        return;
    create_unit_87db8(EF_UNIT(unit)->x, EF_UNIT(unit)->y, EF_UNIT(unit)->z,
                      0, 0, 0, 0, kind, 0, unit);
    if (g_network_game != 0u)
        send_packet_41(EF_UNIT(unit)->id, (int16_t)arg, (uint8_t)code,
                       EF_PROJECTILE(g_last_projectile)->number);
    relink_random_objects_8873c((int32_t)(int16_t)arg, unit, code, g_last_projectile);
}

/* 0x88664, 106 bytes. Launch chaff against radar guidance. */
void unit_event_88664(ef_addr32 unit, uint32_t arg)
{
    unit_event_common(unit, arg, EF_ROUND_CHAFF, 2u);
}

/* 0x886d0, 106 bytes. Launch a flare against infrared guidance. */
void unit_event_886d0(ef_addr32 unit, uint32_t arg)
{
    unit_event_common(unit, arg, EF_ROUND_FLARE, 1u);
}
