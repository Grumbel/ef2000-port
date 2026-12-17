/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Whether a target group has been knocked out. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GROUP_KIND 0x0bu
#define GROUP_COUNT 0x2au
#define GROUP_MEMBERS 0x2cu
#define MEMBER_SIZE 21u
#define MEMBER_TYPE 0u
#define MEMBER_HEALTH 5u
#define MEMBER_PRESENT 6u

#define KIND_AIRFIELD 0x31u
#define KIND_SHIPS 0x49u

#define WRECKED 25u       /* health at or below counts as destroyed */
#define INTACT 100u
#define LOST_SHARE 0x0018eb84u      /* 0.4 */
#define AIRFIELD_SHARE 0x0018eb7cu  /* 0.65 */
#define SHIPS_SHARE 0x0018eb74u     /* 0.5 */

static int is_member_unit(ef_addr32 member)
{
    uint8_t type = EF_U8(member + MEMBER_TYPE);

    return EF_U8(member + MEMBER_PRESENT) != 0u && type != 0xffu && type != 0xfeu;
}

static double share(int32_t part, int32_t whole)
{
    return (double)(int16_t)part / (double)(int16_t)whole;
}

static uint32_t generic_knocked_out(ef_addr32 group)
{
    int32_t units = 0;
    int32_t wrecked = 0;
    int16_t i;

    for (i = 0; i < EF_S16(group + GROUP_COUNT); ++i) {
        ef_addr32 member = EF_U32(group + GROUP_MEMBERS) + (int32_t)i * MEMBER_SIZE;
        if (is_member_unit(member)) {
            if (EF_U8(member + MEMBER_HEALTH) <= WRECKED)
                ++wrecked;
            ++units;
        }
    }
    if ((int16_t)units == 0)
        return 1u;
    return share(wrecked, units) > EF_F64(LOST_SHARE) ? 1u : 0u;
}

/* Airfields: any intact runway (types 0x35/0x37) keeps it open; else
 * enough of the facilities (0x32..0x34, 0x36) must be wrecked. */
static uint32_t airfield_knocked_out(ef_addr32 group)
{
    int32_t facilities = 0;
    int32_t wrecked = 0;
    int32_t runways = 0;
    int16_t i;

    for (i = 0; i < EF_S16(group + GROUP_COUNT); ++i) {
        ef_addr32 member = EF_U32(group + GROUP_MEMBERS) + (int32_t)i * MEMBER_SIZE;
        uint8_t type = EF_U8(member + MEMBER_TYPE);
        if ((type == 0x37u || type == 0x35u) && EF_U8(member + MEMBER_HEALTH) >= INTACT) {
            ++runways;
        } else if (type == 0x36u || type == 0x32u || type == 0x34u || type == 0x33u) {
            if (EF_U8(member + MEMBER_HEALTH) <= WRECKED)
                ++wrecked;
            ++facilities;
        }
    }
    if ((int16_t)facilities == 0)
        return 1u;
    if ((int16_t)runways != 0)
        return 0u;
    if (share(wrecked, facilities) < EF_F64(AIRFIELD_SHARE))
        return 0u;
    return 1u;
}

/* Naval groups: any intact capital ship (0x4b/0x4d) keeps it alive;
 * else half of all members must be wrecked. */
static uint32_t ships_knocked_out(ef_addr32 group)
{
    int32_t members = 0;
    int32_t wrecked = 0;
    int32_t capital = 0;
    int16_t i;

    for (i = 0; i < EF_S16(group + GROUP_COUNT); ++i) {
        ef_addr32 member = EF_U32(group + GROUP_MEMBERS) + (int32_t)i * MEMBER_SIZE;
        uint8_t type = EF_U8(member + MEMBER_TYPE);
        if ((type == 0x4bu || type == 0x4du) && EF_U8(member + MEMBER_HEALTH) >= INTACT)
            ++capital;
        else if (is_member_unit(member) && EF_U8(member + MEMBER_HEALTH) <= WRECKED)
            ++wrecked;
        ++members;
    }
    if ((int16_t)capital != 0)
        return 0u;
    /* An empty group divides 0/0; the x87 compare is unordered and the original reports it intact. */
    if (!(share(wrecked, members) >= EF_F64(SHIPS_SHARE)))
        return 0u;
    return 1u;
}

/* 0x000bc7ec, 711 bytes. 1 when the target group GROUP is knocked out:
 * no units are left or the wrecked share exceeds 40% (airfields and
 * naval groups have their own rules); 0 for group kinds that cannot be. */
uint32_t group_knocked_out_bc7ec(ef_addr32 group)
{
    switch (EF_U8(group + GROUP_KIND)) {
    case 0x00: case 0x05: case 0x0b: case 0x13: case 0x1d: case 0x26:
    case 0x2b: case 0x39: case 0x4f: case 0x56:
        return generic_knocked_out(group);
    case KIND_AIRFIELD:
        return airfield_knocked_out(group);
    case KIND_SHIPS:
        return ships_knocked_out(group);
    default:
        return 0u;
    }
}
