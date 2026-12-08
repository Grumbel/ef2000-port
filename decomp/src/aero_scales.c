/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Per-frame aerodynamic scale factors of the flight model. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = EF_U32(src + 4u);
}

/* 0x000e6e58, 674 bytes. Update the flight model's derived factors.
 * The ramp 0x432bd8 is zero below the threshold 0x432bb8, the full value
 * 0x432bb0 at or above 0x432bc0 and follows a half sine between them; it
 * is added to 0x432bd0 into 0x432c60. Mode 2 (0x43399e) forces the
 * geometry rebuild (0x109ec0, 0x10a220). Without the flag 0x43397f the
 * factors are copied from their fixed defaults; otherwise they are
 * computed from the dynamic pressure terms 0x432da0/0x432da8, the load
 * factor 0x432200 and the reference values at 0x433040..0x43306c. */
void update_aero_scales_e6e58(void)
{
    double q;
    double t;

    EF_U32(0x00432bd8u) = 0u;
    EF_U32(0x00432bdcu) = 0u;
    if (EF_F64(0x00432ad8u) > EF_F64(0x00432bb8u)) {
        copy_double(0x00432bd8u, 0x00432bb0u);
        if (EF_F64(0x00432ad8u) < EF_F64(0x00432bc0u))
            EF_F64(0x00432bd8u) =
                (1.0 + guest_fn_b45ac(((EF_F64(0x00432ad8u) - EF_F64(0x00432bb8u)) * EF_F64(0x00190becu) /
                                        (EF_F64(0x00432bc0u) - EF_F64(0x00432bb8u)) +
                                        EF_F64(0x00190bf4u)) *
                                       EF_F64(0x00190bfcu))) *
                EF_F64(0x00432bb0u);
    }
    EF_F64(0x00432c60u) = EF_F64(0x00432bd0u) + EF_F64(0x00432bd8u);
    if (EF_U8(0x0043399eu) == 2u)
        EF_U8(0x0043399au) = 1u;
    if (EF_U8(0x0043399au) != 0u) {
        derive_geometry_records_109ec0();
        guest_fn_10a220();
    }
    if (EF_U8(0x0043397fu) == 0u) {
        copy_double(0x00432be8u, 0x00432ba8u);
        copy_double(0x00432cb0u, 0x00432c68u);
        copy_double(0x00432b78u, 0x00432b80u);
        copy_double(0x00432b20u, 0x00432a40u);
        copy_double(0x00432b40u, 0x00432ac0u);
        return;
    }
    q = EF_F64(0x00432da0u) * EF_F64(0x00190c0cu) * (1.0 + EF_F64(0x00432200u)) * EF_F64(0x00433058u);
    EF_U32(0x00432be8u) = 0u;
    EF_U32(0x00432becu) = 0u;
    q = square_double_b3fd0(EF_F64(0x00433068u)) * q;
    EF_F64(0x00432b78u) = -pow_b3fec(10.0, 12.0) / q;
    if (EF_U8(0x0043397cu) != 0u)
        copy_double(0x00432b78u, 0x00432b80u);
    EF_F64(0x00432cb0u) = EF_F64(0x00432c68u);
    EF_F64(0x00432390u) =
        (EF_F64(0x00432c88u) * EF_F64(0x00432818u) + EF_F64(0x00432c20u) -
         (EF_F64(0x00432818u) * EF_F64(0x00432c10u) + EF_F64(0x00432ca0u))) /
        EF_F64(0x00432c68u);
    t = (1.0 + EF_F64(0x00432200u)) * EF_F64(0x00432da0u) * EF_F64(0x00433058u);
    EF_F64(0x00432b30u) =
        EF_F64(0x00432f30u) * EF_F64(0x00190c14u) / (square_double_b3fd0(EF_F64(0x00433040u)) * t);
    t = square_double_b3fd0(1.0 + EF_F64(0x00432200u)) * EF_F64(0x00432da0u);
    EF_F64(0x00432b20u) = EF_F64(0x00432da8u) * EF_F64(0x00190c1cu) / t;
    EF_F64(0x00432b40u) =
        EF_F64(0x00432da8u) * EF_F64(0x00190c24u) / ((1.0 + EF_F64(0x00432200u)) * EF_F64(0x00432da0u));
}
