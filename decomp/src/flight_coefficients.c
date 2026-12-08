/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Flight-model coefficient refresh for the aircraft record at 0x432ec0. */

#include "ef_abi.h"
#include "ef_mem.h"

#define AIRCRAFT 0x00432ec0u
#define GUEST_DOUBLE(address) (*(double *)ef_guest_memory_ptr(address))
#define MACH GUEST_DOUBLE(0x00432ad8u)
#define SIX 6.0

/* 0x10a220, 849 bytes. Evaluate the derived coefficient set for the
 * current Mach number (0x432ad8) and store the results as doubles in the
 * 0x432a40..0x432c80 block; then copy the first three record pairs to
 * 0x433058/0x433040/0x433068. Every helper takes the constant 6.0 as its
 * trailing (unused) argument. */
void update_flight_coefficients_10a220(void)
{
    GUEST_DOUBLE(0x00432bc8u) = ratio_inverse_11bb80(AIRCRAFT, MACH, SIX);
    GUEST_DOUBLE(0x00432b80u) = profile_diff_clamped_11b950(AIRCRAFT, 0x00432e70u, MACH, SIX);
    GUEST_DOUBLE(0x00432c68u) = ratio_formula_11b134(AIRCRAFT, MACH, SIX);
    GUEST_DOUBLE(0x00432c80u) = profile_mix_11b3c8(AIRCRAFT, 0x00433768u, MACH, SIX);
    GUEST_DOUBLE(0x00432c10u) = profile_term_11b5a8(0x00433768u, AIRCRAFT, 0x00432f60u,
                                                     0x00432de0u, MACH, SIX);
    GUEST_DOUBLE(0x00432ba8u) = profile_sum_11b6bc(AIRCRAFT, 0x00432e70u);
    GUEST_DOUBLE(0x00432c00u) = level_below_11b694(AIRCRAFT, GUEST_DOUBLE(0x00432cc0u));
    GUEST_DOUBLE(0x00432c08u) = profile_ratio_11b644(AIRCRAFT, 0x004334e0u, 0x00432e70u,
                                                      0x00432fb8u, 0x00432e10u, MACH, SIX);
    GUEST_DOUBLE(0x00432af0u) = falloff_scaled_11bc40(AIRCRAFT, 0x00433768u, MACH);
    GUEST_DOUBLE(0x00432ab0u) = surface_coefficient_delta_11bdc0(AIRCRAFT, 0x00432de0u,
                                                                  0x00432f60u, MACH, SIX);
    GUEST_DOUBLE(0x00432be0u) = ratio_rotated_11baf8(AIRCRAFT, 0x00432e18u, 0x00433408u, MACH,
                                                      SIX, GUEST_DOUBLE(0x00432c28u));
    GUEST_DOUBLE(0x00432ae8u) = scaled_ratio_11bfc8(0x00432e68u, MACH, SIX);
    GUEST_DOUBLE(0x00432a40u) = ratio_offset_11bab4(AIRCRAFT, 0x00432e18u, MACH, SIX);
    GUEST_DOUBLE(0x00432ac0u) = ratio_combo_sum_11bf28(AIRCRAFT, 0x00432e18u, 0x00433408u, MACH,
                                                        SIX, 0x00432c50u,
                                                        GUEST_DOUBLE(0x00432c18u),
                                                        GUEST_DOUBLE(0x00432c60u));
    GUEST_DOUBLE(0x00432b28u) = profile_ratio_11bf78(AIRCRAFT, 0x00433408u, 0x00432e18u,
                                                      0x00432e68u, 0x00432ff8u, MACH, SIX);
    GUEST_DOUBLE(0x00432ac8u) = ratio_sum_11ba7c(AIRCRAFT, 0x00432e18u, 0x00432de8u,
                                                  0x00432e68u, MACH, SIX);
    GUEST_DOUBLE(0x00432ae0u) = profile_term_ratio_11b9ac(AIRCRAFT, 0x00433408u, 0x00432e18u,
                                                           0x00432e68u, 0x00432ff8u, MACH, SIX);
    EF_U32(0x00433058u) = EF_U32(AIRCRAFT);
    EF_U32(0x0043305cu) = EF_U32(AIRCRAFT + 4u);
    EF_U32(0x00433040u) = EF_U32(AIRCRAFT + 8u);
    EF_U32(0x00433044u) = EF_U32(AIRCRAFT + 12u);
    EF_U32(0x00433068u) = EF_U32(AIRCRAFT + 16u);
    EF_U32(0x0043306cu) = EF_U32(AIRCRAFT + 20u);
}
