/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* Palette clearing and argument-forwarding wrappers. */

/* 0xd65e8, 34 bytes. Upload an all-zero (black) 0x300-byte palette. */
void set_black_palette_d65e8(void)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 buf = native_palette_frame();
    fill_bytes_b3fb0(buf, 0, 0x300);
    apply_palette_d663c(buf);
#else
    uint8_t buf[0x300];

    fill_bytes_b3fb0((uint32_t)(uintptr_t)buf, 0, 0x300);
    apply_palette_d663c((uint32_t)(uintptr_t)buf);
#endif
}

/* 0xcc7d0, 23 bytes. Forward two stack arguments to cc90c with the 16-bit register argument sign-extended. */
void forward_word_args_cc7d0(int16_t a, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, uint32_t s1)
{
    guest_fn_cc90c_x((int32_t)a, u1, u2, u3, s0, s1);
}

/* 0xf8600. Forward the site-pair mission arguments and return the next ID. */
int16_t forward_word_args_f8600(int16_t next_id, ef_addr32 site_list,
                                 uint32_t weights, ef_addr32 head,
                                 ef_addr32 tail, ef_addr32 ships,
                                 uint32_t claim_context, ef_addr32 group)
{
    return create_site_pair_missions_f9448(next_id, site_list, weights, head,
                                           tail, ships, claim_context, group);
}

/* 0xf9448. Create a mission for each eligible pair of different sites,
 * passing the latest mission number to each subsequent pair. */
int16_t create_site_pair_missions_f9448(int16_t next_id, ef_addr32 site_list,
                                        uint32_t weights, ef_addr32 head,
                                        ef_addr32 tail, ef_addr32 ships,
                                        uint32_t claim_context, ef_addr32 group)
{
    ef_addr32 owner;
    ef_addr32 site;

    for (owner = EF_U32(site_list); owner != 0; owner = EF_U32(owner + 4u)) {
        if (EF_U8(owner + 0x0cu) != 'I' || EF_U16(owner + 0x50u) == 0 ||
            EF_U8(owner + 0x32u) == 0)
            continue;

        for (site = EF_U32(site_list); site != 0; site = EF_U32(site + 4u)) {
            ef_addr32 slots;

            if ((uint16_t)group_flag_positive_cc22c(EF_U8(owner + 0x0bu),
                                                   EF_U8(site + 0x0bu), group) == 0 ||
                EF_U8(site + 0x0cu) != 'I' || EF_U16(site + 0x50u) == 0 ||
                EF_U16(site + 0x25u) == 0 || site == owner)
                continue;

            slots = create_route_slots_fc1e8(EF_U8(owner + 0x0bu), 0x0e);
            if (slots == 0)
                continue;

            if ((uint16_t)validate_entry_slots_f8b14(slots, owner, site,
                                                     (uint32_t)(int32_t)next_id,
                                                     ships, group, claim_context) != 0) {
                next_id = (int16_t)create_mission_f8e44(slots, 0, owner, site, 0,
                                                       (uint32_t)(int32_t)next_id,
                                                       head, tail, claim_context,
                                                       ships, site_list, weights, 0, group);
            }
            free_entry_array_b1700(slots);
        }
    }
    return next_id;
}
